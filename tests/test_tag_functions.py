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


TAGS = load("tag_functions.py")
needs_owner_split = unittest.skipUnless(
    TAGS.EXE.is_file() and TAGS.TEXT.is_file(), "owner EXE or splat text absent"
)
needs_capstone = unittest.skipUnless("capstone" in sys.modules, "Capstone absent")


class TagFunctionTest(unittest.TestCase):
    def test_every_sdk_name_has_a_library(self):
        names = Path(__file__).resolve().parents[1].joinpath("tools/sdk_names.txt").read_text().splitlines()
        for line in names:
            line = line.strip()
            if not line:
                continue
            name = line.split(None, 1)[1]
            self.assertIsNotNone(TAGS.library_for(name), name)

    def test_prefixes_do_not_steal_neighbours(self):
        self.assertEqual(TAGS.library_for("StopCARD"), "libcard")
        self.assertEqual(TAGS.library_for("StSetRing"), "libcd")
        self.assertEqual(TAGS.library_for("StoreImage"), "libgpu")
        self.assertEqual(TAGS.library_for("ChangeClearRCnt"), "libapi")
        self.assertEqual(TAGS.library_for("ChangeClearPAD"), "libetc")

    @needs_owner_split
    @needs_capstone
    def test_diskerror_string_tags_libcd(self):
        exe = (ROOT / "build" / "files" / "SLUS_004.91").read_bytes()
        # Independent of address_forms. The addiu sits in the jal delay slot.
        pc = 0x80082224
        off = 0x800 + (pc - 0x80010000)
        lui = struct.unpack_from("<I", exe, off)[0]
        self.assertEqual(lui >> 26, 0x0F)
        dest = (lui >> 16) & 31
        hi = lui & 0xFFFF
        addr = None
        for step in range(1, 9):
            word = struct.unpack_from("<I", exe, off + step * 4)[0]
            if (word >> 26) != 0x09 or ((word >> 21) & 31) != dest:
                continue
            lo = word & 0xFFFF
            if lo & 0x8000:
                lo -= 0x10000
            addr = ((hi << 16) + lo) & 0xFFFFFFFF
            break
        self.assertIsNotNone(addr)
        file_off = 0x800 + (addr - 0x80010000)
        self.assertEqual(exe[file_off:file_off + 11], b"DiskError: ")
        found = {int(row["address"], 16): row for row in TAGS.rows()}
        row = found[0x8008204C]
        self.assertEqual(row["tag"], "LIBRARY")
        self.assertEqual(row["library"], "libcd")
        self.assertIn("rule 4", row["evidence"])
        kernel = found[0x800783E4]
        self.assertEqual(kernel["tag"], "LIBRARY")
        self.assertIn("kernel table", kernel["evidence"])

    def test_precedence(self):
        self.assertEqual(TAGS.winning(["adjacency", "sdk", "string_xref"]), "sdk")
        self.assertEqual(TAGS.winning(["call_graph", "bios_stub"]), "bios_stub")
        self.assertEqual(
            TAGS.winning(["string_xref", "address_class"]),
            "address_class",
        )
        self.assertEqual(list(TAGS.PRECEDENCE[:4]), [
            "sdk", "bios_stub", "address_class", "string_xref",
        ])

    @needs_owner_split
    @needs_capstone
    def test_sdk_name_keeps_its_library(self):
        found = {int(row["address"], 16): row for row in TAGS.rows()}
        write = found[0x80080C5C]
        self.assertEqual(write["library"], "libc")
        self.assertTrue(write["evidence"].startswith("rule 1"))

    @needs_owner_split
    @needs_capstone
    def test_every_bios_stub_is_library(self):
        root = Path(__file__).resolve().parents[1]
        exe = (root / "build" / "files" / "SLUS_004.91").read_bytes()
        capstone = TAGS._capstone()
        md = capstone.Cs(
            capstone.CS_ARCH_MIPS,
            capstone.CS_MODE_MIPS32 + capstone.CS_MODE_LITTLE_ENDIAN,
        )
        found = {int(row["address"], 16): row for row in TAGS.rows()}
        seen = 0
        for addr, _name in TAGS.glabel_starts():
            if TAGS.stub_call(md, exe, addr) is None:
                continue
            seen += 1
            self.assertEqual(found[addr]["tag"], "LIBRARY", hex(addr))
        self.assertGreaterEqual(seen, 9)

    @needs_owner_split
    @needs_capstone
    def test_call_graph_does_not_default_game(self):
        found = {int(row["address"], 16): row for row in TAGS.rows()}
        root = found[0x800251F8]
        self.assertEqual(root["tag"], "GAME")
        self.assertIn("game root", root["evidence"])
        callback = found[0x8005BDA4]
        self.assertEqual(callback["tag"], "GAME")
        self.assertIn("callback", callback["evidence"])
        helpers = [
            row for row in found.values()
            if row["evidence"].startswith("rule 5: direct callee of LIBRARY")
        ]
        self.assertGreater(len(helpers), 50)
        self.assertTrue(all(row["tag"] == "LIBRARY" for row in helpers))
        memset = found[0x8007F920]
        self.assertEqual(memset["tag"], "LIBRARY")
        self.assertEqual(memset["library"], "libc")
        self.assertIn("memset", memset["evidence"])
        unknown = [row for row in found.values() if row["tag"] == "UNKNOWN"]
        self.assertGreater(len(unknown), 100)
        self.assertTrue(all(row["evidence"].strip() for row in unknown))

    @needs_owner_split
    @needs_capstone
    def test_pointer_and_game_callees_are_game(self):
        found = {int(row["address"], 16): row for row in TAGS.rows()}
        # Formed in the game root, loaded from a pointer table, or called
        # from a function that was already tagged GAME.
        for addr in (
            0x80022C1C, 0x80059BC8, 0x8005BF80, 0x8005C874, 0x80062194,
            0x800627C8, 0x800638B8, 0x80063B08, 0x80064420, 0x8006447C,
            0x80064528, 0x80065348, 0x8006ED3C, 0x8006EEB8, 0x80073F10,
            0x80073FB0, 0x80077680, 0x8007A750, 0x8007F0B8,
        ):
            row = found[addr]
            self.assertEqual(row["tag"], "GAME", hex(addr))
            self.assertTrue(row["evidence"].startswith("rule 5"), row["evidence"])
        # The load address is stored in the data image and is not code.
        self.assertNotEqual(found[0x80010000]["tag"], "GAME")
        allowed = (
            "direct call",
            "address formed",
            "pointer word",
            "pointer table",
            "pointer passed",
            "jal at",
            "stage-1 trace",
        )
        for row in found.values():
            if row["tag"] != "GAME" or not row["evidence"].startswith("rule 5"):
                continue
            if not any(phrase in row["evidence"] for phrase in allowed):
                self.fail(row["evidence"])
        library = [row for row in found.values() if row["tag"] == "LIBRARY"]
        self.assertTrue(all(row["tag"] != "GAME" for row in library))


class PlatformApiTest(unittest.TestCase):
    @needs_owner_split
    def test_cd_related_count(self):
        root = Path(__file__).resolve().parents[1]
        exe = (root / "build" / "files" / "SLUS_004.91").read_bytes()
        api = load("platform_api.py")
        sites = api.game_calls(exe)
        table = api.tags()
        extra = api.indirect_library(exe, sites)
        cd = [addr for addr in sites if table[addr]["library"] == "libcd"]
        cd_extra = [addr for addr in extra if table[addr]["library"] == "libcd"]
        self.assertEqual(len(cd), 24)
        self.assertIn(0x80083F0C, cd)
        self.assertEqual(sites[0x800849AC], [0x8007B69C])
        text = (root / "docs" / "platform_api.md").read_text(encoding="utf-8")
        self.assertIn("CD-RELATED for this boundary: 4.", text)
        self.assertIn("24 direct, 0 added by indirect scan.", text)
        self.assertIn("0x8007f9f8", text)
        self.assertIn("0x800251f8", text)
        self.assertIn("jtb=800b7580", text)


if __name__ == "__main__":
    unittest.main()
