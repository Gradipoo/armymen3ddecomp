# SPDX-License-Identifier: GPL-3.0-or-later

import importlib.util
import unittest
from pathlib import Path


def load(name):
    path = Path(__file__).resolve().parents[1] / "tools" / name
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


TAGS = load("tag_functions.py")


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


if __name__ == "__main__":
    unittest.main()
