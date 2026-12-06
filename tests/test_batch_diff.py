# SPDX-License-Identifier: GPL-3.0-or-later
"""Translator differential for the tier-2 function batch."""

import importlib.util
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "disc" / "SLUS_004.91"

SPEC = importlib.util.spec_from_file_location("am3d_batch_diff", ROOT / "tools" / "batch_diff.py")
BATCH = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = BATCH
SPEC.loader.exec_module(BATCH)


class BatchDiffTests(unittest.TestCase):
    def test_negative_control_mutated_expectation(self):
        self.assertTrue(BATCH.negative_control())

    def test_case_catalog_matches_tier2(self):
        self.assertEqual(len(BATCH.TIER2), 9)
        for addr in BATCH.TIER2:
            cases = BATCH.cases_for(addr)
            self.assertGreaterEqual(len(cases), 1, hex(addr))

    def test_case_catalog_matches_tier3(self):
        self.assertEqual(len(BATCH.TIER3), 5)
        self.assertEqual(BATCH.TIER3[3], 0x80071F54)
        clear_cases = BATCH.cases_for(0x80071F54)
        self.assertEqual([case.name for case in clear_cases], ["clear-32-blocks"])
        self.assertGreaterEqual(len(clear_cases[0].checks), 32 * 8)
        for addr in BATCH.TIER3:
            self.assertGreaterEqual(len(BATCH.cases_for(addr)), 1, hex(addr))

    def test_case_catalog_matches_tier8(self):
        self.assertEqual(
            list(BATCH.TIER8),
            [0x80018AEC, 0x80038B00, 0x80011DA0, 0x80039C44, 0x80018C28, 0x800216E0],
        )
        for addr in BATCH.TIER8:
            self.assertGreaterEqual(len(BATCH.cases_for(addr)), 1, hex(addr))

    def test_tier3_translator_matches_readable(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        results = BATCH.run_tier3(EXE, ROOT / "build" / "batch-tier3-diff" / "pytest")
        self.assertEqual(len(results), 5)
        for row in results:
            with self.subTest(address=row.address):
                self.assertTrue(row.translator_ok, f"0x{row.address:08x} {row.notes}")
                self.assertEqual(row.cop_insn, 0)

    def test_tier8_translator_matches_readable(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        results = BATCH.run_tier8(EXE, ROOT / "build" / "batch-tier8-diff" / "pytest")
        self.assertEqual(len(results), 6)
        for row in results:
            with self.subTest(address=row.address):
                self.assertTrue(row.translator_ok, f"0x{row.address:08x} {row.notes}")
                self.assertEqual(row.cop_insn, 0)

    def test_tier2_translator_matches_readable(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        results = BATCH.run_all(EXE, ROOT / "build" / "batch-tier2-diff" / "pytest")
        for row in results:
            with self.subTest(address=row.address):
                self.assertTrue(row.translator_ok, f"0x{row.address:08x} {row.notes}")

    def test_tier2_wrong_wrapper_reports_mismatch(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        translator, image, starts = BATCH.load_image(EXE)
        addr = 0x8007FDCC
        body, _size, cops, _un = BATCH.translate_body(addr, image, translator, starts)
        self.assertEqual(cops, 0)
        out = ROOT / "build" / "batch-tier2-diff" / "negative"
        # Build a driver whose native path expects v0+1 on the first case.
        out.mkdir(parents=True, exist_ok=True)
        (out / "cpu.h").write_text(BATCH.PILOT.cpu_header(), encoding="utf-8")
        fn_path = BATCH.PILOT.write_fn(out, addr, body)
        main_src = (
            BATCH.mem_support()
            + f"""
extern "C" void F_{addr:08x}(CPU *c);
int main(void) {{
  batch_mem_clear();
  uint32_t a0 = 5u;
  uint32_t nv = (uint32_t)am3d::exe::call_8007fdcc((int32_t)a0);
  CPU c;
  memset(&c, 0, sizeof c);
  c.r[4] = a0;
  c.r[29] = 0x80100000u;
  F_{addr:08x}(&c);
  uint32_t wrong = nv + 1u;
  if (c.r[2] == wrong) return 0;
  return 1;
}}
"""
        )
        cpp = ROOT / "components" / "exe" / f"call_{addr:08x}.cpp"
        binary = BATCH.PILOT.compile_driver(out, "diff_negative", BATCH.driver_bindings(addr), main_src, [fn_path], [cpp])
        self.assertIsNotNone(binary)
        ran = BATCH.PILOT.run_bin(binary, [])
        self.assertEqual(ran.returncode, 1, "wrong expectation must not match translator")


if __name__ == "__main__":
    unittest.main()
