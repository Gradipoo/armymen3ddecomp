# SPDX-License-Identifier: GPL-3.0-or-later
"""The file-layer entries the oracle entered are splat functions."""

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ENTRIES = (
    0x800741B8,
    0x8007466C,
    0x800749A0,
    0x80074A90,
    0x80074BD4,
    0x80074DA8,
    0x80075198,
    0x8007538C,
)


def symbol_addrs():
    found = set()
    for line in (ROOT / "config" / "symbol_addrs.txt").read_text().splitlines():
        if "= 0x" not in line or "type:func" not in line:
            continue
        found.add(int(line.split("= 0x", 1)[1].split(";", 1)[0], 16))
    return found


def glabels():
    text = (ROOT / "build" / "splat" / "asm" / "text.s").read_text(
        encoding="utf-8", errors="replace"
    )
    label = re.compile(r"^glabel\s+(\S+)")
    vram = re.compile(r"/\*\s+[0-9A-Fa-f]+\s+([0-9A-Fa-f]+)")
    lines = text.splitlines()
    found = set()
    for index, line in enumerate(lines):
        if not label.match(line):
            continue
        for follow in lines[index + 1:index + 8]:
            match = vram.search(follow)
            if match:
                found.add(int(match.group(1), 16))
                break
    return found


class CdEntryTest(unittest.TestCase):
    def test_symbol_file_lists_the_entries(self):
        have = symbol_addrs()
        for addr in ENTRIES:
            self.assertIn(addr, have, hex(addr))

    def test_splat_glabels_match_the_entries(self):
        path = ROOT / "build" / "splat" / "asm" / "text.s"
        if not path.is_file():
            self.skipTest("splat text is local")
        have = glabels()
        for addr in ENTRIES:
            self.assertIn(addr, have, hex(addr))


if __name__ == "__main__":
    unittest.main()
