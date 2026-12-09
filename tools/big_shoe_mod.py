#!/usr/bin/env python3
"""Build the Big Shoe mod from the owner's extracted disc.

The mod is two-player only. It adds rules to Cabin Fever's script
(DATA/MUL2.TXT). The disc's own text is copied from the extracted disc
folder and our rules are appended, so no game file is in the tree. Run
the game with AM3D_MODS set to the output folder.

The radio is Cabin Fever's unused `note`. Whoever picks it up calls the
kid: a shadow (the unused `baz5`) appears under the other sarge, and the
shoe comes down on it three seconds later. A second radio (`key`) drops
a minute after that, with `baz4` as its shadow. Each radio works once.
See docs/mods/big-shoe.md and docs/research/re/mod-explode.md.

    python3 tools/big_shoe_mod.py [--disc build/disc] [--out build/mods/big-shoe]
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

RADIO_CELL = (126, 185)  # mortar2's drop cell, halfway between the bases

RULES = """
//  Big Shoe mod. Not part of the game. See docs/mods/big-shoe.md.
//  Delays are in seconds. EXPLODE runs the explosive blast at an object.
//  Each trigger has one source and one rule.
IF TIMEABSOLUTE 30 THEN
\tPLACEOBJECT note ({x},{y})
IF get_GreenSarge_note THEN
\tPLACEOBJECT baz5 TanSarge1,
\tTRIGGERDELAY 3 shoetan1
IF get_TanSarge1_note THEN
\tPLACEOBJECT baz5 GreenSarge,
\tTRIGGERDELAY 3 shoegrn1
IF shoetan1 THEN
\tEXPLODE baz5,
\tEXPLODE baz5,
\tREMOVEOBJECT baz5,
\tTRIGGERDELAY 60 radiot
IF shoegrn1 THEN
\tEXPLODE baz5,
\tEXPLODE baz5,
\tREMOVEOBJECT baz5,
\tTRIGGERDELAY 60 radiog
IF ONEOF radiot radiog THEN
\tPLACEOBJECT key ({x},{y})
IF get_GreenSarge_key THEN
\tPLACEOBJECT baz4 TanSarge1,
\tTRIGGERDELAY 3 shoetan2
IF get_TanSarge1_key THEN
\tPLACEOBJECT baz4 GreenSarge,
\tTRIGGERDELAY 3 shoegrn2
IF shoetan2 THEN
\tEXPLODE baz4,
\tEXPLODE baz4,
\tREMOVEOBJECT baz4
IF shoegrn2 THEN
\tEXPLODE baz4,
\tEXPLODE baz4,
\tREMOVEOBJECT baz4
"""


def big_shoe_script(disc_text: bytes, cell: tuple[int, int] = RADIO_CELL) -> bytes:
    """The disc's MUL2.TXT with the Big Shoe rules after it, in its CRLF lines."""
    rules = RULES.format(x=cell[0], y=cell[1]).replace("\n", "\r\n")
    return disc_text.rstrip(b"\r\n\t \x1a") + rules.encode("ascii")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--disc", type=Path, default=Path("build/disc"), help="extracted disc folder")
    parser.add_argument("--out", type=Path, default=Path("build/mods/big-shoe"), help="mods folder to write")
    parser.add_argument("--radio", type=int, nargs=2, metavar=("X", "Y"), default=RADIO_CELL,
                        help="cell where the radios drop")
    args = parser.parse_args()
    source = args.disc / "DATA" / "MUL2.TXT"
    if not source.is_file():
        print(f"error: {source} not found; extract the disc with tools/disc.py", file=sys.stderr)
        return 1
    target = args.out / "DATA" / "MUL2.TXT"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(big_shoe_script(source.read_bytes(), tuple(args.radio)))
    print(f"wrote {target}. Run with AM3D_MODS={args.out.resolve()} and pick Cabin Fever.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
