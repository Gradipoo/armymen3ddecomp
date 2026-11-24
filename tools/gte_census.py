#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Count GTE register uses and cop2 commands in the executable text.

Each aligned text word is tested with a bit mask. Capstone is not used.
A word is a GTE command when bits 31-26 are 0x12 and bit 25 is set.
The low 25 bits are the psx-spx command fields: opcode in bits 0-5,
lm in bit 10, cv in bits 13-14, v in bits 15-16, mx in bits 17-18,
and sf in bit 19. mfc2, cfc2, mtc2, and ctc2 use the rd field.
lwc2 and swc2 use the rt field.

    python3 tools/gte_census.py
"""

from __future__ import annotations

import csv
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "build" / "files" / "SLUS_004.91"
TEXT = ROOT / "build" / "splat" / "asm" / "text.s"
TAGS = ROOT / "config" / "function_tags.csv"
OUT = ROOT / "docs" / "gte_ops.md"
LOAD = 0x80010000
TEXT_END = 0x800987C4
FILE_OFF = 0x800
# lwc2 VXY0/VZ0, RTPS, mfc2 SZ3, swc2 SXY2. Not a tools/sdk_names.txt symbol.
ROTTRANSPERS = 0x80066C2C

# Real command numbers from the psx-spx GTE opcode list.
OPCODES = {
    0x01: "RTPS",
    0x06: "NCLIP",
    0x0C: "OP",
    0x10: "DPCS",
    0x11: "INTPL",
    0x12: "MVMVA",
    0x13: "NCDS",
    0x14: "CDP",
    0x16: "NCDT",
    0x1B: "NCCS",
    0x1C: "CC",
    0x1E: "NCS",
    0x20: "NCT",
    0x28: "SQR",
    0x29: "DCPL",
    0x2A: "DPCT",
    0x2D: "AVSZ3",
    0x2E: "AVSZ4",
    0x30: "RTPT",
    0x3D: "GPF",
    0x3E: "GPL",
}


def spans() -> list[tuple[int, int, str]]:
    label = re.compile(r"^glabel\s+(\S+)")
    vram = re.compile(r"/\*\s+[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)")
    lines = TEXT.read_text(encoding="utf-8", errors="replace").splitlines()
    found: list[tuple[int, str]] = []
    for index, line in enumerate(lines):
        match = label.match(line)
        if not match:
            continue
        for follow in lines[index + 1:index + 8]:
            vram_match = vram.search(follow)
            if vram_match:
                found.append((int(vram_match.group(1), 16), match.group(1)))
                break
    found.sort()
    bounds = [item[0] for item in found] + [TEXT_END]
    return [
        (start, bounds[index + 1], name)
        for index, (start, name) in enumerate(found)
    ]


def groups() -> dict[int, str]:
    found: dict[int, str] = {}
    with TAGS.open(encoding="utf-8", newline="") as handle:
        for row in csv.DictReader(handle):
            if row["library"] == "libgte":
                found[int(row["address"], 16)] = "libgte"
            elif row["tag"] == "GAME":
                found[int(row["address"], 16)] = "game"
    return found


def classify(word: int) -> tuple | None:
    """Return a count key, or None when the word is not a GTE op.

    A command key is ("command", opcode, name, sf, lm, mx, v, cv).
    A move key is (mnemonic, register).
    """
    opcode = word >> 26
    if opcode == 0x12 and (word & (1 << 25)):
        low = word & 0x1FFFFFF
        real = low & 0x3F
        return (
            "command",
            real,
            OPCODES.get(real, f"0x{real:02x}"),
            (low >> 19) & 1,
            (low >> 10) & 1,
            (low >> 17) & 3,
            (low >> 15) & 3,
            (low >> 13) & 3,
        )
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
        return None
    if opcode == 0x32:
        return ("lwc2", rt)
    if opcode == 0x3A:
        return ("swc2", rt)
    return None


def words(exe: bytes, start: int, end: int) -> list[int]:
    off = FILE_OFF + (start - LOAD)
    stop = FILE_OFF + (end - LOAD)
    return [
        int.from_bytes(exe[index:index + 4], "little")
        for index in range(off, stop, 4)
    ]


def count_words(data: list[int]) -> Counter:
    counts: Counter = Counter()
    for word in data:
        item = classify(word)
        if item is not None:
            counts[item] += 1
    return counts


def suspect_commands(exe: bytes, ranges: list[tuple[int, int, str]]) -> list[tuple[int, int, str]]:
    """Non-MVMVA commands with mx, v, or cv set.

    Those fields matter for MVMVA. On the other opcodes psx-spx leaves
    them unused, so a hit may be data inside a span.
    """
    found = []
    end = FILE_OFF + (TEXT_END - LOAD)
    for off in range(FILE_OFF, end, 4):
        word = int.from_bytes(exe[off:off + 4], "little")
        item = classify(word)
        if item is None or item[0] != "command" or item[1] == 0x12:
            continue
        if item[5] == 0 and item[6] == 0 and item[7] == 0:
            continue
        addr = LOAD + (off - FILE_OFF)
        owner = next(name for start, stop, name in ranges if start <= addr < stop)
        found.append((addr, word, owner))
    return found


def odd_cop2(exe: bytes) -> list[tuple[int, int]]:
    """Opcode 0x12 words whose bit 25 is clear and whose rs is not a move."""
    found = []
    end = FILE_OFF + (TEXT_END - LOAD)
    for off in range(FILE_OFF, end, 4):
        word = int.from_bytes(exe[off:off + 4], "little")
        if (word >> 26) != 0x12 or (word & (1 << 25)):
            continue
        rs = (word >> 21) & 31
        if rs in (0, 2, 4, 6, 8):
            continue
        found.append((LOAD + (off - FILE_OFF), word))
    return found


def detail(key: tuple) -> str:
    if key[0] == "command":
        _kind, real, name, sf, lm, mx, vec, cv = key
        return (
            f"{name} opcode=0x{real:02x} sf={sf} lm={lm} "
            f"mx={mx} v={vec} cv={cv}"
        )
    return str(key[1])


def render(
    counts: dict[str, Counter],
    odd: list[tuple[int, int]],
    suspect: list[tuple[int, int]],
) -> str:
    lines = [
        "# GTE operations",
        "",
        "Counts are a raw bit mask over each aligned word in the text",
        "image, from the load address through `0x800987c4`. Capstone is",
        "not used. A GTE command is a word whose bits 31-26 are `0x12`",
        "and whose bit 25 is set. The low 25 bits follow the psx-spx",
        "command layout: opcode in bits 0-5, `lm` in bit 10, `cv` in",
        "bits 13-14, `v` in bits 15-16, `mx` in bits 17-18, and `sf` in",
        "bit 19. `mfc2`, `cfc2`, `mtc2`, and `ctc2` count the `rd` field.",
        "`lwc2` and `swc2` count the `rt` field.",
        "",
        "game is every GAME tag. libgte is every function tagged libgte.",
        "other is every remaining span, including untagged code.",
        "",
        "The body at `0x80066c2c` (through `0x80066c54`) loads VXY0 and",
        "VZ0, executes RTPS (`0x4a180001`), reads SZ3, and stores SXY2.",
        "`tools/sdk_names.txt` has `RotTrans` at `0x8008c71c` and no",
        "`RotTransPers` symbol. Callers of this body are `0x800183e4`",
        "and `0x8003be98`. The command test counts this body.",
        "",
    ]
    if suspect:
        owners = sorted({owner for _addr, _word, owner in suspect})
        listed = ", ".join(f"`{name}`" for name in owners)
        lines.extend([
            f"{len(suspect)} command words have `mx`, `v`, or `cv` set on an opcode",
            f"other than MVMVA. They sit in {listed}. GUESS: those words are",
            "data in the span, not executed commands. The mask still counts them.",
            "",
        ])
    for bucket in ("game", "libgte", "other"):
        lines.append(f"## {bucket}")
        lines.append("")
        lines.append("| op | register or command | count |")
        lines.append("|---|---|---:|")
        rows = counts[bucket]
        if not rows:
            lines.append("| none | 0 | 0 |")
        for key, count in sorted(rows.items(), key=lambda item: (item[0][0], detail(item[0]))):
            lines.append(f"| {key[0]} | {detail(key)} | {count} |")
        lines.append("")
    if suspect:
        lines.append("## non-MVMVA commands with mx, v, or cv set")
        lines.append("")
        lines.append("| address | word | span |")
        lines.append("|---|---|---|")
        for addr, word, owner in suspect:
            lines.append(f"| `0x{addr:08x}` | `0x{word:08x}` | {owner} |")
        lines.append("")
    if odd:
        lines.append("## opcode 0x12, bit 25 clear, rs not a move")
        lines.append("")
        lines.append("These words are not commands and are not counted above.")
        lines.append("")
        lines.append("| address | word |")
        lines.append("|---|---|")
        for addr, word in odd:
            lines.append(f"| `0x{addr:08x}` | `0x{word:08x}` |")
        lines.append("")
    return "\n".join(lines)


def main() -> int:
    if not EXE.is_file():
        print(f"missing {EXE}", file=sys.stderr)
        return 1
    if not TEXT.is_file():
        print(f"missing {TEXT}", file=sys.stderr)
        return 1
    exe = EXE.read_bytes()
    who = groups()
    ranges = spans()
    counts = {"libgte": Counter(), "game": Counter(), "other": Counter()}
    for start, end, _name in ranges:
        bucket = who.get(start, "other")
        counts[bucket].update(count_words(words(exe, start, end)))
    odd = odd_cop2(exe)
    suspect = suspect_commands(exe, ranges)
    OUT.write_text(render(counts, odd, suspect), encoding="utf-8", newline="\n")
    print(f"wrote {OUT}")
    for bucket, rows in counts.items():
        commands = sum(count for key, count in rows.items() if key[0] == "command")
        print(bucket, sum(rows.values()), "ops", commands, "commands", len(rows), "kinds")
    pers = count_words(words(exe, ROTTRANSPERS, 0x80066C54))
    pers_cmds = sum(count for key, count in pers.items() if key[0] == "command")
    print(f"rottranspers {ROTTRANSPERS:#x} commands {pers_cmds}")
    return 0 if pers_cmds else 1


if __name__ == "__main__":
    sys.exit(main())
