# SPDX-License-Identifier: GPL-3.0-or-later
"""Disc-free checks of the Big Shoe mod generator. The script text is synthetic."""

import importlib.util
import re
import sys
import unittest
from pathlib import Path


def load_generator():
    path = Path(__file__).resolve().parents[1] / "tools" / "big_shoe_mod.py"
    spec = importlib.util.spec_from_file_location("am3d_big_shoe_mod", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


MOD = load_generator()


class BigShoeScript(unittest.TestCase):
    def setUp(self):
        self.disc = b"PAD power 2 GREEN\r\nIF startup THEN\r\n\tTRIGGER x\r\n\t//last line\x1a"
        self.text = MOD.big_shoe_script(self.disc, (12, 34))

    def test_keeps_the_disc_text_and_crlf_lines(self):
        self.assertTrue(self.text.startswith(b"PAD power 2 GREEN\r\nIF startup THEN\r\n\tTRIGGER x\r\n\t//last line\r\n"))
        self.assertNotIn(b"\x1a", self.text)
        self.assertNotRegex(self.text, rb"[^\r]\n")

    def test_radios_drop_at_the_cell(self):
        self.assertIn(b"PLACEOBJECT note (12,34)", self.text)
        self.assertIn(b"PLACEOBJECT key (12,34)", self.text)

    def test_each_trigger_has_one_source_and_one_rule(self):
        # The game drops a rule whose trigger has no source or two
        # (docs/research/re/mod-explode.md#script-rules).
        text = self.text.decode("ascii")
        sources = re.findall(r"TRIGGERDELAY \d+ (\w+)", text)
        for name in sources:
            self.assertEqual(sources.count(name), 1, name)
            self.assertEqual(len(re.findall(r"^IF (?:ONEOF )?(?:\w+ )*%s\b" % name, text, re.M)), 1, name)
        for rule in re.findall(r"^IF (\w+) THEN", text, re.M):
            if not rule.startswith(("get_", "startup")) and rule not in ("TIMEABSOLUTE",):
                self.assertIn(rule, sources)

    def test_every_shoe_stomps_twice(self):
        text = self.text.decode("ascii")
        for shadow in ("baz4", "baz5"):
            self.assertEqual(text.count(f"EXPLODE {shadow},") % 2, 0)
            self.assertGreater(text.count(f"EXPLODE {shadow}"), 0)


if __name__ == "__main__":
    unittest.main()
