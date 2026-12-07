# SPDX-License-Identifier: GPL-3.0-or-later
"""NCLIP MAC0 is the cross term of the three SXY words."""

import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def load():
    path = ROOT / "tools" / "render_nclip.py"
    spec = importlib.util.spec_from_file_location("render_nclip", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


NCLIP = load()


def word(sx: int, sy: int) -> int:
    return ((sy & 0xFFFF) << 16) | (sx & 0xFFFF)


class NclipMac0Test(unittest.TestCase):
    def test_positive_cross_is_not_a_constant_branch(self):
        # (0, 0), (16, 0), (0, 8): 16*8 = 128.
        mac0 = NCLIP.nclip_mac0(word(0, 0), word(16, 0), word(0, 8))
        self.assertEqual(mac0, 128)
        followed = NCLIP.follow_blez(mac0)
        self.assertFalse(followed["blez_taken"])
        self.assertIsNone(followed["primitive_stored"])
        self.assertIn("0x1f8003e0", followed["next_missing"])

    def test_negative_cross_returns_without_a_primitive(self):
        # (0, 0), (0, 8), (16, 0): -(16*8) = -128.
        mac0 = NCLIP.nclip_mac0(word(0, 0), word(0, 8), word(16, 0))
        self.assertEqual(mac0, -128)
        followed = NCLIP.follow_blez(mac0)
        self.assertTrue(followed["blez_taken"])
        self.assertFalse(followed["primitive_stored"])
        self.assertEqual(followed["control"], 0x8006F784)
        self.assertIsNone(followed["next_missing"])

    def test_zero_cross_is_taken(self):
        mac0 = NCLIP.nclip_mac0(word(0, 0), word(5, 5), word(10, 10))
        self.assertEqual(mac0, 0)
        self.assertTrue(NCLIP.follow_blez(mac0)["blez_taken"])

    def test_signed_halves(self):
        # SX0=-2, SY0=1, SX1=3, SY1=4, SX2=5, SY2=-6.
        mac0 = NCLIP.nclip_mac0(word(-2, 1), word(3, 4), word(5, -6))
        self.assertEqual(mac0, -56)

    def test_greensarge_words_are_not_invented(self):
        result = NCLIP.greensarge_nclip()
        self.assertIsNone(result["sxy0"])
        self.assertIsNone(result["sxy1"])
        self.assertIsNone(result["sxy2"])
        self.assertIsNone(result["mac0"])
        self.assertIsNone(result["blez_taken"])
        self.assertIsNone(result["primitive_stored"])
        self.assertEqual(result["sxy0_slot"], "a1+0x18")
        self.assertEqual(result["sxy1_slot"], "a1+0x10")
        self.assertEqual(result["sxy2_slot"], "a1+0x00")
        text = NCLIP.report_text()
        self.assertIn("mac0 unknown", text)
        self.assertIn("not decided", text)


if __name__ == "__main__":
    unittest.main()
