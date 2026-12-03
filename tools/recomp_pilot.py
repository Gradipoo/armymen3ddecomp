#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Translate one leaf and the camera caller, then run them on the host.

Guest addresses are 32-bit indexes into a byte array. They are not cast
to host pointers. A native override is a table from guest address to an
existing scalar host function. BIOS, a MIPS interpreter, and a JIT are
not linked.

    python3 tools/recomp_pilot.py
    python3 tools/recomp_pilot.py --synthetic
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
import platform
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from collections.abc import Sequence
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
USA_SHA256 = "21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4"
DEFAULT_EXE = ROOT / "build" / "disc" / "SLUS_004.91"
OUT = ROOT / "build" / "recomp-pilot"
LEAF = 0x80030DAC
CALLER = 0x80018C28
RSIN = 0x8008ACAC
SIN1 = 0x8008ACE8
RCOS = 0x8008AD7C
OBJECT = 0x80100000
SCREEN = 0x8007F3C8
SCREEN_LOAD = 0x8007E198
SCREEN_SCALE = 0x8007E1A8
MATRIX_CALL = 0x8007ACB0
MATRIX_ROT = 0x8008C7BC
MATRIX_MUL = 0x8008BFCC
MATRIX_SCALE_WRAP = 0x8007AF74
MATRIX_SCALE = 0x8008C2CC
MATRIX_FUNCS = (
    MATRIX_CALL, MATRIX_ROT, MATRIX_MUL, MATRIX_SCALE_WRAP, MATRIX_SCALE,
)
SUBMIT = 0x800216E0
# jal in FUN_80035e8c returns here. Continuation enters this address.
SUBMIT_RETURN = 0x80035F68
SUBMIT_CALLER = 0x80035E8C
# Image word at 76(sp) before the run. Compared after the epilogue. Not planted.
OBSERVED_CALLER_RA = 0x80024984
# Counter sample. The host body returns 0 and ignores a0. The original loads
# the word selected by a0. For a0 3 that word is 0x800e1980.
COUNTER_SAMPLE = 0x8007D234
# VSyncCallback passes a0 4 to the setter at (word at 0x800b74e8)+0x14.
# That setter addresses 0x800b7508 + a0*4. The slot is 0x800b7518.
VSYNC_CB_SLOT = 0x800B7518
VSYNC_CB = 0x8007CC18
SUBMIT_A0 = 0x80139078
SUBMIT_GLOBAL = 0x800A8468
SUBMIT_SLOT = 0x8013A48C
CAPTURE_NOTE = ROOT / "docs" / "research" / "re" / "submit-entry-capture.md"
CAPTURE_JSONL = ROOT / "build" / "research" / "behavior" / "submit-entry-capture.jsonl"
GLOBAL_NOTE = ROOT / "docs" / "research" / "re" / "submit-global-capture.md"
GLOBAL_JSONL = ROOT / "build" / "research" / "behavior" / "submit-global-capture-80.jsonl"
GLOBAL_PTR_COUNT = 80
ACTOR_JSONL = ROOT / "build" / "research" / "behavior" / "submit-actor-capture.jsonl"
ACTOR_BASE = 0x80139F54
ACTOR_COUNT = 128
ACTOR_HELD_OFF = 0x1B8
FULL_DIR = ROOT / "build" / "research" / "behavior" / "submit-full"
FULL_RAM = FULL_DIR / "ram.bin"
FULL_REGS = FULL_DIR / "regs.json"
FULL_BYTES = 2 * 1024 * 1024
RETAIL_SP = 0x80010B4C
OLD_DRIVER_SP = 0x801FFF48
OLD_STACK_BYTE = 0x801FFF9A
# Installed PCSX-Redux FFI names GPR.n fields r0, at, v0, v1, a0-a3,
# t0-t7, s0-s7, t8, t9, k0, k1, gp, sp, s8, ra. GDB calls register 1 r1
# and register 30 r30. The capture stores s8 as fp. HI and LO are GPR.n.hi
# and GPR.n.lo, not fields of the register struct, and are not invented here.
GPR_FIELD_ALIASES = (
    ("r0",),
    ("at", "r1"),
    ("v0",),
    ("v1",),
    ("a0",),
    ("a1",),
    ("a2",),
    ("a3",),
    ("t0",),
    ("t1",),
    ("t2",),
    ("t3",),
    ("t4",),
    ("t5",),
    ("t6",),
    ("t7",),
    ("s0",),
    ("s1",),
    ("s2",),
    ("s3",),
    ("s4",),
    ("s5",),
    ("s6",),
    ("s7",),
    ("t8",),
    ("t9",),
    ("k0",),
    ("k1",),
    ("gp",),
    ("sp",),
    ("fp", "s8"),
    ("ra",),
)
GPR_NAMES = tuple(names[0] for names in GPR_FIELD_ALIASES)
LOAD_FROM_A0_OPS = (0x20, 0x21, 0x23, 0x24, 0x25, 0x31, 0x32)
CAPTURE_ROW_RE = re.compile(
    r"^\|\s*`\+0x([0-9a-fA-F]+)`\s*\|\s*`(0x[0-9a-fA-F]+)`\s*\|",
    re.M,
)
EXE_INC = ROOT / "components" / "exe"
PLATFORM_INC = ROOT / "components" / "platform"
RUNTIME_INC = ROOT / "components" / "recomp"
_CATALOG = None

RET_RE = re.compile(
    r"\b(void|std::uint32_t|std::int32_t|std::uint16_t|std::int16_t|"
    r"std::uint8_t|std::int8_t|unsigned\s+int|unsigned\s+short|unsigned|"
    r"int|short|char|bool)\s+call_([0-9a-fA-F]{8})\s*\((.*?)\)\s*;",
    re.S,
)
PARAM_RE = re.compile(
    r"^(?:const\s+)?"
    r"(std::uint32_t|std::int32_t|std::uint16_t|std::int16_t|"
    r"std::uint8_t|std::int8_t|unsigned\s+int|unsigned\s+short|unsigned|"
    r"int|short|char|bool)"
    r"(?:\s+const)?\s+[A-Za-z_][A-Za-z0-9_]*$"
)


class HostFn:
    def __init__(self, addr: int, ret: str, args: list[str], cpp: Path):
        self.addr = addr
        self.ret = ret
        self.args = args
        self.cpp = cpp


def _trap_alu(module, word: int) -> str | None:
    """ADD, ADDI, and SUB trap on signed overflow. ADDU and ADDIU do not."""
    op = module.op_of(word)
    funct = word & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    if op == 0 and funct == 0x20:
        return f"am3d_add(c, {rd}, {module.getr(rs)}, {module.getr(rt)});"
    if op == 0 and funct == 0x22:
        return f"am3d_sub(c, {rd}, {module.getr(rs)}, {module.getr(rt)});"
    if op == 0x08:
        imm = module.simm(word & 0xFFFF)
        return f"am3d_add(c, {rt}, {module.getr(rs)}, (uint32_t)(int32_t){imm});"
    return None


def load_translator():
    path = Path(__file__).resolve().parent / "recomp_translate.py"
    spec = importlib.util.spec_from_file_location("am3d_recomp_translate", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    original = module.emit_alu

    def emit_alu(word: int) -> str:
        trapped = _trap_alu(module, word)
        if trapped is not None:
            return trapped
        return original(word)

    module.emit_alu = emit_alu
    return module


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def sdk_name(addr: int) -> str:
    path = ROOT / "tools" / "sdk_names.txt"
    if not path.is_file():
        return ""
    token = f"0x{addr:08x}"
    for line in path.read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) >= 2 and parts[0].lower() == token:
            return parts[1]
    return ""


def lead_size(translator, addr: int) -> int | None:
    for start, size in translator.read_lead_sizes(translator.TSV):
        if start == addr:
            return size
    return None


# s0-s7, fp, and ra. A callee restores these from the stack.
CALLEE_SAVED = set(range(16, 24)) | {30, 31}


def stack_callee(word: int) -> tuple[str, int, int] | None:
    """A sw or lw of one callee-saved register through sp."""
    op = word >> 26
    base = (word >> 21) & 0x1F
    reg = (word >> 16) & 0x1F
    if op not in (0x23, 0x2B) or base != 29 or reg not in CALLEE_SAVED:
        return None
    imm = word & 0xFFFF
    offset = imm - 0x10000 if imm & 0x8000 else imm
    return ("lw" if op == 0x23 else "sw", reg, offset)


def pending_callee_slots(image, addr: int, end: int) -> set[tuple[int, int]]:
    pending: set[tuple[int, int]] = set()
    pc = addr
    while pc < end:
        info = stack_callee(image.word(pc))
        if info is not None:
            slot = (info[1], info[2])
            if info[0] == "sw":
                pending.add(slot)
            else:
                pending.discard(slot)
        pc += 4
    return pending


def _frame_release(word: int) -> bool:
    """addiu that writes v0, or addiu sp, sp, +N."""
    op = word >> 26
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    imm = word & 0xFFFF
    offset = imm - 0x10000 if imm & 0x8000 else imm
    if op != 0x09:
        return False
    if rt == 2 and rs == 0:
        return True
    return rt == 29 and rs == 29 and offset > 0


def _stack_alloc(word: int) -> bool:
    op = word >> 26
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    imm = word & 0xFFFF
    offset = imm - 0x10000 if imm & 0x8000 else imm
    return op == 0x09 and rs == 29 and rt == 29 and offset < 0


def _jr_ra(word: int) -> bool:
    return (word >> 26) == 0 and (word & 0x3F) == 0x08 and ((word >> 21) & 0x1F) == 31


def _epilogue_restores(image, pending: set[tuple[int, int]], start: int, jr: int) -> bool:
    """The straight block before jr reloads every pending slot.

    A frame release or a write of v0 may sit between those loads and jr.
    A branch in that block is a different tail.
    """
    seen: set[tuple[int, int]] = set()
    extras = 0
    pc = jr - 4
    while pc >= start and image.in_text(pc) and pending - seen:
        word = image.word(pc)
        if word == 0:
            pc -= 4
            continue
        info = stack_callee(word)
        if info is not None and info[0] == "lw" and (info[1], info[2]) in pending:
            seen.add((info[1], info[2]))
            pc -= 4
            continue
        if extras < 2 and _frame_release(word):
            extras += 1
            pc -= 4
            continue
        break
    return pending <= seen


def _straight_saved_tail(translator, image, pending: set[tuple[int, int]], end: int, limit: int) -> int:
    pc = end
    restored = False
    while pc < limit and image.in_text(pc):
        word = image.word(pc)
        op = word >> 26
        funct = word & 0x3F
        if translator.is_control(word):
            if op == 0x03 and pc + 4 < limit and image.in_text(pc + 4):
                delay = image.word(pc + 4)
                if translator.is_control(delay):
                    return end
                info = stack_callee(delay)
                if info is not None and info[0] == "lw" and (info[1], info[2]) in pending:
                    restored = True
                pc += 8
                continue
            if op == 0x00 and funct == 0x08 and ((word >> 21) & 0x1F) == 31:
                delay = pc + 4
                if not restored or delay >= limit or not image.in_text(delay):
                    return end
                return delay + 4
            return end
        info = stack_callee(word)
        if info is not None and info[0] == "lw" and (info[1], info[2]) in pending:
            restored = True
        pc += 4
    return end


def _visible_epilogue(translator, image, pending: set[tuple[int, int]], end: int, limit: int) -> int | None:
    """Last jr ra before the next start whose block reloads pending.

    The bytes are read in order. Nothing is executed. A new stack frame
    ends the scan. The tail may be reached by a branch, or shared by
    more than one return, as long as the reload block itself is straight.
    """
    best = None
    pc = end
    while pc < limit and image.in_text(pc):
        word = image.word(pc)
        if _stack_alloc(word):
            break
        if _jr_ra(word):
            delay = pc + 4
            if (
                delay < limit
                and image.in_text(delay)
                and not translator.is_control(image.word(delay))
                and _epilogue_restores(image, pending, end, pc)
            ):
                best = delay + 4
        pc += 4
    return best


def extend_saved_restore(translator, image, starts: list[int], addr: int, end: int) -> int:
    """Include a tail that reloads saved callee registers and returns.

    The lead size can stop on the jal before that tail. The generated
    function would then return from C and leave s0-s7 or ra dirty.
    A straight line is included first. If that line stops on a branch,
    a later straight reload block before the next function is included.
    An indirect jump or the next function start still ends the scan.
    """
    pending = pending_callee_slots(image, addr, end)
    if not pending:
        return end
    later = [item for item in starts if item >= end]
    limit = later[0] if later else image.end
    straight = _straight_saved_tail(translator, image, pending, end, limit)
    if straight != end:
        return straight
    visible = _visible_epilogue(translator, image, pending, end, limit)
    if visible is None:
        return end
    return visible


def function_end(translator, image, starts: list[int], addr: int) -> int | None:
    size = lead_size(translator, addr)
    if size and size % 4 == 0 and image.in_text(addr) and image.in_text(addr + size - 4):
        end = addr + size
    else:
        later = [item for item in starts if item > addr]
        if later and image.in_text(addr):
            end = later[0]
        else:
            return None
    return extend_saved_restore(translator, image, starts, addr, end)


def prologue_slots(translator, image, addr: int, end: int) -> list[tuple[int, int]]:
    """First store of each callee register before the first branch or call.

    The delay slot of that first control instruction is included. A later
    store of the same register is a spill, not the incoming value.
    """
    slots: list[tuple[int, int]] = []
    seen: set[int] = set()
    pc = addr
    while pc < end:
        word = image.word(pc)
        if translator.is_control(word):
            delay = pc + 4
            if delay < end:
                info = stack_callee(image.word(delay))
                if info is not None and info[0] == "sw" and info[1] not in seen:
                    slots.append((info[1], info[2]))
            break
        info = stack_callee(word)
        if info is not None and info[0] == "sw" and info[1] not in seen:
            seen.add(info[1])
            slots.append((info[1], info[2]))
        pc += 4
    return slots


def leads_still_early(translator, image, starts: list[int]) -> list[int]:
    """Leads whose prologue callee saves are still unrestored at function_end.

    The epilogue is past a branch, or the tail is shared, and the bytes
    before the next function do not show the reload.
    """
    early: list[int] = []
    for addr in starts:
        size = lead_size(translator, addr)
        if not (size and size % 4 == 0 and image.in_text(addr) and image.in_text(addr + size - 4)):
            continue
        end = function_end(translator, image, starts, addr)
        if end is None:
            continue
        slots = prologue_slots(translator, image, addr, addr + size)
        if not slots:
            continue
        loaded: set[tuple[int, int]] = set()
        pc = addr
        while pc < end:
            info = stack_callee(image.word(pc))
            if info is not None and info[0] == "lw":
                loaded.add((info[1], info[2]))
            pc += 4
        if any(slot not in loaded for slot in slots):
            early.append(addr)
    return early


def strip_comments(text: str) -> str:
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//.*?$", "", text, flags=re.M)


def host_catalog() -> dict[int, HostFn]:
    """Scalar host functions in components/exe, keyed by guest address.

    A pointer or reference parameter is left out. A ``// gap:`` body is
    left out. The pilot looks this table up by address.
    """
    global _CATALOG
    if _CATALOG is not None:
        return _CATALOG
    found: dict[int, HostFn] = {}
    for hpp in sorted(EXE_INC.glob("call_*.hpp")):
        text = strip_comments(hpp.read_text(encoding="utf-8", errors="replace"))
        for match in RET_RE.finditer(text):
            ret, addr_text, params = match.group(1), match.group(2), match.group(3)
            addr = int(addr_text, 16)
            if addr in found or any(tok in params for tok in "*&["):
                continue
            raw = " ".join(params.split())
            if raw in ("", "void"):
                args: list[str] = []
            else:
                args = []
                bad = False
                for part in raw.split(","):
                    part = " ".join(part.split())
                    param = PARAM_RE.match(part)
                    if param is None:
                        bad = True
                        break
                    args.append(param.group(1))
                if bad or len(args) > 4:
                    continue
            cpp = EXE_INC / f"call_{addr:08x}.cpp"
            if not cpp.is_file():
                continue
            body = cpp.read_text(encoding="utf-8", errors="replace")
            if "// gap:" in body or f"call_{addr:08x}(" not in body:
                continue
            found[addr] = HostFn(addr, " ".join(ret.split()), args, cpp)
    _CATALOG = found
    return found


def jal_targets(translator, image, start: int, end: int) -> list[int]:
    targets = []
    for addr in range(start, end, 4):
        word = image.word(addr)
        if translator.op_of(word) == 0x03:
            targets.append(translator.jump_target(addr, word))
    return targets


_RETURNS_PARAM: dict[int, bool] = {}


def returns_only_parameter(fn: HostFn) -> bool:
    """True when the host body is a single return of one of its parameters."""
    cached = _RETURNS_PARAM.get(fn.addr)
    if cached is not None:
        return cached
    text = strip_comments(fn.cpp.read_text(encoding="utf-8", errors="replace"))
    match = re.search(
        rf"call_{fn.addr:08x}\s*\((.*?)\)\s*\{{(.*?)\}}",
        text,
        re.S,
    )
    result = False
    if match:
        params, body = match.group(1), match.group(2)
        names: list[str] = []
        raw = " ".join(params.split())
        if raw not in ("", "void"):
            for part in raw.split(","):
                tokens = part.replace("*", " ").split()
                if tokens:
                    names.append(tokens[-1])
        body = " ".join(body.split())
        returned = re.fullmatch(r"return\s+([A-Za-z_][A-Za-z0-9_]*)\s*;", body)
        result = returned is not None and returned.group(1) in names
    _RETURNS_PARAM[fn.addr] = result
    return result


def is_lui_lw_jr(translator, image, addr: int) -> bool:
    """True when the original is lui, lw into v0, jr ra, nop.

    The lw base is the lui destination. The lead size is 16 bytes.
    """
    if lead_size(translator, addr) != 16:
        return False
    if not image.in_text(addr) or not image.in_text(addr + 12):
        return False
    lui, load, jr, delay = (image.word(addr + 4 * index) for index in range(4))
    if translator.op_of(lui) != 0x0F or ((lui >> 21) & 0x1F) != 0:
        return False
    base = (lui >> 16) & 0x1F
    if base == 0 or translator.op_of(load) != 0x23:
        return False
    if ((load >> 21) & 0x1F) != base or ((load >> 16) & 0x1F) != 2:
        return False
    return jr == 0x03E00008 and delay == 0


def use_host_override(translator, image, catalog: dict[int, HostFn], addr: int) -> bool:
    """True when the override table should replace the original at addr.

    A lui, lw, jr ra, nop whose host body only returns its parameter stays
    out of the table. The translator runs that load against the fixture.
    The counter sample and the VSync callback stay out too. Their host
    bodies do not perform the original load or the original store.
    """
    if addr in (COUNTER_SAMPLE, VSYNC_CB):
        return False
    fn = catalog.get(addr)
    if fn is None:
        return False
    if returns_only_parameter(fn) and is_lui_lw_jr(translator, image, addr):
        return False
    return True


def override_rows(translator, image, spans: list[tuple[int, int]]) -> list[HostFn]:
    catalog = host_catalog()
    chosen = set()
    for start, end in spans:
        for target in jal_targets(translator, image, start, end):
            if use_host_override(translator, image, catalog, target):
                chosen.add(target)
    return [catalog[addr] for addr in sorted(chosen)]


def host_support_cpps(cpps: list[Path]) -> list[Path]:
    """Selected overrides plus host callees they call by name.

    A callee is not a jal from the translated span, so the override table
    does not list it. The link still needs its object.
    """
    catalog = {fn.addr: fn.cpp for fn in host_catalog().values()}
    ordered: list[Path] = []
    seen: set[Path] = set()
    pending = list(cpps)
    while pending:
        cpp = pending.pop(0)
        if cpp in seen:
            continue
        seen.add(cpp)
        ordered.append(cpp)
        if not cpp.is_file():
            continue
        text = cpp.read_text(encoding="utf-8", errors="replace")
        for match in re.finditer(r"\bcall_([0-9a-fA-F]{8})\s*\(", text):
            dep = catalog.get(int(match.group(1), 16))
            if dep is not None and dep not in seen:
                pending.append(dep)
    return ordered


def make_synthetic(path: Path) -> None:
    words = (0xAC850018, 0xAC86001C, 0x03E00008, 0xAC870020)
    text = struct.pack("<4I", *words)
    blob = bytearray(0x800 + len(text))
    blob[0:8] = b"PS-X EXE"
    struct.pack_into("<IIII", blob, 0x10, 0x80010000, 0, 0x80010000, len(text))
    blob[0x800:] = text
    path.write_bytes(blob)


def cpu_header() -> str:
    return (RUNTIME_INC / "cpu.h").read_text(encoding="utf-8")


def cxx_type(name: str) -> str:
    return name.replace("std::", "")


def override_source(rows: list[HostFn]) -> str:
    if not rows:
        return ""
    headers = "\n".join(f'#include "{row.cpp.with_suffix(".hpp").name}"' for row in rows)
    wrappers = []
    entries = []
    for row in rows:
        params = []
        for index, arg in enumerate(row.args):
            params.append(f"({cxx_type(arg)})c->r[{4 + index}]")
        call = f"am3d::exe::call_{row.addr:08x}({', '.join(params)})"
        if row.ret == "void":
            statement = f"  {call};"
        else:
            statement = f"  c->r[2] = (uint32_t){call};"
        wrappers.append(f"static void ov_{row.addr:08x}(CPU *c) {{\n{statement}\n}}\n")
        entries.append(f"  {{0x{row.addr:08x}u, ov_{row.addr:08x}}},")
    table = "static const Override kOverrides[] = {\n" + "\n".join(entries) + "\n};\n"
    return headers + "\n" + "".join(wrappers) + table


def switch_source(addrs: list[int]) -> str:
    cases = "\n".join(f"  case 0x{addr:08x}u: return F_{addr:08x};" for addr in addrs)
    return f"""static CompiledFunction translated_lookup(uint32_t addr) {{
  switch (addr) {{
{cases}
  default:
    return nullptr;
  }}
}}
"""


def decl_source(addrs: list[int]) -> str:
    return "\n".join(f'extern "C" void F_{addr:08x}(CPU *c);' for addr in addrs)


def render_bindings(
    addrs: list[int], overrides: str, unresolved: str,
    boundary_watch: Sequence[int] = (),
) -> str:
    """Emit one driver's bindings to the compiled runtime library."""
    code = (
        '#include "runtime_internal.hpp"\n'
        'using am3d::recomp::CompiledFunction;\n'
        'using am3d::recomp::Override;\n'
        'using am3d::recomp::configure_runtime;\n'
        'using namespace am3d::recomp::detail;\n'
    )
    code += overrides + decl_source(addrs) + "\n" + switch_source(addrs)
    watch_fn = "nullptr"
    if boundary_watch:
        watch = " || ".join(f"addr == 0x{addr:08x}u" for addr in boundary_watch)
        code += f"static bool watch_boundary(uint32_t addr) {{ return {watch}; }}\n"
        watch_fn = "watch_boundary"
    table = "kOverrides, sizeof kOverrides / sizeof kOverrides[0]" if overrides else "nullptr, 0"
    path = json.dumps(unresolved, ensure_ascii=False)
    return code + f"""
namespace {{
struct InstallDriverBindings {{
  InstallDriverBindings() {{
    configure_runtime({{translated_lookup, {table}, {watch_fn}, {path}}});
  }}
}};
const InstallDriverBindings install_driver_bindings;
}}
"""


def render_runtime(
    rows: list[HostFn], addrs: list[int], unresolved: str,
    boundary_watch: Sequence[int] = (),
) -> str:
    return render_bindings(addrs, override_source(rows), unresolved, boundary_watch)


def leaf_main(fn: str) -> str:
    return f"""
int main(void) {{
  static const uint32_t cases[][3] = {{
    {{0x3b640u, 0x1f29fu, 0u}},
    {{1u, 2u, 3u}},
  }};
  int failed = 0;
  for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {{
    uint32_t a1 = cases[i][0], a2 = cases[i][1], a3 = cases[i][2];
    CPU c;
    memset(&c, 0, sizeof c);
    memset(ram, 0, sizeof ram);
    failures = 0;
    steps = 0;
    c.r[4] = {OBJECT}u;
    c.r[5] = a1;
    c.r[6] = a2;
    c.r[7] = a3;
    c.r[2] = 0xa5a5a5a5u;
    c.r[31] = 0x80000000u;
    {fn}(&c);
    uint32_t gx = read32({OBJECT}u + 0x18u);
    uint32_t gy = read32({OBJECT}u + 0x1cu);
    uint32_t gz = read32({OBJECT}u + 0x20u);
    uint32_t v0 = c.r[2];
    int ran = steps;
    uint32_t nx = 0, ny = 0, nz = 0;
    am3d::exe::call_80030dac(nx, ny, nz, a1, a2, a3);
    uint32_t side = read32({OBJECT}u + 0x14u) | read32({OBJECT}u + 0x24u);
    printf("case %u generated x=0x%08x y=0x%08x z=0x%08x v0=0x%08x steps=%d\\n",
           i, gx, gy, gz, v0, ran);
    printf("case %u native x=0x%08x y=0x%08x z=0x%08x\\n", i, nx, ny, nz);
    if (gx != a1 || gy != a2 || gz != a3 || gx != nx || gy != ny || gz != nz ||
        v0 != 0xa5a5a5a5u || ran != 4 || side != 0 || failures != 0) {{
      printf("case %u mismatch\\n", i);
      failed = 1;
    }}
  }}
  if (failed) return 1;
  printf("leaf compare pass\\n");
  if (gte_check() != 0) {{
    printf("gte fail\\n");
    return 1;
  }}
  printf("gte pass\\n");
  return 0;
}}
"""


def screen_main() -> str:
    return f"""
static int run_model(uint32_t model, const uint32_t rec[8], uint32_t ofx, uint32_t ofy, uint32_t geom_h) {{
  uint32_t sp = 0x801fff00u;
  uint32_t a0 = sp + 0x20u;
  uint32_t a1 = model + 0x18u;
  uint32_t a3 = read32(model + 8u);
  /* Diagnostic clear. These zeros are not retail scratch and stay unknown. */
  memset(scratch, 0, sizeof scratch);
  memset(scratch_kind, 0, sizeof scratch_kind);
  memset(cop2, 0, sizeof cop2);
  memset(cop2c, 0, sizeof cop2c);
  cop2_ctc2(24u, ofx);
  cop2_ctc2(25u, ofy);
  cop2_ctc2(26u, geom_h);
  memset(rtps_pass_sxy, 0, sizeof rtps_pass_sxy);
  for (int i = 0; i < 8; i++) store_bytes(a0 + (uint32_t)i * 4u, 4, rec[i], "record");
  have_jump = 0;
  rtps_seen = 0;
  rtps_rot0 = -1;
  rtps_tr0 = -1;
  rtps_of0 = -1;
  rtps_h = 0;
  rtps_ofx = 0;
  rtps_ofy = 0;
  rtps_c0 = 0;
  rtps_c4 = 0;
  rtps_c7 = 0;
  rtps_vxy0 = 0;
  rtps_vz0 = 0;
  failures = 0;
  steps = 0;
  unresolved_count = 0;
  stop_kind = "none";
  stop_why = "none";
  stop_caller = 0;
  stop_target = 0;
  CPU c;
  memset(&c, 0, sizeof c);
  c.r[4] = a0;
  c.r[5] = a1;
  c.r[6] = 0x1f800000u;
  c.r[7] = a3;
  c.r[29] = sp;
  c.r[31] = 0x80000000u;
  have_jump = 1;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {{
    F_{SCREEN:08x}(&c);
    snap_cpu(&c);
  }}
  uint32_t s0 = rtps_seen > 0 ? rtps_pass_sxy[0] : 0;
  uint32_t s2 = rtps_seen > 2 ? rtps_pass_sxy[2] : 0;
  uint32_t s3 = rtps_seen > 3 ? rtps_pass_sxy[3] : 0;
  printf("screen model=0x%08x a0_reg=sp a0=0x%08x a1=0x%08x a2=0x1f800000 a3=0x%08x rot0=%d tr0=%d of0=%d c0=0x%08x c4=0x%08x c7=0x%08x h=0x%08x ofx=0x%08x ofy=0x%08x vxy0=0x%08x vz0=0x%08x sxy2_0=0x%08x sxy2_2=0x%08x sxy2_3=0x%08x word0=0x%08x word2=0x%08x word3=0x%08x rtps=%d returned=%d kind=%s stop_pc=0x%08x stop_word=0x%08x\\n",
         model, a0, a1, a3, rtps_rot0, rtps_tr0, rtps_of0, rtps_c0, rtps_c4, rtps_c7,
         rtps_h, rtps_ofx, rtps_ofy, rtps_vxy0, rtps_vz0,
         s0, s2, s3, read32(0x1f800000u), read32(0x1f800010u), read32(0x1f800018u),
         rtps_seen, stopped == 0, stop_kind, stop_caller, stop_target);
  if (rtps_seen == 0) return 1;
  return 0;
}}

int main(int argc, char **argv) {{
  if (argc != 4) return 2;
  uint32_t load = (uint32_t)strtoul(argv[2], 0, 0);
  uint32_t size = (uint32_t)strtoul(argv[3], 0, 0);
  memset(ram, 0, sizeof ram);
  if (map_exe(argv[1], load, size) != 0) {{
    fprintf(stderr, "diagnostic image-load 0x%08x\\n", load);
    return 1;
  }}
  scratch_on = 1;
  record_on = 0;
  static const uint32_t first[8] = {{
    0x00001000u, 0x00000000u, 0xf6c3fc2cu, 0x0ec80000u, 0xfffff9e1u, 0u, 0u, 0x200u
  }};
  static const uint32_t second[8] = {{
    0x00000aaau, 0x00000000u, 0x000006aau, 0x00000000u, 0x00000aaau, 0u, 0u, 0x200u
  }};
  if (run_model(0x8006946cu, first, 0x00800000u, 0x00d20000u, 0x200u) != 0) return 1;
  if (run_model(0x8006d530u, second, 0x00c80000u, 0x00db0000u, 0x200u) != 0) return 1;
  return 0;
}}
"""


def report_screen_words(stdout: str) -> None:
    """Report SXY2 for the seeded OFX, OFY, and H setup.

    Pass 3, 2, and 0 are SXY0, SXY1, and SXY2. A non-zero word is this
    seeded setup, not a captured retail frame. A zero triple names the
    H, matrix, and vertex words RTPS read.
    """
    rows = []
    for line in stdout.splitlines():
        if not line.startswith("screen model="):
            continue
        fields = dict(part.split("=", 1) for part in line.split() if "=" in part)
        model = fields.get("model", "0")
        if fields.get("returned") != "1" or int(fields.get("rtps", "0")) < 4:
            print(f"screen nclip model={model} stop=1 kind={fields.get('kind', 'none')}")
            continue
        h = int(fields.get("h", "0"), 16)
        ofx = int(fields.get("ofx", "0"), 16)
        ofy = int(fields.get("ofy", "0"), 16)
        sxy_pass0 = int(fields["sxy2_0"], 16)
        sxy_pass2 = int(fields["sxy2_2"], 16)
        sxy_pass3 = int(fields["sxy2_3"], 16)
        if sxy_pass0 == 0 and sxy_pass2 == 0 and sxy_pass3 == 0:
            print(
                f"screen nclip model={model} sxy=0 "
                f"read_h=0x{h:08x} read_ofx=0x{ofx:08x} read_ofy=0x{ofy:08x} "
                f"read_matrix=0x{int(fields.get('c0', '0'), 16):08x},"
                f"0x{int(fields.get('c4', '0'), 16):08x},"
                f"0x{int(fields.get('c7', '0'), 16):08x} "
                f"rot0={fields.get('rot0', '?')} "
                f"read_vertex=0x{int(fields.get('vxy0', '0'), 16):08x},"
                f"0x{int(fields.get('vz0', '0'), 16):08x}"
            )
            continue
        rows.append((model, sxy_pass3, sxy_pass2, sxy_pass0))
    if not rows:
        return
    path = ROOT / "tools" / "render_nclip.py"
    spec = importlib.util.spec_from_file_location("am3d_render_nclip", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    for model, sxy0, sxy1, sxy2 in rows:
        mac = mod.nclip_mac0(sxy0, sxy1, sxy2)
        taken = bool(mod.follow_blez(mac)["blez_taken"])
        print(
            f"screen nclip model={model} "
            f"sxy2_0=0x{sxy2:08x} sxy2_2=0x{sxy1:08x} sxy2_3=0x{sxy0:08x} "
            f"mac0={mac} blez={int(taken)} setup=seeded retail_frame=0"
        )


def caller_main(phase: str, compare: bool) -> str:
    compare_src = ""
    if compare:
        compare_src = f"""
  static const uint32_t angles[] = {{0u, 0x100u, 0x400u, 0x900u, 0xffffff00u, 0x80000000u}};
  for (unsigned i = 0; i < sizeof angles / sizeof angles[0]; i++) {{
    CPU sample;
    memset(&sample, 0, sizeof sample);
    sample.r[4] = angles[i];
    sample.r[29] = 0x801fff00u;
    sample.r[31] = 0x80000000u;
    failures = 0;
    F_{RSIN:08x}(&sample);
    uint32_t native = (uint32_t)am3d::exe::call_{RSIN:08x}((int32_t)angles[i]);
    printf("rsin angle=0x%08x generated=0x%08x native=0x%08x\\n",
           angles[i], sample.r[2], native);
    if (sample.r[2] != native || failures != 0) return 1;
  }}
  printf("rsin compare pass\\n");
"""
    return f"""
int main(int argc, char **argv) {{
  if (argc != 4) return 2;
  uint32_t load = (uint32_t)strtoul(argv[2], 0, 0);
  uint32_t size = (uint32_t)strtoul(argv[3], 0, 0);
  memset(ram, 0, sizeof ram);
  if (map_exe(argv[1], load, size) != 0) {{
    fprintf(stderr, "diagnostic image-load 0x%08x\\n", load);
    return 1;
  }}
{compare_src}
  entered_count = 0;
  unresolved_count = 0;
  override_hits = 0;
  failures = 0;
  steps = 0;
  record_on = 1;
  stop_kind = "none";
  stop_why = "none";
  memset(cop2, 0, sizeof cop2);
  memset(cop2c, 0, sizeof cop2c);
  store_bytes(0x800dd7c8u, 2, 0x1000u, "flag");
  store_bytes({OBJECT}u + 0x38u, 4, 0x1000u, "angle");
  CPU c;
  memset(&c, 0, sizeof c);
  c.r[4] = {OBJECT}u;
  c.r[29] = 0x801fff00u;
  c.r[31] = 0x80000000u;
  note_enter({CALLER}u);
  have_jump = 1;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {{
    F_{CALLER:08x}(&c);
    snap_cpu(&c);
  }}
  print_measure("{phase}");
  if (stopped == 0) return (unresolved_count == 0 && failures == 0) ? 0 : 1;
  if (unresolved_count != 1 || failures != 1) return 1;
  return 0;
}}
"""


def write_if_changed(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_file() and path.read_text(encoding="utf-8") == text:
        return
    path.write_text(text, encoding="utf-8")


def host_compiler() -> Path:
    command = os.environ.get("CXX")
    if not command:
        command = "c++"
        if sys.platform == "win32":
            command = "cl" if shutil.which("cl") else "clang++"
    executable = shutil.which(command)
    if executable is None:
        raise FileNotFoundError(f"C++ compiler {command!r} not found. Set CXX to a host C++ compiler.")
    return Path(executable).absolute()


def object_key(src: Path, include: Path) -> str:
    """Distinguish objects built for different hosts, compilers, or sources."""
    digest = hashlib.sha256()
    compiler = host_compiler()
    compiler_stat = compiler.stat()
    identity = (sys.platform, platform.machine(), str(compiler), compiler_stat.st_mtime_ns)
    digest.update(repr(identity).encode("utf-8"))
    digest.update(b"\0")
    source = src.read_bytes()
    digest.update(source)
    if b'#include "ordering_table.hpp"' in source:
        digest.update(b"\0ordering_table.hpp\0")
        digest.update((PLATFORM_INC / "ordering_table.hpp").read_bytes())
    if b'#include "runtime_internal.hpp"' in source:
        for name in ("runtime_internal.hpp", "runtime.hpp"):
            digest.update((RUNTIME_INC / name).read_bytes())
    if b'#include "recomp_gte_probe.hpp"' in source:
        digest.update((ROOT / "tests" / "recomp_gte_probe.hpp").read_bytes())
    header = include / "cpu.h"
    if header.is_file():
        digest.update(b"\0cpu.h\0")
        digest.update(header.read_bytes())
    return digest.hexdigest()


def cc_obj(src: Path, obj: Path, include: Path) -> int:
    """Compile src unless an object for these exact bytes already exists.

    The cache is keyed by source bytes, not by the output directory. A
    probe with a different main does not rebuild another driver's objects.
    """
    obj.parent.mkdir(parents=True, exist_ok=True)
    cache = OUT / "obj-cache"
    cache.mkdir(parents=True, exist_ok=True)
    cached = cache / f"{object_key(src, include)}.o"
    if cached.is_file() and cached.stat().st_size > 0:
        if obj.resolve() != cached.resolve():
            shutil.copyfile(cached, obj)
        return 0
    tmp = cache / f"{cached.stem}.{os.getpid()}.o"
    compiler = host_compiler()
    include_dirs = [include, EXE_INC, PLATFORM_INC, RUNTIME_INC, ROOT / "tests"]
    if compiler.stem.lower() == "cl":
        cmd = [
            str(compiler), "/nologo", "/std:c++17", "/EHsc", "/MT",
            *[f"/I{path}" for path in include_dirs], "/c", str(src), f"/Fo{tmp}",
        ]
    else:
        cmd = [
            str(compiler), "-std=c++17", "-Wall", "-Wextra",
            "-Wno-unused-variable", "-Wno-unused-label",
            "-Wno-unused-but-set-variable", "-Wno-unused-function",
            "-Wno-unused-parameter", *[f"-I{path}" for path in include_dirs],
            "-c", str(src), "-o", str(tmp),
        ]
    built = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if built.returncode != 0:
        sys.stderr.write(built.stdout + built.stderr)
        tmp.unlink(missing_ok=True)
        return built.returncode
    os.replace(tmp, cached)
    if obj.resolve() != cached.resolve():
        shutil.copyfile(cached, obj)
    return 0


def driver_dir(kind: str, parent: Path | None = None) -> Path:
    """A fresh directory under build/recomp-pilot for one driver run."""
    base = parent or OUT
    base.mkdir(parents=True, exist_ok=True)
    return Path(tempfile.mkdtemp(prefix=f"{kind}-", dir=base))


def prepare_dir(kind: str, parent: Path | None = None) -> Path:
    directory = driver_dir(kind, parent)
    shutil.copyfile(RUNTIME_INC / "cpu.h", directory / "cpu.h")
    return directory


def executable_path(binary: Path) -> Path:
    return binary.with_suffix(".exe") if sys.platform == "win32" else binary


@lru_cache(maxsize=1)
def runtime_library(compiler: Path) -> Path:
    """Build the same CMake target as CI once for this pilot process."""
    directory = driver_dir("runtime")
    cmake = shutil.which("cmake")
    if cmake is None:
        raise FileNotFoundError("CMake is required to build the translation runtime.")
    configure = [
        cmake, "-S", str(ROOT), "-B", str(directory),
        f"-DCMAKE_CXX_COMPILER={compiler}", "-DBUILD_TESTING=OFF", "-DCMAKE_BUILD_TYPE=Release",
    ]
    if not os.environ.get("CMAKE_GENERATOR") and shutil.which("ninja"):
        configure.extend(["-G", "Ninja"])
    if sys.platform == "win32":
        # Match the static release CRT selected by the standalone drivers.
        configure.append("-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded")
    build = [cmake, "--build", str(directory), "--config", "Release",
             "--target", "am3d_recomp_runtime"]
    for command in (configure, build):
        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
        if result.returncode != 0:
            raise RuntimeError((result.stdout + result.stderr).strip())
    manifest = directory / "recomp-runtime-Release.txt"
    archive = Path(manifest.read_text(encoding="utf-8").strip())
    if not archive.is_file():
        raise FileNotFoundError(f"Runtime library is missing: {archive}")
    return archive


def link_bin(objs: list[Path], binary: Path) -> int:
    compiler = host_compiler()
    try:
        runtime = runtime_library(compiler)
    except (OSError, RuntimeError) as error:
        print(f"runtime build failed: {error}", file=sys.stderr)
        return 1
    output = executable_path(binary)
    objects = [str(obj) for obj in objs]
    if compiler.stem.lower() == "cl":
        cmd = [str(compiler.with_name("link.exe")), "/nologo", f"/OUT:{output}",
               *objects, str(runtime)]
    else:
        cmd = [str(compiler), "-std=c++17", "-o", str(output), *objects, str(runtime)]
    built = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if built.returncode != 0:
        sys.stderr.write(built.stdout + built.stderr)
    return built.returncode


def run_bin(binary: Path, args: list[str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [str(executable_path(binary)), *args], cwd=ROOT, capture_output=True, text=True,
    )


def scratch_probe_main() -> str:
    """Host check: a scratch store reloads, and an unwritten byte stops."""
    return r"""
static void arm_scratch(CPU *c) {
  failures = 0;
  unresolved_count = 0;
  stop_kind = "none";
  stop_why = "none";
  stop_caller = 0;
  stop_target = 0;
  have_jump = 1;
  active_cpu = c;
  c->pc = 0x80000000u;
}

int main(void) {
  CPU c;
  memset(&c, 0, sizeof c);
  memset(scratch, 0x5a, sizeof scratch);
  memset(scratch_kind, 0, sizeof scratch_kind);
  memset(covered, 0, sizeof covered);
  scratch_on = 1;
  strict_missing = 1;
  cover_on = 1;
  c.r[6] = 0x1f800040u;
  arm_scratch(&c);
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f800000u, 4, 0xaabbccddu, "sw");
    uint32_t word = load_bytes(&c, 0x1f800000u, 4, 0, "lw");
    uint32_t kseg0 = load_bytes(&c, 0x9f800000u, 4, 0, "lw");
    uint32_t kseg1 = load_bytes(&c, 0xbf800000u, 4, 0, "lw");
    store_bytes(0x1f800008u, 1, 0x11u, "sb");
    uint32_t byte = load_bytes(&c, 0x9f800008u, 1, 0, "lbu");
    store_bytes(0x1f80000au, 2, 0x2233u, "sh");
    uint32_t half = load_bytes(&c, 0xbf80000au, 2, 0, "lhu");
    scratch[0x10] = 0xab;
    scratch_kind[0x10] = 1;
    uint32_t captured = load_bytes(&c, 0x1f800010u, 1, 0, "lbu");
    store_bytes(0x1f800010u, 1, 0xcdu, "sb");
    uint32_t written = load_bytes(&c, 0x1f800010u, 1, 0, "lbu");
    cop2[14] = 0x89abcdefu;
    am3d_cop(&c, (0x3au << 26) | (6u << 21) | (14u << 16));
    cop2[14] = 0;
    am3d_cop(&c, (0x32u << 26) | (6u << 21) | (14u << 16));
    printf("scratch match=0x%08x kseg0=0x%08x kseg1=0x%08x byte=0x%02x half=0x%04x captured=0x%02x written=0x%02x kind=%u cop=0x%08x\n",
           word, kseg0, kseg1, byte, half, captured, written, scratch_kind[0x10], cop2[14]);
    if (word != 0xaabbccddu || kseg0 != word || kseg1 != word || byte != 0x11u ||
        half != 0x2233u || captured != 0xabu || written != 0xcdu ||
        scratch_kind[0x10] != 2u || cop2[14] != 0x89abcdefu) return 1;
    load_bytes(&c, 0x1f800020u, 1, 0, "lbu");
    printf("scratch unknown continued\n");
    return 1;
  }
  printf("scratch stop kind=%s why=%s target=0x%08x byte=0x%02x\n",
         stop_kind, stop_why, stop_target, scratch[0x20]);
  if (strcmp(stop_kind, "lbu") != 0 || strcmp(stop_why, "scratchpad") != 0 ||
      stop_target != 0x1f800020u || scratch[0x20] != 0x5au) return 1;
  arm_scratch(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f800018u, 2, 0x1234u, "sh");
    load_bytes(&c, 0x1f800018u, 4, 0, "lw");
    printf("scratch partial continued\n");
    return 1;
  }
  printf("scratch partial kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lw") != 0 || stop_target != 0x1f80001au || scratch[0x1a] != 0x5au) return 1;
  uint8_t low = scratch[0];
  uint8_t mid = scratch[1];
  arm_scratch(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f800001u, 4, 0xffffffffu, "sw");
    printf("scratch misaligned continued\n");
    return 1;
  }
  printf("scratch misaligned kind=%s why=%s target=0x%08x low=0x%02x mid=0x%02x\n",
         stop_kind, stop_why, stop_target, scratch[0], scratch[1]);
  if (strcmp(stop_why, "fail") != 0 || stop_target != 0x1f800001u ||
      scratch[0] != low || scratch[1] != mid) return 1;
  arm_scratch(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8003feu, 4, 0xffffffffu, "sw");
    printf("scratch span continued\n");
    return 1;
  }
  printf("scratch span kind=%s why=%s target=0x%08x byte0=0x%02x tail=0x%02x\n",
         stop_kind, stop_why, stop_target, scratch[0], scratch[0x3fe]);
  if (strcmp(stop_why, "fail") != 0 || stop_target != 0x1f8003feu ||
      scratch[0] != low || scratch[0x3fe] != 0x5au) return 1;
  printf("scratch probe pass\n");
  return 0;
}
"""


def run_scratch_probe(out: Path | None = None) -> tuple[int, str, str]:
    directory = prepare_dir("scratch", out)
    binary = compile_driver(
        directory,
        "scratch",
        render_runtime([], [], ""),
        scratch_probe_main(),
        [],
        [],
    )
    if binary is None:
        return 1, "", "compile failed"
    ran = run_bin(binary, [])
    return ran.returncode, ran.stdout, ran.stderr


def unaligned_probe_main() -> str:
    """Host check for little-endian LWL, LWR, SWL, and SWR."""
    return r"""
static void arm_unaligned(CPU *c) {
  failures = 0;
  unresolved_count = 0;
  stop_kind = "none";
  stop_why = "none";
  stop_caller = 0;
  stop_target = 0;
  have_jump = 1;
  active_cpu = c;
  c->pc = 0x80000000u;
}

int main(void) {
  static CPU c;
  const uint32_t word = 0xa1b2c3d4u;
  const uint32_t base = 0x80010000u;
  const uint32_t dest = 0x80010010u;
  const uint32_t mark = 0x80010020u;
  const uint32_t hole = 0x80010040u;
  const uint32_t span = 0x80010060u;
  memset(&c, 0, sizeof c);
  memset(scratch, 0x5a, sizeof scratch);
  memset(scratch_kind, 0, sizeof scratch_kind);
  memset(covered, 0, sizeof covered);
  memset(ram, 0, sizeof ram);
  scratch_on = 1;
  strict_missing = 1;
  cover_on = 1;
  arm_unaligned(&c);
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(base, 4, word, "sw");
    c.r[9] = 0xffffffffu;
    am3d_lwl(&c, 9, base + 3u);
    uint32_t lwl = c.r[9];
    c.r[9] = 0xffffffffu;
    am3d_lwr(&c, 9, base);
    uint32_t lwr = c.r[9];
    c.r[9] = 0x11223344u;
    am3d_lwl(&c, 9, base + 3u);
    am3d_lwr(&c, 9, base);
    uint32_t both = c.r[9];
    c.r[9] = 0xffffffffu;
    am3d_lwl(&c, 9, 0xa0010003u);
    am3d_lwr(&c, 9, 0xa0010000u);
    uint32_t kseg = c.r[9];
    printf("unaligned pair lwl=0x%08x lwr=0x%08x both=0x%08x\n", lwl, lwr, both);
    printf("unaligned kseg=0x%08x\n", kseg);
    if (lwl != word || lwr != word || both != word || kseg != word) return 1;

    c.r[9] = word;
    am3d_swl(&c, 9, dest + 3u);
    uint32_t swl = read32(dest);
    int fullmark = 0;
    for (int i = 0; i < 4; i++) fullmark += covered[0x10010 + i] ? 1 : 0;
    int outside = covered[0x10014] ? 1 : 0;
    for (int i = 0; i < 4; i++) ram[0x10010 + i] = 0;
    am3d_swr(&c, 9, dest);
    uint32_t swr = read32(dest);
    printf("unaligned store swl=0x%08x swr=0x%08x\n", swl, swr);
    printf("unaligned fullmark=%d outside=%d\n", fullmark, outside);
    if (swl != word || swr != word || fullmark != 4 || outside != 0) return 1;

    c.r[9] = 0xffffffffu;
    am3d_lwl(&c, 9, base + 1u);
    uint32_t lwl1 = c.r[9];
    c.r[9] = 0xffffffffu;
    am3d_lwr(&c, 9, base + 1u);
    uint32_t lwr1 = c.r[9];
    store_bytes(span, 4, 0x11223344u, "sw");
    c.r[9] = word;
    am3d_swl(&c, 9, span + 1u);
    uint32_t swl1 = read32(span);
    store_bytes(span, 4, 0x11223344u, "sw");
    am3d_swr(&c, 9, span + 1u);
    uint32_t swr1 = read32(span);
    printf("unaligned span lwl1=0x%08x lwr1=0x%08x swl1=0x%08x swr1=0x%08x\n",
           lwl1, lwr1, swl1, swr1);
    if (lwl1 != 0xc3d4ffffu || lwr1 != 0xffa1b2c3u ||
        swl1 != 0x1122a1b2u || swr1 != 0xb2c3d444u) return 1;

    c.r[9] = word;
    am3d_swl(&c, 9, mark);
    am3d_swr(&c, 9, mark + 3u);
    printf("unaligned mark b0=0x%02x b3=0x%02x c0=%d c1=%d c3=%d c4=%d\n",
           ram[0x10020], ram[0x10023],
           covered[0x10020] ? 1 : 0, covered[0x10021] ? 1 : 0,
           covered[0x10023] ? 1 : 0, covered[0x10024] ? 1 : 0);
    if (ram[0x10020] != 0xa1u || ram[0x10023] != 0xd4u ||
        !covered[0x10020] || covered[0x10021] || !covered[0x10023] ||
        covered[0x10024]) return 1;

    ram[0x10030] = 0x11u;
    covered[0x10030] = 1;
    c.r[9] = word;
    am3d_lwl(&c, 9, 0x80010030u);
    uint32_t keep_lwl = c.r[9];
    ram[0x10037] = 0x11u;
    covered[0x10037] = 1;
    c.r[9] = word;
    am3d_lwr(&c, 9, 0x80010037u);
    uint32_t keep_lwr = c.r[9];
    printf("unaligned keep lwl=0x%08x lwr=0x%08x\n", keep_lwl, keep_lwr);
    if (keep_lwl != 0x11b2c3d4u || keep_lwr != 0xa1b2c311u) return 1;

    ram[0x10048] = 0xa1u;
    covered[0x10048] = 1;
    ram[0x10049] = 0xffu;
    ram[0x1004a] = 0xffu;
    ram[0x1004b] = 0xffu;
    c.r[9] = 0;
    am3d_lwl(&c, 9, 0x80010048u);
    printf("unaligned neighbor=0x%08x\n", c.r[9]);
    if (c.r[9] != 0xa1000000u) return 1;

    ram[0x10040] = 0xabu;
    c.r[9] = 0x11223344u;
    am3d_lwr(&c, 9, hole);
    printf("unaligned uncovered continued\n");
    return 1;
  }
  printf("unaligned uncovered kind=%s why=%s target=0x%08x reg=0x%08x byte=0x%02x\n",
         stop_kind, stop_why, stop_target, c.r[9], ram[0x10040]);
  if (strcmp(stop_kind, "lwr") != 0 || strcmp(stop_why, "uncovered") != 0 ||
      stop_target != hole || c.r[9] != 0x11223344u || ram[0x10040] != 0xabu) return 1;

  arm_unaligned(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    c.r[9] = word;
    am3d_swr(&c, 9, 0x1f800000u);
    c.r[9] = 0xffffffffu;
    am3d_lwl(&c, 9, 0x9f800003u);
    am3d_lwr(&c, 9, 0xbf800000u);
    printf("unaligned scratch pair=0x%08x\n", c.r[9]);
    if (c.r[9] != word) return 1;
    c.r[9] = word;
    am3d_swl(&c, 9, 0x1f800010u);
    c.r[9] = 0;
    am3d_lwl(&c, 9, 0x1f800010u);
    printf("unaligned scratch merge=0x%08x kind=%u,%u\n",
           c.r[9], scratch_kind[0x10], scratch_kind[0x11]);
    if (c.r[9] != 0xa1000000u || scratch_kind[0x10] != 2u || scratch_kind[0x11] != 0u) return 1;
    c.r[9] = word;
    am3d_swr(&c, 9, 0x1f800013u);
    printf("unaligned scratch mark=%u,%u,%u,%u\n",
           scratch_kind[0x10], scratch_kind[0x11], scratch_kind[0x12], scratch_kind[0x13]);
    if (scratch_kind[0x10] != 2u || scratch_kind[0x11] != 0u ||
        scratch_kind[0x12] != 0u || scratch_kind[0x13] != 2u ||
        scratch[0x10] != 0xa1u || scratch[0x13] != 0xd4u || scratch[0x12] != 0x5au) return 1;
    c.r[9] = 0x11223344u;
    am3d_lwr(&c, 9, 0x1f800012u);
    printf("unaligned scratch continued\n");
    return 1;
  }
  printf("unaligned scratch stop kind=%s why=%s target=0x%08x reg=0x%08x byte=0x%02x\n",
         stop_kind, stop_why, stop_target, c.r[9], scratch[0x12]);
  if (strcmp(stop_kind, "lwr") != 0 || strcmp(stop_why, "scratchpad") != 0 ||
      stop_target != 0x1f800012u || c.r[9] != 0x11223344u || scratch[0x12] != 0x5au) return 1;
  printf("unaligned probe pass\n");
  return 0;
}
"""


def run_unaligned_probe(out: Path | None = None) -> tuple[int, str, str]:
    directory = prepare_dir("unaligned", out)
    binary = compile_driver(
        directory,
        "unaligned",
        render_runtime([], [], ""),
        unaligned_probe_main(),
        [],
        [],
    )
    if binary is None:
        return 1, "", "compile failed"
    ran = run_bin(binary, [])
    return ran.returncode, ran.stdout, ran.stderr


def io_probe_main() -> str:
    """Host check for the hardware page. The pc is not a port load."""
    return r"""
#include "ordering_table.hpp"

static void arm_io(CPU *c) {
  failures = 0;
  unresolved_count = 0;
  stop_kind = "none";
  stop_why = "none";
  stop_caller = 0;
  stop_target = 0;
  have_jump = 1;
  strict_missing = 1;
  active_cpu = c;
  c->pc = 0x80000000u;
}

static void reset_timer(void) {
  timer1_count = 0;
  timer1_pair = 0;
  timer1_reads = 0;
  timer1_matched = 0;
  call_depth = 0;
  vsync_armed = 0;
  vsync_parent = 0;
  vsync_grand = 0;
  vsync_grand_index = -1;
  vsync_loop_returns = 0;
  dma2_chcr = 0;
  dma2_chcr_busy_reads = 0;
  dma2_madr = 0;
  dma2_bcr = 0;
  dma2_header = 0;
  gpu_data_words.clear();
  gpu_ctrl_stores = 0;
  imask_half = 0;
  imask_reads = 0;
  imask_stores = 0;
  imask_read_value = 0;
  imask_write_value = 0;
  dicr_word = 0;
  dma6_madr = 0;
  dma6_bcr = 0;
  dma6_chcr = 0;
  dma6_start = 0;
  dma6_cleared = 0;
  dma6_ram_writes = 0;
  store_count = 0;
}

static uint32_t ram_sum(void) {
  uint32_t sum = 2166136261u;
  for (uint32_t i = 0; i < (uint32_t)AM3D_RAM; i++) sum = (sum ^ ram[i]) * 16777619u;
  return sum;
}

int main(void) {
  CPU c;
  memset(&c, 0, sizeof c);
  reset_timer();
  arm_io(&c);
  uint32_t stat = load_bytes(&c, 0x1f801814u, 4, 0, "lw");
  uint32_t stat_kseg = load_bytes(&c, 0xbf801814u, 4, 0, "lw");
  uint32_t t0 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t t1 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t t2 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t t3 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  store_bytes(0x1f801810u, 4, 0x20ffffffu, "sw");
  store_bytes(0x1f801814u, 4, 0x01000000u, "sw");
  uint32_t stat_after = load_bytes(&c, 0x1f801814u, 4, 0, "lw");
  uint32_t t4 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t t5 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t t6 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t t7 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  printf("io stat=0x%08x kseg=0x%08x after=0x%08x t=%u,%u,%u,%u,%u,%u,%u,%u reads=%d count=0x%08x gpu_data=%d gpu_ctrl=%d stores=%d\n",
         stat, stat_kseg, stat_after, t0, t1, t2, t3, t4, t5, t6, t7,
         timer1_reads, timer1_count, gpu_data_count(), gpu_ctrl_stores, store_count);
  if (stat != 0x84000000u || stat_kseg != stat || stat_after != stat) return 1;
  if (t0 != 0u || t1 != 0u || t2 != 1u || t3 != 1u || t4 != 2u || t5 != 2u ||
      t6 != 3u || t7 != 3u || timer1_reads != 8 || timer1_count != 4u) return 1;
  if (gpu_data_count() != 1 || gpu_ctrl_stores != 1 || store_count != 2) return 1;
  uint32_t chcr = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t chcr_kseg = load_bytes(&c, 0xbf8010a8u, 4, 0, "lw");
  store_bytes(0x1f8010a8u, 4, 0x00000401u, "sw");
  uint32_t chcr_idle = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  store_bytes(0x1f8010a8u, 4, 0x01000201u, "sw");
  uint32_t b0 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t b1 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t b2 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t b3 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t b4 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t b5 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t b6 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  uint32_t b7 = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  printf("io chcr=0x%08x kseg=0x%08x idle=0x%08x busy=0x%08x reads=%d\n",
         chcr, chcr_kseg, chcr_idle, b0, dma2_chcr_busy_reads);
  if (chcr != 0u || chcr_kseg != 0u || chcr_idle != 0x00000401u) return 1;
  if (b0 != 0x01000201u || b1 != b0 || b2 != b0 || b3 != b0 || b4 != b0 ||
      b5 != b0 || b6 != b0 || b7 != b0 || dma2_chcr_busy_reads != 8) return 1;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {
    load_bytes(&c, 0x1f801110u, 4, 0, "lw");
    printf("io cap continued\n");
    return 1;
  }
  printf("io cap kind=%s why=%s target=0x%08x reads=%d\n",
         stop_kind, stop_why, stop_target, timer1_reads);
  if (strcmp(stop_kind, "lw") != 0 || strcmp(stop_why, "timer-cap") != 0 ||
      stop_target != 0x1f801110u || timer1_reads != 8) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t again = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
    printf("io dma continued value=0x%08x\n", again);
    return 1;
  }
  printf("io dma cap kind=%s why=%s target=0x%08x reads=%d\n",
         stop_kind, stop_why, stop_target, dma2_chcr_busy_reads);
  if (strcmp(stop_kind, "lw") != 0 || strcmp(stop_why, "dma-cap") != 0 ||
      stop_target != 0x1f8010a8u || dma2_chcr_busy_reads != 8) return 1;
  arm_io(&c);
  uint32_t first_madr = load_bytes(&c, 0x1f8010a0u, 4, 0, "lw");
  uint32_t first_bcr = load_bytes(&c, 0x1f8010a4u, 4, 0, "lw");
  uint32_t madr_kseg = load_bytes(&c, 0xbf8010a0u, 4, 0, "lw");
  store_bytes(0x1f8010a0u, 4, 0x800e160cu, "sw");
  store_bytes(0x1f8010a4u, 4, 0u, "sw");
  uint32_t stored_madr = load_bytes(&c, 0xbf8010a0u, 4, 0, "lw");
  uint32_t stored_bcr = load_bytes(&c, 0x1f8010a4u, 4, 0, "lw");
  for (int i = 0; i < 64; i++) ram[0x000e160cu + i] = (uint8_t)(0xa0 + i);
  store_bytes(0x800e160cu, 4, 0x00ffffffu, "sw");
  uint8_t dma_before[64];
  memcpy(dma_before, ram + 0x000e160cu, sizeof dma_before);
  uint32_t sum_before = ram_sum();
  int gpu_before = gpu_data_count();
  int stores_before = store_count;
  store_bytes(0xbf8010a0u, 4, 0x800e160cu, "sw");
  store_bytes(0x1f8010a4u, 4, 0x00000010u, "sw");
  store_bytes(0x1f8010a8u, 4, 0x01000401u, "sw");
  uint32_t again_madr = load_bytes(&c, 0x1f8010a0u, 4, 0, "lw");
  uint32_t again_bcr = load_bytes(&c, 0xbf8010a4u, 4, 0, "lw");
  uint32_t chcr_busy = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  int same = memcmp(dma_before, ram + 0x000e160cu, sizeof dma_before) == 0;
  int copied = (!same || ram_sum() != sum_before || gpu_data_count() != gpu_before ||
                store_count != stores_before + 3) ? 1 : 0;
  printf("io dma regs first_madr=0x%08x first_bcr=0x%08x kseg=0x%08x madr=0x%08x bcr=0x%08x again_madr=0x%08x again_bcr=0x%08x chcr=0x%08x header=0x%08x copied=%d gpu_data=%d\n",
         first_madr, first_bcr, madr_kseg, stored_madr, stored_bcr, again_madr, again_bcr,
         chcr_busy, dma2_header, copied, gpu_data_count());
  if (first_madr != 0u || first_bcr != 0u || madr_kseg != 0u) return 1;
  if (stored_madr != 0x800e160cu || stored_bcr != 0u) return 1;
  if (again_madr != 0x800e160cu || again_bcr != 0x00000010u || chcr_busy != 0x00000401u) return 1;
  if (dma2_header != 0x00ffffffu || copied != 0 || gpu_data_count() != 1) return 1;
  store_bytes(0x1f8010a8u, 4, 0x01000201u, "sw");
  uint32_t sync_busy = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  store_bytes(0x1f8010a0u, 4, 0xa00e160cu, "sw");
  store_bytes(0x1f8010a8u, 4, 0x01000401u, "sw");
  uint32_t list_kseg = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  store_bytes(0x1f8010a0u, 4, 0x80200000u, "sw");
  store_bytes(0x1f8010a8u, 4, 0x01000401u, "sw");
  uint32_t outside = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  store_bytes(0x1f8010a0u, 4, 0x800e160du, "sw");
  store_bytes(0x1f8010a8u, 4, 0x01000401u, "sw");
  uint32_t odd = load_bytes(&c, 0x1f8010a8u, 4, 0, "lw");
  store_bytes(0x1f8010a0u, 4, 0x800e160cu, "sw");
  printf("io dma list sync=0x%08x kseg=0x%08x outside=0x%08x odd=0x%08x header=0x%08x gpu_data=%d\n",
         sync_busy, list_kseg, outside, odd, dma2_header, gpu_data_count());
  if (sync_busy != 0x01000201u || list_kseg != 0x00000401u || outside != 0x01000401u ||
      odd != 0x01000401u || dma2_header != 0x00ffffffu || gpu_data_count() != 1) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t byte = load_bytes(&c, 0x1f8010a0u, 1, 0, "lbu");
    printf("io madr byte continued value=0x%08x\n", byte);
    return 1;
  }
  printf("io madr byte kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lbu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a0u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t half = load_bytes(&c, 0x1f8010a0u, 2, 0, "lhu");
    printf("io madr half continued value=0x%08x\n", half);
    return 1;
  }
  printf("io madr half kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lhu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a0u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010a0u, 1, 0xffu, "sb");
    printf("io madr byte store continued\n");
    return 1;
  }
  uint32_t still_madr = load_bytes(&c, 0x1f8010a0u, 4, 0, "lw");
  printf("io madr byte store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_madr);
  if (strcmp(stop_kind, "sb") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a0u || still_madr != 0x800e160cu) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010a0u, 2, 0xffffu, "sh");
    printf("io madr half store continued\n");
    return 1;
  }
  still_madr = load_bytes(&c, 0xbf8010a0u, 4, 0, "lw");
  printf("io madr half store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_madr);
  if (strcmp(stop_kind, "sh") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a0u || still_madr != 0x800e160cu) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t byte = load_bytes(&c, 0x1f8010a4u, 1, 0, "lbu");
    printf("io bcr byte continued value=0x%08x\n", byte);
    return 1;
  }
  printf("io bcr byte kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lbu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a4u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t half = load_bytes(&c, 0x1f8010a4u, 2, 0, "lhu");
    printf("io bcr half continued value=0x%08x\n", half);
    return 1;
  }
  printf("io bcr half kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lhu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a4u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010a4u, 1, 0xffu, "sb");
    printf("io bcr byte store continued\n");
    return 1;
  }
  uint32_t still_bcr = load_bytes(&c, 0x1f8010a4u, 4, 0, "lw");
  printf("io bcr byte store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_bcr);
  if (strcmp(stop_kind, "sb") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a4u || still_bcr != 0x00000010u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010a4u, 2, 0xffffu, "sh");
    printf("io bcr half store continued\n");
    return 1;
  }
  still_bcr = load_bytes(&c, 0xbf8010a4u, 4, 0, "lw");
  printf("io bcr half store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_bcr);
  if (strcmp(stop_kind, "sh") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010a4u || still_bcr != 0x00000010u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t other = load_bytes(&c, 0x1f80109cu, 4, 0, "lw");
    printf("io dma other continued value=0x%08x\n", other);
    return 1;
  }
  printf("io dma other kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lw") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f80109cu) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f801000u, 4, 0xffffffffu, "sw");
    printf("io store continued\n");
    return 1;
  }
  printf("io store kind=%s why=%s target=0x%08x gpu_data=%d gpu_ctrl=%d\n",
         stop_kind, stop_why, stop_target, gpu_data_count(), gpu_ctrl_stores);
  if (strcmp(stop_kind, "sw") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f801000u || gpu_data_count() != 1 || gpu_ctrl_stores != 1) return 1;
  uint32_t mask0 = load_bytes(&c, 0x1f801074u, 2, 0, "lhu");
  uint32_t mask_kseg = load_bytes(&c, 0xbf801074u, 2, 0, "lhu");
  store_bytes(0x1f801074u, 2, 0x00000012u, "sh");
  uint32_t mask1 = load_bytes(&c, 0xbf801074u, 2, 0, "lhu");
  store_bytes(0xbf801074u, 2, 0x00008001u, "sh");
  uint32_t mask2 = load_bytes(&c, 0x1f801074u, 2, 0, "lhu");
  uint32_t mask_signed = load_bytes(&c, 0x1f801074u, 2, 1, "lh");
  printf("io mask first=0x%08x kseg=0x%08x stored=0x%08x again=0x%08x signed=0x%08x reads=%d stores=%d gpu_data=%d gpu_ctrl=%d\n",
         mask0, mask_kseg, mask1, mask2, mask_signed, imask_reads, imask_stores,
         gpu_data_count(), gpu_ctrl_stores);
  if (mask0 != 0u || mask_kseg != 0u || mask1 != 0x00000012u || mask2 != 0x00008001u ||
      mask_signed != 0xffff8001u || imask_reads != 5 || imask_stores != 2 ||
      gpu_data_count() != 1 || gpu_ctrl_stores != 1) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t word = load_bytes(&c, 0x1f801074u, 4, 0, "lw");
    printf("io mask word continued value=0x%08x\n", word);
    return 1;
  }
  printf("io mask word kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lw") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f801074u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t byte = load_bytes(&c, 0x1f801074u, 1, 0, "lbu");
    printf("io mask byte continued value=0x%08x\n", byte);
    return 1;
  }
  printf("io mask byte kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lbu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f801074u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f801074u, 4, 0xffffffffu, "sw");
    printf("io mask word store continued\n");
    return 1;
  }
  uint32_t still = load_bytes(&c, 0x1f801074u, 2, 0, "lhu");
  printf("io mask word store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still);
  if (strcmp(stop_kind, "sw") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f801074u || still != 0x00008001u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f801074u, 1, 0xffu, "sb");
    printf("io mask byte store continued\n");
    return 1;
  }
  still = load_bytes(&c, 0x1f801074u, 2, 0, "lhu");
  printf("io mask byte store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still);
  if (strcmp(stop_kind, "sb") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f801074u || still != 0x00008001u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t other = load_bytes(&c, 0x1f801070u, 2, 0, "lhu");
    printf("io mask other continued value=0x%08x\n", other);
    return 1;
  }
  printf("io mask other kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lhu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f801070u) return 1;
  uint32_t dicr0 = load_bytes(&c, 0x1f8010f0u, 4, 0, "lw");
  uint32_t dicr_kseg = load_bytes(&c, 0xbf8010f0u, 4, 0, "lw");
  store_bytes(0x1f8010f0u, 4, 0x08000000u, "sw");
  uint32_t dicr1 = load_bytes(&c, 0xbf8010f0u, 4, 0, "lw");
  store_bytes(0xbf8010f0u, 4, 0xffffffffu, "sw");
  uint32_t dicr2 = load_bytes(&c, 0x1f8010f0u, 4, 0, "lw");
  printf("io dicr first=0x%08x kseg=0x%08x stored=0x%08x again=0x%08x gpu_data=%d gpu_ctrl=%d\n",
         dicr0, dicr_kseg, dicr1, dicr2, gpu_data_count(), gpu_ctrl_stores);
  if (dicr0 != 0u || dicr_kseg != 0u || dicr1 != 0x08000000u || dicr2 != 0xffffffffu ||
      gpu_data_count() != 1 || gpu_ctrl_stores != 1) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t half = load_bytes(&c, 0x1f8010f0u, 2, 0, "lhu");
    printf("io dicr half continued value=0x%08x\n", half);
    return 1;
  }
  printf("io dicr half kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lhu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010f0u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t byte = load_bytes(&c, 0x1f8010f0u, 1, 0, "lbu");
    printf("io dicr byte continued value=0x%08x\n", byte);
    return 1;
  }
  printf("io dicr byte kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lbu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010f0u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010f0u, 2, 0xffffu, "sh");
    printf("io dicr half store continued\n");
    return 1;
  }
  uint32_t still_dicr = load_bytes(&c, 0x1f8010f0u, 4, 0, "lw");
  printf("io dicr half store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_dicr);
  if (strcmp(stop_kind, "sh") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010f0u || still_dicr != 0xffffffffu) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010f0u, 1, 0xffu, "sb");
    printf("io dicr byte store continued\n");
    return 1;
  }
  still_dicr = load_bytes(&c, 0xbf8010f0u, 4, 0, "lw");
  printf("io dicr byte store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_dicr);
  if (strcmp(stop_kind, "sb") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010f0u || still_dicr != 0xffffffffu) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t other = load_bytes(&c, 0x1f8010f4u, 4, 0, "lw");
    printf("io dicr other continued value=0x%08x\n", other);
    return 1;
  }
  printf("io dicr other kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lw") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010f4u) return 1;
  uint32_t otc_madr0 = load_bytes(&c, 0x1f8010e0u, 4, 0, "lw");
  uint32_t otc_bcr0 = load_bytes(&c, 0x1f8010e4u, 4, 0, "lw");
  uint32_t otc_chcr0 = load_bytes(&c, 0x1f8010e8u, 4, 0, "lw");
  uint32_t otc_kseg = load_bytes(&c, 0xbf8010e8u, 4, 0, "lw");
  store_bytes(0x1f8010e8u, 4, 0u, "sw");
  uint32_t otc_zero = load_bytes(&c, 0xbf8010e8u, 4, 0, "lw");
  store_bytes(0x1f8010e0u, 4, 0x800c8518u, "sw");
  store_bytes(0xbf8010e4u, 4, 0x00000010u, "sw");
  uint32_t otc_madr1 = load_bytes(&c, 0xbf8010e0u, 4, 0, "lw");
  uint32_t otc_bcr1 = load_bytes(&c, 0x1f8010e4u, 4, 0, "lw");
  constexpr uint32_t otc_last = 0x800c8518u;
  constexpr uint32_t otc_first = otc_last - 15u * 4u;
  store_bytes(otc_first - 4u, 4, 0x12345678u, "sw");
  store_bytes(otc_last + 4u, 4, 0x87654321u, "sw");
  int gpu_otc = gpu_data_count();
  int stores_otc = store_count;
  uint8_t list_byte = ram[0x000e160c];
  store_bytes(0xbf8010e8u, 4, 0x11000002u, "sw");
  uint32_t otc_after = load_bytes(&c, 0x1f8010e8u, 4, 0, "lw");
  uint32_t otc_after_kseg = load_bytes(&c, 0xbf8010e8u, 4, 0, "lw");
  for (uint32_t addr = otc_last; addr > otc_first; addr -= 4u) {
    if (load_bytes(&c, addr, 4, 0, "lw") != ((addr - 4u) & 0xffffffu)) return 1;
  }
  if (load_bytes(&c, otc_first, 4, 0, "lw") != am3d::platform::ordering_table_end ||
      load_bytes(&c, otc_first - 4u, 4, 0, "lw") != 0x12345678u ||
      load_bytes(&c, otc_last + 4u, 4, 0, "lw") != 0x87654321u ||
      gpu_data_count() != gpu_otc || store_count != stores_otc + 1 ||
      ram[0x000e160c] != list_byte) return 1;
  printf("io otc first_madr=0x%08x first_bcr=0x%08x first_chcr=0x%08x kseg=0x%08x zero=0x%08x madr=0x%08x bcr=0x%08x start=0x%08x chcr=0x%08x mirror=0x%08x cleared=%d ram=%d gpu_data=%d\n",
         otc_madr0, otc_bcr0, otc_chcr0, otc_kseg, otc_zero, otc_madr1, otc_bcr1,
         dma6_start, otc_after, otc_after_kseg, dma6_cleared, dma6_ram_writes, gpu_data_count());
  if (otc_madr0 != 0u || otc_bcr0 != 0u || otc_chcr0 != 0u || otc_kseg != 0u || otc_zero != 0u) return 1;
  if (otc_madr1 != 0x800c8518u || otc_bcr1 != 0x00000010u) return 1;
  if (dma6_start != 0x11000002u || otc_after != 0x10000002u || otc_after_kseg != 0x10000002u) return 1;
  if (dma6_cleared != 1 || dma6_ram_writes != 16 || gpu_data_count() != 1 || gpu_ctrl_stores != 1) return 1;
  if (dma2_chcr != 0x01000401u || dicr_word != 0xffffffffu) return 1;
  store_bytes(0x1f8010e8u, 4, 0u, "sw");
  uint32_t otc_cleared_zero = load_bytes(&c, 0x1f8010e8u, 4, 0, "lw");
  printf("io otc zero=0x%08x start=0x%08x cleared=%d ram_writes=%d\n",
         otc_cleared_zero, dma6_start, dma6_cleared, dma6_ram_writes);
  if (otc_cleared_zero != 0u || dma6_start != 0x11000002u || dma6_cleared != 1 ||
      dma6_ram_writes != 16) return 1;
  store_bytes(0x1f8010e8u, 4, 0x10000002u, "sw");
  uint32_t otc_idle = load_bytes(&c, 0xbf8010e8u, 4, 0, "lw");
  if (otc_idle != 0x10000002u || dma6_start != 0x11000002u || dma6_cleared != 1) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t byte = load_bytes(&c, 0x1f8010e8u, 1, 0, "lbu");
    printf("io otc chcr byte continued value=0x%08x\n", byte);
    return 1;
  }
  printf("io otc chcr byte kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lbu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e8u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t half = load_bytes(&c, 0x1f8010e8u, 2, 0, "lhu");
    printf("io otc chcr half continued value=0x%08x\n", half);
    return 1;
  }
  printf("io otc chcr half kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lhu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e8u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010e8u, 1, 0xffu, "sb");
    printf("io otc chcr byte store continued\n");
    return 1;
  }
  uint32_t still_otc = load_bytes(&c, 0x1f8010e8u, 4, 0, "lw");
  printf("io otc chcr byte store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_otc);
  if (strcmp(stop_kind, "sb") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e8u || still_otc != 0x10000002u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010e8u, 2, 0xffffu, "sh");
    printf("io otc chcr half store continued\n");
    return 1;
  }
  still_otc = load_bytes(&c, 0xbf8010e8u, 4, 0, "lw");
  printf("io otc chcr half store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_otc);
  if (strcmp(stop_kind, "sh") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e8u || still_otc != 0x10000002u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t byte = load_bytes(&c, 0x1f8010e0u, 1, 0, "lbu");
    printf("io otc madr byte continued value=0x%08x\n", byte);
    return 1;
  }
  printf("io otc madr byte kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lbu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e0u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010e0u, 2, 0xffffu, "sh");
    printf("io otc madr half store continued\n");
    return 1;
  }
  uint32_t still_madr6 = load_bytes(&c, 0x1f8010e0u, 4, 0, "lw");
  printf("io otc madr half store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_madr6);
  if (strcmp(stop_kind, "sh") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e0u || still_madr6 != 0x800c8518u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t half = load_bytes(&c, 0x1f8010e4u, 2, 0, "lhu");
    printf("io otc bcr half continued value=0x%08x\n", half);
    return 1;
  }
  printf("io otc bcr half kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lhu") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e4u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    store_bytes(0x1f8010e4u, 1, 0xffu, "sb");
    printf("io otc bcr byte store continued\n");
    return 1;
  }
  uint32_t still_bcr6 = load_bytes(&c, 0xbf8010e4u, 4, 0, "lw");
  printf("io otc bcr byte store kind=%s why=%s target=0x%08x still=0x%08x\n",
         stop_kind, stop_why, stop_target, still_bcr6);
  if (strcmp(stop_kind, "sb") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010e4u || still_bcr6 != 0x00000010u) return 1;
  arm_io(&c);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    uint32_t other = load_bytes(&c, 0x1f8010ecu, 4, 0, "lw");
    printf("io otc other continued value=0x%08x\n", other);
    return 1;
  }
  printf("io otc other kind=%s why=%s target=0x%08x\n", stop_kind, stop_why, stop_target);
  if (strcmp(stop_kind, "lw") != 0 || strcmp(stop_why, "unimplemented") != 0 ||
      stop_target != 0x1f8010ecu) return 1;
  if (dma6_chcr != 0x10000002u || dma6_ram_writes != 16 || gpu_data_count() != 1) return 1;
  reset_timer();
  arm_io(&c);
  note_enter(0x80087a80u);
  note_enter(0x80088afcu);
  note_enter(0x8008549cu);
  uint32_t r0 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t r1 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  am3d_step(&c, 0x800854e0u);
  note_return(0x8008549cu);
  uint32_t r2 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  uint32_t r3 = load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  note_return(0x80088afcu);
  printf("io vsync reset pair=%u,%u next=%u,%u reads=%d returns=%d\n",
         r0, r1, r2, r3, timer1_reads, vsync_loop_returns);
  if (r0 != 0u || r1 != 0u || r2 != 1u || r3 != 1u || timer1_reads != 2 ||
      vsync_loop_returns != 1) return 1;
  for (int i = 0; i < 6; i++) load_bytes(&c, 0x1f801110u, 4, 0, "lw");
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    load_bytes(&c, 0x1f801110u, 4, 0, "lw");
    printf("io vsync cap continued\n");
    return 1;
  }
  printf("io vsync cap kind=%s why=%s target=0x%08x reads=%d\n",
         stop_kind, stop_why, stop_target, timer1_reads);
  if (strcmp(stop_kind, "lw") != 0 || strcmp(stop_why, "timer-cap") != 0 ||
      stop_target != 0x1f801110u || timer1_reads != 8) return 1;
  reset_timer();
  arm_io(&c);
  note_enter(0x800889c0u);
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    for (int i = 0; i < 4; i++) {
      note_enter(0x80088b30u);
      note_enter(0x8008549cu);
      load_bytes(&c, 0x1f801110u, 4, 0, "lw");
      load_bytes(&c, 0x1f801110u, 4, 0, "lw");
      am3d_step(&c, 0x800854e0u);
      note_return(0x8008549cu);
      note_return(0x80088b30u);
    }
    printf("io vsync loop continued\n");
    return 1;
  }
  printf("io vsync loop kind=%s why=%s target=0x%08x returns=%d\n",
         stop_kind, stop_why, stop_target, vsync_loop_returns);
  if (strcmp(stop_kind, "return") != 0 || strcmp(stop_why, "vsync-loop") != 0 ||
      stop_target != 0x80088b30u || vsync_loop_returns != 4) return 1;
  printf("io probe pass\n");
  return 0;
}
"""


def div_probe_main() -> str:
    """Host check: a zero divisor writes HI and LO, and break still stops."""
    return r"""
int main(void) {
  CPU c;
  memset(&c, 0, sizeof c);
  failures = 0;
  have_jump = 0;
  strict_missing = 1;
  active_cpu = &c;
  stop_kind = "none";
  stop_why = "none";
  c.pc = 0x8001f6a8u;
  am3d_div(&c, 0u, 0u);
  printf("div zero hi=0x%08x lo=0x%08x fail=%d\n", c.hi, c.lo, failures);
  if (c.hi != 0u || c.lo != 0xffffffffu || failures != 0) return 1;
  am3d_div(&c, 0x80000000u, 0u);
  printf("div neg hi=0x%08x lo=0x%08x fail=%d\n", c.hi, c.lo, failures);
  if (c.hi != 0x80000000u || c.lo != 1u || failures != 0) return 1;
  am3d_divu(&c, 0x0000002au, 0u);
  printf("divu zero hi=0x%08x lo=0x%08x fail=%d\n", c.hi, c.lo, failures);
  if (c.hi != 0x0000002au || c.lo != 0xffffffffu || failures != 0) return 1;
  am3d_div(&c, 0x80000000u, 0xffffffffu);
  printf("div min hi=0x%08x lo=0x%08x fail=%d\n", c.hi, c.lo, failures);
  if (c.hi != 0u || c.lo != 0x80000000u || failures != 0) return 1;
  have_jump = 1;
  c.hi = 0;
  c.lo = 0;
  c.pc = 0x8001f6a8u;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {
    am3d_div(&c, 0u, 0u);
    if (c.hi != 0u || c.lo != 0xffffffffu || failures != 0) {
      printf("div before break hi=0x%08x lo=0x%08x fail=%d\n", c.hi, c.lo, failures);
      return 1;
    }
    c.pc = 0x8001f6b4u;
    am3d_break(&c, 0x1c00u);
    printf("div break continued\n");
    return 1;
  }
  printf("div break kind=%s why=%s target=0x%08x pc=0x%08x\n",
         stop_kind, stop_why, stop_target, stop_caller);
  if (strcmp(stop_kind, "break") != 0 || strcmp(stop_why, "fail") != 0 ||
      stop_target != 0x1c00u || stop_caller != 0x8001f6b4u) return 1;
  c.r[2] = 0xffeaa404u;
  c.r[16] = 0x80106004u;
  c.r[17] = 0x11111111u;
  c.pc = 0x80072060u;
  failures = 0;
  stop_kind = "none";
  stop_why = "none";
  stop_caller = 0;
  stop_target = 0;
  have_jump = 1;
  active_cpu = &c;
  stopped = setjmp(stop_jump);
  if (stopped == 0) {
    am3d_add(&c, 17, c.r[2], c.r[16]);
    printf("add overflow continued s1=0x%08x\n", c.r[17]);
    return 1;
  }
  printf("add overflow s1=0x%08x kind=%s why=%s target=0x%08x pc=0x%08x\n",
         c.r[17], stop_kind, stop_why, stop_target, stop_caller);
  if (c.r[17] != 0x11111111u) return 1;
  if (c.r[17] == 0x7ffb0408u || c.r[17] == 0x80080000u) return 1;
  if (strcmp(stop_kind, "add") != 0 || strcmp(stop_why, "fail") != 0 ||
      stop_target != 0x80072060u || stop_caller != 0x80072060u) return 1;
  have_jump = 0;
  failures = 0;
  c.r[17] = 0;
  am3d_add(&c, 17, 1u, 2u);
  printf("add small s1=0x%08x fail=%d\n", c.r[17], failures);
  if (c.r[17] != 3u || failures != 0) return 1;
  printf("div probe pass\n");
  return 0;
}
"""


def run_div_probe(out: Path | None = None) -> tuple[int, str, str]:
    directory = prepare_dir("div", out)
    binary = compile_driver(
        directory,
        "div",
        render_runtime([], [], ""),
        div_probe_main(),
        [],
        [],
    )
    if binary is None:
        return 1, "", "compile failed"
    ran = run_bin(binary, [])
    return ran.returncode, ran.stdout, ran.stderr


def run_io_probe(out: Path | None = None) -> tuple[int, str, str]:
    directory = prepare_dir("io", out)
    binary = compile_driver(
        directory,
        "io",
        render_runtime([], [], ""),
        io_probe_main(),
        [],
        [],
    )
    if binary is None:
        return 1, "", "compile failed"
    ran = run_bin(binary, [])
    return ran.returncode, ran.stdout, ran.stderr


def parse_measure(stdout: str) -> dict[str, str]:
    for line in reversed(stdout.splitlines()):
        if line.startswith("measure "):
            return dict(part.split("=", 1) for part in line.split()[1:] if "=" in part)
    return {}


def write_fn(directory: Path, addr: int, body: str) -> Path:
    path = directory / f"F_{addr:08x}.cpp"
    write_if_changed(path, '#include "cpu.h"\nextern "C" {\n' + body + "\n}\n")
    return path


def compile_driver(
    directory: Path,
    name: str,
    bindings: str,
    main_src: str,
    fn_sources: list[Path],
    host_cpps: list[Path],
) -> Path | None:
    include = directory
    obj_dir = directory / "obj"
    driver_source = directory / f"{name}.cpp"
    write_if_changed(driver_source, bindings + "\n" + main_src)
    objects: list[Path] = []
    driver_object = obj_dir / f"{name}.o"
    if cc_obj(driver_source, driver_object, include) != 0:
        return None
    objects.append(driver_object)
    for src in fn_sources:
        obj = obj_dir / (src.stem + ".o")
        if cc_obj(src, obj, include) != 0:
            return None
        objects.append(obj)
    seen = set()
    for cpp in host_support_cpps(host_cpps):
        if cpp in seen:
            continue
        seen.add(cpp)
        obj = obj_dir / (cpp.stem + ".o")
        if cc_obj(cpp, obj, include) != 0:
            return None
        objects.append(obj)
    binary = directory / name
    if link_bin(objects, binary) != 0:
        return None
    return binary


def count_cop(image, start: int, end: int) -> int:
    count = 0
    for addr in range(start, end, 4):
        op = (image.word(addr) >> 26) & 0x3F
        if op in (0x11, 0x12, 0x31, 0x32, 0x39, 0x3A):
            count += 1
    return count


def matrix_main() -> str:
    """FUN_8007acb0 then, for the second greensarge call, FUN_8007af74.

    The first call's angles are the immediates at 0x80021844 and 0x80021848
    and the halfword at 0x8009f364. The second call's angles are the
    halfwords at 0x8009f318, 0x8009f31c, and 0x8009f320. Each path starts
    from the FUN_8007abf8 halfwords.
    """
    return """
static void write_known(uint32_t a0) {
  store_bytes(a0 + 0x00u, 4, 0x00001000u, "known");
  store_bytes(a0 + 0x04u, 4, 0x00000000u, "known");
  store_bytes(a0 + 0x08u, 4, 0x00000a00u, "known");
  store_bytes(a0 + 0x0cu, 4, 0x00000000u, "known");
  store_bytes(a0 + 0x10u, 4, 0x00001000u, "known");
}

static int call_fn(void (*fn)(CPU *), uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
  CPU c;
  memset(&c, 0, sizeof c);
  memset(cop2, 0, sizeof cop2);
  memset(cop2c, 0, sizeof cop2c);
  failures = 0;
  steps = 0;
  c.r[4] = a0;
  c.r[5] = a1;
  c.r[6] = a2;
  c.r[7] = a3;
  c.r[29] = 0x801fff00u;
  c.r[31] = 0x80000000u;
  have_jump = 1;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) fn(&c);
  return (stopped || failures) ? 1 : 0;
}

int main(int argc, char **argv) {
  if (argc != 4) return 2;
  uint32_t load = (uint32_t)strtoul(argv[2], 0, 0);
  uint32_t size = (uint32_t)strtoul(argv[3], 0, 0);
  memset(ram, 0, sizeof ram);
  scratch_on = 0;
  record_on = 0;
  if (map_exe(argv[1], load, size) != 0) return 1;
  uint32_t a0 = 0x80100000u;
  write_known(a0);
  if (call_fn(F_8007acb0, a0, 0x5000u, 0u, 0u) != 0) return 1;
  uint32_t first[5];
  uint32_t second[5];
  for (int i = 0; i < 5; i++) first[i] = read32(a0 + (uint32_t)i * 4u);
  write_known(a0);
  if (call_fn(F_8007acb0, a0, 0u, 0u, 0u) != 0) return 1;
  if (call_fn(F_8007af74, a0, 0xaaau, 0xaaau, 0xaaau) != 0) return 1;
  for (int i = 0; i < 5; i++) second[i] = read32(a0 + (uint32_t)i * 4u);
  printf("matrix first=0x%08x,0x%08x,0x%08x,0x%08x,0x%08x second=0x%08x,0x%08x,0x%08x,0x%08x,0x%08x\\n",
         first[0], first[1], first[2], first[3], first[4],
         second[0], second[1], second[2], second[3], second[4]);
  return 0;
}
"""


def run_matrix(translator, image, starts, exe: Path, load: int, size: int, out: Path) -> int:
    out = prepare_dir("matrix", out)
    refs = translator.referenced_insns(image)
    bodies = {}
    for addr in MATRIX_FUNCS:
        end = function_end(translator, image, starts, addr)
        if end is None:
            print(f"step matrix fail missing 0x{addr:08x}", file=sys.stderr)
            return 1
        bodies[addr] = translator.translate_function(
            image, addr, end, set(starts), refs, [], [], [],
        )
        write_fn(out, addr, bodies[addr])
    binary = compile_driver(
        out,
        "matrix",
        render_runtime([], list(MATRIX_FUNCS), ""),
        matrix_main(),
        [out / f"F_{addr:08x}.cpp" for addr in MATRIX_FUNCS],
        [],
    )
    if binary is None:
        print("step matrix fail", file=sys.stderr)
        return 1
    ran = run_bin(binary, [str(exe), f"0x{load:08x}", f"0x{size:08x}"])
    sys.stdout.write(ran.stdout)
    if ran.stderr:
        sys.stderr.write(ran.stderr)
    if ran.returncode != 0 or "matrix first=" not in ran.stdout:
        print("step matrix fail", file=sys.stderr)
        return 1
    print("step matrix pass")
    return 0


def header_words(path: Path) -> list[int]:
    data = path.read_bytes()
    return [struct.unpack_from("<I", data, off)[0] for off in range(0x10, 0x40, 4)]


def seed_targets(path: Path, translator, image, starts, catalog: dict[int, HostFn], done: set[int]) -> list[int]:
    if not path.is_file():
        return []
    found = []
    for line in path.read_text(encoding="utf-8").splitlines():
        parts = line.split()
        if len(parts) != 3 or parts[2] not in ("jal", "jalr"):
            continue
        addr = int(parts[1], 16)
        if addr in done or addr in found or use_host_override(translator, image, catalog, addr):
            continue
        if function_end(translator, image, starts, addr) is None:
            continue
        found.append(addr)
    return found


def load_from_a0_offset_zero(word: int) -> bool:
    """True when the word is a load of 0(a0)."""
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    imm = word & 0xFFFF
    if imm & 0x8000:
        imm -= 0x10000
    return op in LOAD_FROM_A0_OPS and rs == 4 and imm == 0


def words_from_capture_note(text: str) -> list[int]:
    found = {}
    for off_text, word_text in CAPTURE_ROW_RE.findall(text):
        found[int(off_text, 16)] = int(word_text, 16)
    words = []
    for index in range(64):
        off = index * 4
        if off not in found:
            raise ValueError(f"capture note missing +0x{off:02x}")
        words.append(found[off])
    return words


def words_from_capture_jsonl(text: str) -> list[int] | None:
    for line in text.splitlines():
        if not line.strip():
            continue
        obj = json.loads(line)
        if obj.get("event") != "hit" or "actor_words" not in obj:
            continue
        if int(str(obj.get("lw_actor", "0")), 16) != SUBMIT_SLOT:
            continue
        raw = obj["actor_words"]
        return [int(str(raw[f"w{index}"]), 16) for index in range(64)]
    return None


def capture_window() -> list[int]:
    """Sixty-four words at 0x8013a48c.

    The note is the source. A jsonl capture has to match it. This window
    is not original initialization.
    """
    note = words_from_capture_note(CAPTURE_NOTE.read_text(encoding="utf-8"))
    if not CAPTURE_JSONL.is_file():
        return note
    logged = words_from_capture_jsonl(CAPTURE_JSONL.read_text(encoding="utf-8"))
    if logged is None or logged != note:
        raise ValueError("submit capture jsonl does not match the note")
    return logged


def _backtick_words(line: str) -> list[int]:
    return [int(token, 16) for token in re.findall(r"`(0x[0-9a-fA-F]+)`", line)]


def global_capture(text: str | None = None) -> tuple[int, list[int], list[int]]:
    """Live word at 0x800a8468, sixteen words there, and eight words at a0.

    The note is the source. This fixture is not original initialization.
    Cop controls named in the same paragraph are not planted.
    """
    if text is None:
        text = GLOBAL_NOTE.read_text(encoding="utf-8")
    global_line = None
    a0_line = None
    for line in text.splitlines():
        if "live word at `0x800a8468`" in line:
            global_line = line
        if "first eight words at `a0`" in line:
            a0_line = line
    if global_line is None or a0_line is None:
        raise ValueError("submit global note is missing the captured words")
    global_words = _backtick_words(global_line)
    if len(global_words) != 18 or global_words[0] != SUBMIT_GLOBAL:
        raise ValueError("submit global note global window does not match")
    live = global_words[1]
    obj = global_words[2:]
    a0_words = _backtick_words(a0_line)
    if len(a0_words) < 9 or a0_words[0] != SUBMIT_A0:
        raise ValueError("submit global note a0 window does not match")
    a0 = a0_words[1:9]
    if a0[0] != SUBMIT_SLOT:
        raise ValueError("submit global note a0 pointer does not match the slot")
    if live < 0x80000000 or live >= 0x80200000:
        raise ValueError(f"submit global pointer 0x{live:08x} is outside RAM")
    return live, obj, a0


def global_ptr_window(text: str | None = None) -> list[int]:
    """Eighty words at 0x80137e2c from the wider retail capture.

    The jsonl is the source. The note still supplies the pointer and the
    first sixteen words. This window is not original initialization.
    The word at offset 0xc0 is planted. It is not a separate object.
    """
    if text is None:
        if not GLOBAL_JSONL.is_file():
            raise ValueError("submit global 80-word capture is missing")
        text = GLOBAL_JSONL.read_text(encoding="utf-8")
    found = None
    for line in text.splitlines():
        if not line.strip():
            continue
        obj = json.loads(line)
        if obj.get("event") != "hit" or "global_ptr_words" not in obj:
            continue
        raw = obj["global_ptr_words"]
        a0_raw = obj.get("a0_words") or {}
        try:
            words = [int(str(raw[f"w{index}"]), 16) for index in range(GLOBAL_PTR_COUNT)]
            a0_words = [int(str(a0_raw[f"w{index}"]), 16) for index in range(8)]
        except (KeyError, TypeError, ValueError) as exc:
            raise ValueError("submit global 80-word window is incomplete") from exc
        live = int(str(obj.get("global_800a8468", "0")), 16)
        a0 = int(str(obj.get("a0", "0")), 16)
        found = (live, a0, words, a0_words)
        break
    if found is None:
        raise ValueError("submit global 80-word capture has no hit")
    live, a0, words, a0_words = found
    note_live, note_obj, note_a0 = global_capture()
    if live != note_live or a0 != SUBMIT_A0 or a0_words != note_a0:
        raise ValueError("submit global 80-word capture does not match the note")
    if words[:16] != note_obj:
        raise ValueError("submit global 80-word window does not extend the note")
    if words[0xC0 // 4] != 0:
        raise ValueError("submit global word at offset 0xc0 is not zero")
    return words


def actor_window(text: str | None = None) -> list[int]:
    """128 words at 0x80139f54 from the retail actor capture.

    The jsonl is the source. The earlier windows stay as they were.
    This window is not original initialization. The word at offset
    0x1b8 is inside the window. It is not a separate object.
    """
    if text is None:
        if not ACTOR_JSONL.is_file():
            raise ValueError("submit actor capture is missing")
        text = ACTOR_JSONL.read_text(encoding="utf-8")
    found = None
    for line in text.splitlines():
        if not line.strip():
            continue
        obj = json.loads(line)
        if obj.get("event") != "hit" or "extra_words" not in obj:
            continue
        raw = obj["extra_words"]
        raw_global = obj.get("global_ptr_words") or {}
        raw_a0 = obj.get("a0_words") or {}
        try:
            words = [int(str(raw[f"w{index}"]), 16) for index in range(ACTOR_COUNT)]
            got_global = [int(str(raw_global[f"w{index}"]), 16) for index in range(GLOBAL_PTR_COUNT)]
            a0_words = [int(str(raw_a0[f"w{index}"]), 16) for index in range(8)]
        except (KeyError, TypeError, ValueError) as exc:
            raise ValueError("submit actor window is incomplete") from exc
        base = int(str(obj.get("extra_addr", "0")), 16)
        a0 = int(str(obj.get("a0", "0")), 16)
        live = int(str(obj.get("global_800a8468", "0")), 16)
        found = (base, a0, live, words, got_global, a0_words)
        break
    if found is None:
        raise ValueError("submit actor capture has no hit")
    base, a0, live, words, got_global, a0_words = found
    if base != ACTOR_BASE or a0 != SUBMIT_A0:
        raise ValueError("submit actor capture address does not match")
    if words[ACTOR_HELD_OFF // 4] != 0:
        raise ValueError("submit actor word at offset 0x1b8 is not zero")
    note_live, _note_obj, note_a0 = global_capture()
    if live != note_live or a0_words != note_a0 or a0_words[0] != SUBMIT_SLOT:
        raise ValueError("submit actor capture does not match the earlier fixture")
    if got_global != global_ptr_window():
        raise ValueError("submit actor capture global window does not match")
    return words


def exe_initial_sp(path: Path) -> int:
    return struct.unpack_from("<I", path.read_bytes(), 0x30)[0]


def parse_submit(stdout: str) -> dict[str, str]:
    for line in reversed(stdout.splitlines()):
        if line.startswith("submit "):
            return dict(part.split("=", 1) for part in line.split() if "=" in part)
    return {}


def parse_image(stdout: str) -> dict[str, str]:
    for line in reversed(stdout.splitlines()):
        if line.startswith("image "):
            return dict(part.split("=", 1) for part in line.split() if "=" in part)
    return {}


def guard_uncaptured(body: str) -> str:
    """Route uncaptured HI, LO, and fp through checks.

    A multiply or an explicit move defines HI and LO. A read before that
    stops. fp stops until this run writes it. The captured file has neither.
    """
    body = re.sub(r"c->hi = ([^;]+);", r"am3d_set_hi(c, \1);", body)
    body = re.sub(r"c->lo = ([^;]+);", r"am3d_set_lo(c, \1);", body)
    body = body.replace("(c->hi)", "am3d_get_hi(c)")
    body = body.replace("(c->lo)", "am3d_get_lo(c)")
    body = re.sub(r"c->r\[30\] = ([^;]+);", r"am3d_set_fp(c, \1);", body)
    body = re.sub(r"c->r\[30\](?!\s*=(?!=))", "am3d_get_fp(c)", body)
    return body


def gpr_from_capture(regs: dict) -> tuple[list[int], list[int]]:
    """Load one GPR value from the first present alias. Do not invent it."""
    gpr: list[int] = []
    known: list[int] = []
    for names in GPR_FIELD_ALIASES:
        found = [name for name in names if name in regs]
        if not found:
            gpr.append(0)
            known.append(0)
            continue
        values = {int(str(regs[name]), 16) & 0xFFFFFFFF for name in found}
        if len(values) != 1:
            raise ValueError(f"full regs disagree on {names[0]}")
        gpr.append(values.pop())
        known.append(1)
    return gpr, known


def scratch_capture() -> bytes | None:
    """Retail scratchpad when the one dump succeeded. Unknown when it did not."""
    how = FULL_DIR / "scratch-how.txt"
    path = FULL_DIR / "scratch.bin"
    if how.is_file() and how.read_text(encoding="utf-8").startswith("fail"):
        return None
    if not path.is_file():
        return None
    blob = path.read_bytes()
    if len(blob) != 0x400:
        raise ValueError(f"scratch image is {len(blob)} bytes")
    return blob


def full_state() -> dict:
    """Captured main RAM and registers at FUN_800216e0. Not initialization."""
    if not FULL_RAM.is_file():
        raise ValueError("full ram image is missing")
    blob = FULL_RAM.read_bytes()
    if len(blob) != FULL_BYTES:
        raise ValueError(f"full ram image is {len(blob)} bytes")
    live = struct.unpack_from("<I", blob, 0xA8468)[0]
    if live != 0x80137E2C:
        raise ValueError(f"full ram word at 0x800a8468 is 0x{live:08x}")
    if not FULL_REGS.is_file():
        raise ValueError("full regs are missing")
    regs = json.loads(FULL_REGS.read_text(encoding="utf-8"))
    if "hi" in regs or "lo" in regs:
        raise ValueError("full regs include hi or lo")
    gpr, known = gpr_from_capture(regs)
    for index, names in enumerate(GPR_FIELD_ALIASES):
        if index != 30 and not known[index]:
            raise ValueError(f"full regs missing {names[0]}")
    if gpr[4] != SUBMIT_A0 or gpr[29] != RETAIL_SP:
        raise ValueError("full regs a0 or sp does not match the note")
    if gpr[29] == OLD_DRIVER_SP:
        raise ValueError("full regs sp is the driver stack")
    pc = int(str(regs["pc"]), 16)
    if pc != SUBMIT:
        raise ValueError("full regs pc does not match")
    cop2 = [int(str(regs[f"cp2d{index}"]), 16) & 0xFFFFFFFF for index in range(32)]
    cop2c = [int(str(regs[f"cp2c{index}"]), 16) & 0xFFFFFFFF for index in range(32)]
    return {
        "pc": pc,
        "gpr": gpr,
        "known": known,
        "cop2": cop2,
        "cop2c": cop2c,
        "live": live,
        "scratch": scratch_capture(),
    }


def _word_rows(words: list[int], width: int) -> str:
    rows = []
    for index in range(0, len(words), width):
        rows.append("  " + ", ".join(f"0x{word:08x}u" for word in words[index:index + width]))
    return ",\n".join(rows)


def submit_main(
    words: list[int],
    sp: int,
    live: int,
    obj: list[int],
    a0_words: list[int],
    actor: list[int] | None = None,
) -> str:
    """One call of FUN_800216e0 on the captured windows and the executable image."""
    text = r"""
int main(int argc, char **argv) {
  if (argc != 4) return 2;
  uint32_t load = (uint32_t)strtoul(argv[2], 0, 0);
  uint32_t size = (uint32_t)strtoul(argv[3], 0, 0);
  static const uint32_t window[64] = {
@@WORDS@@
  };
  static const uint32_t a0_words[8] = {
@@A0_WORDS@@
  };
  static const uint32_t obj_words[@@COUNT@@] = {
@@OBJ_WORDS@@
  };
@@ACTOR_DECL@@
  memset(ram, 0, sizeof ram);
  memset(covered, 0, sizeof covered);
  memset(cop2, 0, sizeof cop2);
  memset(cop2c, 0, sizeof cop2c);
  cover_on = 1;
  scratch_on = 0;
  if (map_exe(argv[1], load, size) != 0) return 1;
  /* Retail capture placed at the traced addresses. Not original initialization. */
  for (int i = 0; i < 64; i++) store_bytes(@@SLOT@@u + (uint32_t)i * 4u, 4, window[i], "capture");
  mark_covered(@@SLOT@@u, 256u);
  for (int i = 0; i < 8; i++) store_bytes(@@A0@@u + (uint32_t)i * 4u, 4, a0_words[i], "capture-a0");
  mark_covered(@@A0@@u, 32u);
  store_bytes(@@GLOBAL@@u, 4, @@LIVE@@u, "capture-global");
  mark_covered(@@GLOBAL@@u, 4u);
  for (int i = 0; i < @@COUNT@@; i++) store_bytes(@@OBJ@@u + (uint32_t)i * 4u, 4, obj_words[i], "capture-obj");
  mark_covered(@@OBJ@@u, @@BYTES@@u);
@@ACTOR_PLANT@@
  int planted = 1;
  entered_count = 0;
  unresolved_count = 0;
  override_hits = 0;
  failures = 0;
  steps = 0;
  record_on = 1;
  stop_kind = "none";
  stop_why = "none";
  stop_caller = 0;
  stop_target = 0;
  CPU c;
  memset(&c, 0, sizeof c);
  c.r[4] = @@A0@@u;
  c.r[29] = @@SP@@u;
  c.r[31] = 0x80000000u;
  note_enter(0x@@FN@@u);
  have_jump = 1;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {
    F_@@FN@@(&c);
    snap_cpu(&c);
  }
  printf("submit entered=%d returned=%d target=0x%08x kind=%s pc=0x%08x planted=%d\n",
         entered_count, stopped == 0 ? 1 : 0, stop_target, stop_kind, stop_caller, planted);
  print_measure("submit");
  if (stopped == 0) return failures == 0 ? 0 : 1;
  if (unresolved_count == 1 && failures == 1) return 0;
  return 1;
}
"""
    count = len(obj)
    if actor:
        actor_decl = (
            f"  static const uint32_t actor_words[{len(actor)}] = {{\n"
            f"{_word_rows(actor, 4)}\n"
            "  };"
        )
        actor_plant = (
            "  /* Actor window. The word at +0x1b8 stays inside it. */\n"
            f"  for (int i = 0; i < {len(actor)}; i++) "
            f"store_bytes(0x{ACTOR_BASE:08x}u + (uint32_t)i * 4u, 4, actor_words[i], \"capture-actor\");\n"
            f"  mark_covered(0x{ACTOR_BASE:08x}u, {len(actor) * 4}u);"
        )
    else:
        actor_decl = ""
        actor_plant = ""
    return (
        text.replace("@@WORDS@@", _word_rows(words, 4))
        .replace("@@A0_WORDS@@", _word_rows(a0_words, 4))
        .replace("@@OBJ_WORDS@@", _word_rows(obj, 4))
        .replace("@@ACTOR_DECL@@", actor_decl)
        .replace("@@ACTOR_PLANT@@", actor_plant)
        .replace("@@COUNT@@", str(count))
        .replace("@@BYTES@@", str(count * 4))
        .replace("@@SP@@", f"0x{sp:08x}")
        .replace("@@A0@@", f"0x{SUBMIT_A0:08x}")
        .replace("@@SLOT@@", f"0x{SUBMIT_SLOT:08x}")
        .replace("@@GLOBAL@@", f"0x{SUBMIT_GLOBAL:08x}")
        .replace("@@LIVE@@", f"0x{live:08x}")
        .replace("@@OBJ@@", f"0x{live:08x}")
        .replace("@@FN@@", f"{SUBMIT:08x}")
    )


def run_submit(translator, image, starts, exe: Path, load: int, size: int, out: Path, unresolved: Path) -> int:
    """Run FUN_800216e0 once. Stop at the first uncovered load or cop word."""
    try:
        words = capture_window()
        live, _note_obj, a0_words = global_capture()
        obj = global_ptr_window()
        actor = actor_window()
    except ValueError as exc:
        print(f"step submit fail {exc}", file=sys.stderr)
        return 1
    sp = exe_initial_sp(exe)
    if sp < 0x80000000 or sp >= 0x80200000:
        print(f"step submit fail sp=0x{sp:08x}", file=sys.stderr)
        return 1
    out = prepare_dir("submit", out)
    refs = translator.referenced_insns(image)
    catalog = host_catalog()
    bodies: dict[int, str] = {}
    ends: dict[int, int] = {}

    def ensure(addr: int) -> bool:
        if addr in bodies:
            return True
        end = function_end(translator, image, starts, addr)
        if end is None:
            return False
        try:
            bodies[addr] = translator.translate_function(
                image, addr, end, set(starts), refs, [], [], [],
            )
        except Exception as exc:
            print(f"error: translate 0x{addr:08x}: {exc}", file=sys.stderr)
            return False
        ends[addr] = end
        return True

    translated = [SUBMIT]
    final: dict[str, str] = {}
    final_run = None
    rows: list[HostFn] = []
    for _ in range(8):
        for addr in translated:
            if not ensure(addr):
                print(f"step submit fail missing 0x{addr:08x}", file=sys.stderr)
                return 1
            write_fn(out, addr, bodies[addr])
        rows = override_rows(translator, image, [(addr, ends[addr]) for addr in translated])
        binary = compile_driver(
            out,
            "submit",
            render_runtime(rows, translated, str(unresolved.resolve())),
            submit_main(words, sp, live, obj, a0_words, actor),
            [out / f"F_{addr:08x}.cpp" for addr in translated],
            [row.cpp for row in rows],
        )
        if binary is None:
            print("step submit fail", file=sys.stderr)
            return 1
        final_run = run_bin(binary, [str(exe), f"0x{load:08x}", f"0x{size:08x}"])
        sys.stdout.write(final_run.stdout)
        if final_run.stderr:
            sys.stderr.write(final_run.stderr)
        final = parse_submit(final_run.stdout)
        if final_run.returncode != 0 or not final:
            print("step submit fail", file=sys.stderr)
            return 1
        if final.get("returned") == "1":
            break
        kind = final.get("kind", "")
        if kind not in ("jal", "jalr"):
            break
        target = int(final.get("target", "0"), 16)
        if use_host_override(translator, image, catalog, target) or target in translated:
            break
        if function_end(translator, image, starts, target) is None:
            break
        translated.append(target)
        print(f"seed 0x{target:08x}")
    else:
        print("step submit fail seed-limit", file=sys.stderr)
        return 1
    if final.get("planted") != "1" or final_run is None:
        print("step submit fail plant", file=sys.stderr)
        return 1
    returned = final.get("returned", "0")
    kind = final.get("kind", "none") if returned != "1" else "none"
    target = final.get("target", "0x00000000")
    pc = final.get("pc", "0x00000000")
    uncovered = "none" if returned == "1" else target
    if returned != "1":
        line = f"{pc} {target} {kind}"
        have = unresolved.read_text(encoding="utf-8").splitlines() if unresolved.is_file() else []
        if line not in have:
            with unresolved.open("a", encoding="utf-8") as handle:
                handle.write(line + "\n")
    measure = parse_measure(final_run.stdout)
    print(
        "step submit pass "
        f"entered={final.get('entered', '0')} returned={returned} "
        f"uncovered={uncovered} kind={kind} pc={pc} planted=1 "
        f"table={len(rows)} addrs={measure.get('entered_addrs', '')} "
        f"fixture=capture init=0 obj={len(obj)} actor={len(actor)}"
    )
    return 0


def enclosing_lead(translator, addr: int) -> tuple[int, int] | None:
    """Tightest lead-table body that contains addr. None when the table does not."""
    best = None
    for start, size in translator.read_lead_sizes(translator.TSV):
        if size <= 0 or addr < start or addr >= start + size:
            continue
        if best is None or size < best[1]:
            best = (start, size)
    if best is None:
        return None
    return best[0], best[0] + best[1]


def enclosing_range(translator, image, starts: list[int], addr: int) -> tuple[int, int] | None:
    """Function body that contains addr. The lead table wins over a discovered split."""
    lead = enclosing_lead(translator, addr)
    if lead is not None:
        return lead
    prior = [item for item in starts if item <= addr]
    if not prior or not image.in_text(addr):
        return None
    start = prior[-1]
    end = function_end(translator, image, starts, start)
    if end is None or addr >= end:
        return None
    return start, end


def inject_resume(body: str, addrs: Sequence[int]) -> str:
    """Enter the translated body at addr. The prologue stays in the function."""
    if not addrs:
        return body
    lines = body.splitlines()
    for addr in addrs:
        step = f"am3d_step(c, 0x{addr:08x}u);"
        label = f"L_{addr:08x}:"
        if any(line.strip() == label for line in lines):
            continue
        slot = next((index for index, line in enumerate(lines) if step in line), None)
        if slot is None:
            raise ValueError(f"resume 0x{addr:08x} is not in the translated body")
        lines.insert(slot, label)
    checks = [
        f"  if (c->resume == 0x{addr:08x}u) {{ c->resume = 0; goto L_{addr:08x}; }}"
        for addr in addrs
    ]
    slot = next(index for index, line in enumerate(lines) if "uint32_t taken;" in line)
    lines[slot + 1:slot + 1] = checks
    text = "\n".join(lines)
    if body.endswith("\n"):
        text += "\n"
    return text


def resume_switch(resume: dict[int, int]) -> str:
    """Call the owning function with resume set, so the prologue is skipped."""
    cases = []
    for addr, owner in sorted(resume.items()):
        cases.append(
            f"  case 0x{addr:08x}u: note_enter(0x{addr:08x}u); "
            f"c->resume = 0x{addr:08x}u; F_{owner:08x}(c); "
            f"c->resume = 0; note_return(0x{addr:08x}u); return 1;"
        )
    body = "\n".join(cases)
    return f"""static int resume_call(CPU *c, uint32_t addr) {{
  switch (addr) {{
{body}
  default:
    (void)c;
    return 0;
  }}
}}
"""


def submit_full_main(state: dict, resume: dict[int, int] | None = None) -> str:
    """One call of FUN_800216e0 on the captured RAM image. No planted windows.

    After that call returns, execution continues at ra on the same CPU.
    """
    if resume is None:
        resume = {SUBMIT_RETURN: SUBMIT_CALLER}
    text = r"""
@@RESUME@@
int main(int argc, char **argv) {
  resume_hook = resume_call;
  if (argc != 3) return 2;
  static const uint32_t gpr_value[32] = {
@@GPR@@
  };
  static const uint8_t gpr_known[32] = {
@@KNOWN@@
  };
  static const uint32_t cop_data[32] = {
@@COP2@@
  };
  static const uint32_t cop_ctrl[32] = {
@@COP2C@@
  };
  strict_missing = 1;
  scratch_on = 1;
  scratch_captured = 0;
  cover_on = 1;
  hi_defined = 0;
  lo_defined = 0;
  fp_defined = 0;
  store_count = 0;
  store_addr = 0;
  store_value = 0;
  last_store_addr = 0;
  unaligned_lwl_seen = 0;
  unaligned_lwl_addr = 0;
  unaligned_lwl_value = 0;
  unaligned_lwr_seen = 0;
  unaligned_lwr_addr = 0;
  unaligned_lwr_value = 0;
  unaligned_swl_count = 0;
  unaligned_swl_addr = 0;
  unaligned_swr_count = 0;
  unaligned_swr_addr = 0;
  slot_watch = 1;
  slot_watch_done = 0;
  slot_had_actor = 0;
  slot_lines = 0;
  slot_clobber_pc = 0;
  slot_clobber_value = 0;
  slot_clobber_width = 0;
  gpu_data_words.clear();
  gpu_ctrl_stores = 0;
  timer1_count = 0;
  timer1_pair = 0;
  timer1_reads = 0;
  timer1_matched = 0;
  call_depth = 0;
  vsync_armed = 0;
  vsync_parent = 0;
  vsync_grand = 0;
  vsync_grand_index = -1;
  vsync_loop_returns = 0;
  dma2_chcr = 0;
  dma2_chcr_busy_reads = 0;
  dma2_madr = 0;
  dma2_bcr = 0;
  dma2_header = 0;
  imask_half = 0;
  imask_reads = 0;
  imask_stores = 0;
  imask_read_value = 0;
  imask_write_value = 0;
  dicr_word = 0;
  dma6_madr = 0;
  dma6_bcr = 0;
  dma6_chcr = 0;
  dma6_start = 0;
  dma6_cleared = 0;
  dma6_ram_writes = 0;
  reload_seen = 0;
  reload_word = 0;
  vsync_ticked = 0;
  same_hits = 0;
  vsync_cb_word = 0;
  returned_calls = 0;
  memset(scratch_kind, 0, sizeof scratch_kind);
  /* Every byte of the 2MB mirror is captured state. Scratch stays unknown unless a dump is present. HI and LO are not set to 0. */
@@SCRATCH@@
  if (map_image(argv[1]) != 0) return 1;
  vsync_cb_word = guest_word(VSYNC_CB_SLOT);
  uint32_t live = 0;
  if (!quiet_word(0x800a8468u, &live) || live != 0x@@LIVE@@u) return 1;
  for (int i = 0; i < 32; i++) {
    cop2[i] = cop_data[i];
    cop2c[i] = cop_ctrl[i];
  }
  entered_count = 0;
  unresolved_count = 0;
  override_hits = 0;
  failures = 0;
  steps = 0;
  boundary_lines = 0;
  boundary_fp = fopen(argv[2], "w");
  if (!boundary_fp) {
    perror(argv[2]);
    return 1;
  }
  record_on = 1;
  stop_kind = "none";
  stop_why = "none";
  stop_caller = 0;
  stop_target = 0;
  CPU c;
  memset(&c, 0, sizeof c);
  /* r30 stays unread when the capture has no fp. */
  for (int i = 1; i < 32; i++) if (gpr_known[i]) c.r[i] = gpr_value[i];
  fp_defined = gpr_known[30];
  if (c.r[4] != 0x80139078u || c.r[29] != 0x80010b4cu) return 4;
  int planted = 0;
  active_cpu = &c;
  note_enter(0x@@FN@@u);
  have_jump = 1;
  active_cpu = &c;
  entry_returned = 0;
  after_epilogue = 0;
  reached_24984 = 0;
  int stopped = setjmp(stop_jump);
  if (stopped == 0) {
    F_@@FN@@(&c);
    entry_returned = 1;
    /* Same CPU and the same RAM. The next address is the live ra. */
    int hops = 0;
    while (hops < 64) {
      uint32_t next = c.r[31];
      if (next == 0u) break;
      if (!resume_call(&c, next)) {
        snap_cpu(&c);
        record_unresolved(c.pc, next, "resume", "no-body");
        failures++;
        longjmp(stop_jump, 1);
      }
      hops++;
      if (hops == 1) after_epilogue = c.r[31];
      if (c.r[31] == next) {
        snap_cpu(&c);
        record_unresolved(c.pc, next, "resume", "same-ra");
        failures++;
        longjmp(stop_jump, 1);
      }
    }
    if (hops == 64) {
      snap_cpu(&c);
      record_unresolved(c.pc, c.r[31], "resume", "hop-limit");
      failures++;
      longjmp(stop_jump, 1);
    }
    snap_cpu(&c);
  }
  uint32_t sp_out = stopped ? snap_sp : c.r[29];
  fprintf(stderr, "slot summary lines=%d had=%d clobber_pc=0x%08x clobber_value=0x%08x clobber_width=%u word=0x%08x reload_seen=%d reload=0x%08x\n",
          slot_lines, slot_had_actor, slot_clobber_pc, slot_clobber_value, slot_clobber_width, slot_word(),
          reload_seen, reload_word);
  fprintf(stderr, "partial lwl_addr=0x%08x lwl=0x%08x lwr_addr=0x%08x lwr=0x%08x swl=%d swl_addr=0x%08x swr=%d swr_addr=0x%08x\n",
          unaligned_lwl_addr, unaligned_lwl_value, unaligned_lwr_addr, unaligned_lwr_value,
          unaligned_swl_count, unaligned_swl_addr, unaligned_swr_count, unaligned_swr_addr);
  printf("image entered=%d returned=%d target=0x%08x kind=%s why=%s pc=0x%08x planted=%d entry=0x80010b4c sp=0x%08x bytes=%u stores=%d store=0x%08x value=0x%08x last=0x%08x scratch=%d back=%d init=0 c16=0x%08x c17=0x%08x c18=0x%08x c19=0x%08x c20=0x%08x gpu_data=%d gpu_ctrl=%d timer_reads=%d timer=0x%08x chcr=0x%08x madr=0x%08x bcr=0x%08x header=0x%08x dicr=0x%08x otc_madr=0x%08x otc_bcr=0x%08x otc_chcr=0x%08x otc_start=0x%08x otc_cleared=%d otc_ram=%d busy_reads=%d mask_read=0x%08x mask_write=0x%08x mask=0x%08x mask_reads=%d mask_stores=%d reload_seen=%d reload=0x%08x after=0x%08x reached=%d cb_slot=0x%08x cb=0x%08x\n",
         entered_count, entry_returned, stop_target, stop_kind, stop_why,
         stopped ? stop_caller : snap_pc, planted, sp_out, (unsigned)AM3D_RAM,
         store_count, store_addr, store_value, last_store_addr, scratch_captured, returned_calls,
         cop2c[16], cop2c[17], cop2c[18], cop2c[19], cop2c[20],
         gpu_data_count(), gpu_ctrl_stores, timer1_reads, timer1_count, dma2_chcr,
         dma2_madr, dma2_bcr, dma2_header, dicr_word,
         dma6_madr, dma6_bcr, dma6_chcr, dma6_start, dma6_cleared, dma6_ram_writes,
         dma2_chcr_busy_reads,
         imask_read_value, imask_write_value, imask_half, imask_reads, imask_stores,
         reload_seen, reload_word,
         after_epilogue, reached_24984, VSYNC_CB_SLOT, vsync_cb_word);
  print_measure("image");
  if (stopped == 0) return failures == 0 ? 0 : 1;
  if (unresolved_count == 1 && failures == 1) return 0;
  return 1;
}
"""
    scratch = state.get("scratch")
    if scratch:
        rows = []
        blob = scratch
        for index in range(0, len(blob), 16):
            chunk = blob[index:index + 16]
            rows.append("  " + ", ".join(f"0x{byte:02x}" for byte in chunk))
        planted = (
            "  static const uint8_t scratch_capture[0x400] = {\n"
            + ",\n".join(rows)
            + "\n  };\n"
            "  memcpy(scratch, scratch_capture, sizeof scratch_capture);\n"
            "  memset(scratch_kind, 1, sizeof scratch_kind);\n"
            "  scratch_captured = 1;"
        )
    else:
        planted = "  /* Scratchpad bytes were not captured. Loads of them stop. */"
    return (
        text.replace("@@GPR@@", _word_rows(state["gpr"], 4))
        .replace("@@KNOWN@@", ", ".join(str(bit) for bit in state["known"]))
        .replace("@@COP2@@", _word_rows(state["cop2"], 4))
        .replace("@@COP2C@@", _word_rows(state["cop2c"], 4))
        .replace("@@LIVE@@", f"{state['live']:08x}")
        .replace("@@FN@@", f"{SUBMIT:08x}")
        .replace("@@SCRATCH@@", planted)
        .replace("@@RESUME@@", resume_switch(resume))
    )


def run_submit_full(
    translator, image, starts, out: Path, unresolved: Path,
    boundary_watch: Sequence[int] = (),
) -> int:
    """Run FUN_800216e0 once on the retail RAM image."""
    boundaries = out / "boundaries.txt"
    out = prepare_dir("image", out)
    try:
        state = full_state()
    except ValueError as exc:
        print(f"step image fail {exc}", file=sys.stderr)
        return 1
    if state["gpr"][29] != RETAIL_SP:
        print("step image fail sp", file=sys.stderr)
        return 1
    refs = translator.referenced_insns(image)
    catalog = host_catalog()
    bodies: dict[tuple[int, tuple[int, ...]], str] = {}
    ends: dict[int, int] = {}

    def body_for(addr: int, points: tuple[int, ...]) -> str | None:
        key = (addr, points)
        if key in bodies:
            return bodies[key]
        end = ends.get(addr) or function_end(translator, image, starts, addr)
        if end is None:
            return None
        try:
            delay_entries = [
                pc for pc in points if pc > addr and translator.is_control(image.word(pc - 4))
            ]
            body = translator.translate_function(
                image, addr, end, set(starts), refs.union(delay_entries), [], [], [],
            )
            bodies[key] = inject_resume(guard_uncaptured(body), points)
        except Exception as exc:
            print(f"error: translate 0x{addr:08x}: {exc}", file=sys.stderr)
            return None
        ends[addr] = end
        return bodies[key]

    resume = {SUBMIT_RETURN: SUBMIT_CALLER}
    translated = [SUBMIT, SUBMIT_CALLER, COUNTER_SAMPLE]
    slot = struct.unpack_from("<I", FULL_RAM.read_bytes(), VSYNC_CB_SLOT - 0x80000000)[0]
    if slot == VSYNC_CB:
        translated.append(VSYNC_CB)
    print(f"vsync cb slot=0x{VSYNC_CB_SLOT:08x} cb=0x{slot:08x}")
    final: dict[str, str] = {}
    final_run = None
    rows: list[HostFn] = []
    for _ in range(400):
        for addr in translated:
            points = tuple(sorted(pc for pc, owner in resume.items() if owner == addr))
            body = body_for(addr, points)
            if body is None:
                print(f"step image fail missing 0x{addr:08x}", file=sys.stderr)
                return 1
            write_fn(out, addr, body)
        rows = override_rows(translator, image, [(addr, ends[addr]) for addr in translated])
        binary = compile_driver(
            out,
            "image",
            render_runtime(rows, translated, str(unresolved.resolve()), boundary_watch),
            submit_full_main(state, resume),
            [out / f"F_{addr:08x}.cpp" for addr in translated],
            [row.cpp for row in rows],
        )
        if binary is None:
            print("step image fail", file=sys.stderr)
            return 1
        final_run = run_bin(binary, [str(FULL_RAM), str(boundaries)])
        sys.stdout.write(final_run.stdout)
        if final_run.stderr:
            sys.stderr.write(final_run.stderr)
        final = parse_image(final_run.stdout)
        if final_run.returncode != 0 or not final:
            print("step image fail", file=sys.stderr)
            return 1
        kind = final.get("kind", "") or ""
        target = int(final.get("target", "0"), 16)
        if kind in ("j", "jal", "jalr", "resume"):
            found = enclosing_range(translator, image, starts, target)
            if (
                found is not None
                and found[0] < target < found[1]
                and target not in resume
            ):
                owner = found[0]
                resume[target] = owner
                if owner not in translated:
                    if function_end(translator, image, starts, owner) is None:
                        break
                    translated.append(owner)
                print(f"resume 0x{target:08x} owner 0x{owner:08x}")
                continue
        if kind == "resume" and final.get("why") == "no-body":
            if target in resume:
                break
            found = enclosing_range(translator, image, starts, target)
            if found is None:
                break
            owner, _end = found
            if owner not in translated and function_end(translator, image, starts, owner) is None:
                break
            resume[target] = owner
            if owner not in translated:
                translated.append(owner)
            print(f"resume 0x{target:08x} owner 0x{owner:08x}")
            continue
        if kind in ("jal", "jalr"):
            if use_host_override(translator, image, catalog, target) or target in translated:
                break
            if function_end(translator, image, starts, target) is None:
                break
            translated.append(target)
            print(f"seed 0x{target:08x}")
            continue
        break
    else:
        print("step image fail seed-limit", file=sys.stderr)
        return 1
    if final.get("planted") != "0" or final.get("entry") != f"0x{RETAIL_SP:08x}" or final_run is None:
        print("step image fail entry", file=sys.stderr)
        return 1
    if final.get("bytes") != str(FULL_BYTES) or final.get("init") != "0":
        print("step image fail image", file=sys.stderr)
        return 1
    returned = final.get("returned", "0")
    kind = final.get("kind", "none") or "none"
    why = final.get("why", "none") or "none"
    target = final.get("target", "0x00000000")
    pc = final.get("pc", "0x00000000")
    bug = "1" if why == "translator-bug" or int(target, 16) == OLD_STACK_BYTE else "0"
    if returned != "1" or kind != "none":
        line = f"{pc} {target} {kind}"
        have = unresolved.read_text(encoding="utf-8").splitlines() if unresolved.is_file() else []
        if line not in have:
            with unresolved.open("a", encoding="utf-8") as handle:
                handle.write(line + "\n")
    measure = parse_measure(final_run.stdout)
    print(
        "step image pass "
        f"entered={final.get('entered', '0')} returned={returned} "
        f"stop={kind} why={why} target={target} pc={pc} "
        f"planted=0 init=0 bytes={FULL_BYTES} entry=0x{RETAIL_SP:08x} "
        f"sp={final.get('sp', '0x0')} stores={final.get('stores', '0')} "
        f"store={final.get('store', '0x0')} last={final.get('last', '0x0')} "
        f"scratch={final.get('scratch', '0')} back={final.get('back', '0')} bug={bug} "
        f"gpu_data={final.get('gpu_data', '0')} gpu_ctrl={final.get('gpu_ctrl', '0')} "
        f"timer_reads={final.get('timer_reads', '0')} timer={final.get('timer', '0x0')} "
        f"chcr={final.get('chcr', '0x0')} "
        f"madr={final.get('madr', '0x0')} "
        f"bcr={final.get('bcr', '0x0')} "
        f"header={final.get('header', '0x0')} "
        f"dicr={final.get('dicr', '0x0')} "
        f"otc_madr={final.get('otc_madr', '0x0')} "
        f"otc_bcr={final.get('otc_bcr', '0x0')} "
        f"otc_chcr={final.get('otc_chcr', '0x0')} "
        f"otc_start={final.get('otc_start', '0x0')} "
        f"otc_cleared={final.get('otc_cleared', '0')} "
        f"otc_ram={final.get('otc_ram', '0')} "
        f"busy_reads={final.get('busy_reads', '0')} "
        f"mask_read={final.get('mask_read', '0x0')} "
        f"mask_write={final.get('mask_write', '0x0')} "
        f"mask={final.get('mask', '0x0')} "
        f"mask_reads={final.get('mask_reads', '0')} "
        f"mask_stores={final.get('mask_stores', '0')} "
        f"reload_seen={final.get('reload_seen', '0')} reload={final.get('reload', '0x0')} "
        f"after={final.get('after', '0x0')} reached={final.get('reached', '0')} "
        f"cb_slot={final.get('cb_slot', '0x0')} cb={final.get('cb', '0x0')} "
        f"addrs={measure.get('entered_addrs', '')} fixture=ram"
    )
    return 0


def read_boundary_watch(path: Path) -> list[int]:
    addresses = set()
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        token = line.partition("#")[0].strip()
        if not token:
            continue
        if not re.fullmatch(r"(?:0[xX])?[0-9a-fA-F]{1,8}", token):
            raise ValueError(f"{path}:{number}: expected a hexadecimal address")
        address = int(token, 16)
        if address % 4:
            raise ValueError(f"{path}:{number}: address must be word-aligned")
        addresses.add(address)
    if not addresses:
        raise ValueError(f"{path}: no boundary addresses")
    return sorted(addresses)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Compile and run the recompilation pilot.")
    parser.add_argument("--exe", type=Path, default=DEFAULT_EXE)
    parser.add_argument("--synthetic", action="store_true")
    parser.add_argument("--output-dir", type=Path, default=OUT)
    parser.add_argument("--boundary-watch", type=Path, help="Log only these image replay entries")
    args = parser.parse_args(argv)
    if args.synthetic and args.boundary_watch:
        parser.error("--boundary-watch requires an image replay")
    try:
        boundary_watch = read_boundary_watch(args.boundary_watch) if args.boundary_watch else []
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    out = args.output_dir.resolve()
    if args.synthetic:
        out = out / "synthetic"
    if ROOT / "build" not in out.resolve().parents and out.resolve() != (ROOT / "build"):
        print("error: output dir must be under build/", file=sys.stderr)
        return 1

    translator = load_translator()
    exe = args.exe
    temp_dir = None
    if args.synthetic:
        temp_dir = tempfile.TemporaryDirectory(prefix="am3d-recomp-")
        exe = Path(temp_dir.name) / "synthetic.exe"
        make_synthetic(exe)

    def finish(code: int) -> int:
        if temp_dir is not None:
            temp_dir.cleanup()
        return code

    if not exe.is_file():
        print(f"error: file not found: {exe}", file=sys.stderr)
        return finish(1)
    digest = sha256(exe)
    if args.synthetic:
        print("step1 discovery pass hash=skipped synthetic=1")
    elif digest != USA_SHA256:
        print(f"step1 discovery fail hash={digest}", file=sys.stderr)
        return finish(1)
    else:
        print("step1 discovery pass hash=ok")

    try:
        compiler = host_compiler()
    except FileNotFoundError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return finish(1)

    try:
        pc, load, size, text = translator.read_exe(exe)
    except translator.ToolError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return finish(1)
    image = translator.Image(pc, load, text)
    leads = translator.read_lead_sizes(translator.TSV)
    starts = translator.discover(image, [start for start, _size in leads], translator.tsv_bodies(image, leads))
    leaf = 0x80010000 if args.synthetic else LEAF
    leaf_end = leaf + (16 if args.synthetic else (lead_size(translator, leaf) or 16))
    print(
        f"step1 starts={len(starts)} pc=0x{pc:08x} load=0x{load:08x} "
        f"text=0x{size:08x} leaf_start={'yes' if leaf in starts else 'no'}"
    )
    if leaf not in starts or leaf_end - leaf != 16:
        print("step1 discovery fail leaf-range", file=sys.stderr)
        return finish(1)
    if not args.synthetic:
        index = starts.index(leaf)
        if index + 1 >= len(starts) or starts[index + 1] != leaf_end:
            print("step1 discovery fail leaf-neighbor", file=sys.stderr)
            return finish(1)

    body = translator.translate_function(
        image, leaf, leaf_end, set(starts), translator.referenced_insns(image), [], [], [],
    )
    if "am3d_sw(c, (c->r[4] + 32), c->r[7]);" not in body or "return;" not in body.split("am3d_sw(c, (c->r[4] + 32)")[-1]:
        print("step2 translate fail delay-store", file=sys.stderr)
        return finish(1)
    leaf_out = prepare_dir("leaf", out)
    leaf_name = f"F_{leaf:08x}"
    leaf_runtime = render_runtime([], [], "")
    leaf_cpp = leaf_out / "leaf.cpp"
    write_if_changed(
        leaf_cpp,
        leaf_runtime + '\n#include "call_80030dac.hpp"\n#include "recomp_gte_probe.hpp"\n'
        + 'extern "C" {\n' + body + "\n}\n" + leaf_main(leaf_name),
    )
    leaf_bin = leaf_out / "leaf_driver"
    leaf_obj = leaf_out / "obj" / "leaf.o"
    native = EXE_INC / "call_80030dac.cpp"
    if cc_obj(leaf_cpp, leaf_obj, leaf_out) != 0 or cc_obj(native, leaf_out / "obj" / "call_80030dac.o", leaf_out) != 0:
        print("step3 execute fail")
        return finish(1)
    if link_bin([leaf_obj, leaf_out / "obj" / "call_80030dac.o"], leaf_bin) != 0:
        print("step3 execute fail")
        return finish(1)
    ran = run_bin(leaf_bin, [])
    sys.stdout.write(ran.stdout)
    if ran.stderr:
        sys.stderr.write(ran.stderr)
    if ran.returncode != 0 or "leaf compare pass" not in ran.stdout or "gte pass" not in ran.stdout:
        print("step3 execute fail" if ran.returncode != 0 else "step4 compare fail")
        return finish(1)
    host = f"{platform.system()} {platform.machine()}"
    print(f"step2 translate pass address=0x{leaf:08x} size=16")
    print(f"step3 execute pass host={host} compiler={compiler.name}")
    print("step4 compare pass stores=a1,a2,a3")
    print("step5 native pass call_80030dac match=yes swap=direct-compare")
    print("step gte pass nclip=opcode-0x06 moves=mfc2,mtc2,cfc2,ctc2,lwc2,swc2 rtps=opcode-0x01 rtpt=opcode-0x30 mvmva=opcode-0x12 ncs=opcode-0x1e gpf=opcode-0x3d gpl=opcode-0x3e op=opcode-0x0c sqr=opcode-0x28")

    if args.synthetic:
        print("step6 caller skip synthetic=1")
        print(f"host {host}")
        return finish(0)

    caller_end = function_end(translator, image, starts, CALLER)
    if caller_end is None or CALLER not in starts:
        print("step6 caller fail missing-lead", file=sys.stderr)
        return finish(1)
    refs = translator.referenced_insns(image)
    unnamed: list[tuple[int, str]] = []
    bodies: dict[int, str] = {}
    ends: dict[int, int] = {CALLER: caller_end}
    bodies[CALLER] = translator.translate_function(
        image, CALLER, caller_end, set(starts), refs, [], [], unnamed,
    )
    static = unnamed[0] if unnamed else None
    first_jal = None
    for addr in range(CALLER, caller_end, 4):
        word = image.word(addr)
        if translator.op_of(word) == 0x03:
            first_jal = (addr, translator.jump_target(addr, word))
            break
    if first_jal is None or static is None:
        print("step6 caller fail missing-site", file=sys.stderr)
        return finish(1)

    unresolved = out / "unresolved.txt"
    unresolved.write_text("", encoding="utf-8")
    catalog = host_catalog()

    def ensure(addr: int) -> bool:
        if addr in bodies:
            return True
        end = function_end(translator, image, starts, addr)
        if end is None:
            return False
        try:
            bodies[addr] = translator.translate_function(
                image, addr, end, set(starts), refs, [], [], [],
            )
        except Exception as exc:
            print(f"error: translate 0x{addr:08x}: {exc}", file=sys.stderr)
            return False
        ends[addr] = end
        return True

    caller_out = prepare_dir("caller", out)

    def build_phase(phase: str, addrs: list[int], use_table: bool) -> tuple[Path | None, list[HostFn]]:
        spans = [(addr, ends[addr]) for addr in addrs]
        rows = override_rows(translator, image, spans) if use_table else []
        if use_table and not {RSIN, RCOS} <= {row.addr for row in rows}:
            print("error: caller scalar targets missing from override table", file=sys.stderr)
            return None, rows
        for addr in addrs:
            write_fn(caller_out, addr, bodies[addr])
        runtime = render_runtime(rows, addrs, str(unresolved.resolve()))
        binary = compile_driver(
            caller_out,
            f"caller_{phase}",
            runtime,
            caller_main(phase, compare=use_table),
            [caller_out / f"F_{addr:08x}.cpp" for addr in addrs],
            [row.cpp for row in rows],
        )
        return binary, rows

    if not ensure(CALLER):
        return finish(1)
    before_bin, _ = build_phase("before", [CALLER], False)
    if before_bin is None:
        print("step6 caller fail")
        return finish(1)
    before_run = run_bin(before_bin, [str(exe), f"0x{load:08x}", f"0x{size:08x}"])
    sys.stdout.write(before_run.stdout)
    if before_run.stderr:
        sys.stderr.write(before_run.stderr)
    before = parse_measure(before_run.stdout)
    if before_run.returncode != 0 or before.get("entered") != "1" or before.get("unresolved") != "1":
        print("step6 caller fail")
        return finish(1)

    translated = [CALLER, RSIN, SIN1]
    for addr in translated:
        if not ensure(addr):
            print("step6 caller fail")
            return finish(1)
    final = before
    final_run = before_run
    for _ in range(12):
        for addr in seed_targets(unresolved, translator, image, starts, catalog, set(translated)):
            if ensure(addr):
                translated.append(addr)
                print(f"seed 0x{addr:08x}")
        after_bin, rows = build_phase("after", translated, True)
        if after_bin is None:
            print("step6 caller fail")
            return finish(1)
        final_run = run_bin(after_bin, [str(exe), f"0x{load:08x}", f"0x{size:08x}"])
        sys.stdout.write(final_run.stdout)
        if final_run.stderr:
            sys.stderr.write(final_run.stderr)
        final = parse_measure(final_run.stdout)
        if final_run.returncode != 0 or not final:
            print("step6 caller fail")
            return finish(1)
        kind = final.get("kind", "")
        target = int(final.get("target", "0"), 16)
        if kind in ("jal", "jalr") and target in set(translated):
            print("step6 caller fail linked-target-still-stopped")
            return finish(1)
        if kind == "cop":
            break
        if kind in ("jal", "jalr") and not use_host_override(translator, image, catalog, target):
            if function_end(translator, image, starts, target) is not None:
                continue
        break
    else:
        print("step6 caller fail seed-limit", file=sys.stderr)
        return finish(1)

    if final.get("phase") != "after" or final.get("unresolved") not in ("0", "1"):
        print("step6 caller fail")
        return finish(1)
    if final.get("unresolved") == "0" and final.get("kind") != "none":
        print("step6 caller fail")
        return finish(1)
    if final.get("unresolved") == "1" and final.get("kind") not in ("jal", "jalr", "cop"):
        print("step6 caller fail")
        return finish(1)
    if int(final.get("entered", "0")) <= int(before["entered"]):
        print("step6 caller fail entered-not-improved")
        return finish(1)
    if "rsin compare pass" not in final_run.stdout:
        print("step6 caller fail rsin-compare")
        return finish(1)
    name = sdk_name(first_jal[1]) or "unnamed"
    rel = unresolved.relative_to(ROOT)
    print(
        "step6 caller pass "
        f"entered_before={before['entered']} unresolved_before={before['unresolved']} "
        f"entered_after={final['entered']} unresolved_after={final['unresolved']} "
        f"stop_caller={final.get('caller', '0x0')} stop_target={final.get('target', '0x0')} "
        f"stop_kind={final.get('kind', 'none')} "
        f"first_call=0x{first_jal[0]:08x} target=0x{first_jal[1]:08x} name={name} "
        f"static_unnamed=0x{static[0]:08x} kind={static[1]} "
        f"unresolved_file={rel.as_posix()} overrides={final.get('overrides', '0')}"
    )
    print(
        f"caller_cop={count_cop(image, CALLER, caller_end)} "
        f"leaf_cop={count_cop(image, leaf, leaf_end)}"
    )
    words = header_words(exe)
    print(
        "exe_header "
        + " ".join(f"0x{off:02x}=0x{word:08x}" for off, word in zip(range(0x10, 0x40, 4), words))
    )
    print(f"host {host}")
    print("linux-windows not-run")
    screen_addrs = [SCREEN, SCREEN_LOAD, SCREEN_SCALE]
    screen_out = prepare_dir("screen", out)
    for addr in screen_addrs:
        if not ensure(addr):
            print("step screen fail", file=sys.stderr)
            return finish(1)
        write_fn(screen_out, addr, bodies[addr])
    screen_bin = compile_driver(
        screen_out,
        "screen",
        render_runtime([], screen_addrs, str(unresolved.resolve())),
        screen_main(),
        [screen_out / f"F_{addr:08x}.cpp" for addr in screen_addrs],
        [],
    )
    if screen_bin is None:
        print("step screen fail")
        return finish(1)
    screen_run = run_bin(screen_bin, [str(exe), f"0x{load:08x}", f"0x{size:08x}"])
    sys.stdout.write(screen_run.stdout)
    if screen_run.stderr:
        sys.stderr.write(screen_run.stderr)
    if screen_run.returncode != 0:
        print("step screen fail")
        return finish(1)
    if screen_run.stdout.count("screen model=") < 2:
        print("step screen fail")
        return finish(1)
    report_screen_words(screen_run.stdout)
    print("step screen pass")
    if run_matrix(translator, image, starts, exe, load, size, out) != 0:
        return finish(1)
    if run_submit(translator, image, starts, exe, load, size, out, unresolved) != 0:
        return finish(1)
    if run_submit_full(translator, image, starts, out, unresolved, boundary_watch) != 0:
        return finish(1)
    return finish(0)


if __name__ == "__main__":
    sys.exit(main())
