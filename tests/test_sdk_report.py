# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("am3d_sdk_report", ROOT / "tools" / "sdk_report.py")
REPORT = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(REPORT)


class SdkReportTests(unittest.TestCase):
    def setUp(self):
        self.items = REPORT.rows()
        self.by_addr = {item["address"]: item for item in self.items}

    def test_apply_matrix_sv_is_confirmed_libgte(self):
        row = self.by_addr["0x8008c23c"]
        self.assertEqual(row["sdk_name"], "ApplyMatrixSV")
        self.assertEqual(row["library"], "libgte")
        self.assertEqual(row["class"], "confirmed_sdk")
        self.assertEqual(row["size"], "92")
        self.assertEqual(row["status"], "verified")
        self.assertEqual(row["confidence"], "high")

    def test_rot_matrix_zyx_is_named_and_not_reconstructed(self):
        row = self.by_addr["0x8008ccdc"]
        self.assertEqual(row["sdk_name"], "RotMatrixZYX")
        self.assertEqual(row["library"], "libgte")
        self.assertEqual(row["class"], "confirmed_sdk")
        self.assertEqual(row["size"], "652")
        self.assertEqual(row["status"], "")

    def test_angle_wrapper_stays_game_code(self):
        row = self.by_addr["0x8007ab9c"]
        self.assertEqual(row["class"], "game")
        self.assertEqual(row["sdk_name"], "")

    def test_neighbors_include_the_rotation_family(self):
        names = []
        for item in self.items:
            addr = int(item["address"], 16)
            if 0x8008c23c <= addr < 0x8008c23c + 0x1000 and item["sdk_name"]:
                names.append(item["sdk_name"])
        self.assertIn("TransMatrix", names)
        self.assertIn("RotMatrixZYX", names)
        self.assertIn("SetRotMatrix", names)
