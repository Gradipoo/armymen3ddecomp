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

import bisect
import csv
import re
import sys
from collections import Counter, defaultdict, deque
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "build" / "files" / "SLUS_004.91"
TEXT = ROOT / "build" / "splat" / "asm" / "text.s"
TAGS = ROOT / "config" / "function_tags.csv"
OUT = ROOT / "docs" / "gte_ops.md"
LOAD = 0x80010000
TEXT_END = 0x800987C4
FILE_OFF = 0x800
ENTRY = 0x8007F9F8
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


def func_at(ranges: list[tuple[int, int, str]], addr: int) -> int | None:
    starts = [start for start, _end, _name in ranges]
    index = bisect.bisect_right(starts, addr) - 1
    if index < 0:
        return None
    start, end, _name = ranges[index]
    if start <= addr < end:
        return start
    return None


def direct_callees(exe: bytes, ranges: list[tuple[int, int, str]]) -> dict[int, set[int]]:
    """jal and j targets. jalr is not followed."""
    edges: dict[int, set[int]] = defaultdict(set)
    for start, end, _name in ranges:
        for word in words(exe, start, end):
            opcode = word >> 26
            if opcode not in (2, 3):
                continue
            dest = ((word & 0x3FFFFFF) << 2) | 0x80000000
            callee = func_at(ranges, dest)
            if callee is not None and callee != start:
                edges[start].add(callee)
    return edges


def reachable_funcs(exe: bytes, ranges: list[tuple[int, int, str]]) -> set[int]:
    """Functions reached from ENTRY by direct jal and j only."""
    edges = direct_callees(exe, ranges)
    start = func_at(ranges, ENTRY)
    if start is None:
        return set()
    seen: set[int] = set()
    queue: deque[int] = deque([start])
    while queue:
        current = queue.popleft()
        if current in seen:
            continue
        seen.add(current)
        queue.extend(edges[current] - seen)
    return seen


def command_evidence(data: list[int], index: int) -> str:
    for step in range(max(0, index - 3), min(len(data), index + 4)):
        if step == index:
            continue
        item = classify(data[step])
        if item is not None and item[0] != "command":
            return "near move"
    if index + 1 < len(data):
        nxt = data[index + 1]
        rs = (nxt >> 21) & 31
        rt = (nxt >> 16) & 31
        if (nxt >> 26) == 0x09 and rs == 29 and rt == 29:
            return "stack prologue"
    return "no nearby move"


def command_sites(exe: bytes, ranges: list[tuple[int, int, str]]) -> list[tuple[int, int, str]]:
    found = []
    for start, end, name in ranges:
        base = start
        for index, word in enumerate(words(exe, start, end)):
            item = classify(word)
            if item is not None and item[0] == "command":
                found.append((base + index * 4, start, name))
    return found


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
    suspect: list[tuple[int, int, str]],
    other_rows: list[str],
    command_total: int,
    command_reach: int,
    outside_note: str,
) -> str:
    lines = [
        "# GTE operations",
        "",
        "Counts are a raw bit mask over aligned text words. Capstone is",
        "not used. A GTE command is a word whose bits 31-26 are `0x12`",
        "and whose bit 25 is set. The low 25 bits follow the psx-spx",
        "command layout: opcode in bits 0-5, `lm` in bit 10, `cv` in",
        "bits 13-14, `v` in bits 15-16, `mx` in bits 17-18, and `sf` in",
        "bit 19. `mfc2`, `cfc2`, `mtc2`, and `ctc2` count the `rd` field.",
        "`lwc2` and `swc2` count the `rt` field.",
        "",
        f"The text holds {command_total} command words. A function is reachable",
        "when a direct `jal` or `j` chain from `entry_point`",
        f"(`0x{ENTRY:08x}`) reaches it. `jalr` is not followed.",
        f"{command_reach} command words sit in that closure. {outside_note}",
        "The tables below count only reachable functions. game is every",
        "reachable GAME tag. libgte is every reachable function tagged",
        "libgte. other is every remaining reachable span.",
        "",
        "The body at `0x80066c2c` loads VXY0 and VZ0, executes RTPS",
        "(`0x4a180001`), reads SZ3, and stores SXY2. It is outside the",
        "direct-call closure. The command test still counts that body.",
        "`tools/sdk_names.txt` has `RotTrans` at `0x8008c71c` and no",
        "`RotTransPers` symbol.",
        "",
        "## Untagged command words",
        "",
        "These are the command words whose function is not tagged GAME",
        "or libgte. `near move` means a cop2 move within three",
        "instructions. `stack prologue` means the next word is",
        "`addiu sp, sp, imm`. `func_8007F04C` is outside the closure.",
        "",
        "| address | function | in closure | evidence |",
        "|---|---|---|---|",
        *other_rows,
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
    reached = reachable_funcs(exe, ranges)
    counts = {"libgte": Counter(), "game": Counter(), "other": Counter()}
    command_total = 0
    command_reach = 0
    outside_by_name: Counter = Counter()
    odd_field_outside = 0
    other_rows: list[str] = []
    for start, end, name in ranges:
        bucket = who.get(start, "other")
        data = words(exe, start, end)
        for index, word in enumerate(data):
            item = classify(word)
            if item is None or item[0] != "command":
                continue
            command_total += 1
            addr = start + index * 4
            inside = start in reached
            if inside:
                command_reach += 1
            else:
                outside_by_name[name] += 1
                if item[1] != 0x12 and (item[5] or item[6] or item[7]):
                    odd_field_outside += 1
            if bucket == "other":
                other_rows.append(
                    f"| `0x{addr:08x}` | `{name}` | "
                    f"{'yes' if inside else 'no'} | {command_evidence(data, index)} |"
                )
        if start in reached:
            counts[bucket].update(count_words(data))
    odd = [item for item in odd_cop2(exe) if func_at(ranges, item[0]) in reached]
    suspect = [
        item for item in suspect_commands(exe, ranges)
        if func_at(ranges, item[0]) in reached
    ]
    dac = outside_by_name.get("func_80066DAC", 0)
    outside_note = (
        f"{command_total - command_reach} are outside it, "
        f"including {dac} in `func_80066DAC`. "
        f"{odd_field_outside} of those outside words set `mx`, `v`, or `cv` "
        "on an opcode other than MVMVA."
    )
    OUT.write_text(
        render(
            counts, odd, suspect, other_rows,
            command_total, command_reach, outside_note,
        ),
        encoding="utf-8",
        newline="\n",
    )
    print(f"wrote {OUT}")
    print(f"commands {command_total} reachable {command_reach}")
    for bucket, rows in counts.items():
        commands = sum(count for key, count in rows.items() if key[0] == "command")
        print(bucket, sum(rows.values()), "ops", commands, "commands", len(rows), "kinds")
    pers = count_words(words(exe, ROTTRANSPERS, 0x80066C54))
    pers_cmds = sum(count for key, count in pers.items() if key[0] == "command")
    print(f"rottranspers {ROTTRANSPERS:#x} commands {pers_cmds}")
    return 0 if pers_cmds else 1


if __name__ == "__main__":
    sys.exit(main())
