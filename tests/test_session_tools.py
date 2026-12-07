# SPDX-License-Identifier: GPL-3.0-or-later
"""Disc-free checks for tools/session.py and tools/env_vars.py."""

import importlib.util
import io
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))
sys.path.insert(0, str(Path(__file__).resolve().parent))


def load(name):
    spec = importlib.util.spec_from_file_location(f"am3d_{name}", TOOLS / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


SESSION = load("session")
ENV_VARS = load("env_vars")
from test_cue import write_tiny_disc  # noqa: E402


class SessionToolTests(unittest.TestCase):
    def run_session(self, *argv):
        out, err = io.StringIO(), io.StringIO()
        with redirect_stdout(out), redirect_stderr(err):
            status = SESSION.main(list(argv))
        return status, out.getvalue(), err.getvalue()

    def test_missing_cue_fails(self):
        status, _, err = self.run_session("--disc", "/no/such.cue", "--print-env")
        self.assertEqual(status, 2)
        self.assertIn("cue not found", err)

    def test_print_env_names_track_and_options(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            cue = write_tiny_disc(root)
            log = root / "run.tsv"
            status, out, _ = self.run_session("--disc", str(cue), "--frontend", "--two-player",
                                              "--log", str(log), "--watch", "8009f860,800a0200",
                                              "--print-env")
            self.assertEqual(status, 0)
            for name in ("AM3D_RECOMP_TRACK_FILE", "AM3D_RECOMP_TRACK_FIRST",
                         "AM3D_RECOMP_TRACK_COUNT", "AM3D_RECOMP_TRACK_TOC", "AM3D_RECOMP_CUE", "AM3D_FRONTEND=1",
                         "AM3D_TWO_PLAYER=1", "AM3D_RECOMP_CHECKPOINT_LOG",
                         "AM3D_RECOMP_WATCH_WORDS"):
                self.assertIn(name, out)
            self.assertEqual(log.with_suffix(".watch.txt").read_text(), "8009f860\n800a0200\n")

    def test_finds_single_and_multi_config_builds(self):
        name = "am3d_native_session.exe" if SESSION.os.name == "nt" else "am3d_native_session"
        with tempfile.TemporaryDirectory() as tmp:
            build = Path(tmp)
            self.assertEqual(SESSION.find_session(build), build / name)
            (build / "Release").mkdir()
            (build / "Release" / name).write_bytes(b"")
            self.assertEqual(SESSION.find_session(build), build / "Release" / name)
            (build / name).write_bytes(b"")
            self.assertEqual(SESSION.find_session(build), build / name)

    def test_watch_needs_log(self):
        with tempfile.TemporaryDirectory() as tmp:
            cue = write_tiny_disc(Path(tmp))
            status, _, err = self.run_session("--disc", str(cue), "--watch", "8009f860",
                                              "--print-env")
            self.assertEqual(status, 2)
            self.assertIn("--watch needs --log", err)


class EnvVarsToolTests(unittest.TestCase):
    def test_finds_reads_and_helper_names(self):
        found = ENV_VARS.reads()
        # Read with getenv, and through a helper that takes the name.
        self.assertIn("AM3D_CONFIG", found)
        self.assertIn("AM3D_RECOMP_WATCH_WORDS", found)

    def test_every_variable_is_documented(self):
        found = ENV_VARS.reads()
        self.assertEqual(sorted(set(found) - ENV_VARS.documented(found)), [])


if __name__ == "__main__":
    unittest.main()
