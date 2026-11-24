#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Re-check function tags against the executable.

GAME spans come from splat glabel boundaries in build/splat/asm/text.s.
Hardware and cop2 scans use Capstone, not the project's instruction decoder.
A LIBRARY jal or j to a GAME address must be named in docs/platform_api.md.

    python3 tools/lib_boundary_check.py
"""

from __future__ import annotations

import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TAGS = ROOT / "config" / "function_tags.csv"
EXE = ROOT / "build" / "files" / "SLUS_004.91"
TEXT = ROOT / "build" / "splat" / "asm" / "text.s"
API = ROOT / "docs" / "platform_api.md"
VENV = ROOT / "build" / "venv" / "bin" / "python"
LOAD = 0x80010000
FILE_BASE = 0x800
TEXT_END = 0x800987C4
TAGS_ALLOWED = {"LIBRARY", "GAME", "UNKNOWN"}
LIBS = {
    "libcd", "libcard", "libapi", "libgpu", "libgte", "libetc", "libsnd",
    "libspu", "libc", "bios_stub", "other", "",
}
COP2 = {"mfc2", "mtc2", "cfc2", "ctc2", "lwc2", "swc2", "cop2"}
GLABEL = re.compile(r"^glabel\s+(\S+)")
VRAM = re.compile(r"/\*\s+[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)")


def _need_capstone():
    try:
        import capstone
    except ImportError:
        import os
        if os.environ.get("AM3D_CAPSTONE_TRIED") != "1" and VENV.is_file():
            os.environ["AM3D_CAPSTONE_TRIED"] = "1"
            os.execv(str(VENV), [str(VENV), __file__, *sys.argv[1:]])
        raise SystemExit("capstone is not installed; build/venv has it")
    return capstone


def load_tags() -> list[dict[str, str]]:
    with TAGS.open(encoding="utf-8", newline="") as handle:
        return list(csv.DictReader(handle))


def glabel_addresses(text: str) -> list[int]:
    lines = text.splitlines()
    found: list[int] = []
    for index, line in enumerate(lines):
        if not GLABEL.match(line):
            continue
        for follow in lines[index + 1:index + 8]:
            match = VRAM.search(follow)
            if match:
                found.append(int(match.group(1), 16))
                break
    return sorted(set(found))


def span_end(start: int, bounds: list[int]) -> int:
    for bound in bounds:
        if bound > start:
            return bound
    if start < TEXT_END:
        return TEXT_END
    raise ValueError(f"no end for 0x{start:08x}")


def hardware_hits(md, data: bytes, start: int) -> list[str]:
    hits: list[str] = []
    for insn in md.disasm(data, start):
        if insn.mnemonic in COP2:
            hits.append(f"0x{insn.address:08x} {insn.mnemonic} {insn.op_str}")
        if insn.mnemonic == "lui":
            imm = insn.op_str.split(",")[-1].strip().lower()
            if imm in {"0x1f80", "0xa0", "0xb0", "0xc0"}:
                hits.append(f"0x{insn.address:08x} {insn.mnemonic} {insn.op_str}")
    return hits


def direct_calls(md, data: bytes, start: int) -> list[int]:
    calls: list[int] = []
    for insn in md.disasm(data, start):
        if insn.mnemonic in {"jal", "j"}:
            try:
                calls.append(int(insn.op_str, 16))
            except ValueError:
                continue
    return calls


def main() -> int:
    capstone = _need_capstone()
    problems: list[str] = []
    rows = load_tags()
    if not rows:
        problems.append("no tags")
    seen: set[int] = set()
    unknown = 0
    for row in rows:
        try:
            addr = int(row["address"], 16)
        except (KeyError, ValueError):
            problems.append(f"bad address {row}")
            continue
        if addr in seen:
            problems.append(f"duplicate 0x{addr:08x}")
        seen.add(addr)
        tag = row.get("tag", "")
        library = row.get("library", "")
        confidence = row.get("confidence", "")
        evidence = row.get("evidence", "")
        if tag not in TAGS_ALLOWED:
            problems.append(f"0x{addr:08x} bad tag {tag}")
        if library not in LIBS:
            problems.append(f"0x{addr:08x} bad library {library}")
        if confidence not in {"high", "med", "low"}:
            problems.append(f"0x{addr:08x} bad confidence")
        if not evidence.strip():
            problems.append(f"0x{addr:08x} missing evidence")
        if tag == "GAME" and library:
            problems.append(f"0x{addr:08x} GAME has library {library}")
        if tag == "LIBRARY" and not library:
            problems.append(f"0x{addr:08x} LIBRARY missing library")
        if tag == "UNKNOWN":
            unknown += 1
            if evidence.strip() in {"", "unknown"}:
                problems.append(f"0x{addr:08x} UNKNOWN without a reason")
    if not EXE.is_file() or not TEXT.is_file():
        problems.append("need build/files/SLUS_004.91 and build/splat/asm/text.s")
        _report(problems, unknown, 0)
        return 1
    exe = EXE.read_bytes()
    bounds = glabel_addresses(TEXT.read_text(encoding="utf-8", errors="replace"))
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_LITTLE_ENDIAN)
    game = {int(row["address"], 16) for row in rows if row["tag"] == "GAME"}
    edges: list[tuple[int, int]] = []
    for row in rows:
        addr = int(row["address"], 16)
        if not FILE_BASE <= 0x800 + (addr - LOAD) < len(exe):
            continue
        if addr < LOAD or addr >= TEXT_END:
            continue
        end = span_end(addr, bounds)
        data = exe[0x800 + (addr - LOAD):0x800 + (end - LOAD)]
        if row["tag"] == "GAME":
            hits = hardware_hits(md, data, addr)
            if hits:
                problems.append(f"GAME 0x{addr:08x} touches hardware: {hits[0]}")
        if row["tag"] == "LIBRARY":
            for target in direct_calls(md, data, addr):
                if target in game:
                    edges.append((addr, target))
    api = API.read_text(encoding="utf-8") if API.is_file() else ""
    for src, dst in edges:
        if f"0x{src:08x}" not in api or f"0x{dst:08x}" not in api:
            problems.append(f"LIBRARY 0x{src:08x} calls GAME 0x{dst:08x} and platform_api.md does not list it")
    _report(problems, unknown, len(edges))
    return 1 if problems else 0


def _report(problems: list[str], unknown: int, edges: int) -> None:
    print(f"unknown {unknown}")
    print(f"library_to_game {edges}")
    if problems:
        print(f"problems {len(problems)}")
        for item in problems:
            print(f"error: {item}")
    else:
        print("lib boundary ok")


if __name__ == "__main__":
    sys.exit(main())
