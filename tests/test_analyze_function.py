# SPDX-License-Identifier: GPL-3.0-or-later
import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("am3d_analyze", ROOT / "tools" / "analyze_function.py")
ANALYZE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ANALYZE)


class AnalyzeFunctionTests(unittest.TestCase):
    def test_jal_target(self):
        target = 0x80011DA0
        word = (3 << 26) | ((target >> 2) & 0x03FFFFFF)
        self.assertEqual(ANALYZE.jal_target(word, 0x80042490), target)

    def test_calls_in_range(self):
        target = 0x8008C23C
        word = (3 << 26) | ((target >> 2) & 0x03FFFFFF)
        code = (0).to_bytes(4, "little") + word.to_bytes(4, "little")
        self.assertEqual(ANALYZE.calls_in(code, 0x80010000), [(0x80010004, target)])


if __name__ == "__main__":
    unittest.main()
