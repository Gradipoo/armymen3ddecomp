# SPDX-License-Identifier: GPL-3.0-or-later
"""Synthetic run of the static recompilation pilot.

The retail executable is optional. A missing file skips that case.
"""

import importlib.util
import io
import struct
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / "build" / "disc" / "SLUS_004.91"


def load_pilot():
    path = ROOT / "tools" / "recomp_pilot.py"
    spec = importlib.util.spec_from_file_location("am3d_recomp_pilot", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


PILOT = load_pilot()


def make_exe(path: Path) -> None:
    text = struct.pack("<4I", 0xAC850018, 0xAC86001C, 0x03E00008, 0xAC870020)
    blob = bytearray(0x800 + len(text))
    blob[0:8] = b"PS-X EXE"
    struct.pack_into("<IIII", blob, 0x10, 0x80010000, 0, 0x80010000, len(text))
    blob[0x800:] = text
    path.write_bytes(blob)


class RecompPilotTests(unittest.TestCase):
    def test_override_catalog_is_a_table(self):
        rows = PILOT.host_catalog()
        self.assertIn(0x8008ACAC, rows)
        self.assertIn(0x8008AD7C, rows)
        self.assertNotIn(0x8007AB9C, rows)
        self.assertNotIn(0x8007B170, rows)
        self.assertGreater(len(rows), 2)

    def test_submit_capture_window(self):
        words = PILOT.capture_window()
        self.assertEqual(len(words), 64)
        self.assertEqual(words[0], 0)
        self.assertEqual(words[7], 0x80139F54)
        self.assertEqual(words[63], 0x00000DE9)
        self.assertTrue(PILOT.load_from_a0_offset_zero(0x8C820000))
        self.assertTrue(PILOT.load_from_a0_offset_zero(0x8C830000))
        self.assertFalse(PILOT.load_from_a0_offset_zero(0x8C820004))
        self.assertFalse(PILOT.load_from_a0_offset_zero(0x8C620000))
        live, obj, a0_words = PILOT.global_capture()
        self.assertEqual(live, 0x80137E2C)
        self.assertEqual(
            obj,
            [
                0x00000000, 0x00001000, 0x00000000, 0x0F90FC68,
                0xF0700000, 0x0000FC68, 0x0003B640, 0x0001EBAF,
                0x00000CF2, 0x00000000, 0x00000000, 0x00000000,
                0x00000000, 0x0000FF01, 0xFFFFFFFF, 0xFFFFFFFF,
            ],
        )
        self.assertEqual(
            a0_words,
            [
                0x8013A48C, 0x00580270, 0x00080028, 0x001D0000,
                0xB1860000, 0x0040026C, 0x00080018, 0x00190005,
            ],
        )
        planted = PILOT.submit_main(words, 0x801FFFF0, live, obj, a0_words)
        self.assertIn("0x800a8468u", planted)
        self.assertIn("0x80137e2cu", planted)
        self.assertIn("0xb1860000u", planted)
        self.assertIn("obj_words[16]", planted)
        self.assertNotIn("capture-ptr", planted)
        if PILOT.GLOBAL_JSONL.is_file():
            wide = PILOT.global_ptr_window()
            self.assertEqual(len(wide), 80)
            self.assertEqual(wide[:16], obj)
            self.assertEqual(wide[0xC0 // 4], 0)
            wide_planted = PILOT.submit_main(words, 0x801FFFF0, live, wide, a0_words)
            self.assertIn("obj_words[80]", wide_planted)
            self.assertIn("mark_covered(0x80137e2cu, 320u);", wide_planted)
            self.assertNotIn("320uu", wide_planted)
            self.assertIn("0x80137e20u", wide_planted)
        if PILOT.ACTOR_JSONL.is_file():
            actor = PILOT.actor_window()
            self.assertEqual(len(actor), 128)
            self.assertEqual(actor[0], 0x801393B4)
            self.assertEqual(actor[0x1B8 // 4], 0)
            self.assertEqual(actor[127], 0x80139240)
            self.assertNotIn(0x8013A10C, actor)
            actor_planted = PILOT.submit_main(words, 0x801FFFF0, live, wide if PILOT.GLOBAL_JSONL.is_file() else obj, a0_words, actor)
            self.assertIn("actor_words[128]", actor_planted)
            self.assertIn("mark_covered(0x80139f54u, 512u);", actor_planted)
            self.assertIn("0x801393b4u", actor_planted)
            self.assertNotIn("0x8013a10cu", actor_planted)
            self.assertIn("obj_words[80]" if PILOT.GLOBAL_JSONL.is_file() else "obj_words[16]", actor_planted)

    def test_full_image_fixture_does_not_plant(self):
        if not PILOT.FULL_RAM.is_file():
            self.skipTest("full image absent")
        state = PILOT.full_state()
        self.assertEqual(state["pc"], 0x800216E0)
        self.assertEqual(state["gpr"][4], 0x80139078)
        self.assertEqual(state["gpr"][29], 0x80010B4C)
        self.assertEqual(state["known"][30], 1)
        self.assertEqual(state["gpr"][30], 0x800A0000)
        self.assertEqual(len(state["cop2"]), 32)
        self.assertEqual(len(state["cop2c"]), 32)
        self.assertEqual(state["live"], 0x80137E2C)
        body = (
            "  c->r[2] = (uint32_t)(c->hi);\n"
            "  c->hi = c->r[4];\n"
            "  c->lo = c->r[5];\n"
            "  c->r[3] = (uint32_t)(c->lo);\n"
            "  am3d_sw(c, (c->r[29] + 160), c->r[30]);\n"
            "  c->r[30] = (uint32_t)(c->r[30] + c->r[4]);\n"
            "  taken = (uint32_t)(c->r[30] == c->r[4]);\n"
        )
        guarded = PILOT.guard_uncaptured(body)
        self.assertIn("am3d_get_hi(c)", guarded)
        self.assertIn("am3d_set_hi(c, c->r[4]);", guarded)
        self.assertIn("am3d_get_lo(c)", guarded)
        self.assertNotIn("(c->hi)", guarded)
        self.assertNotIn("(c->lo)", guarded)
        self.assertIn("am3d_sw(c, (c->r[29] + 160), am3d_get_fp(c));", guarded)
        self.assertIn("am3d_set_fp(c, (uint32_t)(am3d_get_fp(c) + c->r[4]));", guarded)
        self.assertIn("am3d_get_fp(c) == c->r[4]", guarded)
        main = PILOT.submit_full_main(state)
        self.assertIn("0x80010b4cu", main)
        self.assertIn("map_image", main)
        self.assertIn("gpr_known[30]", main)
        self.assertNotIn("0x801fff48", main)
        self.assertNotIn("window[64]", main)
        self.assertNotIn("capture-obj", main)
        self.assertNotIn("0x801ffff0", main)

    def test_synthetic_leaf_matches_native(self):
        stdout = io.StringIO()
        stderr = io.StringIO()
        with redirect_stdout(stdout), redirect_stderr(stderr):
            rc = PILOT.main(["--synthetic", "--output-dir", str(ROOT / "build" / "recomp-pilot")])
        self.assertEqual(rc, 0, stderr.getvalue())
        text = stdout.getvalue()
        self.assertIn("step3 execute pass", text)
        self.assertIn("step4 compare pass", text)
        self.assertIn("step5 native pass", text)
        self.assertIn("leaf compare pass", text)
        self.assertIn("gte pass", text)
        self.assertIn("mvmva_mac1=0x00000009", text)
        self.assertIn("z=0x00000003", text)

    def test_missing_exe_fails(self):
        stderr = io.StringIO()
        with redirect_stdout(io.StringIO()), redirect_stderr(stderr):
            rc = PILOT.main(["--exe", str(ROOT / "build" / "recomp-pilot" / "missing.exe")])
        self.assertNotEqual(rc, 0)
        self.assertIn("not found", stderr.getvalue())

    def test_wrong_hash_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "SLUS"
            make_exe(path)
            stderr = io.StringIO()
            with redirect_stdout(io.StringIO()), redirect_stderr(stderr):
                rc = PILOT.main(["--exe", str(path)])
        self.assertNotEqual(rc, 0)
        self.assertIn("hash", stderr.getvalue())

    def test_retail_exe_when_present(self):
        if not EXE.is_file():
            self.skipTest("EXE absent")
        stdout = io.StringIO()
        stderr = io.StringIO()
        with redirect_stdout(stdout), redirect_stderr(stderr):
            rc = PILOT.main(["--exe", str(EXE)])
        self.assertEqual(rc, 0, stderr.getvalue())
        text = stdout.getvalue()
        self.assertIn("hash=ok", text)
        self.assertIn("step5 native pass", text)
        self.assertIn("gte pass", text)
        self.assertIn("rsin compare pass", text)
        self.assertIn("step6 caller pass", text)
        self.assertIn("entered_before=1", text)
        self.assertIn("unresolved_before=1", text)
        self.assertIn("unresolved_after=0", text)
        self.assertIn("entered_after=9", text)
        self.assertIn("stop_kind=none", text)
        self.assertIn("mvmva_mac1=0x00000009", text)
        self.assertIn("mvmva=opcode-0x12", text)
        self.assertIn("rtps_sxy2=0x00200011", text)
        self.assertIn("step screen pass", text)
        self.assertIn(
            "matrix first=0x00001000,0x00000000,0xf6c3fc2c,0x0ec80000,0xfffff9e1 "
            "second=0x00000aaa,0x00000000,0x000006aa,0x00000000,0x00000aaa",
            text,
        )
        self.assertIn("step matrix pass", text)
        self.assertIn("screen model=0x8006946c", text)
        self.assertIn("a0_reg=sp", text)
        self.assertIn("a3=0x00000032", text)
        self.assertIn("vxy0=0xfffeffd5", text)
        self.assertIn("vz0=0x00000002", text)
        self.assertIn("screen model=0x8006d530", text)
        self.assertIn("a3=0x00000024", text)
        self.assertIn("vxy0=0xffff0018", text)
        self.assertIn("vz0=0x0000fffe", text)
        self.assertIn("rot0=0", text)
        self.assertIn("tr0=0", text)
        self.assertIn("of0=0", text)
        self.assertIn("c0=0x00001000", text)
        self.assertIn("c0=0x00000aaa", text)
        self.assertIn("c4=0xfffff9e1", text)
        self.assertIn("c4=0x00000aaa", text)
        self.assertIn("c7=0x00000200", text)
        self.assertIn("h=0x00000200", text)
        self.assertIn("ofx=0x00800000", text)
        self.assertIn("ofy=0x00d20000", text)
        self.assertIn("ofx=0x00c80000", text)
        self.assertIn("ofy=0x00db0000", text)
        self.assertIn("sxy2_0=0x00d00054", text)
        self.assertIn("sxy2_2=0x00d3006c", text)
        self.assertIn("sxy2_3=0x00d4006e", text)
        self.assertIn("sxy2_0=0x00d900d7", text)
        self.assertIn("sxy2_2=0x00d900c5", text)
        self.assertIn("sxy2_3=0x00db00c5", text)
        self.assertIn("returned=1", text)
        self.assertIn("mac0=-18", text)
        self.assertIn("blez=1", text)
        self.assertIn("mac0=36", text)
        self.assertIn("blez=0", text)
        self.assertIn("setup=seeded", text)
        self.assertIn("retail_frame=0", text)
        self.assertNotIn("matrix0=1", text)
        self.assertNotIn("h=0x00000000", text)
        self.assertNotIn("sxy=0", text)
        self.assertNotIn("vxy0=0x00000000", text)
        self.assertIn("0x8008acac", text)
        self.assertIn("0x8001910c", text)
        self.assertIn("unresolved_file=build/recomp-pilot/unresolved.txt", text)
        self.assertNotIn("stop_target=0x8008acac", text)
        runtime = (ROOT / "build" / "recomp-pilot" / "caller_after.cpp").read_text(encoding="utf-8")
        self.assertIn("kOverrides", runtime)
        self.assertIn("0x8008acacu", runtime)
        self.assertIn("0x8008ad7cu", runtime)
        self.assertNotIn("0x8006f7bc", runtime)
        lines = (ROOT / "build" / "recomp-pilot" / "unresolved.txt").read_text(encoding="utf-8").splitlines()
        self.assertTrue(any(line.endswith(" jal") and "0x8008acac" in line for line in lines))
        self.assertTrue(any(line == "0x80018f58 0x800272a4 jal" for line in lines))
        self.assertFalse(any("0x4a41e012" in line for line in lines))
        self.assertGreaterEqual(len(lines), 7)
        self.assertIn(
            "step submit pass entered=2 returned=0 uncovered=0x801fff9a",
            text,
        )
        self.assertIn("planted=1", text)
        self.assertIn("init=0", text)
        self.assertIn("fixture=capture", text)
        self.assertIn("obj=80", text)
        self.assertIn("actor=128", text)
        self.assertIn("kind=lw", text)
        self.assertIn("pc=0x8008c47c", text)
        self.assertIn("0x8008c46c", text)
        self.assertTrue(any(line == "0x8008c47c 0x801fff9a lw" for line in lines))
        self.assertFalse(any(line == "0x80021740 0x8013a10c lw" for line in lines))
        self.assertFalse(any(line == "0x80021718 0x80137eec lw" for line in lines))
        self.assertIn(
            "step image pass entered=17 returned=0 stop=scratch why=scratchpad "
            "target=0x1f800000 pc=0x8007f48c planted=0 init=0 bytes=2097152 "
            "entry=0x80010b4c sp=0x80010aa4 stores=88 store=0x80010b48 bug=0",
            text,
        )
        self.assertIn("fixture=ram", text)
        self.assertIn("0x8007f3c8", text)
        self.assertTrue(any(line == "0x8007f48c 0x1f800000 scratch" for line in lines))
        self.assertFalse(any(line.endswith(" 0x801fff9a fp") for line in lines))
