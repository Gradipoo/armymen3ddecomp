# SPDX-License-Identifier: GPL-3.0-or-later
"""The GTE command count uses a raw bit mask, not the census decoder."""

import importlib.util
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "files" / "SLUS_004.91"
LOAD = 0x80010000
FILE_OFF = 0x800
# lwc2 VXY0, lwc2 VZ0, nop, nop, RTPS, nop, mfc2 SZ3, swc2 SXY2.
ROTTRANSPERS = 0x80066C2C
ROTTRANSPERS_END = 0x80066C54
RTPS_AT = 0x80066C3C


def load(name):
    path = ROOT / "tools" / name
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


CENSUS = load("gte_census.py")


def text_word(exe: bytes, addr: int) -> int:
    off = FILE_OFF + (addr - LOAD)
    return struct.unpack_from("<I", exe, off)[0]


def independent_command(word: int) -> tuple | None:
    """psx-spx command fields. This is not tools/gte_census.py."""
    if (word >> 26) != 0x12 or (word & (1 << 25)) == 0:
        return None
    low = word & 0x1FFFFFF
    return (
        low & 0x3F,
        (low >> 19) & 1,
        (low >> 10) & 1,
        (low >> 17) & 3,
        (low >> 15) & 3,
        (low >> 13) & 3,
    )


def independent_commands(exe: bytes, start: int, end: int) -> list[tuple]:
    found = []
    for addr in range(start, end, 4):
        item = independent_command(text_word(exe, addr))
        if item is not None:
            found.append(item)
    return found


class GteCommandTest(unittest.TestCase):
    def test_rtps_word_fields(self):
        word = 0x4A180001
        self.assertEqual(independent_command(word), (0x01, 1, 0, 0, 0, 0))
        kind = CENSUS.classify(word)
        self.assertEqual(kind[0], "command")
        self.assertEqual(kind[1:], (0x01, "RTPS", 1, 0, 0, 0, 0))

    def test_bit25_clear_is_not_a_command(self):
        self.assertIsNone(independent_command(0x480A9800))
        self.assertEqual(CENSUS.classify(0x480A9800), ("mfc2", 19))

    def test_rottranspers_has_commands(self):
        exe = EXE.read_bytes()
        raw = text_word(exe, RTPS_AT)
        fields = independent_command(raw)
        self.assertEqual(fields, (0x01, 1, 0, 0, 0, 0))
        found = independent_commands(exe, ROTTRANSPERS, ROTTRANSPERS_END)
        self.assertGreater(len(found), 0)
        counted = CENSUS.count_words(CENSUS.words(exe, ROTTRANSPERS, ROTTRANSPERS_END))
        census_cmds = [
            (key[1], key[3], key[4], key[5], key[6], key[7])
            for key, count in counted.items()
            if key[0] == "command"
            for _ in range(count)
        ]
        self.assertEqual(sorted(census_cmds), sorted(found))
        self.assertGreater(len(census_cmds), 0)


if __name__ == "__main__":
    unittest.main()
