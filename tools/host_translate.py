# SPDX-License-Identifier: GPL-3.0-or-later
"""Translate a PS-X EXE into host C under build/.

Does not import another project's translator. Reads the local EXE, writes
an inventory, one C function per start, and a translator report. Output
stays under build/, which .gitignore already excludes.

Function starts are the header PC, every tools/sdk_names.txt address inside
the text image, every in-text jal target, and every jalr whose register
value is a constant inside the text image. A start owns code from itself
up to the next start. Delay slots are emitted before the control transfer.
Branch conditions and indirect targets are taken from the registers before
the delay slot. jalr and jr through a register other than a plain jr ra go
through the start table. A target of 0xa0, 0xb0, or 0xc0 goes to a BIOS stub.

    python3 tools/host_translate.py build/disc/SLUS_004.91
"""

from __future__ import annotations

import argparse
import sys
from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NAMES = ROOT / "tools" / "sdk_names.txt"
OUT_DIR = ROOT / "build" / "host-c"
INVENTORY = ROOT / "build" / "f3-inventory.txt"
UNNAMED = ROOT / "build" / "f3-unnamed-sites.txt"
REPORT = ROOT / "build" / "f3-translate-report.txt"
BIOS = {0xA0: "A", 0xB0: "B", 0xC0: "C"}
TEXT_OFF = 0x800


class ToolError(Exception):
    pass


def read_exe(path: Path) -> tuple[int, int, int, bytes]:
    if not path.is_file():
        raise ToolError(f"file not found: {path}")
    data = path.read_bytes()
    if len(data) < 8 or data[:8] != b"PS-X EXE":
        raise ToolError("not a PS-X EXE (bad magic)")
    if len(data) < 0x20:
        raise ToolError("PS-X EXE header is truncated")
    pc = int.from_bytes(data[0x10:0x14], "little")
    load = int.from_bytes(data[0x18:0x1C], "little")
    size = int.from_bytes(data[0x1C:0x20], "little")
    end = TEXT_OFF + size
    if len(data) < end:
        raise ToolError("PS-X EXE text is truncated")
    return pc, load, size, data[TEXT_OFF:end]


def load_names(load: int, size: int) -> dict[int, str]:
    rows: dict[int, str] = {}
    text = NAMES.read_text(encoding="utf-8")
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) != 2 or not parts[0].startswith("0x"):
            raise ToolError(f"bad name on line {lineno}")
        addr = int(parts[0], 16) & 0xFFFFFFFF
        if load <= addr < load + size:
            rows[addr] = parts[1]
    return rows


def jump_target(addr: int, word: int) -> int:
    return ((addr + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)


def simm(word: int) -> int:
    imm = word & 0xFFFF
    return imm - 0x10000 if imm & 0x8000 else imm


def in_text(load: int, size: int, addr: int) -> bool:
    return load <= addr < load + size and (addr - load) % 4 == 0


def word_at(words: list[int], load: int, addr: int) -> int:
    return words[(addr - load) // 4]


def is_control(word: int) -> str | None:
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    funct = word & 0x3F
    if op == 0 and funct == 8:
        return "jr"
    if op == 0 and funct == 9:
        return "jalr"
    if op == 2:
        return "j"
    if op == 3:
        return "jal"
    if op in (4, 5, 6, 7):
        return "branch"
    if op == 1 and rt in (0, 1, 16, 17):
        return "branch"
    if op in (0x10, 0x11, 0x12) and rs == 8:
        return "branch"
    return None


def branch_target(addr: int, word: int) -> int:
    return (addr + 4 + (simm(word) << 2)) & 0xFFFFFFFF


def step_const(word: int, known: int, vals: tuple[int, ...]) -> tuple[int, tuple[int, ...]]:
    """Update a constant map for one instruction. Register 0 stays 0."""
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    sa = (word >> 6) & 0x1F
    funct = word & 0x3F
    imm = word & 0xFFFF
    signed = simm(word)
    out_k = known
    out_v = list(vals)

    def put(reg: int, value: int | None) -> None:
        nonlocal out_k
        if reg == 0:
            return
        if value is None:
            out_k &= ~(1 << reg)
            out_v[reg] = 0
        else:
            out_k |= 1 << reg
            out_v[reg] = value & 0xFFFFFFFF

    def get(reg: int) -> int | None:
        if reg == 0:
            return 0
        if known & (1 << reg):
            return vals[reg]
        return None

    if op == 0:
        if funct in (0x18, 0x19, 0x1A, 0x1B, 0x0C, 0x0D):
            return out_k, tuple(out_v)
        if funct in (0, 2, 3):
            src = get(rt)
            put(rd, None if src is None else (src << sa if funct == 0 else
                                               (src & 0xFFFFFFFF) >> sa if funct == 2 else
                                               (src if src < 0x80000000 else src - 0x100000000) >> sa))
        elif funct in (4, 6, 7):
            put(rd, None)
        elif funct in (0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x2A, 0x2B):
            a, b = get(rs), get(rt)
            if a is None or b is None:
                put(rd, None)
            elif funct in (0x20, 0x21):
                put(rd, (a + b) & 0xFFFFFFFF)
            elif funct in (0x22, 0x23):
                put(rd, (a - b) & 0xFFFFFFFF)
            elif funct == 0x24:
                put(rd, a & b)
            elif funct == 0x25:
                put(rd, a | b)
            elif funct == 0x26:
                put(rd, a ^ b)
            elif funct == 0x27:
                put(rd, ~(a | b))
            else:
                put(rd, None)
        elif funct in (0x10, 0x12):
            put(rd, None)
        elif funct == 9:
            put(rd, None)
        elif funct == 8:
            pass
        else:
            put(rd, None)
    elif op in (8, 9):
        base = get(rs)
        put(rt, None if base is None else (base + signed))
    elif op == 0x0A or op == 0x0B:
        put(rt, None)
    elif op == 0x0C:
        base = get(rs)
        put(rt, None if base is None else (base & imm))
    elif op == 0x0D:
        base = get(rs)
        put(rt, None if base is None else (base | imm))
    elif op == 0x0E:
        base = get(rs)
        put(rt, None if base is None else (base ^ imm))
    elif op == 0x0F:
        put(rt, imm << 16)
    elif op in (0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26):
        put(rt, None)
    elif op == 0x10 and rs == 0:
        put(rt, None)
    return out_k, tuple(out_v)


def merge(a, b):
    if a is None:
        return b
    if b is None:
        return a
    ak, av = a
    bk, bv = b
    bits = 0
    out = [0] * 32
    both = ak & bk
    for i in range(32):
        if both & (1 << i) and av[i] == bv[i]:
            bits |= 1 << i
            out[i] = av[i]
    return bits, tuple(out)


def discover(words: list[int], load: int, size: int, seeds: set[int]):
    """Return starts, code addresses, and constant-in state per address."""
    end = load + size
    starts = set(seeds)
    code: set[int] = set()
    state: dict[int, tuple[int, tuple[int, ...]]] = {}
    pending = deque(sorted(seeds))
    queued: set[int] = set(seeds)
    while pending:
        start = pending.popleft()
        queued.discard(start)
        if not in_text(load, size, start):
            continue
        entry = (1, tuple(0 for _ in range(32)))  # r0 known 0
        if start not in state:
            state[start] = entry
        local = deque([start])
        in_local: set[int] = {start}
        while local:
            pc = local.popleft()
            in_local.discard(pc)
            if not in_text(load, size, pc):
                continue
            incoming = state.get(pc)
            if incoming is None:
                continue
            code.add(pc)
            word = word_at(words, load, pc)
            kind = is_control(word)
            known, vals = incoming
            rs = (word >> 21) & 0x1F
            dest_const = vals[rs] if (rs != 0 and known & (1 << rs)) else (0 if rs == 0 else None)
            after = step_const(word, known, vals)
            succs: list[int] = []
            extra: list[int] = []
            if kind is None:
                succs = [pc + 4]
                after_flow = after
            else:
                delay = pc + 4
                delay_word = word_at(words, load, delay) if in_text(load, size, delay) else 0
                after_flow = step_const(delay_word, *after) if in_text(load, size, delay) else after
                if kind == "jal":
                    target = jump_target(pc, word)
                    succs = [pc + 8]
                    if in_text(load, size, target):
                        extra.append(target)
                elif kind == "j":
                    succs = [jump_target(pc, word)]
                elif kind == "branch":
                    succs = [pc + 8, branch_target(pc, word)]
                    op = (word >> 26) & 0x3F
                    rt = (word >> 16) & 0x1F
                    if op == 1 and rt in (16, 17):
                        target = branch_target(pc, word)
                        if in_text(load, size, target):
                            extra.append(target)
                elif kind == "jalr":
                    succs = [pc + 8]
                    if dest_const is not None and in_text(load, size, dest_const):
                        extra.append(dest_const)
                else:
                    succs = []
            for nxt in succs:
                if not in_text(load, size, nxt):
                    continue
                merged = merge(state.get(nxt), after_flow)
                if state.get(nxt) != merged:
                    state[nxt] = merged
                    if nxt not in in_local:
                        local.append(nxt)
                        in_local.add(nxt)
            for target in extra:
                if target not in starts:
                    starts.add(target)
                    state.setdefault(target, entry)
                    if target not in queued:
                        pending.append(target)
                        queued.add(target)
    return starts, code, state


def floor_start(sorted_starts: list[int], addr: int) -> int | None:
    lo, hi = 0, len(sorted_starts)
    while lo < hi:
        mid = (lo + hi) // 2
        if sorted_starts[mid] <= addr:
            lo = mid + 1
        else:
            hi = mid
    if lo == 0:
        return None
    return sorted_starts[lo - 1]


def reg_known(state, pc: int, reg: int) -> int | None:
    if reg == 0:
        return 0
    found = state.get(pc)
    if found is None:
        return None
    known, vals = found
    if known & (1 << reg):
        return vals[reg]
    return None


def c_name(addr: int) -> str:
    return f"am3d_fn_{addr:08x}"


def emit_header(path: Path) -> None:
    path.write_text(
        """#ifndef AM3D_CPU_H
#define AM3D_CPU_H

#include <stdint.h>

typedef struct Am3dCpu {
    uint32_t r[32];
    uint32_t hi;
    uint32_t lo;
    uint32_t pc;
    uint32_t enter;
    uint8_t *mem;
    uint32_t mem_size;
} Am3dCpu;

void am3d_bios(Am3dCpu *cpu, uint32_t table);
void am3d_unresolved(Am3dCpu *cpu, uint32_t addr);
void am3d_enter(Am3dCpu *cpu, uint32_t addr);

static inline uint32_t am3d_mask(uint32_t addr) {
    return addr & 0x1fffffffu;
}

static inline uint32_t am3d_load32(Am3dCpu *cpu, uint32_t addr) {
    uint32_t phys = am3d_mask(addr);
    if (cpu->mem == 0 || phys + 3 >= cpu->mem_size) {
        return 0;
    }
    uint8_t *p = cpu->mem + phys;
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline void am3d_store32(Am3dCpu *cpu, uint32_t addr, uint32_t value) {
    uint32_t phys = am3d_mask(addr);
    if (cpu->mem == 0 || phys + 3 >= cpu->mem_size) {
        return;
    }
    uint8_t *p = cpu->mem + phys;
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static inline uint32_t am3d_load16(Am3dCpu *cpu, uint32_t addr) {
    uint32_t phys = am3d_mask(addr);
    if (cpu->mem == 0 || phys + 1 >= cpu->mem_size) {
        return 0;
    }
    return (uint32_t)cpu->mem[phys] | ((uint32_t)cpu->mem[phys + 1] << 8);
}

static inline void am3d_store16(Am3dCpu *cpu, uint32_t addr, uint32_t value) {
    uint32_t phys = am3d_mask(addr);
    if (cpu->mem == 0 || phys + 1 >= cpu->mem_size) {
        return;
    }
    cpu->mem[phys] = (uint8_t)value;
    cpu->mem[phys + 1] = (uint8_t)(value >> 8);
}

static inline uint32_t am3d_load8(Am3dCpu *cpu, uint32_t addr) {
    uint32_t phys = am3d_mask(addr);
    if (cpu->mem == 0 || phys >= cpu->mem_size) {
        return 0;
    }
    return cpu->mem[phys];
}

static inline void am3d_store8(Am3dCpu *cpu, uint32_t addr, uint32_t value) {
    uint32_t phys = am3d_mask(addr);
    if (cpu->mem == 0 || phys >= cpu->mem_size) {
        return;
    }
    cpu->mem[phys] = (uint8_t)value;
}

static inline void am3d_set(Am3dCpu *cpu, int rd, uint32_t value) {
    if (rd != 0) {
        cpu->r[rd] = value;
    }
}

#endif
""",
        encoding="utf-8",
    )


def emit_support(path: Path, starts: list[int]) -> None:
    lines = [
        '#include "am3d_cpu.h"',
        "",
        "void am3d_bios(Am3dCpu *cpu, uint32_t table) {",
        "    (void)cpu;",
        "    (void)table;",
        "}",
        "",
        "void am3d_unresolved(Am3dCpu *cpu, uint32_t addr) {",
        "    (void)cpu;",
        "    (void)addr;",
        "}",
        "",
    ]
    for addr in starts:
        lines.append(f"void {c_name(addr)}(Am3dCpu *cpu);")
    lines += [
        "",
        "typedef void (*Am3dFn)(Am3dCpu *);",
        f"static const uint32_t am3d_starts[{len(starts)}] = {{",
    ]
    for addr in starts:
        lines.append(f"    0x{addr:08x}u,")
    lines += [
        "};",
        f"static const Am3dFn am3d_fns[{len(starts)}] = {{",
    ]
    for addr in starts:
        lines.append(f"    {c_name(addr)},")
    lines += [
        "};",
        "",
        "void am3d_enter(Am3dCpu *cpu, uint32_t addr) {",
        "    if (addr == 0xa0u || addr == 0xb0u || addr == 0xc0u) {",
        "        am3d_bios(cpu, addr);",
        "        return;",
        "    }",
        "    uint32_t lo = 0;",
        f"    uint32_t hi = {len(starts)}u;",
        "    while (lo < hi) {",
        "        uint32_t mid = lo + (hi - lo) / 2u;",
        "        if (am3d_starts[mid] <= addr) {",
        "            lo = mid + 1u;",
        "        } else {",
        "            hi = mid;",
        "        }",
        "    }",
        "    if (lo == 0u) {",
        "        am3d_unresolved(cpu, addr);",
        "        return;",
        "    }",
        "    cpu->enter = addr;",
        "    am3d_fns[lo - 1u](cpu);",
        "}",
        "",
    ]
    path.write_text("\n".join(lines), encoding="utf-8")


def emit_op(out: list[str], word: int) -> None:
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    sa = (word >> 6) & 0x1F
    funct = word & 0x3F
    signed = simm(word)
    imm = word & 0xFFFF
    if word == 0:
        out.append("        ;")
        return
    if op == 0 and funct == 0:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rt}] << {sa});")
    elif op == 0 and funct == 2:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rt}] >> {sa});")
    elif op == 0 and funct == 3:
        out.append(f"        am3d_set(cpu, {rd}, (uint32_t)((int32_t)cpu->r[{rt}] >> {sa}));")
    elif op == 0 and funct == 4:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rt}] << (cpu->r[{rs}] & 31u));")
    elif op == 0 and funct == 6:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rt}] >> (cpu->r[{rs}] & 31u));")
    elif op == 0 and funct == 7:
        out.append(f"        am3d_set(cpu, {rd}, (uint32_t)((int32_t)cpu->r[{rt}] >> (cpu->r[{rs}] & 31u)));")
    elif op == 0 and funct in (0x20, 0x21):
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rs}] + cpu->r[{rt}]);")
    elif op == 0 and funct in (0x22, 0x23):
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rs}] - cpu->r[{rt}]);")
    elif op == 0 and funct == 0x24:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rs}] & cpu->r[{rt}]);")
    elif op == 0 and funct == 0x25:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rs}] | cpu->r[{rt}]);")
    elif op == 0 and funct == 0x26:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rs}] ^ cpu->r[{rt}]);")
    elif op == 0 and funct == 0x27:
        out.append(f"        am3d_set(cpu, {rd}, ~(cpu->r[{rs}] | cpu->r[{rt}]));")
    elif op == 0 and funct == 0x2A:
        out.append(f"        am3d_set(cpu, {rd}, (int32_t)cpu->r[{rs}] < (int32_t)cpu->r[{rt}]);")
    elif op == 0 and funct == 0x2B:
        out.append(f"        am3d_set(cpu, {rd}, cpu->r[{rs}] < cpu->r[{rt}]);")
    elif op == 0 and funct == 0x18:
        out.append(f"        {{ int64_t _p = (int64_t)(int32_t)cpu->r[{rs}] * (int64_t)(int32_t)cpu->r[{rt}]; cpu->lo = (uint32_t)_p; cpu->hi = (uint32_t)(_p >> 32); }}")
    elif op == 0 and funct == 0x19:
        out.append(f"        {{ uint64_t _p = (uint64_t)cpu->r[{rs}] * (uint64_t)cpu->r[{rt}]; cpu->lo = (uint32_t)_p; cpu->hi = (uint32_t)(_p >> 32); }}")
    elif op == 0 and funct == 0x1A:
        out.append(f"        if (cpu->r[{rt}] != 0) {{ cpu->lo = (uint32_t)((int32_t)cpu->r[{rs}] / (int32_t)cpu->r[{rt}]); cpu->hi = (uint32_t)((int32_t)cpu->r[{rs}] % (int32_t)cpu->r[{rt}]); }}")
    elif op == 0 and funct == 0x1B:
        out.append(f"        if (cpu->r[{rt}] != 0) {{ cpu->lo = cpu->r[{rs}] / cpu->r[{rt}]; cpu->hi = cpu->r[{rs}] % cpu->r[{rt}]; }}")
    elif op == 0 and funct == 0x10:
        out.append(f"        am3d_set(cpu, {rd}, cpu->hi);")
    elif op == 0 and funct == 0x12:
        out.append(f"        am3d_set(cpu, {rd}, cpu->lo);")
    elif op == 0 and funct == 0x11:
        out.append(f"        cpu->hi = cpu->r[{rs}];")
    elif op == 0 and funct == 0x13:
        out.append(f"        cpu->lo = cpu->r[{rs}];")
    elif op == 0 and funct in (0x0C, 0x0D):
        out.append(f"        cpu->pc = 0x{word:08x}u;")
    elif op in (8, 9):
        out.append(f"        am3d_set(cpu, {rt}, cpu->r[{rs}] + (uint32_t){signed});")
    elif op == 0x0A:
        out.append(f"        am3d_set(cpu, {rt}, (int32_t)cpu->r[{rs}] < {signed});")
    elif op == 0x0B:
        out.append(f"        am3d_set(cpu, {rt}, cpu->r[{rs}] < (uint32_t){signed});")
    elif op == 0x0C:
        out.append(f"        am3d_set(cpu, {rt}, cpu->r[{rs}] & {imm}u);")
    elif op == 0x0D:
        out.append(f"        am3d_set(cpu, {rt}, cpu->r[{rs}] | {imm}u);")
    elif op == 0x0E:
        out.append(f"        am3d_set(cpu, {rt}, cpu->r[{rs}] ^ {imm}u);")
    elif op == 0x0F:
        out.append(f"        am3d_set(cpu, {rt}, {imm}u << 16);")
    elif op == 0x20:
        out.append(f"        am3d_set(cpu, {rt}, (uint32_t)(int8_t)am3d_load8(cpu, cpu->r[{rs}] + (uint32_t){signed}));")
    elif op == 0x24:
        out.append(f"        am3d_set(cpu, {rt}, am3d_load8(cpu, cpu->r[{rs}] + (uint32_t){signed}));")
    elif op == 0x21:
        out.append(f"        am3d_set(cpu, {rt}, (uint32_t)(int16_t)am3d_load16(cpu, cpu->r[{rs}] + (uint32_t){signed}));")
    elif op == 0x25:
        out.append(f"        am3d_set(cpu, {rt}, am3d_load16(cpu, cpu->r[{rs}] + (uint32_t){signed}));")
    elif op == 0x23:
        out.append(f"        am3d_set(cpu, {rt}, am3d_load32(cpu, cpu->r[{rs}] + (uint32_t){signed}));")
    elif op == 0x28:
        out.append(f"        am3d_store8(cpu, cpu->r[{rs}] + (uint32_t){signed}, cpu->r[{rt}]);")
    elif op == 0x29:
        out.append(f"        am3d_store16(cpu, cpu->r[{rs}] + (uint32_t){signed}, cpu->r[{rt}]);")
    elif op == 0x2B:
        out.append(f"        am3d_store32(cpu, cpu->r[{rs}] + (uint32_t){signed}, cpu->r[{rt}]);")
    elif op in (0x22, 0x26):
        out.append(f"        cpu->pc = 0x{word:08x}u;")
    elif op == 0x10 and rs == 0:
        out.append(f"        am3d_set(cpu, {rt}, 0);")
    elif op == 0x10 and rs == 4:
        out.append("        ;")
    else:
        out.append(f"        cpu->pc = 0x{word:08x}u;")


def cond_expr(word: int) -> str:
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    if op == 4:
        return f"_rs == _rt"
    if op == 5:
        return f"_rs != _rt"
    if op == 6:
        return f"(int32_t)_rs <= 0"
    if op == 7:
        return f"(int32_t)_rs > 0"
    if op == 1 and rt in (0, 16):
        return f"(int32_t)_rs < 0"
    if op == 1 and rt in (1, 17):
        return f"(int32_t)_rs >= 0"
    return "_cop"


def emit_function(out: list[str], addr: int, end: int, words, load, size, names, state, code) -> None:
    label = names.get(addr)
    note = f" /* {label} */" if label else ""
    out.append(f"void {c_name(addr)}(Am3dCpu *cpu){note} {{")
    out.append("    uint32_t pc = cpu->enter;")
    out.append("    for (;;) {")
    out.append("        switch (pc) {")
    pc = addr
    while pc < end:
        if pc not in code or floor_start_linear(pc) != addr:
            pc += 4
            continue
        word = word_at(words, load, pc)
        kind = is_control(word)
        out.append(f"        case 0x{pc:08x}u: {{")
        if kind is None:
            emit_op(out, word)
            out.append(f"            pc = 0x{pc + 4:08x}u;")
            out.append("            break;")
            out.append("        }")
            pc += 4
            continue
        rs = (word >> 21) & 0x1F
        rt = (word >> 16) & 0x1F
        rd = (word >> 11) & 0x1F
        delay = pc + 4
        delay_word = word_at(words, load, delay) if in_text(load, size, delay) else 0
        if kind in ("jr", "jalr"):
            const = reg_known(state, pc, rs)
            if const is None:
                out.append(f"            uint32_t _dest = cpu->r[{rs}];")
            else:
                out.append(f"            uint32_t _dest = 0x{const:08x}u;")
            if kind == "jalr" and rd != 0:
                out.append(f"            am3d_set(cpu, {rd}, 0x{pc + 8:08x}u);")
        elif kind in ("j", "jal"):
            target = jump_target(pc, word)
            out.append(f"            uint32_t _dest = 0x{target:08x}u;")
            if kind == "jal":
                out.append(f"            am3d_set(cpu, 31, 0x{pc + 8:08x}u);")
        elif kind == "branch":
            out.append(f"            uint32_t _rs = cpu->r[{rs}];")
            out.append(f"            uint32_t _rt = cpu->r[{rt}];")
            op = (word >> 26) & 0x3F
            if op in (0x10, 0x11, 0x12):
                out.append("            int _take = 0;")
            else:
                out.append(f"            int _take = {cond_expr(word)};")
            if op == 1 and rt in (16, 17):
                out.append(f"            am3d_set(cpu, 31, 0x{pc + 8:08x}u);")
            target = branch_target(pc, word)
            out.append(f"            uint32_t _dest = 0x{target:08x}u;")
        emit_op(out, delay_word)
        if kind == "jr" and rs == 31:
            out.append("            return;")
        elif kind in ("jr", "j"):
            out.append("            am3d_enter(cpu, _dest);")
            out.append("            return;")
        elif kind in ("jal", "jalr"):
            out.append("            am3d_enter(cpu, _dest);")
            link = pc + 8
            out.append(f"            pc = 0x{link:08x}u;")
            out.append("            break;")
        else:
            op = (word >> 26) & 0x3F
            rt = (word >> 16) & 0x1F
            linked = op == 1 and rt in (16, 17)
            out.append("            if (_take) {")
            if linked:
                out.append("                am3d_enter(cpu, _dest);")
                out.append(f"                pc = 0x{pc + 8:08x}u;")
            else:
                inside = addr <= branch_target(pc, word) < end
                if inside:
                    out.append("                pc = _dest;")
                else:
                    out.append("                am3d_enter(cpu, _dest);")
                    out.append("                return;")
            out.append("                break;")
            out.append("            }")
            out.append(f"            pc = 0x{pc + 8:08x}u;")
            out.append("            break;")
        out.append("        }")
        pc += 4
    out.append("        default:")
    out.append("            return;")
    out.append("        }")
    out.append("    }")
    out.append("}")
    out.append("")


# Set during emit so floor is the function we are writing. The ownership
# check uses the half-open range [addr, end) instead.
def floor_start_linear(pc: int) -> int:
    return _EMIT_OWNER


_EMIT_OWNER = 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Translate a PS-X EXE to host C under build/.")
    parser.add_argument("exe", help="Path to a PS-X EXE.")
    args = parser.parse_args(argv)
    try:
        pc, load, size, text = read_exe(Path(args.exe))
        names = load_names(load, size)
    except ToolError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    words = [int.from_bytes(text[i:i + 4], "little") for i in range(0, len(text), 4)]
    seeds = {pc} | set(names)
    for index, word in enumerate(words):
        if (word >> 26) & 0x3F == 3:
            addr = load + index * 4
            target = jump_target(addr, word)
            if in_text(load, size, target):
                seeds.add(target)
    starts, code, state = discover(words, load, size, seeds)
    ordered = sorted(starts)
    ranges = []
    for index, start in enumerate(ordered):
        end = ordered[index + 1] if index + 1 < len(ordered) else load + size
        count = 0
        scan = start
        while scan < end:
            if scan in code:
                count += 1
            scan += 4
        ranges.append((start, end, count * 4))

    indirect = []
    bios_sites = []
    unnamed = []
    for addr in sorted(code):
        word = word_at(words, load, addr)
        kind = is_control(word)
        if kind not in ("jr", "jalr", "jal"):
            continue
        rs = (word >> 21) & 0x1F
        if kind == "jal":
            target = jump_target(addr, word)
            if target in BIOS:
                bios_sites.append((addr, target))
            elif target not in names:
                unnamed.append((addr, kind, target))
            continue
        if kind == "jr" and rs == 31:
            continue
        const = reg_known(state, addr, rs)
        indirect.append((addr, kind, rs, const))
        if const in BIOS:
            bios_sites.append((addr, const))
        elif const is None or const not in names:
            unnamed.append((addr, kind, const))

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    emit_header(OUT_DIR / "am3d_cpu.h")
    emit_support(OUT_DIR / "am3d_table.c", ordered)

    skipped = 0
    emitted = 0
    chunk: list[str] = ['#include "am3d_cpu.h"', ""]
    file_index = 0
    per_file = 80

    global _EMIT_OWNER
    for index, (start, end, _nbytes) in enumerate(ranges):
        _EMIT_OWNER = start
        try:
            emit_function(chunk, start, end, words, load, size, names, state, code)
            emitted += 1
        except Exception as exc:  # noqa: BLE001 - counted as a skip
            skipped += 1
            chunk.append(f"void {c_name(start)}(Am3dCpu *cpu) {{")
            chunk.append(f"    (void)cpu; /* skipped: {exc} */")
            chunk.append("}")
            chunk.append("")
        if (index + 1) % per_file == 0 or index + 1 == len(ranges):
            (OUT_DIR / f"fn_{file_index:03d}.c").write_text("\n".join(chunk), encoding="utf-8")
            file_index += 1
            chunk = ['#include "am3d_cpu.h"', ""]

    inv = []
    inv.append("F3 inventory")
    inv.append(f"exe_load=0x{load:08x}")
    inv.append(f"exe_pc=0x{pc:08x}")
    inv.append(f"text_size=0x{size:08x}")
    inv.append("method=header PC, sdk_names.txt addresses, in-text jal targets, constant jalr targets")
    inv.append("ranges are half-open [start, end). size is the code byte count inside the range.")
    inv.append(f"function_ranges={len(ranges)}")
    inv.append("")
    inv.append("# function ranges")
    for start, end, nbytes in ranges:
        name = names.get(start, "-")
        inv.append(f"0x{start:08x} 0x{end:08x} size=0x{nbytes:x} {name}")
    inv.append("")
    inv.append(f"# indirect sites ({len(indirect)})")
    for addr, kind, rs, const in indirect:
        dest = "unknown" if const is None else f"0x{const:08x}"
        inv.append(f"0x{addr:08x} {kind} r{rs} {dest}")
    inv.append("")
    inv.append(f"# BIOS sites ({len(bios_sites)})")
    for addr, table in bios_sites:
        inv.append(f"0x{addr:08x} {BIOS[table]} 0x{table:x}")
    inv.append("")
    inv.append(f"# unnamed sites ({len(unnamed)})")
    inv.append(f"list={UNNAMED.relative_to(ROOT)}")
    INVENTORY.write_text("\n".join(inv) + "\n", encoding="utf-8")
    unnamed_lines = []
    for addr, kind, const in unnamed:
        dest = "unknown" if const is None else f"0x{const:08x}"
        unnamed_lines.append(f"0x{addr:08x} {kind} {dest}")
    UNNAMED.write_text("\n".join(unnamed_lines) + ("\n" if unnamed_lines else ""), encoding="utf-8")

    bios_a = sum(1 for _, table in bios_sites if table == 0xA0)
    bios_b = sum(1 for _, table in bios_sites if table == 0xB0)
    bios_c = sum(1 for _, table in bios_sites if table == 0xC0)
    report = [
        "F3 translator report",
        f"functions={len(ranges)}",
        f"emitted={emitted}",
        f"skipped_functions={skipped}",
        f"indirect_sites={len(indirect)}",
        f"bios_a={bios_a}",
        f"bios_b={bios_b}",
        f"bios_c={bios_c}",
        f"unnamed_sites={len(unnamed)}",
        f"inventory={INVENTORY.relative_to(ROOT)}",
        f"unnamed_list={UNNAMED.relative_to(ROOT)}",
        f"c_dir={OUT_DIR.relative_to(ROOT)}",
        "delay_slots=hardware order (condition and target before the delay slot, transfer after)",
        "indirect=am3d_enter start table",
        "bios=am3d_bios stub for 0xa0, 0xb0, 0xc0",
    ]
    REPORT.write_text("\n".join(report) + "\n", encoding="utf-8")
    print("\n".join(report))
    return 0 if skipped == 0 else 2


if __name__ == "__main__":
    sys.exit(main())
