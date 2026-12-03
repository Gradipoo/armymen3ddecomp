# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import os
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VENV = ROOT / "build" / "venv" / "bin" / "python"
if "capstone" not in sys.modules:
    try:
        import capstone  # noqa: F401
    except ImportError:
        if os.environ.get("AM3D_CAPSTONE_TRIED") != "1" and VENV.is_file():
            os.environ["AM3D_CAPSTONE_TRIED"] = "1"
            os.execv(str(VENV), [str(VENV), "-m", "unittest", *sys.argv[1:]])


def load(name):
    path = ROOT / "tools" / name
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


CHECK = load("lib_boundary_check.py")


def word(value: int) -> bytes:
    return struct.pack("<I", value)


def scan(words: list[int]):
    capstone = CHECK._need_capstone()
    md = capstone.Cs(capstone.CS_ARCH_MIPS, capstone.CS_MODE_MIPS32 + capstone.CS_MODE_LITTLE_ENDIAN)
    data = b"".join(word(item) for item in words)
    return CHECK.memory_accesses(md, data, 0x80010000)


class AddressClassTest(unittest.TestCase):
    def test_classes(self):
        self.assertEqual(CHECK.address_class(0x1F800010), "scratchpad")
        self.assertEqual(CHECK.address_class(0x9F800010), "scratchpad")
        self.assertEqual(CHECK.address_class(0x1F800400), "gap")
        self.assertEqual(CHECK.address_class(0x1F801810), "io")
        self.assertEqual(CHECK.address_class(0xBF801810), "io")
        self.assertEqual(CHECK.address_class(0x1F802000), "expansion")
        self.assertEqual(CHECK.address_class(0xBFC00000), "bios_rom")
        self.assertEqual(CHECK.address_class(0x80000200), "kernel_table")
        self.assertIsNone(CHECK.address_class(0x80010000))

    @unittest.skipUnless("capstone" in sys.modules, "Capstone absent")
    def test_effective_address_classes(self):
        # lui a0, 0x1f80; sw v0, 0x10(a0)
        scratch = scan([0x3C041F80, 0xAC820010])
        self.assertEqual(scratch, [(0x80010004, "scratchpad", 0x1F800010)])
        # sw v0, 0x1810(a0) after the same lui
        io = scan([0x3C041F80, 0xAC821810])
        self.assertEqual(io, [(0x80010004, "io", 0x1F801810)])
        expansion = scan([0x3C041F80, 0xAC822000])
        self.assertEqual(expansion, [(0x80010004, "expansion", 0x1F802000)])
        # lui a0, 0xbfc0; lw v0, 0(a0)
        bios = scan([0x3C04BFC0, 0x8C820000])
        self.assertEqual(bios, [(0x80010004, "bios_rom", 0xBFC00000)])
        # lui a0, 0x8000; lw v0, 0x200(a0)
        kernel = scan([0x3C048000, 0x8C820200])
        self.assertEqual(kernel, [(0x80010004, "kernel_table", 0x80000200)])
        # ori builds the scratchpad end, then sw at -4 is still scratchpad
        end = scan([0x3C041F80, 0x34840400, 0xAC82FFFC])
        self.assertEqual(end, [(0x80010008, "scratchpad", 0x1F8003FC)])


if __name__ == "__main__":
    unittest.main()
