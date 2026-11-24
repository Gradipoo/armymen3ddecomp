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


def _bodies(exe: bytes, ranges: list[tuple[int, int, str]]) -> dict[int, list[int]]:
    return {start: words(exe, start, end) for start, end, _name in ranges}


def _refs(exe: bytes, data: list[int], starts: set[int]) -> list[int]:
    """Function starts this body forms, stores, jalrs, or loads from a slot."""
    found: list[int] = []
    count = len(data)
    for index, word in enumerate(data):
        if (word >> 26) != 0x0F:
            continue
        reg = (word >> 16) & 31
        hi = word & 0xFFFF
        for step in range(1, 8):
            if index + step >= count:
                break
            formed = data[index + step]
            opcode = formed >> 26
            if ((formed >> 21) & 31) != reg:
                continue
            if opcode not in (0x09, 0x0D):
                break
            field = formed & 0xFFFF
            signed = field - 0x10000 if field & 0x8000 else field
            if opcode == 0x09:
                addr = ((hi << 16) + signed) & 0xFFFFFFFF
            else:
                addr = ((hi << 16) | field) & 0xFFFFFFFF
            dest = (formed >> 16) & 31
            if addr in starts:
                found.append(addr)
            for follow in range(index + step + 1, min(count, index + step + 12)):
                use = data[follow]
                use_op = use >> 26
                if ((use >> 16) & 31) == dest and use_op in (0x0F, 0x09, 0x0D):
                    break
                if use_op == 0x23 and ((use >> 21) & 31) == dest:
                    disp = use & 0xFFFF
                    if disp & 0x8000:
                        disp -= 0x10000
                    slot = (addr + disp) & 0xFFFFFFFF
                    off = FILE_OFF + (slot - LOAD)
                    if 0 <= off <= len(exe) - 4 and off % 4 == 0:
                        pointed = int.from_bytes(exe[off:off + 4], "little")
                        if pointed in starts:
                            found.append(pointed)
                if use_op in (0x28, 0x29, 0x2B) and ((use >> 16) & 31) == dest and addr in starts:
                    found.append(addr)
                if use_op == 0 and (use & 0x3F) == 9 and ((use >> 21) & 31) == dest and addr in starts:
                    found.append(addr)
            break
    return found


def indirect_funcs(exe: bytes, ranges: list[tuple[int, int, str]], direct: set[int]) -> set[int]:
    """Functions reached by a formed pointer, a pointer load, or jal/j from those."""
    starts = {start for start, _end, _name in ranges if LOAD <= start < TEXT_END}
    bodies = _bodies(exe, ranges)
    edges = direct_callees(exe, ranges)
    found: set[int] = set()
    frontier = set(direct)
    changed = True
    guard = 0
    while changed and guard < 30:
        guard += 1
        changed = False
        for func in list(frontier):
            for target in _refs(exe, bodies.get(func, []), starts):
                if target not in direct and target not in found:
                    found.add(target)
                    frontier.add(target)
                    changed = True
            if func in found:
                for nxt in edges.get(func, ()):
                    if nxt not in direct and nxt not in found:
                        found.add(nxt)
                        frontier.add(nxt)
                        changed = True
    return found


def is_data_word(data: list[int], index: int, item: tuple) -> bool:
    """Non-MVMVA field junk, or an unknown opcode, with no cop2 move within 8 words."""
    if item[1] in OPCODES and item[1] == 0x12:
        return False
    if item[1] in OPCODES and item[5] == 0 and item[6] == 0 and item[7] == 0:
        return False
    for step in range(max(0, index - 8), min(len(data), index + 9)):
        if step == index:
            continue
        other = classify(data[step])
        if other is not None and other[0] != "command":
            return False
    return True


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
    command_lines: list[str],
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
        f"The text holds {command_total} command words. Every one is listed",
        "below. REACHABLE-DIRECT means a `jal` or `j` chain from",
        f"`entry_point` (`0x{ENTRY:08x}`) reaches the function, including a",
        "jump into its body. REACHABLE-INDIRECT means a reached function",
        "forms, stores, or loads the address, or `jalr`s a constant target,",
        "and later `jal` or `j` edges are followed from there.",
        f"{command_reach} words are REACHABLE-DIRECT. {outside_note}",
        "",
        "`func_8007F04C` is REACHABLE-INDIRECT. `entry_point` calls",
        "`0x800251f8`, which forms `0x80022c1c`. That calls `0x8006eeb8`,",
        "which forms `0x80064420`, which calls `0x8006f12c`, which jumps to",
        "`0x8007f178` inside `func_8007F04C`. The three direct callers",
        "`0x8003412c`, `0x80043260`, and `0x80044864` are themselves unreached.",
        "The three command words there have cop2 moves beside them.",
        "",
        "`func_80066DAC` has no `jal`, `j`, pointer word, or lui/addiu of",
        "its address. One word, the GPF at `0x80066de8`, sits in an",
        "instruction stream (`mtc2` before it, `mfc2` after it) and is",
        "UNREACHED. The other seven are DATA: `mx`, `v`, or `cv` is set on",
        "a non-MVMVA opcode, or the opcode is not in the psx-spx list",
        "(`0x18` at `0x8006d87c`), and no cop2 move is within 8 words.",
        "Two of them repeat: `0x4b4ebe10` has the same neighbors",
        "`0x00132c2c` and `0x39633718` at `0x800696a0` and `0x80069d9c`.",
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
        "## All command words",
        "",
        "| address | command | function | class |",
        "|---|---|---|---|",
        *command_lines,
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
    indirect = indirect_funcs(exe, ranges, reached)
    counts = {"libgte": Counter(), "game": Counter(), "other": Counter()}
    command_total = 0
    command_reach = 0
    outside_by_name: Counter = Counter()
    odd_field_outside = 0
    other_rows: list[str] = []
    command_lines: list[str] = []
    class_count: Counter = Counter()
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
            if is_data_word(data, index, item):
                label = "DATA"
            elif start in reached:
                label = "REACHABLE-DIRECT"
            elif start in indirect:
                label = "REACHABLE-INDIRECT"
            else:
                label = "UNREACHED"
            class_count[label] += 1
            command_lines.append(
                f"| `0x{addr:08x}` | {detail(item)} | `{name}` | {label} |"
            )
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
    outside_note = (
        f"Classes: {class_count['REACHABLE-DIRECT']} REACHABLE-DIRECT, "
        f"{class_count['REACHABLE-INDIRECT']} REACHABLE-INDIRECT, "
        f"{class_count['UNREACHED']} UNREACHED, "
        f"{class_count['DATA']} DATA."
    )
    OUT.write_text(
        render(
            counts, odd, suspect, other_rows,
            command_total, command_reach, outside_note, command_lines,
        ),
        encoding="utf-8",
        newline="\n",
    )
    print(f"wrote {OUT}")
    print(f"commands {command_total} reachable {command_reach} {dict(class_count)}")
    for bucket, rows in counts.items():
        commands = sum(count for key, count in rows.items() if key[0] == "command")
        print(bucket, sum(rows.values()), "ops", commands, "commands", len(rows), "kinds")
    pers = count_words(words(exe, ROTTRANSPERS, 0x80066C54))
    pers_cmds = sum(count for key, count in pers.items() if key[0] == "command")
    print(f"rottranspers {ROTTRANSPERS:#x} commands {pers_cmds}")
    return 0 if pers_cmds else 1


if __name__ == "__main__":
    sys.exit(main())
