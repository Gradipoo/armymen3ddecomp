# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path


def load_tool():
    path = Path(__file__).resolve().parents[1] / "tools" / "extract_disc.py"
    spec = importlib.util.spec_from_file_location("am3d_extract_disc", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


TOOL = load_tool()


class ExtractDiscTest(unittest.TestCase):
    def test_hash_match_and_mismatch(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "track.bin"
            path.write_bytes(b"slus-00491-stand-in")
            digest = TOOL.sha256_file(path)
            self.assertEqual(TOOL.require_track1(path, digest), digest)
            with self.assertRaises(ValueError):
                TOOL.require_track1(path, "0" * 64)

    def test_missing_cue_is_an_error(self):
        self.assertEqual(TOOL.main(["--cue", "no-such-disc.cue", "--check"]), 1)


if __name__ == "__main__":
    unittest.main()
