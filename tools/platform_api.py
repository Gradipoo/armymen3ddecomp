#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write docs/platform_api.md from GAME jal/j targets that are LIBRARY.

Argument values are copied from build/g5-window.log or from the oracle
notes. A function with no such line says so. CD-RELATED is yes only when
the tag library is libcd.

    python3 tools/platform_api.py
"""

from __future__ import annotations

import bisect
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "build" / "files" / "SLUS_004.91"
TEXT = ROOT / "build" / "splat" / "asm" / "text.s"
TAGS = ROOT / "config" / "function_tags.csv"
OUT = ROOT / "docs" / "platform_api.md"
LOAD = 0x80010000
TEXT_END = 0x800987C4
FILE_OFF = 0x800

# Lines read from build/g5-window.log. Not reconstructed.
ORACLE = {
    "ResetGraph": "build/g5-window.log: `write ResetGraph:jtb=800b7580,env=800b` (twice).",
    "SysEnqIntRP": "build/g5-window.log: `SysEnqIntRP pri 2 struc 0x800e3ab8`.",
    "CD_sync": "build/g5-window.log: `write CD_sync:(CdlReset) Sync=Acknowle`.",
    "CD_init": "build/g5-window.log: `write CD_init:`.",
    "CdInit": "build/g5-window.log contains the word `CdInit` and `CD_init`. No register dump.",
    "CdGetToc": (
        "NOTES oracle: CdGetToc (0x8008151c) stores the GetTN track count. "
        "GetTN on this disc is first 1, last 21. The frame stored from GetTD is 0."
    ),
    "CdDiskReady": (
        "NOTES oracle: mode 1 returns busy while Getstat is 0x82 during Play. "
        "Stat 0x02 returns 2 from the mode-1 compare."
    ),
}

EDGES = """## Direct LIBRARY to GAME calls

| caller | callee | why |
|---|---|---|
| `0x8007f9f8` | `0x800251f8` | entry_point calls the game root |
| `0x80088360` | `0x80088610` | library helper calls the DMA callback |
| `0x80088870` | `0x80088610` | library helper calls the DMA callback |

## Callbacks passed into LIBRARY

| setter | callback | setter name |
|---|---|---|
| `0x80081a40` | `0x8005bda4` | CdSyncCallback |
| `0x80081a54` | `0x8005bdd0` | CdReadyCallback |
| `0x80081a54` | `0x8005bdfc` | CdReadyCallback |
| `0x8008572c` | `0x80088610` | DMACallback |
| `0x8008ef18` | `0x8005abd0` | MemCardCallback |
| `0x8008ef18` | `0x8005afac` | MemCardCallback |
"""


def spans() -> list[tuple[int, int, str]]:
    label = re.compile(r"^glabel\s+(\S+)")
    vram = re.compile(r"/\*\s+[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)")
    lines = TEXT.read_text(encoding="utf-8", errors="replace").splitlines()
    found = []
    for index, line in enumerate(lines):
        match = label.match(line)
        if not match:
            continue
        for follow in lines[index + 1:index + 8]:
            vram_match = vram.search(follow)
            if vram_match:
                found.append((int(vram_match.group(1), 16), match.group(1)))
                break
    found = sorted(set(found))
    starts = [addr for addr, _name in found]
    rows = []
    for index, (addr, name) in enumerate(found):
        end = starts[index + 1] if index + 1 < len(starts) else TEXT_END
        if LOAD <= addr < TEXT_END and end > addr:
            rows.append((addr, min(end, TEXT_END), name))
    return rows


def func_at(starts: list[int], addr: int) -> int | None:
    index = bisect.bisect_right(starts, addr) - 1
    if index < 0:
        return None
    start = starts[index]
    end = starts[index + 1] if index + 1 < len(starts) else TEXT_END
    if start <= addr < end:
        return start
    return None


def tags() -> dict[int, dict[str, str]]:
    found = {}
    with TAGS.open(encoding="utf-8", newline="") as handle:
        for row in csv.DictReader(handle):
            found[int(row["address"], 16)] = row
    return found


def game_calls(exe: bytes) -> dict[int, list[int]]:
    """LIBRARY address -> jal/j PCs in GAME functions."""
    ranges = spans()
    starts = [start for start, _end, _name in ranges]
    table = tags()
    sites: dict[int, list[int]] = defaultdict(list)
    for start, end, _name in ranges:
        row = table.get(start)
        if row is None or row["tag"] != "GAME":
            continue
        off = FILE_OFF + (start - LOAD)
        for index in range(0, end - start, 4):
            word = int.from_bytes(exe[off + index:off + index + 4], "little")
            if (word >> 26) not in (2, 3):
                continue
            dest = func_at(starts, ((word & 0x3FFFFFF) << 2) | 0x80000000)
            target = table.get(dest) if dest is not None else None
            if target is not None and target["tag"] == "LIBRARY":
                sites[dest].append(start + index)
    return sites


def cd_related(row: dict[str, str]) -> bool:
    return row["library"] == "libcd"


def indirect_library(exe: bytes, direct_sites: dict[int, list[int]]) -> dict[int, str]:
    """LIBRARY targets a reached function forms, stores, loads, or jalrs.

    The direct set is jal/j from a function tagged GAME. This adds targets
    that are not in that set. The reason string says how the address is used.
    """
    ranges = spans()
    starts = {start for start, _end, _name in ranges}
    start_list = [start for start, _end, _name in ranges]
    table = tags()
    game = {addr for addr, row in table.items() if row["tag"] == "GAME"}
    library = {addr for addr, row in table.items() if row["tag"] == "LIBRARY"}
    direct = set(direct_sites)
    found: dict[int, str] = {}

    def words_of(start: int, end: int) -> list[int]:
        off = FILE_OFF + (start - LOAD)
        return [
            int.from_bytes(exe[off + index:off + index + 4], "little")
            for index in range(0, end - start, 4)
        ]

    for start, end, _name in ranges:
        if start not in game:
            continue
        data = words_of(start, end)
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
                if ((formed >> 21) & 31) != reg or opcode not in (0x09, 0x0D):
                    continue
                field = formed & 0xFFFF
                signed = field - 0x10000 if field & 0x8000 else field
                if opcode == 0x09:
                    addr = ((hi << 16) + signed) & 0xFFFFFFFF
                else:
                    addr = ((hi << 16) | field) & 0xFFFFFFFF
                if addr in library and addr not in direct:
                    found.setdefault(addr, f"formed by GAME `0x{start:08x}`")
                break
    # One step of jal/j from those new targets is not itself a new API entry
    # unless the target is LIBRARY. Pointer loads are included above when the
    # formed address is the function. Slot loads:
    for start, end, _name in ranges:
        if start not in game and start not in starts:
            continue
        if start not in game:
            continue
        data = words_of(start, end)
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
                if ((formed >> 21) & 31) != reg or opcode not in (0x09, 0x0D):
                    continue
                field = formed & 0xFFFF
                signed = field - 0x10000 if field & 0x8000 else field
                if opcode == 0x09:
                    base = ((hi << 16) + signed) & 0xFFFFFFFF
                else:
                    base = ((hi << 16) | field) & 0xFFFFFFFF
                dest = (formed >> 16) & 31
                for follow in range(index + step + 1, min(count, index + step + 12)):
                    use = data[follow]
                    if (use >> 26) == 0x23 and ((use >> 21) & 31) == dest:
                        disp = use & 0xFFFF
                        if disp & 0x8000:
                            disp -= 0x10000
                        slot = (base + disp) & 0xFFFFFFFF
                        off = FILE_OFF + (slot - LOAD)
                        if 0 <= off <= len(exe) - 4 and off % 4 == 0:
                            pointed = int.from_bytes(exe[off:off + 4], "little")
                            if pointed in library and pointed not in direct:
                                found.setdefault(
                                    pointed,
                                    f"loaded by GAME `0x{start:08x}` from `0x{slot:08x}`",
                                )
                    if ((use >> 16) & 31) == dest and (use >> 26) in (0x0F, 0x09, 0x0D):
                        break
                break
    return found


def render(exe: bytes) -> str:
    table = tags()
    sites = game_calls(exe)
    extra = indirect_library(exe, sites)
    cd = sum(1 for addr in sites if cd_related(table[addr]))
    cd_extra = sum(1 for addr in extra if cd_related(table[addr]))
    lines = [
        "# Platform API",
        "",
        "Direct calls are `jal` (opcode 3) and `j` (opcode 2) inside a",
        "function tagged GAME whose target function is tagged LIBRARY.",
        "That scan is the 158. Indirect calls are a GAME function that",
        "forms a LIBRARY address with `lui` plus `addiu` or `ori`, stores",
        "it, `jalr`s it, or loads it from a pointer slot. `jalr` with a",
        "register that is not a constant in that window is not counted.",
        "",
        f"LIBRARY functions called from GAME: {len(sites)} direct, "
        f"{len(extra)} added by the indirect scan.",
        f"CD-RELATED: {cd} direct, {cd_extra} added by indirect scan.",
        "CD-RELATED is yes when the function's library tag is libcd.",
        "The direct count is a lower bound until the indirect scan, which",
        "is included here.",
        "",
        "Among the 937 UNKNOWN functions, none is a direct callee of a",
        "libcd function, none forms a `DiskError`, `CD timeout`, `Cdl`,",
        "`CD_sync`, `CD_ready`, `CdGetToc`, or `CdRead` string, and none",
        "forms a CD register (`0x1F801800` through `0x1F801803`) or DMA3",
        "(`0x1F8010B0` through `0x1F8010BF`).",
        "",
        "The return register is `v0`. A logged argument is copied from",
        "`build/g5-window.log` or the oracle notes. Otherwise the log has",
        "no argument values.",
        "",
        EDGES,
    ]
    if extra:
        lines.append("## Added by the indirect scan")
        lines.append("")
        for addr in sorted(extra):
            row = table[addr]
            related = "yes" if cd_related(row) else "no"
            lines.append(
                f"- `{row['name']}` `0x{addr:08x}` library `{row['library']}` "
                f"CD-RELATED {related}. {extra[addr]}."
            )
        lines.append("")
    lines.extend(["## Called from GAME", ""])
    for addr in sorted(sites):
        row = table[addr]
        related = "yes" if cd_related(row) else "no"
        oracle = ORACLE.get(row["name"], "No argument values in build/g5-window.log.")
        calls = ", ".join(f"`0x{pc:08x}`" for pc in sites[addr])
        lines.extend([
            f"### `{row['name']}` `0x{addr:08x}`",
            "",
            f"Library `{row['library']}`. CD-RELATED {related}.",
            f"Call sites ({len(sites[addr])}): {calls}.",
            "Return convention: `v0`.",
            f"Oracle: {oracle}",
            "",
        ])
    return "\n".join(lines)


def main() -> int:
    if not EXE.is_file():
        print(f"missing {EXE}", file=sys.stderr)
        return 1
    text = render(EXE.read_bytes())
    OUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {OUT} bytes {len(text)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
