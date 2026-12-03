# SPDX-License-Identifier: GPL-3.0-or-later

import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = 0x80010000


class RecompProgramTest(unittest.TestCase):
    def generate(self, path: Path, target: int) -> subprocess.CompletedProcess[str]:
        # A direct call followed by a return. The callee is absent from the
        # catalog and returns 42 when the call points inside this fixture.
        words = (0x0C000000 | ((target >> 2) & 0x03FFFFFF), 0, 0x03E00008, 0,
                 0x2402002A, 0x03E00008, 0)
        payload = struct.pack("<7I", *words)
        header = bytearray(0x800)
        header[:8] = b"PS-X EXE"
        struct.pack_into("<4I", header, 0x10, BASE, 0, BASE, len(payload))
        exe = path / "synthetic.exe"
        exe.write_bytes(header + payload)
        catalog = path / "catalog.csv"
        catalog.write_text(f"address\n0x{BASE:08x}\n", encoding="utf-8")
        return subprocess.run(
            [sys.executable, str(ROOT / "tools" / "recomp_program.py"),
             str(exe), str(catalog), str(path / "gen"), "2"],
            cwd=ROOT, capture_output=True, text=True, check=False,
        )

    def setUp(self):
        build = ROOT / "build"
        build.mkdir(exist_ok=True)
        work = tempfile.TemporaryDirectory(prefix="recomp-program-test-", dir=build)
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)

    def test_dispatch_contains_catalog_and_discovered_callee(self):
        result = self.generate(self.work, BASE + 16)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("2 entries (1 catalog, 1 discovered)", result.stdout)
        source = (self.work / "gen" / "dispatch.cpp").read_text(encoding="utf-8")
        self.assertIn("case 0x80010000u: return F_80010000;", source)
        self.assertIn("case 0x80010010u: return F_80010010;", source)

    def test_generation_reports_untranslated_direct_target(self):
        result = self.generate(self.work, BASE + 0x1000)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unresolved direct target 0x80011000 at 0x80010000", result.stderr)
        self.assertFalse((self.work / "gen" / "dispatch.cpp").exists())
