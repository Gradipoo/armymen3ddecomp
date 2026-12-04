# SPDX-License-Identifier: GPL-3.0-or-later

import os
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = 0x80010000


class RecompProgramTest(unittest.TestCase):
    def write_image(self, words, starts, *, entry=BASE, gp=0, stack=0, offset=0):
        payload = struct.pack(f"<{len(words)}I", *words)
        header = bytearray(0x800)
        header[:8] = b"PS-X EXE"
        struct.pack_into("<4I", header, 0x10, entry, gp, BASE, len(payload))
        struct.pack_into("<2I", header, 0x30, stack, offset)
        exe = self.work / "synthetic.exe"
        exe.write_bytes(header + payload)
        catalog = self.work / "catalog.csv"
        catalog.write_text("address\n" + "".join(f"0x{addr:08x}\n" for addr in starts),
                           encoding="utf-8")
        return exe, catalog

    def generate(self, words: tuple[int, ...],
                 starts: tuple[int, ...] = (BASE,)) -> subprocess.CompletedProcess[str]:
        exe, catalog = self.write_image(words, starts)
        return subprocess.run(
            [sys.executable, str(ROOT / "tools" / "recomp_program.py"),
             str(exe), str(catalog), str(self.work / "gen"), "2"],
            cwd=ROOT, capture_output=True, text=True, check=False,
        )

    def setUp(self):
        build = ROOT / "build"
        build.mkdir(exist_ok=True)
        # Workspace providers can write sidecar files while cleaning build trees.
        work = tempfile.TemporaryDirectory(prefix="recomp-program-test-", dir=build,
                                           ignore_cleanup_errors=True)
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

    def test_split_chunk_dispatches_to_the_next_start(self):
        result = self.generate(
            (0x27BDFFE8, 0x24020001, 0x27BD0018, 0x03E00008, 0),
            (BASE, BASE + 8),
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        source = "".join(
            path.read_text(encoding="utf-8")
            for path in sorted((self.work / "gen").glob("functions_*.cpp"))
        )
        self.assertIn("am3d_dispatch(c, 0x80010008u);", source)
        prefix, _, tail = source.partition("void F_80010008")
        self.assertTrue(tail)
        self.assertIn("am3d_dispatch(c, 0x80010008u);", prefix)
        self.assertNotIn("am3d_dispatch(c, 0x80010008u);", tail)

    def test_cold_probe_uses_header_entry_and_registers(self):
        gp, stack, offset = 0x01234567, 0x801fff00, 0x98
        # The entry adds gp and sp, stores at sp, and reads it back in the
        # return delay slot. The load address itself has a break.
        exe, catalog = self.write_image(
            (0x0000000D, 0, 0x039D2021, 0xAFA40000, 0x03E00008, 0x8FA20000),
            (BASE, BASE + 8),
            entry=BASE + 8, gp=gp, stack=stack, offset=offset,
        )
        build = self.work / "build"
        configure = ["cmake", "-S", str(ROOT), "-B", str(build),
                     f"-DAM3D_RECOMP_EXE={exe}", f"-DAM3D_RECOMP_CATALOG={catalog}",
                     f"-DPython3_EXECUTABLE={sys.executable}"]
        if shutil.which("ninja"):
            configure.extend(["-G", "Ninja"])
        result = subprocess.run(configure, cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        env = os.environ.copy()
        env.pop("AM3D_DISC", None)
        env.pop("AM3D_RECOMP_BOOT_STEPS", None)
        result = subprocess.run(
            ["cmake", "--build", str(build), "--config", "Release", "--parallel", "2",
             "--target", "am3d_run_recomp_boot_probe"],
            cwd=ROOT, capture_output=True, text=True, env=env,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("boot entry=0x80010008", result.stdout)
        self.assertIn(f"boot entry returned steps=4 v0=0x{gp + stack + offset:08x}", result.stdout)

        run = ["cmake", "--build", str(build), "--config", "Release",
               "--target", "am3d_run_recomp_boot_probe"]
        result = subprocess.run(run, cwd=ROOT, capture_output=True, text=True,
                                env={**env, "AM3D_RECOMP_BOOT_STEPS": "1"})
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("boot stopped steps=2", result.stderr)

        raw_track = bytearray(19 * 2352)
        descriptor = 17 * 2352 + 24
        raw_track[descriptor:descriptor + 7] = b"\x01CD001\x01"
        track = self.work / "local track.bin"
        track.write_bytes(raw_track)
        cue = self.work / "local.cue"
        cue.write_text('FILE "local track.bin" BINARY\n'
                       '  TRACK 01 MODE2/2352\n'
                       '    INDEX 01 00:00:01\n', encoding="ascii")
        env["AM3D_DISC"] = str(cue)
        result = subprocess.run(run, cwd=ROOT, capture_output=True, text=True, env=env)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("boot entry returned steps=4", result.stdout)

        raw_track[descriptor] = 0
        track.write_bytes(raw_track)
        result = subprocess.run(run, cwd=ROOT, capture_output=True, text=True, env=env)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("could not mount the original data track", result.stdout + result.stderr)

        exe.write_bytes(exe.read_bytes() + b"changed")
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools" / "recomp_boot_probe.py"), str(exe),
             str(build / "recomp-program" / "image.sha256"), str(build / "unused-probe")],
            cwd=ROOT, capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 2)
        self.assertIn("the executable differs from the image used for translation", result.stderr)
