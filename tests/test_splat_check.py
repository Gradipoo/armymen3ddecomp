# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import unittest
from pathlib import Path


def load_tool():
    path = Path(__file__).resolve().parents[1] / "tools" / "splat_check.py"
    spec = importlib.util.spec_from_file_location("am3d_splat_check", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


TOOL = load_tool()


class SplatCheckTest(unittest.TestCase):
    def test_header_word_and_text_comment(self):
        header = TOOL.parse_asm('.word 0x8007F9F8\n', True)
        self.assertEqual(header, bytes.fromhex("f8f90780"))
        text = TOOL.parse_asm("    /* 800 80010000 003B0B80 */  lb $t3, 0x3B00($zero)\n", False)
        self.assertEqual(text, bytes.fromhex("003b0b80"))
        short = TOOL.parse_asm("    /* 701E0 8007F9E0 */ .short 0x0030\n", False)
        self.assertEqual(short, bytes.fromhex("3000"))


if __name__ == "__main__":
    unittest.main()
