#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run one straight-line MIPS leaf and the matching native function.

This is a development check. The native game does not import it.
The public cases use the instruction words already printed in the
research notes. When the local PS-X EXE is present, the tool also
checks those words against the file. A leaf match is not a live frame.
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LOAD = 0x80010000
FILE_BASE = 0x800

CASES = {
    "80030dac": {
        "address": 0x80030DAC,
        "words": (0xAC850018, 0xAC86001C, 0x03E00008, 0xAC870020),
        "x": 0,
        "y": 0,
        "z": 0,
        "a1": 0x3B640,
        "a2": 0x1F29F,
        "a3": 0,
    },
    "80030ba4": {
        "address": 0x80030BA4,
        "words": (
            0x8C820018,
            0x8C830020,
            0x00451021,
            0xAC820018,
            0x8C82001C,
            0x00671821,
            0xAC830020,
            0x00461021,
            0x03E00008,
            0xAC82001C,
        ),
        "x": 1,
        "y": 2,
        "z": 3,
        "a1": 0x10,
        "a2": 0x20,
        "a3": 0x30,
    },
    "80019074": {
        "address": 0x80019074,
        "words": (
            0x87A30098, 0x8E22003C, 0x00000000, 0x00431021, 0xAE220064,
            0x87A3009A, 0x8E220040, 0x8E24003C, 0x00431021, 0xAE220068,
            0x87A5009C, 0x8E220044, 0x8E230064, 0x00451021, 0x00641823,
            0xAE22006C, 0xAFA30050,
        ),
        "x": 0x3AB8C,
        "y": 0x22BB7,
        "z": 0xE80,
        "a1": 0x1B4F,
        "a2": 0xFB2A,
        "a3": 0xFC1A,
        "integrate": True,
    },
    "8008c29c": {
        "address": 0x8008C29C,
        "words": (
            0x8CA80000, 0x8CA90004, 0x8CAA0008, 0xAC880014, 0xAC890018,
            0xAC8A001C, 0x00801021, 0x03E00008, 0x00000000,
        ),
        "x": 0,
        "y": 0,
        "z": 0,
        "a1": 0x3B640,
        "a2": 0x1F29F,
        "a3": 0x871,
        "trans": True,
    },
}


def u32(value: int) -> int:
    return value & 0xFFFFFFFF


def signed16(imm: int) -> int:
    imm &= 0xFFFF
    if imm & 0x8000:
        return imm - 0x10000
    return imm


def load32(mem: dict[int, int], addr: int) -> int:
    word = 0
    for i in range(4):
        word |= mem.get(addr + i, 0) << (8 * i)
    return word


def load16(mem: dict[int, int], addr: int) -> int:
    return mem.get(addr, 0) | (mem.get(addr + 1, 0) << 8)


def store16(mem: dict[int, int], addr: int, value: int) -> None:
    mem[addr] = value & 0xFF
    mem[addr + 1] = (value >> 8) & 0xFF


def store32(mem: dict[int, int], addr: int, value: int) -> None:
    for i in range(4):
        mem[addr + i] = (value >> (8 * i)) & 0xFF


def execute(words: tuple[int, ...], a0: int, a1: int, a2: int, a3: int, mem: dict[int, int],
            s1: int = 0, sp: int = 0) -> int:
    reg = [0] * 32
    reg[4] = u32(a0)
    reg[5] = u32(a1)
    reg[6] = u32(a2)
    reg[7] = u32(a3)
    reg[17] = u32(s1)
    reg[29] = u32(sp)
    pc = 0
    delay = None
    steps = 0
    while steps < 64:
        steps += 1
        if delay is not None:
            word = delay
            delay = None
            returning = True
        else:
            if pc >= len(words):
                return reg[2]
            word = words[pc]
            pc += 1
            returning = False
        op = word >> 26
        rs = (word >> 21) & 31
        rt = (word >> 16) & 31
        imm = signed16(word)
        funct = word & 63
        if op == 0 and funct == 8:
            delay = words[pc] if pc < len(words) else 0
            continue
        if op == 0 and funct == 0 and word == 0:
            pass
        elif op == 0 and funct == 0x21:
            rd = (word >> 11) & 31
            reg[rd] = u32(reg[rs] + reg[rt])
        elif op == 0 and funct == 0x23:
            rd = (word >> 11) & 31
            reg[rd] = u32(reg[rs] - reg[rt])
        elif op == 0x21:
            half = load16(mem, u32(reg[rs] + imm))
            if half & 0x8000:
                half -= 0x10000
            reg[rt] = u32(half)
        elif op == 0x23:
            reg[rt] = load32(mem, u32(reg[rs] + imm))
        elif op == 0x2B:
            store32(mem, u32(reg[rs] + imm), reg[rt])
        else:
            raise RuntimeError(f"unsupported word 0x{word:08x}")
        reg[0] = 0
        if returning:
            return reg[2]
    raise RuntimeError("leaf did not return")


def exe_words(path: Path, address: int, count: int) -> tuple[int, ...]:
    data = path.read_bytes()
    offset = FILE_BASE + (address - LOAD)
    out = []
    for i in range(count):
        at = offset + i * 4
        out.append(int.from_bytes(data[at:at + 4], "little"))
    return tuple(out)


def native_result(name: str, case: dict) -> tuple[int, int, int, int]:
    binary = ROOT / "build" / "diff_leaf_driver"
    binary.parent.mkdir(parents=True, exist_ok=True)
    source = ROOT / "tools" / "diff_leaf_driver.cpp"
    subprocess.run(
        [
            "c++",
            "-std=c++17",
            "-I",
            str(ROOT / "components" / "exe"),
            str(source),
            str(ROOT / "components" / "exe" / "call_80030dac.cpp"),
            str(ROOT / "components" / "exe" / "call_80030ba4.cpp"),
            str(ROOT / "components" / "exe" / "call_80019074.cpp"),
            str(ROOT / "components" / "exe" / "call_8008c29c.cpp"),
            "-o",
            str(binary),
        ],
        check=True,
    )
    completed = subprocess.run(
        [
            str(binary),
            name,
            str(case["x"]),
            str(case["y"]),
            str(case["z"]),
            str(case["a1"]),
            str(case["a2"]),
            str(case["a3"]),
        ],
        check=True,
        capture_output=True,
        text=True,
    )
    parts = [int(part, 16) for part in completed.stdout.split()]
    if len(parts) != 4:
        raise RuntimeError(completed.stdout)
    return tuple(parts)


def run_case(name: str, exe: Path | None) -> None:
    case = CASES[name]
    if exe is not None:
        found = exe_words(exe, case["address"], len(case["words"]))
        if found != case["words"]:
            raise SystemExit(f"{name}: executable words differ from the published leaf")
    base = 0x1000
    mem: dict[int, int] = {}
    if case.get("integrate"):
        s1 = 0x3000
        sp = 0x2000
        store32(mem, s1 + 0x3C, case["x"])
        store32(mem, s1 + 0x40, case["y"])
        store32(mem, s1 + 0x44, case["z"])
        store16(mem, sp + 0x98, case["a1"])
        store16(mem, sp + 0x9A, case["a2"])
        store16(mem, sp + 0x9C, case["a3"])
        execute(case["words"], 0, 0, 0, 0, mem, s1=s1, sp=sp)
        mips = (
            load32(mem, s1 + 0x64),
            load32(mem, s1 + 0x68),
            load32(mem, s1 + 0x6C),
            load32(mem, sp + 0x50),
        )
    elif case.get("trans"):
        src = 0x2000
        store32(mem, src, case["a1"])
        store32(mem, src + 4, case["a2"])
        store32(mem, src + 8, case["a3"])
        v0 = execute(case["words"], base, src, 0, 0, mem)
        mips = (load32(mem, base + 0x14), load32(mem, base + 0x18), load32(mem, base + 0x1C), v0)
    else:
        store32(mem, base + 0x18, case["x"])
        store32(mem, base + 0x1C, case["y"])
        store32(mem, base + 0x20, case["z"])
        v0 = execute(case["words"], base, case["a1"], case["a2"], case["a3"], mem)
        mips = (load32(mem, base + 0x18), load32(mem, base + 0x1C), load32(mem, base + 0x20), v0)
    native = native_result(name, case)
    if mips != native:
        raise SystemExit(f"{name}: mips {mips} native {native}")
    print(f"{name} match {mips[0]:08x} {mips[1]:08x} {mips[2]:08x} v0 {mips[3]:08x}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--case", choices=tuple(CASES), required=True)
    parser.add_argument("--exe", type=Path, default=None)
    args = parser.parse_args(argv)
    exe = args.exe
    if exe is None:
        default = ROOT / "build" / "disc" / "SLUS_004.91"
        if default.is_file():
            exe = default
    run_case(args.case, exe)
    return 0


if __name__ == "__main__":
    sys.exit(main())
