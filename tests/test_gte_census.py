# SPDX-License-Identifier: GPL-3.0-or-later
"""The GTE command count uses a raw bit mask, not the census decoder."""

import bisect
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

    @unittest.skipUnless(EXE.is_file(), "owner EXE absent")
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

    @unittest.skipUnless(EXE.is_file() and CENSUS.TEXT.is_file(), "owner EXE or splat text absent")
    def test_reachable_command_count(self):
        exe = EXE.read_bytes()
        ranges = CENSUS.spans()
        starts = [start for start, _end, _name in ranges]

        def func_at(addr):
            index = bisect.bisect_right(starts, addr) - 1
            if index < 0:
                return None
            start, end, _name = ranges[index]
            if start <= addr < end:
                return start
            return None

        edges = {}
        for start, end, _name in ranges:
            edges[start] = set()
            off = FILE_OFF + (start - LOAD)
            for addr in range(start, end, 4):
                word = struct.unpack_from("<I", exe, off + (addr - start))[0]
                opcode = word >> 26
                if opcode not in (2, 3):
                    continue
                dest = ((word & 0x3FFFFFF) << 2) | 0x80000000
                callee = func_at(dest)
                if callee is not None and callee != start:
                    edges[start].add(callee)
        seen = set()
        stack = [func_at(0x8007F9F8)]
        while stack:
            current = stack.pop()
            if current in seen or current is None:
                continue
            seen.add(current)
            stack.extend(edges[current])
        tool = CENSUS.reachable_funcs(exe, ranges)
        self.assertEqual(tool, seen)
        reachable_cmds = []
        all_cmds = []
        for start, end, _name in ranges:
            off = FILE_OFF + (start - LOAD)
            for addr in range(start, end, 4):
                word = struct.unpack_from("<I", exe, off + (addr - start))[0]
                if independent_command(word) is None:
                    continue
                all_cmds.append(addr)
                if start in seen:
                    reachable_cmds.append(addr)
        self.assertEqual(len(all_cmds), 91)
        self.assertEqual(len(reachable_cmds), 51)
        self.assertNotIn(0x8007F23C, reachable_cmds)
        self.assertIn(0x8006EC84, reachable_cmds)
        doc = (ROOT / "docs" / "gte_ops.md").read_text(encoding="utf-8")
        self.assertIn("0x8007f23c", doc)
        self.assertIn("REACHABLE-INDIRECT", doc)
        self.assertIn("0x8006d87c", doc)
        self.assertIn("| DATA |", doc)


if __name__ == "__main__":
    unittest.main()
