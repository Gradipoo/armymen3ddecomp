#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Count GTE register and cop2-command uses.

Capstone supplies the instruction bytes. The register is the rd field of
mfc2/mtc2/cfc2/ctc2 and the rt field of lwc2/swc2. A cop2 command keeps
the low 25 bits. Counts are split by the current function tag.

    python3 tools/gte_census.py
"""

from __future__ import annotations

import csv
import os
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "build" / "files" / "SLUS_004.91"
TEXT = ROOT / "build" / "splat" / "asm" / "text.s"
TAGS = ROOT / "config" / "function_tags.csv"
OUT = ROOT / "docs" / "gte_ops.md"
VENV = ROOT / "build" / "venv" / "bin" / "python"
LOAD = 0x80010000
TEXT_END = 0x800987C4


def _capstone():
    try:
        import capstone
    except ImportError:
        if os.environ.get("AM3D_CAPSTONE_TRIED") != "1" and VENV.is_file():
            os.environ["AM3D_CAPSTONE_TRIED"] = "1"
            os.execv(str(VENV), [str(VENV), __file__, *sys.argv[1:]])
        raise SystemExit("capstone is not installed; build/venv has it")
    return capstone


def spans() -> list[tuple[int, int]]:
    label = re.compile(r"^glabel\s+(\S+)")
    vram = re.compile(r"/\*\s+[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)")
    lines = TEXT.read_text(encoding="utf-8", errors="replace").splitlines()
    starts: list[int] = []
    for index, line in enumerate(lines):
        if not label.match(line):
            continue
        for follow in lines[index + 1:index + 8]:
            match = vram.search(follow)
            if match:
                starts.append(int(match.group(1), 16))
                break
    starts = sorted(set(starts))
    bounds = starts + [TEXT_END]
    return list(zip(starts, bounds[1:]))


def groups() -> dict[int, str]:
    found: dict[int, str] = {}
    with TAGS.open(encoding="utf-8", newline="") as handle:
        for row in csv.DictReader(handle):
            if row["library"] == "libgte":
                found[int(row["address"], 16)] = "libgte"
            elif row["tag"] == "GAME":
                found[int(row["address"], 16)] = "game"
    return found


def decode(word: int) -> tuple[str, int] | None:
    opcode = word >> 26
    rs = (word >> 21) & 31
    rt = (word >> 16) & 31
    rd = (word >> 11) & 31
    if opcode == 0x12:
        if rs == 0:
            return ("mfc2", rd)
        if rs == 2:
            return ("cfc2", rd)
        if rs == 4:
            return ("mtc2", rd)
        if rs == 6:
            return ("ctc2", rd)
        if rs & 0x10:
            return ("cop2", word & 0x1FFFFFF)
        return None
    if opcode == 0x32:
        return ("lwc2", rt)
    if opcode == 0x3A:
        return ("swc2", rt)
    return None


def main() -> int:
    capstone = _capstone()
    exe = EXE.read_bytes()
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_LITTLE_ENDIAN)
    who = groups()
    counts = {"libgte": Counter(), "game": Counter(), "other": Counter()}
    for start, end in spans():
        bucket = who.get(start, "other")
        off = 0x800 + (start - LOAD)
        data = exe[off:0x800 + (end - LOAD)]
        for insn in md.disasm(data, start):
            word = int.from_bytes(insn.bytes, "little")
            item = decode(word)
            if item is not None:
                counts[bucket][item] += 1
    lines = [
        "# GTE operations",
        "",
        "Counts are from Capstone bytes in the splat function spans.",
        "mfc2, mtc2, cfc2, and ctc2 use the rd field as the GTE register.",
        "lwc2 and swc2 use the rt field. A cop2 command is the low 25 bits.",
        "game is every GAME tag. libgte is every function tagged libgte.",
        "other is every remaining span, including untagged code.",
        "",
    ]
    for bucket in ("game", "libgte", "other"):
        lines.append(f"## {bucket}")
        lines.append("")
        lines.append("| op | register or command | count |")
        lines.append("|---|---:|---:|")
        for (op, reg), count in sorted(counts[bucket].items()):
            lines.append(f"| {op} | {reg} | {count} |")
        if not counts[bucket]:
            lines.append("| none | 0 | 0 |")
        lines.append("")
    OUT.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    print(f"wrote {OUT}")
    for bucket in counts:
        print(bucket, sum(counts[bucket].values()), "ops", len(counts[bucket]), "kinds")
    return 0


if __name__ == "__main__":
    sys.exit(main())
