#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Rebuild the PS-X EXE from splat's assembly and compare it to the file.

The check walks the split files in ROM order: header, text, the data before
the copyright strings, that rodata, then the remaining data. It reads the
byte encodings splat wrote (instruction comments, .byte, .short, .word, and
.ascii). The GNU linker script groups sections by type, so it is not the
file image. This ROM-order rebuild is the hash check.

    python3 tools/splat_check.py
    python3 tools/splat_check.py --split
"""

from __future__ import annotations

import argparse
import hashlib
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
YAML = ROOT / "config" / "slus_004.91.yaml"
EXE = ROOT / "build" / "files" / "SLUS_004.91"
SPLAT_PYTHON = ROOT / "build" / "analysis" / "venv" / "bin" / "python"

# ROM order. The linker script does not use this order.
PARTS = (
    (ROOT / "build" / "splat" / "asm" / "header.s", 0x0, 0x800, True),
    (ROOT / "build" / "splat" / "asm" / "text.s", 0x800, 0x88FC4, False),
    (ROOT / "build" / "splat" / "asm" / "data" / "early.data.s", 0x88FC4, 0x8FC0C, False),
    (ROOT / "build" / "splat" / "asm" / "data" / "copyright.rodata.s", 0x8FC0C, 0x8FD20, False),
    (ROOT / "build" / "splat" / "asm" / "data" / "tail.data.s", 0x8FD20, 0xB6000, False),
)

WORD_COMMENT = re.compile(r"/\*\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)\s+\*/")
HEX_ONLY = re.compile(r"^\s*/\*\s+([0-9A-Fa-f]+)\s+\*/\s*$")
DIRECTIVE = re.compile(r"\.(byte|short|hword|word)\s+(0x[0-9A-Fa-f]+|-?\d+)")
ASCII = re.compile(r'\.ascii\s+"(.*)"\s*(?:/\*|$)')
SIZES = {"byte": 1, "short": 2, "hword": 2, "word": 4}


def unescape(text: str) -> bytes:
    out = bytearray()
    index = 0
    while index < len(text):
        if text[index] != "\\":
            out.append(ord(text[index]))
            index += 1
            continue
        mark = text[index + 1]
        if mark == "0":
            out.append(0)
            index += 2
        elif mark == "n":
            out.append(10)
            index += 2
        elif mark == "t":
            out.append(9)
            index += 2
        elif mark == "x":
            out.append(int(text[index + 2:index + 4], 16))
            index += 4
        else:
            out.append(ord(mark))
            index += 2
    return bytes(out)


def encode_number(kind: str, value: int) -> bytes:
    size = SIZES[kind]
    return (value & ((1 << (8 * size)) - 1)).to_bytes(size, "little")


def parse_asm(text: str, header: bool) -> bytes:
    out = bytearray()
    for line in text.splitlines():
        if header:
            ascii_line = ASCII.search(line)
            if ascii_line:
                out += unescape(ascii_line.group(1))
                continue
            number = DIRECTIVE.search(line)
            if number:
                out += encode_number(number.group(1), int(number.group(2), 0))
            continue
        word = WORD_COMMENT.search(line)
        if word and len(word.group(1)) % 2 == 0:
            out += bytes.fromhex(word.group(1))
            continue
        only = HEX_ONLY.match(line)
        if only and len(only.group(1)) % 2 == 0:
            out += bytes.fromhex(only.group(1))
            continue
        number = DIRECTIVE.search(line)
        if number:
            out += encode_number(number.group(1), int(number.group(2), 0))
    return bytes(out)


def rebuild() -> bytes:
    parts: list[bytes] = []
    for path, start, end, header in PARTS:
        if not path.is_file():
            raise FileNotFoundError(path)
        data = parse_asm(path.read_text(encoding="utf-8", errors="replace"), header)
        if len(data) != end - start:
            raise ValueError(f"{path.name} is {len(data)} bytes, expected {end - start}")
        parts.append(data)
    return b"".join(parts)


def split() -> None:
    if not SPLAT_PYTHON.is_file():
        raise FileNotFoundError(SPLAT_PYTHON)
    subprocess.run(
        [str(SPLAT_PYTHON), "-m", "splat", "split", str(YAML)],
        cwd=ROOT,
        check=True,
    )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Hash the splat rebuild against the PS-X EXE.")
    parser.add_argument("--split", action="store_true", help="Run splat before the hash check.")
    args = parser.parse_args(argv)
    try:
        if args.split:
            split()
        if not EXE.is_file():
            raise FileNotFoundError(EXE)
        built = rebuild()
        original = EXE.read_bytes()
        built_hash = hashlib.sha256(built).hexdigest()
        original_hash = hashlib.sha256(original).hexdigest()
        print(f"rebuilt {built_hash}")
        print(f"exe     {original_hash}")
        if built != original:
            print("error: rebuilt bytes differ", file=sys.stderr)
            return 1
        print(f"match {len(built)} bytes")
        return 0
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
