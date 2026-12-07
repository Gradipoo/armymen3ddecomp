# SPDX-License-Identifier: GPL-3.0-or-later
"""Summarize one original function from the executable and the inventory.

This is the higher-level pass. It names the function, its callers, its
callees, and its SDK hits. It does not copy decompiler C into the tree.
When analyzeHeadless is available, python tools/ghidra/import.py
--decompile ADDR writes that C under build/ghidra/.

    python tools/analyze_function.py 0x80011da0
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TEXT_OFF = 0x800
INVENTORY = ROOT / "docs" / "research" / "re" / "game-functions.tsv"
NAMES = ROOT / "tools" / "sdk_names.txt"


def load_names(path: Path) -> dict[int, str]:
    found: dict[int, str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        row = line.split("#", 1)[0].strip()
        if not row:
            continue
        address, name = row.split(None, 1)
        found[int(address, 16)] = name.split()[0]
    return found


def load_inventory(path: Path) -> dict[int, tuple[int, str]]:
    found: dict[int, tuple[int, str]] = {}
    lines = path.read_text(encoding="utf-8").splitlines()
    for line in lines[1:]:
        address, size, name = line.split("\t")
        found[int(address, 16)] = (int(size), name)
    return found


def jal_target(word: int, pc: int) -> int | None:
    if word >> 26 == 3:
        return ((pc + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
    return None


def calls_in(code: bytes, start: int) -> list[tuple[int, int | None]]:
    found = []
    for offset in range(0, len(code), 4):
        word = int.from_bytes(code[offset:offset + 4], "little")
        pc = start + offset
        target = jal_target(word, pc)
        if target is not None:
            found.append((pc, target))
        elif word >> 26 == 0 and (word & 63) == 9:
            found.append((pc, None))
    return found


def callers_of(text: bytes, load: int, target: int) -> list[int]:
    found = []
    for offset in range(0, len(text), 4):
        word = int.from_bytes(text[offset:offset + 4], "little")
        pc = load + offset
        if jal_target(word, pc) == target:
            found.append(pc)
    return found


def report(text: bytes, load: int, address: int, inventory: dict[int, tuple[int, str]],
           names: dict[int, str]) -> str:
    if address not in inventory:
        raise SystemExit(f"address is not in the inventory: {address:#x}")
    size, name = inventory[address]
    code = text[address - load:address - load + size]
    lines = [f"function {address:#x} {name} size {size}"]
    lines.append("callers")
    for pc in callers_of(text, load, address):
        owner = _owner(inventory, pc)
        lines.append(f"  {pc:#x} in {owner}")
    lines.append("callees")
    for pc, target in calls_in(code, address):
        if target is None:
            lines.append(f"  {pc:#x} jalr")
        else:
            callee = names.get(target) or _owner(inventory, target)
            lines.append(f"  {pc:#x} {target:#x} {callee}")
    return "\n".join(lines) + "\n"


def _owner(inventory: dict[int, tuple[int, str]], pc: int) -> str:
    owner = "unknown"
    for entry, (size, name) in inventory.items():
        if entry <= pc < entry + size:
            owner = f"{entry:#x} {name}"
            break
    return owner


def main() -> int:
    parser = argparse.ArgumentParser(description="Summarize one inventoried function.")
    parser.add_argument("address")
    parser.add_argument("--exe", type=Path, default=ROOT / "build" / "disc" / "SLUS_004.91")
    args = parser.parse_args()
    data = args.exe.read_bytes()
    if data[:8] != b"PS-X EXE":
        raise SystemExit("not a PS-X EXE")
    load = int.from_bytes(data[0x18:0x1C], "little")
    text = data[TEXT_OFF:]
    text_out = report(text, load, int(args.address, 16), load_inventory(INVENTORY), load_names(NAMES))
    out = ROOT / "build" / "analysis" / f"{int(args.address, 16):08x}.txt"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text_out, encoding="utf-8")
    sys.stdout.write(text_out)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
