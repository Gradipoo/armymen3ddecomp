# SPDX-License-Identifier: GPL-3.0-or-later
"""Disc-free checks of the release scripts in tools/release/."""
import importlib.util
import os
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RELEASE = ROOT / "tools" / "release"
sys.path.insert(0, str(RELEASE))


def load(name):
    spec = importlib.util.spec_from_file_location(f"am3d_release_{name}", RELEASE / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


PREPARE = load("prepare_disc")
BUILD = load("build_game")
CONFIGURE = load("configure")
INSTALL = load("install_mod")


class PrepareDiscTests(unittest.TestCase):
    def test_raw_sector_layout(self):
        user = bytes(range(256)) * 8
        frame = PREPARE.raw_sector(0, user)
        self.assertEqual(len(frame), 2352)
        self.assertEqual(frame[:12], b"\x00" + b"\xff" * 10 + b"\x00")
        self.assertEqual(frame[12:16], bytes([0x00, 0x02, 0x00, 0x02]))
        self.assertEqual(frame[16:24], bytes([0, 0, 8, 0, 0, 0, 8, 0]))
        self.assertEqual(frame[24:24 + 2048], user)

    def test_raw_sector_minutes_in_bcd(self):
        # LBA 4500 plus the 150-frame lead-in is 1 minute, 2 seconds, frame 0.
        self.assertEqual(PREPARE.raw_sector(4500, bytes(2048))[12:15], bytes([0x01, 0x02, 0x00]))
        # LBA 4499 + 150 = 4649 = 61 seconds and 74 frames.
        self.assertEqual(PREPARE.raw_sector(4499, bytes(2048))[12:15], bytes([0x01, 0x01, 0x74]))

    def test_convert_iso(self):
        with tempfile.TemporaryDirectory() as folder:
            iso = Path(folder) / "disc.iso"
            iso.write_bytes(b"a" * 2048 + b"b" * 2048)
            out = Path(folder) / "track01.bin"
            self.assertEqual(PREPARE.convert_iso(iso, out), 2)
            data = out.read_bytes()
            self.assertEqual(len(data), 2 * 2352)
            self.assertEqual(data[24:24 + 2048], b"a" * 2048)
            self.assertEqual(data[2352 + 24:2352 + 24 + 2048], b"b" * 2048)

    def test_convert_iso_rejects_partial_sector(self):
        with tempfile.TemporaryDirectory() as folder:
            iso = Path(folder) / "short.iso"
            iso.write_bytes(bytes(100))
            with self.assertRaises(PREPARE.DiscError):
                PREPARE.convert_iso(iso, Path(folder) / "out.bin")


class BuildGameTests(unittest.TestCase):
    def make_bundle(self, folder):
        root = Path(folder)
        (root / "lib").mkdir()
        for name in BUILD.LIBRARIES:
            (root / "lib" / f"lib{name}.a").write_bytes(name.encode())
        (root / "target.txt").write_text("x86_64-linux-gnu.2.35\n", encoding="ascii")
        exe = root / "SLUS_004.91"
        exe.write_bytes(b"one")
        return root, exe

    def test_stamp_follows_inputs(self):
        with tempfile.TemporaryDirectory() as folder:
            root, exe = self.make_bundle(folder)
            first = BUILD.build_stamp(exe, root)
            self.assertEqual(first, BUILD.build_stamp(exe, root))
            exe.write_bytes(b"two")
            second = BUILD.build_stamp(exe, root)
            self.assertNotEqual(first, second)
            BUILD.library_path(root, BUILD.LIBRARIES[0]).write_bytes(b"changed")
            self.assertNotEqual(second, BUILD.build_stamp(exe, root))

    def test_copy_replaces_read_only_file(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "new.dylib"
            source.write_bytes(b"new")
            target = Path(folder) / "old.dylib"
            target.write_bytes(b"old")
            target.chmod(0o444)
            BUILD.replace_file(source, target)
            self.assertEqual(target.read_bytes(), b"new")
            self.assertTrue(os.access(target, os.W_OK))

    def test_macos_game_uses_bundle_sdl(self):
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            stale = out / "libSDL2-2.0.0.dylib"
            stale.write_bytes(b"old")
            stale.chmod(0o444)
            BUILD.copy_sdl(out / "sdl", "aarch64-macos.13.0", out)
            self.assertFalse(stale.exists())

    def test_executable_names(self):
        self.assertEqual(BUILD.exe_name("am3d_game", "x86_64-windows-gnu"), "am3d_game.exe")
        self.assertEqual(BUILD.exe_name("am3d_game", "aarch64-macos.13.0"), "am3d_game")


class ConfigureTests(unittest.TestCase):
    def test_command_uses_zig_for_every_tool(self):
        with tempfile.TemporaryDirectory() as folder:
            zig = Path(folder) / "zig"
            command = CONFIGURE.cmake_command(zig, "x86_64-windows-gnu", Path(folder) / "build", None,
                                              "v0.1.0-alpha", True, None)
            self.assertIn("-DCMAKE_CXX_COMPILER_ARG1=c++ -target x86_64-windows-gnu", command)
            self.assertIn("-DAM3D_VERSION=v0.1.0-alpha", command)
            archiver = next(arg for arg in command if arg.startswith("-DCMAKE_AR="))
            wrapper = Path(archiver.split("=", 1)[1])
            text = wrapper.read_text(encoding="ascii")
            self.assertIn(str(zig), text)
            self.assertIn(" ar ", text)
            if os.name != "nt":
                self.assertTrue(os.access(wrapper, os.X_OK))


if __name__ == "__main__":
    unittest.main()


class InstallModTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.disc = self.root / "disc"
        for rel in ("DATA/MUL2.TXT", "DATA/MUL2.GLB", "MISSION.INI", "SYSTEM.CNF"):
            (self.disc / rel).parent.mkdir(parents=True, exist_ok=True)
            (self.disc / rel).write_bytes(b"disc")
        self.mods = self.root / "mods"

    def tearDown(self):
        self.tmp.cleanup()

    def make_zip(self, name, members):
        import zipfile
        path = self.root / name
        with zipfile.ZipFile(path, "w") as zf:
            for member, data in members.items():
                zf.writestr(member, data)
        return path

    def test_zip_in_a_folder_keeps_disc_names(self):
        archive = self.make_zip("Big Shoe v2.zip", {
            "Big Shoe/data/mul2.txt": "script",
            "Big Shoe/DATA/bigshoe.ini": "ini",
            "Big Shoe/DATA/toolongname.bin": "x",
            "Big Shoe/README.md": "read me",
            "Big Shoe/mission.ini": "ini",
            "__MACOSX/Big Shoe/._x": "fork",
        })
        name, count, skipped = INSTALL.install(archive, self.disc, self.mods)
        self.assertEqual(name, "Big-Shoe-v2")
        self.assertEqual(count, 3)
        files = sorted(p.relative_to(self.mods / name).as_posix() for p in (self.mods / name).rglob("*") if p.is_file())
        self.assertEqual(files, ["DATA/BIGSHOE.INI", "DATA/MUL2.TXT", "MISSION.INI"])
        self.assertIn("data/toolongname.bin", [s.lower() for s in skipped])
        self.assertIn("README.md", skipped)

    def test_reinstall_replaces_the_mod(self):
        INSTALL.install(self.make_zip("m.zip", {"DATA/MUL2.TXT": "a", "DATA/NEW.BIN": "n"}), self.disc, self.mods)
        INSTALL.install(self.make_zip("m.zip", {"DATA/MUL2.TXT": "b"}), self.disc, self.mods)
        self.assertEqual((self.mods / "m" / "DATA" / "MUL2.TXT").read_text(), "b")
        self.assertFalse((self.mods / "m" / "DATA" / "NEW.BIN").exists())
        self.assertEqual([p.name for p in self.mods.iterdir()], ["m"])

    def test_refuses_unsafe_or_empty_archives(self):
        with self.assertRaises(INSTALL.InstallError):
            INSTALL.install(self.make_zip("bad.zip", {"../DATA/MUL2.TXT": "x"}), self.disc, self.mods)
        with self.assertRaises(INSTALL.InstallError):
            INSTALL.install(self.make_zip("none.zip", {"notes/readme.txt": "x"}), self.disc, self.mods)
        with self.assertRaises(INSTALL.InstallError):
            INSTALL.install(self.root / "disc" / "SYSTEM.CNF", self.disc, self.mods)
        self.assertFalse((self.root / "DATA").exists())

    def test_a_folder_installs(self):
        folder = self.root / "MyMod"
        (folder / "DATA").mkdir(parents=True)
        (folder / "DATA" / "MUL2.GLB").write_bytes(b"glb")
        name, count, _ = INSTALL.install(folder, self.disc, self.mods)
        self.assertEqual((name, count), ("MyMod", 1))
