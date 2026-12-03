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
    def generate(self, words: tuple[int, ...],
                 starts: tuple[int, ...] = (BASE,)) -> subprocess.CompletedProcess[str]:
        payload = struct.pack(f"<{len(words)}I", *words)
        header = bytearray(0x800)
        header[:8] = b"PS-X EXE"
        struct.pack_into("<4I", header, 0x10, BASE, 0, BASE, len(payload))
        exe = self.work / "synthetic.exe"
        exe.write_bytes(header + payload)
        catalog = self.work / "catalog.csv"
        catalog.write_text("address\n" + "".join(f"0x{addr:08x}\n" for addr in starts),
                           encoding="utf-8")
        return subprocess.run(
            [sys.executable, str(ROOT / "tools" / "recomp_program.py"),
             str(exe), str(catalog), str(self.work / "gen"), "2"],
            cwd=ROOT, capture_output=True, text=True, check=False,
        )

    def setUp(self):
        build = ROOT / "build"
        build.mkdir(exist_ok=True)
        work = tempfile.TemporaryDirectory(prefix="recomp-program-test-", dir=build)
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)

    def test_dispatch_contains_catalog_and_discovered_callee(self):
        result = self.generate((0x0C004004, 0, 0x03E00008, 0,
                                0x2402002A, 0x03E00008, 0))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("2 entries (1 catalog, 1 from other seeds and discovery)", result.stdout)
        source = (self.work / "gen" / "dispatch.cpp").read_text(encoding="utf-8")
        self.assertIn("case 0x80010000u: return F_80010000;", source)
        self.assertIn("case 0x80010010u: return F_80010010;", source)
        self.assertIn("config.native_libgpu = false;", source)

    def test_generation_reports_untranslated_direct_target(self):
        result = self.generate((0x0C004400, 0, 0x03E00008, 0))
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unresolved direct target 0x80011000 at 0x80010000", result.stderr)
        self.assertFalse((self.work / "gen" / "dispatch.cpp").exists())

    def test_generation_checks_direct_call_after_indirect_return(self):
        # jalr a0 has a return link. Its continuation calls outside the image.
        result = self.generate((0x0080F809, 0, 0x0C004400, 0, 0x03E00008, 0))
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("unresolved direct target 0x80011000 at 0x80010008", result.stderr)

    def test_inline_jump_table_adds_local_jump_entries(self):
        words = (
            0x3C0F8001, 0x25EF001C,           # lui/addiu build the table base
            0x308A0004, 0x000A5040,           # andi/sll make an eight-byte stride
            0x014F5021, 0x01400008,           # addu/jr enter one of the slots
            0x24050001,                       # jr delay writes a1
            0x0800400B, 0x24060002,           # first jump and a2 delay write
            0x0800400D, 0x24060003,           # second jump and a2 delay write
            0x03E00008, 0x00A61021,           # first handler returns a1 + a2
            0x03E00008, 0x00A61021,           # second handler does the same
            0x03E00008, 0,                    # next function bounds the switch
        )
        result = self.generate(words, (BASE, BASE + 60))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("inline jump at 0x80010014: 2 slots", result.stdout)
        source = (self.work / "gen" / "functions_0.cpp").read_text(encoding="utf-8")
        self.assertIn("case 0x8001001cu: goto L_8001001c;", source)
        self.assertIn("case 0x80010024u: goto L_80010024;", source)
