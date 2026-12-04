# SPDX-License-Identifier: GPL-3.0-or-later
"""Translate a PS-X EXE into host C under build/recomp/.

One C function per discovered function. The delay-slot instruction is
emitted before the branch or jump takes effect. Direct jal calls that
function. jalr, and jr through a register other than a return through
ra, go through the function-start table. A jump or call whose target is
BIOS A (0xa0), B (0xb0), or C (0xc0) goes to a stub.

This is a local translator. It does not import OpenTM2.

    python3 tools/recomp_translate.py build/disc/SLUS_004.91
"""

from __future__ import annotations

import argparse
import hashlib
import csv
import struct
import sys
from collections.abc import Iterable
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TSV = ROOT / "docs" / "research" / "re" / "game-functions.tsv"
OUT = ROOT / "build" / "recomp"
GEN = OUT / "gen"
BIOS = {0xA0: "A", 0xB0: "B", 0xC0: "C"}
REGIMM = {0x00, 0x01, 0x10, 0x11}
CHUNK = 40


class ToolError(Exception):
    pass


def read_exe(path: Path) -> tuple[int, int, int, bytes]:
    if not path.is_file():
        raise ToolError(f"file not found: {path}")
    return parse_exe(path.read_bytes())


def parse_exe(data: bytes) -> tuple[int, int, int, bytes]:
    if len(data) < 0x800 or data[:8] != b"PS-X EXE":
        raise ToolError("not a PS-X EXE (bad magic)")
    pc, _gp, load, size = struct.unpack_from("<IIII", data, 0x10)
    if load % 4 or size % 4 or len(data) < 0x800 + size:
        raise ToolError("PS-X EXE text is truncated or misaligned")
    return pc, load, size, data[0x800:0x800 + size]


def read_tsv(path: Path) -> list[int]:
    if not path.is_file():
        return []
    starts = []
    with path.open(encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle, delimiter="\t")
        if reader.fieldnames != ["address", "size", "name"]:
            raise ToolError("function lead table has unexpected columns")
        for row in reader:
            starts.append(int(row["address"], 16))
    return starts


def simm(imm: int) -> int:
    return imm - 0x10000 if imm & 0x8000 else imm


def jump_target(addr: int, word: int) -> int:
    return ((addr + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)


def branch_target(addr: int, word: int) -> int:
    return (addr + 4 + (simm(word & 0xFFFF) << 2)) & 0xFFFFFFFF


def op_of(word: int) -> int:
    return (word >> 26) & 0x3F


def is_control(word: int) -> bool:
    op = op_of(word)
    if op in (0x02, 0x03, 0x04, 0x05, 0x06, 0x07):
        return True
    if op == 0x01 and ((word >> 16) & 0x1F) in REGIMM:
        return True
    if op == 0x00 and (word & 0x3F) in (0x08, 0x09):
        return True
    return False


def control_target(addr: int, word: int) -> int | None:
    op = op_of(word)
    if op in (0x02, 0x03):
        return jump_target(addr, word)
    if op in (0x04, 0x05, 0x06, 0x07) or (
        op == 0x01 and ((word >> 16) & 0x1F) in REGIMM
    ):
        return branch_target(addr, word)
    return None


def is_stack_prologue(word: int) -> bool:
    op = op_of(word)
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    imm = simm(word & 0xFFFF)
    return op == 0x09 and rs == 29 and rt == 29 and imm < 0 and imm % 4 == 0


class Image:
    def __init__(self, pc: int, load: int, text: bytes):
        self.pc = pc
        self.load = load
        self.text = text
        self.words = [
            struct.unpack_from("<I", text, index)[0]
            for index in range(0, len(text), 4)
        ]
        self.end = load + len(text)

    def in_text(self, addr: int) -> bool:
        return self.load <= addr < self.end and (addr - self.load) % 4 == 0

    def word(self, addr: int) -> int:
        return self.words[(addr - self.load) // 4]


def tsv_bodies(image: Image, leads: list[tuple[int, int]]) -> list[tuple[int, int]]:
    bodies = []
    for start, size in leads:
        if image.in_text(start) and size > 0 and image.in_text(start + size - 4):
            bodies.append((start, start + size))
    bodies.sort()
    return bodies


def read_lead_sizes(path: Path) -> list[tuple[int, int]]:
    if not path.is_file():
        return []
    rows = []
    with path.open(encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle, delimiter="\t")
        for row in reader:
            rows.append((int(row["address"], 16), int(row["size"], 10)))
    return rows


def in_bodies(addr: int, bodies: list[tuple[int, int]]) -> bool:
    lo = 0
    hi = len(bodies) - 1
    while lo <= hi:
        mid = (lo + hi) // 2
        start, end = bodies[mid]
        if addr < start:
            hi = mid - 1
        elif addr >= end:
            lo = mid + 1
        else:
            return True
    return False


def usa_startup_callbacks(image: Image) -> list[int]:
    """Read the descriptor table used by 0x8007a628 on the hash-checked USA image."""
    begin = image.word(0x8007F9B0)
    end = image.word(0x8007F9B4)
    if (begin, end) != (0x80010000, 0x8001007C):
        raise ToolError("unexpected USA startup descriptor table")
    callbacks = []
    for slot in range(begin, end, 4):
        descriptor = image.word(slot)
        if not image.in_text(descriptor):
            raise ToolError(f"startup descriptor outside text at 0x{slot:08x}")
        callback = image.word(descriptor)
        if callback != 0:
            if not image.in_text(callback):
                raise ToolError(f"startup callback outside text at 0x{descriptor:08x}")
            callbacks.append(callback)
    return callbacks


def discover(image: Image, lead_starts: list[int], bodies: list[tuple[int, int]]) -> list[int]:
    """Function starts from the EXE, checked against the lead table."""
    starts = {addr for addr in lead_starts if image.in_text(addr)}
    if image.in_text(image.pc):
        starts.add(image.pc)
    for index, word in enumerate(image.words):
        if is_stack_prologue(word):
            addr = image.load + index * 4
            if not in_bodies(addr, bodies):
                starts.add(addr)
    changed = True
    while changed:
        changed = False
        ordered = sorted(starts)
        limit_of = {
            start: ordered[index + 1] if index + 1 < len(ordered) else image.end
            for index, start in enumerate(ordered)
        }
        for start in ordered:
            limit = limit_of[start]
            for _addr, word, target in cfg_edges(image, start, limit):
                if target is None or not image.in_text(target):
                    continue
                if op_of(word) == 0x03 or target < start or target >= limit:
                    if target not in starts:
                        starts.add(target)
                        changed = True
    return sorted(starts)


def cfg_edges(image: Image, start: int, limit: int, entries: Iterable[int] = ()):
    """Yield (addr, word, direct_target or None) for one function walk."""
    seen: set[int] = set()
    stack = [start, *entries]
    while stack:
        addr = stack.pop()
        if addr in seen or addr < start or addr >= limit or not image.in_text(addr):
            continue
        seen.add(addr)
        word = image.word(addr)
        op = op_of(word)
        funct = word & 0x3F
        control = is_control(word)
        target = control_target(addr, word) if control else None
        yield addr, word, target
        if not control:
            stack.append(addr + 4)
            continue
        # A delay instruction can still be reached as an independent entry.
        # Only skip over it on this branch or call's own fall-through.
        returns_to_next = op == 0 and funct == 0x09 and ((word >> 11) & 31) != 0
        if op in (0x01, 0x03, 0x04, 0x05, 0x06, 0x07) or returns_to_next:
            stack.append(addr + 8)
        if target is not None and start <= target < limit:
            stack.append(target)


def ranges_for(image: Image, starts: list[int]) -> list[tuple[int, int]]:
    ranges = []
    for index, start in enumerate(starts):
        if index + 1 < len(starts):
            end = starts[index + 1]
        else:
            end = start
            for addr, word, _target in cfg_edges(image, start, image.end):
                size = 8 if is_control(word) and image.in_text(addr + 4) else 4
                end = max(end, addr + size)
            if end == start:
                end = start + 4
        if end <= start or not image.in_text(start) or end > image.end:
            continue
        ranges.append((start, end))
    return ranges


def referenced_insns(image: Image) -> set[int]:
    found = set()
    for word in image.words:
        if image.in_text(word):
            found.add(word)
    return found


def getr(reg: int) -> str:
    if reg == 0:
        return "0u"
    return f"c->r[{reg}]"


def setr(reg: int, expr: str) -> str:
    if reg == 0:
        return f"(void)({expr});"
    return f"c->r[{reg}] = (uint32_t)({expr});"


def apply_const(consts: list[int | None], word: int) -> None:
    """Update a straight-line constant map. Labels clear this before use."""
    op = op_of(word)
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    imm = word & 0xFFFF
    if op == 0x09 and rs == 0:
        consts[rt] = imm if imm < 0x8000 else None
        return
    if op == 0x0D and rs == 0:
        consts[rt] = imm
        return
    if op == 0x0F:
        consts[rt] = (imm << 16) & 0xFFFFFFFF
        return
    if op == 0x09 and consts[rs] is not None:
        consts[rt] = (consts[rs] + simm(imm)) & 0xFFFFFFFF
        return
    if op == 0x0D and consts[rs] is not None:
        consts[rt] = consts[rs] | imm
        return
    if op == 0x00 and (word & 0x3F) == 0x21 and word >> 11:
        if consts[rs] is not None and consts[rt] is not None:
            consts[rd] = (consts[rs] + consts[rt]) & 0xFFFFFFFF
            return
    if op in (0x02, 0x03) or (op == 0x00 and (word & 0x3F) in (0x08, 0x09)):
        return
    writers = set()
    if op == 0x00:
        funct = word & 0x3F
        if funct in (0x10, 0x12):
            writers.add(rd)
        elif funct not in (0x08, 0x09, 0x0C, 0x0D, 0x18, 0x19, 0x1A, 0x1B, 0x11, 0x13):
            writers.add(rd)
    elif op in (0x01, 0x04, 0x05, 0x06, 0x07, 0x02, 0x03):
        if op == 0x01 and rt in (0x10, 0x11):
            writers.add(31)
    elif op in (0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x22):
        if op not in (0x28, 0x29, 0x2A, 0x2B, 0x2E):
            writers.add(rt)
    else:
        writers.add(rt)
    for reg in writers:
        if reg != 0:
            consts[reg] = None


def emit_cop(word: int) -> str:
    """Send every coprocessor word to the runtime.

    The stock stub ignores the word. The pilot runtime executes mfc2,
    mtc2, cfc2, ctc2, lwc2, swc2, NCLIP (cop2 opcode 0x06), RTPS
    (cop2 opcode 0x01), and MVMVA (cop2 opcode 0x12). Any other cop
    word stops the driver.
    """
    return f"am3d_cop(c, 0x{word:08x}u);"


def emit_alu(word: int) -> str:
    op = op_of(word)
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    sa = (word >> 6) & 0x1F
    funct = word & 0x3F
    imm = word & 0xFFFF
    if word == 0:
        return "(void)0;"
    if op == 0x00:
        if funct == 0x00:
            return setr(rd, f"{getr(rt)} << {sa}")
        if funct == 0x02:
            return setr(rd, f"{getr(rt)} >> {sa}")
        if funct == 0x03:
            return setr(rd, f"(uint32_t)((int32_t){getr(rt)} >> {sa})")
        if funct == 0x04:
            return setr(rd, f"{getr(rt)} << ({getr(rs)} & 31u)")
        if funct == 0x06:
            return setr(rd, f"{getr(rt)} >> ({getr(rs)} & 31u)")
        if funct == 0x07:
            return setr(
                rd, f"(uint32_t)((int32_t){getr(rt)} >> ({getr(rs)} & 31u))"
            )
        if funct == 0x10:
            return setr(rd, "c->hi")
        if funct == 0x11:
            return f"c->hi = {getr(rs)};"
        if funct == 0x12:
            return setr(rd, "c->lo")
        if funct == 0x13:
            return f"c->lo = {getr(rs)};"
        if funct == 0x18:
            return f"am3d_mult(c, {getr(rs)}, {getr(rt)});"
        if funct == 0x19:
            return f"am3d_multu(c, {getr(rs)}, {getr(rt)});"
        if funct == 0x1A:
            return f"am3d_div(c, {getr(rs)}, {getr(rt)});"
        if funct == 0x1B:
            return f"am3d_divu(c, {getr(rs)}, {getr(rt)});"
        if funct == 0x20:
            return setr(rd, f"(uint32_t)((int32_t){getr(rs)} + (int32_t){getr(rt)})")
        if funct == 0x21:
            return setr(rd, f"{getr(rs)} + {getr(rt)}")
        if funct == 0x22:
            return setr(rd, f"(uint32_t)((int32_t){getr(rs)} - (int32_t){getr(rt)})")
        if funct == 0x23:
            return setr(rd, f"{getr(rs)} - {getr(rt)}")
        if funct == 0x24:
            return setr(rd, f"{getr(rs)} & {getr(rt)}")
        if funct == 0x25:
            return setr(rd, f"{getr(rs)} | {getr(rt)}")
        if funct == 0x26:
            return setr(rd, f"{getr(rs)} ^ {getr(rt)}")
        if funct == 0x27:
            return setr(rd, f"~({getr(rs)} | {getr(rt)})")
        if funct == 0x2A:
            return setr(rd, f"(int32_t){getr(rs)} < (int32_t){getr(rt)}")
        if funct == 0x2B:
            return setr(rd, f"{getr(rs)} < {getr(rt)}")
        if funct == 0x0C:
            return f"am3d_syscall(c, {word >> 6});"
        if funct == 0x0D:
            return f"am3d_break(c, {word >> 6});"
        return emit_cop(word)
    off = simm(imm)
    base = f"({getr(rs)} + {off})"
    if op == 0x08:
        return setr(rt, f"(uint32_t)((int32_t){getr(rs)} + {off})")
    if op == 0x09:
        return setr(rt, f"{getr(rs)} + {off}")
    if op == 0x0A:
        return setr(rt, f"(int32_t){getr(rs)} < {off}")
    if op == 0x0B:
        return setr(rt, f"{getr(rs)} < (uint32_t){off}")
    if op == 0x0C:
        return setr(rt, f"{getr(rs)} & {imm}u")
    if op == 0x0D:
        return setr(rt, f"{getr(rs)} | {imm}u")
    if op == 0x0E:
        return setr(rt, f"{getr(rs)} ^ {imm}u")
    if op == 0x0F:
        return setr(rt, f"{imm}u << 16")
    if op == 0x20:
        return setr(rt, f"am3d_lb(c, {base})")
    if op == 0x24:
        return setr(rt, f"am3d_lbu(c, {base})")
    if op == 0x21:
        return setr(rt, f"am3d_lh(c, {base})")
    if op == 0x25:
        return setr(rt, f"am3d_lhu(c, {base})")
    if op == 0x23:
        return setr(rt, f"am3d_lw(c, {base})")
    if op == 0x22:
        return f"am3d_lwl(c, {rt}, {base});"
    if op == 0x26:
        return f"am3d_lwr(c, {rt}, {base});"
    if op == 0x28:
        return f"am3d_sb(c, {base}, {getr(rt)});"
    if op == 0x29:
        return f"am3d_sh(c, {base}, {getr(rt)});"
    if op == 0x2B:
        return f"am3d_sw(c, {base}, {getr(rt)});"
    if op == 0x2A:
        return f"am3d_swl(c, {rt}, {base});"
    if op == 0x2E:
        return f"am3d_swr(c, {rt}, {base});"
    if op == 0x10 and rs == 0:
        return setr(rt, f"am3d_mfc0(c, {rd})")
    if op == 0x10 and rs == 4:
        return f"am3d_mtc0(c, {rd}, {getr(rt)});"
    if op == 0x10 and (rs & 0x10) and funct == 0x10:
        return "am3d_rfe(c);"
    return emit_cop(word)


def translate_function(
    image: Image,
    start: int,
    end: int,
    starts: set[int],
    refs: set[int],
    indirect: list[tuple[int, str]],
    bios_sites: list[tuple[int, str]],
    unnamed: list[tuple[int, str]],
) -> str:
    labels = {start}
    for addr in range(start, end, 4):
        word = image.word(addr)
        target = control_target(addr, word)
        if target is not None and start <= target < end:
            labels.add(target)
    for addr in refs:
        if start <= addr < end:
            labels.add(addr)
    lines = [
        f"void F_{start:08x}(CPU *c) {{",
        f"  c->pc = 0x{start:08x}u;",
        "  uint32_t dest;",
        "  uint32_t taken;",
    ]
    consts: list[int | None] = [None] * 32
    consumed: set[int] = set()
    after_delay: set[int] = set()
    addr = start
    while addr < end:
        if addr in consumed:
            addr += 4
            continue
        if addr in after_delay:
            lines.append(f"AfterDelay_{addr:08x}:")
        if addr in labels:
            lines.append(f"L_{addr:08x}:")
        if addr in labels or addr in after_delay:
            consts = [None] * 32
        word = image.word(addr)
        lines.append(f"  am3d_step(c, 0x{addr:08x}u);")
        if not is_control(word):
            lines.append(f"  {emit_alu(word)}")
            apply_const(consts, word)
            addr += 4
            continue
        lines.extend(
            emit_control(
                image, start, end, addr, word, consts, starts, labels,
                indirect, bios_sites, unnamed, consumed,
            )
        )
        # A direct jump to the slot starts a new instruction. Only the
        # inline copy participates in the preceding branch or call.
        op = op_of(word)
        falls_through = op != 0x02 and not (op == 0 and (word & 0x3F) == 0x08)
        if falls_through and addr + 4 < end and addr + 4 in labels:
            continuation = addr + 8
            lines.append(f"  goto AfterDelay_{continuation:08x};")
            after_delay.add(continuation)
        addr += 4
    if end in after_delay:
        lines.append(f"AfterDelay_{end:08x}:")
        lines.extend(emit_chunk_fallthrough(end, starts, True))
    else:
        last = end - 4
        while last >= start and last in consumed:
            last -= 4
        if last >= start and not control_terminates(image.word(last)):
            lines.extend(emit_chunk_fallthrough(end, starts, False))
    lines.append("}")
    return "\n".join(lines) + "\n"


def control_terminates(word: int) -> bool:
    op = op_of(word)
    return op == 0x02 or (op == 0 and (word & 0x3F) == 0x08)


def emit_chunk_fallthrough(end: int, starts: set[int], after_delay: bool) -> list[str]:
    # A catalog split is not a MIPS return. Continue at the next start.
    if end in starts:
        lines = [f"  am3d_dispatch(c, 0x{end:08x}u);"]
        if after_delay:
            lines.append("  return;")
        return lines
    return ["  return;"] if after_delay else []


def delay_lines(
    image: Image,
    addr: int,
    end: int,
    labels: set[int],
    consumed: set[int],
    consts: list[int | None],
) -> list[str]:
    delay_addr = addr + 4
    if not image.in_text(delay_addr):
        return [f"  {emit_cop(0)}"]
    word = image.word(delay_addr)
    # A branch in a delay slot is still emitted in program order. Its
    # control effect is not nested; the word still runs as an operation.
    if not is_control(word):
        apply_const(consts, word)
    if delay_addr < end and delay_addr not in labels:
        consumed.add(delay_addr)
    return [f"  am3d_step(c, 0x{delay_addr:08x}u);", f"  {emit_alu(word)}"]


def emit_control(
    image: Image,
    start: int,
    end: int,
    addr: int,
    word: int,
    consts: list[int | None],
    starts: set[int],
    labels: set[int],
    indirect: list[tuple[int, str]],
    bios_sites: list[tuple[int, str]],
    unnamed: list[tuple[int, str]],
    consumed: set[int],
) -> list[str]:
    op = op_of(word)
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    funct = word & 0x3F
    lines = [f"  /* 0x{addr:08x} */"]
    known_dest = consts[rs]
    if op == 0x03 or (op == 0x01 and rt in (0x10, 0x11)):
        lines.append(f"  c->r[31] = 0x{addr + 8:08x}u;")
        consts[31] = addr + 8
    cond = None
    if op == 0x04:
        cond = f"{getr(rs)} == {getr(rt)}"
    elif op == 0x05:
        cond = f"{getr(rs)} != {getr(rt)}"
    elif op == 0x06:
        cond = f"(int32_t){getr(rs)} <= 0"
    elif op == 0x07:
        cond = f"(int32_t){getr(rs)} > 0"
    elif op == 0x01 and rt in (0x00, 0x10):
        cond = f"(int32_t){getr(rs)} < 0"
    elif op == 0x01 and rt in (0x01, 0x11):
        cond = f"(int32_t){getr(rs)} >= 0"
    if cond is not None:
        lines.append(f"  taken = (uint32_t)({cond});")
    if op == 0x00 and funct == 0x09:
        lines.append(f"  dest = {getr(rs)};")
        lines.append(f"  c->r[{rd}] = 0x{addr + 8:08x}u;" if rd else "  (void)dest;")
        if rd:
            consts[rd] = addr + 8
        indirect.append((addr, "jalr"))
    elif op == 0x00 and funct == 0x08 and rs != 31:
        lines.append(f"  dest = {getr(rs)};")
        indirect.append((addr, "jr"))
    elif op == 0x00 and funct == 0x08:
        lines.append(f"  dest = {getr(31)};")
    lines.extend(delay_lines(image, addr, end, labels, consumed, consts))
    if op == 0x00 and funct == 0x08 and rs == 31:
        lines.append("  (void)dest;")
        lines.append("  return;")
        return lines
    if op == 0x00 and funct in (0x08, 0x09):
        lines.extend(
            emit_indirect(
                addr, known_dest, start, end, starts, labels, bios_sites, unnamed,
                call=funct == 0x09,
            )
        )
        return lines
    if op in (0x02, 0x03):
        target = jump_target(addr, word)
        lines.extend(emit_direct(addr, target, start, end, starts, unnamed, call=op == 0x03))
        return lines
    target = branch_target(addr, word)
    if start <= target < end:
        if target <= addr:
            lines.extend(("  if (taken) {", "    am3d_poll_interrupts(c);",
                          f"    goto L_{target:08x};", "  }"))
        else:
            lines.append(f"  if (taken) goto L_{target:08x};")
    else:
        lines.append(f"  if (taken) {{ am3d_dispatch(c, 0x{target:08x}u); return; }}")
        if target not in starts and target not in BIOS:
            unnamed.append((addr, "branch-outside"))
    return lines


def emit_direct(
    addr: int,
    target: int,
    start: int,
    end: int,
    starts: set[int],
    unnamed: list[tuple[int, str]],
    call: bool,
) -> list[str]:
    if target in BIOS:
        # Recorded by the indirect path. Direct encodings of these
        # addresses do not occur from the 0x80000000 region.
        if call:
            return [f"  am3d_bios(c, 0x{target:02x}u);"]
        return [f"  am3d_bios(c, 0x{target:02x}u);", "  return;"]
    if start <= target < end and not call:
        poll = ["  am3d_poll_interrupts(c);"] if target <= addr else []
        return [*poll, f"  goto L_{target:08x};"]
    if target not in starts:
        unnamed.append((addr, "jal-unresolved" if call else "jump-unresolved"))
    if call:
        return [f"  am3d_dispatch(c, 0x{target:08x}u);"]
    return [f"  am3d_dispatch(c, 0x{target:08x}u);", "  return;"]


def emit_indirect(
    addr: int,
    known: int | None,
    start: int,
    end: int,
    starts: set[int],
    labels: set[int],
    bios_sites: list[tuple[int, str]],
    unnamed: list[tuple[int, str]],
    call: bool,
) -> list[str]:
    if known in BIOS:
        bios_sites.append((addr, BIOS[known]))
        if call:
            return [f"  am3d_bios(c, 0x{known:02x}u);"]
        return [f"  am3d_bios(c, 0x{known:02x}u);", "  return;"]
    if known is not None and start <= known < end and not call:
        poll = ["  am3d_poll_interrupts(c);"] if known <= addr else []
        return [*poll, f"  goto L_{known:08x};"]
    if known is not None and known in starts:
        if call:
            return [f"  am3d_dispatch(c, 0x{known:08x}u);"]
        return [f"  am3d_dispatch(c, 0x{known:08x}u);", "  return;"]
    unnamed.append((addr, "indirect-unnamed"))
    cases = [
        f"    case 0x{label:08x}u: goto L_{label:08x};"
        for label in sorted(labels)
        if start <= label < end and (not call or label not in starts)
    ]
    body = "\n".join(cases)
    follow = "am3d_dispatch(c, dest);" if call else "am3d_dispatch(c, dest); return;"
    return [
        "  switch (dest) {",
        body,
        f"    default: {follow}",
        "  }",
    ]


def write_support(starts: list[int]) -> None:
    prototypes = "\n".join(f"void F_{addr:08x}(CPU *c);" for addr in starts)
    cpu_h = f"""#ifndef AM3D_RECOMP_CPU_H
#define AM3D_RECOMP_CPU_H

#include <stdint.h>

typedef struct CPU {{
  uint32_t r[32];
  uint32_t hi;
  uint32_t lo;
  uint32_t pc;
}} CPU;

void am3d_step(CPU *c, uint32_t pc);
void am3d_poll_interrupts(CPU *c);
void am3d_dispatch(CPU *c, uint32_t addr);
void am3d_bios(CPU *c, uint32_t table);
void am3d_mult(CPU *c, uint32_t rs, uint32_t rt);
void am3d_multu(CPU *c, uint32_t rs, uint32_t rt);
void am3d_div(CPU *c, uint32_t rs, uint32_t rt);
void am3d_divu(CPU *c, uint32_t rs, uint32_t rt);
void am3d_syscall(CPU *c, uint32_t code);
void am3d_break(CPU *c, uint32_t code);
void am3d_cop(CPU *c, uint32_t word);
uint32_t am3d_lb(CPU *c, uint32_t addr);
uint32_t am3d_lbu(CPU *c, uint32_t addr);
uint32_t am3d_lh(CPU *c, uint32_t addr);
uint32_t am3d_lhu(CPU *c, uint32_t addr);
uint32_t am3d_lw(CPU *c, uint32_t addr);
void am3d_lwl(CPU *c, int rt, uint32_t addr);
void am3d_lwr(CPU *c, int rt, uint32_t addr);
void am3d_sb(CPU *c, uint32_t addr, uint32_t value);
void am3d_sh(CPU *c, uint32_t addr, uint32_t value);
void am3d_sw(CPU *c, uint32_t addr, uint32_t value);
void am3d_swl(CPU *c, int rt, uint32_t addr);
void am3d_swr(CPU *c, int rt, uint32_t addr);
uint32_t am3d_mfc0(CPU *c, int rd);
void am3d_mtc0(CPU *c, int rd, uint32_t value);
void am3d_rfe(CPU *c);

{prototypes}

#endif
"""
    (GEN / "cpu.h").write_text(cpu_h, encoding="utf-8")
    stub = """#include "cpu.h"

int am3d_dispatch_recompiled(CPU *c, uint32_t addr);
void am3d_dispatch(CPU *c, uint32_t addr) { (void)am3d_dispatch_recompiled(c, addr); }
void am3d_step(CPU *c, uint32_t pc) { c->pc = pc; }
void am3d_poll_interrupts(CPU *c) { (void)c; }
void am3d_bios(CPU *c, uint32_t table) { (void)c; (void)table; }
void am3d_mult(CPU *c, uint32_t rs, uint32_t rt) { (void)rs; (void)rt; c->hi = 0; c->lo = 0; }
void am3d_multu(CPU *c, uint32_t rs, uint32_t rt) { (void)rs; (void)rt; c->hi = 0; c->lo = 0; }
void am3d_div(CPU *c, uint32_t rs, uint32_t rt) { (void)rs; (void)rt; c->hi = 0; c->lo = 0; }
void am3d_divu(CPU *c, uint32_t rs, uint32_t rt) { (void)rs; (void)rt; c->hi = 0; c->lo = 0; }
void am3d_syscall(CPU *c, uint32_t code) { (void)c; (void)code; }
void am3d_break(CPU *c, uint32_t code) { (void)c; (void)code; }
void am3d_cop(CPU *c, uint32_t word) { (void)c; (void)word; }
uint32_t am3d_lb(CPU *c, uint32_t addr) { (void)c; (void)addr; return 0; }
uint32_t am3d_lbu(CPU *c, uint32_t addr) { (void)c; (void)addr; return 0; }
uint32_t am3d_lh(CPU *c, uint32_t addr) { (void)c; (void)addr; return 0; }
uint32_t am3d_lhu(CPU *c, uint32_t addr) { (void)c; (void)addr; return 0; }
uint32_t am3d_lw(CPU *c, uint32_t addr) { (void)c; (void)addr; return 0; }
void am3d_lwl(CPU *c, int rt, uint32_t addr) { (void)c; (void)rt; (void)addr; }
void am3d_lwr(CPU *c, int rt, uint32_t addr) { (void)c; (void)rt; (void)addr; }
void am3d_sb(CPU *c, uint32_t addr, uint32_t value) { (void)c; (void)addr; (void)value; }
void am3d_sh(CPU *c, uint32_t addr, uint32_t value) { (void)c; (void)addr; (void)value; }
void am3d_sw(CPU *c, uint32_t addr, uint32_t value) { (void)c; (void)addr; (void)value; }
void am3d_swl(CPU *c, int rt, uint32_t addr) { (void)c; (void)rt; (void)addr; }
void am3d_swr(CPU *c, int rt, uint32_t addr) { (void)c; (void)rt; (void)addr; }
uint32_t am3d_mfc0(CPU *c, int rd) { (void)c; (void)rd; return 0; }
void am3d_mtc0(CPU *c, int rd, uint32_t value) { (void)c; (void)rd; (void)value; }
void am3d_rfe(CPU *c) { (void)c; }
"""
    (GEN / "cpu_stub.c").write_text(stub, encoding="utf-8")
    cases = "\n".join(
        f"  case 0x{addr:08x}u: F_{addr:08x}(c); return 1;" for addr in starts
    )
    dispatch = f"""#include "cpu.h"

int am3d_dispatch_recompiled(CPU *c, uint32_t addr) {{
  switch (addr) {{
{cases}
  default:
    return 0;
  }}
}}
"""
    (GEN / "dispatch.c").write_text(dispatch, encoding="utf-8")


def write_reports(
    ranges: list[tuple[int, int]],
    indirect: list[tuple[int, str]],
    bios_sites: list[tuple[int, str]],
    unnamed: list[tuple[int, str]],
    skipped: int,
) -> None:
    inv = ["# function start end size"]
    for start, end in ranges:
        inv.append(f"0x{start:08x} 0x{end:08x} {end - start}")
    inv.append("# indirect address kind")
    for addr, kind in indirect:
        inv.append(f"0x{addr:08x} {kind}")
    inv.append("# bios address table")
    for addr, table in bios_sites:
        inv.append(f"0x{addr:08x} {table}")
    inv.append("# unnamed address reason")
    for addr, reason in unnamed:
        inv.append(f"0x{addr:08x} {reason}")
    (OUT / "inventory.txt").write_text("\n".join(inv) + "\n", encoding="utf-8")
    unnamed_lines = [f"0x{addr:08x} {reason}" for addr, reason in unnamed]
    (OUT / "unnamed-sites.txt").write_text(
        ("\n".join(unnamed_lines) + "\n") if unnamed_lines else "",
        encoding="utf-8",
    )
    bios_a = sum(1 for _addr, table in bios_sites if table == "A")
    bios_b = sum(1 for _addr, table in bios_sites if table == "B")
    bios_c = sum(1 for _addr, table in bios_sites if table == "C")
    report = "\n".join([
        "translator: tools/recomp_translate.py",
        "method: one host function per EXE function; delay slot before the transfer; indirect jalr/jr through the start table; BIOS A/B/C to stubs",
        f"functions: {len(ranges)}",
        f"skipped: {skipped}",
        f"indirect: {len(indirect)}",
        f"bios_a: {bios_a}",
        f"bios_b: {bios_b}",
        f"bios_c: {bios_c}",
        f"unnamed: {len(unnamed)}",
        "inventory: build/recomp/inventory.txt",
        "unnamed_list: build/recomp/unnamed-sites.txt",
        "generated: build/recomp/gen",
        "",
    ])
    (OUT / "translate-report.txt").write_text(report, encoding="utf-8")


def main(argv: list[str] | None = None) -> int:
    global OUT, GEN
    parser = argparse.ArgumentParser(description="Translate a PS-X EXE to host C under build/recomp/.")
    parser.add_argument("exe", help="Path to the local PS-X EXE.")
    parser.add_argument("--output-dir", type=Path, default=OUT,
                        help="Local directory for generated sources and reports.")
    parser.add_argument("--require-usa-hash", action="store_true")
    args = parser.parse_args(argv)
    OUT = args.output_dir.resolve()
    if ROOT / "build" not in OUT.parents:
        parser.error("--output-dir must be under build/")
    GEN = OUT / "gen"
    try:
        if args.require_usa_hash:
            digest = hashlib.sha256(Path(args.exe).read_bytes()).hexdigest()
            if digest != "21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4":
                raise ToolError(f"unexpected USA EXE SHA-256: {digest}")
        pc, load, _size, text = read_exe(Path(args.exe))
        image = Image(pc, load, text)
        leads = read_lead_sizes(TSV)
        bodies = tsv_bodies(image, leads)
        seeds = [start for start, _size in leads]
        if args.require_usa_hash:
            seeds.extend(usa_startup_callbacks(image))
        starts = discover(image, seeds, bodies)
        ranges = ranges_for(image, starts)
        covered = {start for start, _end in ranges}
        skipped_addrs = [start for start in starts if start not in covered]
        refs = referenced_insns(image)
        indirect: list[tuple[int, str]] = []
        bios_sites: list[tuple[int, str]] = []
        unnamed: list[tuple[int, str]] = []
        GEN.mkdir(parents=True, exist_ok=True)
        chunk: list[str] = []
        chunk_index = 0
        produced = 0
        for start, end in ranges:
            try:
                text_c = translate_function(
                    image, start, end, set(starts), refs, indirect, bios_sites, unnamed,
                )
            except Exception as exc:
                raise ToolError(f"skipped 0x{start:08x}: {exc}") from exc
            if not text_c.startswith("void F_"):
                skipped_addrs.append(start)
                continue
            chunk.append(text_c)
            produced += 1
            if len(chunk) >= CHUNK:
                path = GEN / f"funcs_{chunk_index:03d}.c"
                path.write_text('#include "cpu.h"\n\n' + "\n".join(chunk), encoding="utf-8")
                chunk = []
                chunk_index += 1
        if chunk:
            path = GEN / f"funcs_{chunk_index:03d}.c"
            path.write_text('#include "cpu.h"\n\n' + "\n".join(chunk), encoding="utf-8")
        write_support(starts)
        write_reports(ranges, indirect, bios_sites, unnamed, len(skipped_addrs))
        print(f"functions {produced}")
        print(f"skipped {len(skipped_addrs)}")
        print(f"indirect {len(indirect)}")
        print(f"bios {len(bios_sites)}")
        print(f"unnamed {len(unnamed)}")
        if skipped_addrs:
            return 2
    except (OSError, ToolError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
