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
        self.assertIn("step6 caller pass", text)
        self.assertIn("0x8008acac", text)
        self.assertIn("0x8001910c", text)
