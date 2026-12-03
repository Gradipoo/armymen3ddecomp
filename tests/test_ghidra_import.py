# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


def load_import():
    path = Path(__file__).resolve().parents[1] / "tools" / "ghidra" / "import.py"
    spec = importlib.util.spec_from_file_location("am3d_ghidra_import", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


IMPORT = load_import()


class GhidraImportDiscoveryTests(unittest.TestCase):
    def test_find_java_from_homebrew_bundle_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            home = (
                Path(tmp)
                / "opt"
                / "openjdk@25"
                / "libexec"
                / "openjdk.jdk"
                / "Contents"
                / "Home"
            )
            (home / "bin").mkdir(parents=True)
            java = "java.exe" if sys.platform == "win32" else "java"
            (home / "bin" / java).write_text("", encoding="utf-8")
            prefix = Path(tmp)
            with patch.object(IMPORT, "_homebrew_prefixes", return_value=[prefix]):
                with patch.dict(
                    IMPORT.os.environ,
                    {},
                    clear=False,
                ):
                    IMPORT.os.environ.pop("JAVA_HOME", None)
                    found = IMPORT.find_java_home()
            self.assertEqual(found, home)

    def test_find_ghidra_from_homebrew_libexec(self):
        with tempfile.TemporaryDirectory() as tmp:
            libexec = Path(tmp) / "libexec"
            support = libexec / "support"
            support.mkdir(parents=True)
            (support / "analyzeHeadless").write_text("", encoding="utf-8")
            with patch.dict(IMPORT.os.environ, {}, clear=False):
                IMPORT.os.environ.pop("GHIDRA_INSTALL_DIR", None)
                with patch.object(IMPORT, "_common_roots", return_value=[libexec]):
                    with patch.object(IMPORT.shutil, "which", return_value=None):
                        found = IMPORT.find_analyze_headless()
            self.assertIsNotNone(found)
            self.assertTrue(found.name.startswith("analyzeHeadless"))

    def test_missing_java_error_names_tool(self):
        with patch.dict(IMPORT.os.environ, {}, clear=True):
            with patch.object(IMPORT, "find_java_home", return_value=None):
                with self.assertRaises(IMPORT.ToolError) as ctx:
                    IMPORT._require_java_home()
        self.assertIn("Java not found", str(ctx.exception))

    def test_missing_ghidra_error_names_tool(self):
        with patch.object(IMPORT, "find_analyze_headless", return_value=None):
            with self.assertRaises(IMPORT.ToolError) as ctx:
                IMPORT._require_headless()
        self.assertIn("Ghidra not found", str(ctx.exception))
