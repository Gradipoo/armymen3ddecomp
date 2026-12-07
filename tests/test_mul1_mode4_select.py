# SPDX-License-Identifier: GPL-3.0-or-later
"""Owner EXE words for the original 2 Players mode-4 store."""

import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "disc" / "SLUS_004.91"
TEXT_OFF = 0x800


def va_off(load: int, va: int) -> int:
    return TEXT_OFF + (va - load)


class Mul1Mode4SelectTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        if not EXE.is_file():
            raise unittest.SkipTest("owner EXE absent")
        cls.data = EXE.read_bytes()
        if cls.data[:8] != b"PS-X EXE":
            raise unittest.SkipTest("not a PS-X EXE")
        cls.load = struct.unpack_from("<I", cls.data, 0x18)[0]

    def word(self, va: int) -> int:
        off = va_off(self.load, va)
        return struct.unpack_from("<I", self.data, off)[0]

    def test_two_players_object_points_at_fun_8005ecb0(self) -> None:
        self.assertEqual(self.word(0x800B465C), 0x8005ECB0)

    def test_fun_8005ecb0_stores_mode_4(self) -> None:
        # addiu v0, zero, 4
        self.assertEqual(self.word(0x8005ECC0), 0x24020004)
        # sw v0, -0x7e0(s0)
        self.assertEqual(self.word(0x8005ECC4), 0xAE02F820)

    def test_two_players_label(self) -> None:
        off = va_off(self.load, 0x800C38F4)
        raw = self.data[off : off + 10]
        self.assertEqual(raw.split(b"\x00", 1)[0], b"2 Players")

    def test_no_sw_offset_948(self) -> None:
        text = self.data[TEXT_OFF:]
        for index in range(0, len(text) - 4, 4):
            word = struct.unpack_from("<I", text, index)[0]
            if (word >> 26) == 0x2B and (word & 0xFFFF) == 0x0948:
                self.fail(f"sw 0x948 at {self.load + index:#x}")


if __name__ == "__main__":
    unittest.main()
