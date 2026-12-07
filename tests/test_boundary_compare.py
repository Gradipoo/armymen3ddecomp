# SPDX-License-Identifier: GPL-3.0-or-later
"""The boundary compare reports the first mismatch and rejects a planted error."""

import unittest

from tools.boundary_compare import first_mismatch, parse_enters

WATCH = ["0x800216e0", "0x8008c46c", "0x8001f6b4"]

RETAIL = """
enter addr=0x800216e0 n=1 a0=0x80139078 a1=0x0 a2=0x0 a3=0x01000000 sp=0x80010b4c ra=0x80035f68
enter addr=0x8008c46c n=2 a0=0x80010ae4 a1=0x0 a2=0x0 a3=0x01000000 sp=0x80010aa4 ra=0x8002182c
"""

TRANSLATED = """
enter addr=0x800216e0 n=1 a0=0x80139078 a1=0x0 a2=0x0 a3=0x01000000 sp=0x80010b4c ra=0x80035f68
enter addr=0x8008c46c n=2 a0=0x80010ae4 a1=0x0 a2=0x0 a3=0x01000000 sp=0x80010aa4 ra=0x8002182c
enter addr=0x8001f6b4 n=3 a0=0x0 a1=0x0 a2=0x0 a3=0x0 sp=0x80010aa4 ra=0x800164f4
"""


class BoundaryCompareTests(unittest.TestCase):
    def test_matching_prefix_reports_the_unreached_break(self):
        self.assertEqual(
            first_mismatch(parse_enters(RETAIL), parse_enters(TRANSLATED), WATCH),
            "retail-missing 0x8001f6b4",
        )

    def test_a_later_retail_call_is_not_hidden_by_an_early_match(self):
        retail = parse_enters(
            RETAIL
            + "enter addr=0x8007e130 n=3 a0=0x100 a1=0x78 a2=0x0 a3=0x0 "
            "sp=0x80010b9c ra=0x80024224\n"
        )
        self.assertEqual(
            first_mismatch(
                retail,
                parse_enters(TRANSLATED),
                ["0x800216e0", "0x8008c46c", "0x8007e130"],
            ),
            "translated-missing 0x8007e130",
        )

    def test_wrong_argument_is_the_first_mismatch(self):
        retail = parse_enters(RETAIL.replace("0x80010ae4", "0x80010a00", 1))
        translated = parse_enters(TRANSLATED)
        self.assertEqual(
            first_mismatch(retail, translated, WATCH),
            "field a0 addr=0x8008c46c retail=0x80010a00 translated=0x80010ae4",
        )


if __name__ == "__main__":
    unittest.main()
