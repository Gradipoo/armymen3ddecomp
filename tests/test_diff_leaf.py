# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "am3d_diff_leaf", ROOT / "tools" / "diff_leaf.py")
DIFF = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(DIFF)


class DiffLeafTests(unittest.TestCase):
    def test_placement_leaf_matches_native(self):
        DIFF.run_case("80030dac", None)

    def test_add_leaf_matches_native(self):
        DIFF.run_case("80030ba4", None)

    def test_integrate_matches_native(self):
        DIFF.run_case("80019074", None)

    def test_trans_matrix_matches_native(self):
        DIFF.run_case("8008c29c", None)

    def test_local_exe_words_when_present(self):
        exe = ROOT / "build" / "disc" / "SLUS_004.91"
        if not exe.is_file():
            self.skipTest("local executable is not present")
        for name, case in DIFF.CASES.items():
            found = DIFF.exe_words(exe, case["address"], len(case["words"]))
            self.assertEqual(found, case["words"], name)
