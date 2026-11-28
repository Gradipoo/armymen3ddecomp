# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "am3d_function_batch", ROOT / "tools" / "function_batch.py")
BATCH = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BATCH)


def words(*values: int) -> bytes:
    return b"".join(value.to_bytes(4, "little") for value in values)


def jr_ra() -> int:
    return (31 << 21) | 8


def nop() -> int:
    return 0


def beq() -> int:
    return 4 << 26


def jal(target: int) -> int:
    return (3 << 26) | ((target >> 2) & 0x03FFFFFF)


LEAF = words(nop(), jr_ra(), nop())
BRANCH = words(beq(), jr_ra(), nop())


class SelectTests(unittest.TestCase):
    def test_excludes_implemented_and_listed_addresses(self):
        rows = [
            (0x80010000, 12, "FUN_80010000"),
            (0x80010020, 12, "FUN_80010020"),
            (0x80010040, 12, "FUN_80010040"),
        ]
        seed = 0x80010000
        bodies = {
            0x80010000: words(jal(0x80010020), jal(0x80010040), jr_ra(), nop()),
            0x80010020: LEAF,
            0x80010040: LEAF,
        }
        callees = {0x80010000: [0x80010020, 0x80010040]}
        selected = BATCH.select_rows(
            rows, bodies, callees, {0x80010020}, {0x80010040}, {}, seeds=(seed,))
        by_addr = {row["address"]: row for row in selected}
        self.assertEqual(by_addr["0x80010020"]["classification"], "skipped")
        self.assertEqual(by_addr["0x80010020"]["reason"], "implemented")
        self.assertEqual(by_addr["0x80010040"]["reason"], "excluded")
        self.assertEqual(BATCH.counts(selected)["accepted"], 0)

    def test_skips_branch_unnamed_call_and_duplicate(self):
        rows = [
            (0x80020000, 16, "SEED"),
            (0x80020020, 12, "BRANCH"),
            (0x80020040, 12, "UNNAMED"),
            (0x80020060, 12, "KEEP"),
            (0x80020080, 12, "DUP"),
            (0x800200A0, 12, "OFF"),
        ]
        bodies = {
            0x80020000: words(jal(0x80020020), jal(0x80020040), jal(0x80020060), jal(0x80020080)),
            0x80020020: BRANCH,
            0x80020040: words(jal(0x80030000), jr_ra(), nop()),
            0x80020060: LEAF,
            0x80020080: LEAF,
            0x800200A0: LEAF,
        }
        callees = {
            0x80020000: [0x80020020, 0x80020040, 0x80020060, 0x80020080],
        }
        selected = BATCH.select_rows(
            rows, bodies, callees, set(), set(), {0x8007FDCC: "abs"}, seeds=(0x80020000,))
        by_addr = {row["address"]: row for row in selected}
        self.assertEqual(by_addr["0x80020020"]["reason"], "unknown-branch")
        tier2 = BATCH.select_rows(
            rows, bodies, callees, set(), set(), {0x8007FDCC: "abs"},
            seeds=(0x80020000,), tier=2, max_accepted=10,
        )
        tier2_by = {row["address"]: row for row in tier2}
        self.assertEqual(tier2_by["0x80020020"]["classification"], "readable-candidate")
        self.assertEqual(tier2_by["0x80020020"]["reason"], "branch")
        self.assertEqual(by_addr["0x80020040"]["reason"], "unnamed-call")
        self.assertEqual(by_addr["0x80020060"]["classification"], "readable-candidate")
        self.assertEqual(by_addr["0x80020080"]["reason"], "duplicate-of-80020060")
        self.assertEqual(by_addr["0x800200a0"]["reason"], "off-path")
        self.assertEqual(BATCH.counts(selected)["accepted"], 1)

    def test_named_sdk_call_stays_a_candidate(self):
        rows = [
            (0x80030000, 12, "SEED"),
            (0x80030020, 12, "WRAP"),
        ]
        bodies = {
            0x80030000: words(jal(0x80030020), jr_ra(), nop()),
            0x80030020: words(jal(0x8007FDCC), jr_ra(), nop()),
        }
        callees = {0x80030000: [0x80030020]}
        selected = BATCH.select_rows(
            rows, bodies, callees, set(), set(), {0x8007FDCC: "abs"}, seeds=(0x80030000,))
        by_addr = {row["address"]: row for row in selected}
        self.assertEqual(by_addr["0x80030020"]["classification"], "readable-candidate")

    def test_missing_exe_exits_with_an_error(self):
        proc = subprocess.run(
            [sys.executable, str(ROOT / "tools" / "function_batch.py"),
             "--exe", str(ROOT / "build" / "disc" / "missing-SLUS")],
            capture_output=True, text=True, check=False)
        self.assertEqual(proc.returncode, 1)
        self.assertIn("PS-X EXE not found", proc.stderr)


if __name__ == "__main__":
    unittest.main()
