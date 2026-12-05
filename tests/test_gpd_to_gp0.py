# SPDX-License-Identifier: GPL-3.0-or-later
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


TOOL = Path(__file__).resolve().parents[1] / "tools" / "pcsx" / "gpd_to_gp0.py"
VRAM_BYTES = 1024 * 512 * 2


def packet(kind, payload=b""):
    return struct.pack("<I", (kind << 24) | (len(payload) // 4)) + payload


class GpuDumpCheckpoint(unittest.TestCase):
    def test_vsync_stops_before_control_write_at_same_gp0_offset(self):
        start = bytes([0xA5]) * VRAM_BYTES
        first = struct.pack("<I", 0xE1000200)
        second = struct.pack("<I", 0xE1000000)
        draw_origin = struct.pack("<I", 0x0503C000)
        next_origin = struct.pack("<I", 0x05000000)
        dump = b"PSXGPUDUMPv1r1\0\0" + b"".join((
            packet(0, struct.pack("<III", 0xA0000000, 0, 0x02000400) + start),
            packet(0, first),
            packet(1, draw_origin),
            packet(2, bytes(8)),
            packet(1, next_origin),
            packet(0, second),
            packet(2, bytes(8)),
        ))
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "fixture.gpd"
            source.write_bytes(dump)
            command = [sys.executable, str(TOOL), str(source), str(root / "frame")]

            subprocess.run([*command, "--through-vsync", "1"], check=True, capture_output=True)
            self.assertEqual((root / "frame.gp0").read_bytes(), first)
            self.assertEqual((root / "frame.gp1").read_text(), "1 0x0503c000\n")
            self.assertEqual((root / "frame-start.vram").read_bytes(), start)

            subprocess.run(command, check=True, capture_output=True)
            self.assertEqual((root / "frame.gp0").read_bytes(), first + second)
            self.assertEqual((root / "frame.gp1").read_text(), "1 0x0503c000\n1 0x05000000\n")

            missing = subprocess.run([*command, "--through-vsync", "3"], capture_output=True)
            self.assertNotEqual(missing.returncode, 0)
            self.assertIn(b"only 2 VSync records", missing.stderr)
