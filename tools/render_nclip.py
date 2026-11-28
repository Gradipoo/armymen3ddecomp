# SPDX-License-Identifier: GPL-3.0-or-later
"""MAC0 for the NCLIP at 0x8006f7bc.

The cross term is computed from three SXY words. A branch is reported
only after that multiply. The greensarge words are the record words at
a1. call-80070970.md and call-80070a14.md do not state them.
"""

from __future__ import annotations

import argparse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPORT = ROOT / "build" / "render-exec" / "nclip-8006f7bc.txt"

# Command 0x00300240 loads these slots. Command 0x0000003a loads SXY2.
# The notes name the slots and do not give the words.
SXY0_SLOT = "a1+0x18"
SXY1_SLOT = "a1+0x10"
SXY2_SLOT = "a1+0x00"
FETCH = 0x8006F784
BLEZ = 0x8006F7F0
NCLIP = 0x8006F7BC
# Fall-through of blez. The compared word is scratch +0x60.
SPACE_BRANCH = 0x8006F804
SPACE_WORD = 0x1F8003E0


def _i16(half: int) -> int:
    half &= 0xFFFF
    if half >= 0x8000:
        return half - 0x10000
    return half


def _i32(value: int) -> int:
    value &= 0xFFFFFFFF
    if value >= 0x80000000:
        return value - 0x100000000
    return value


def unpack_sxy(word: int) -> tuple[int, int]:
    """Split one cop2 screen word into signed SX and SY."""
    word &= 0xFFFFFFFF
    return _i16(word), _i16(word >> 16)


def nclip_mac0(sxy0: int, sxy1: int, sxy2: int) -> int:
    """PS1 NCLIP. MAC0 is SX0*SY1+SX1*SY2+SX2*SY0-SX0*SY2-SX1*SY0-SX2*SY1.

    Each coordinate is a signed 16-bit half of an SXY word. The sum is
    the low 32 bits, returned as a signed value. Products that fit in
    signed 32 bits are unchanged.
    """
    sx0, sy0 = unpack_sxy(sxy0)
    sx1, sy1 = unpack_sxy(sxy1)
    sx2, sy2 = unpack_sxy(sxy2)
    mac = (
        sx0 * sy1
        + sx1 * sy2
        + sx2 * sy0
        - sx0 * sy2
        - sx1 * sy0
        - sx2 * sy1
    )
    return _i32(mac)


def follow_blez(mac0: int) -> dict[str, object]:
    """Follow blez at 0x8006f7f0 from a computed MAC0.

    MAC0 <= 0 returns to the fetch. The next command word is not read.
    MAC0 > 0 falls into the space check. That check still needs the
    word at 0x1f8003e0 and s1.
    """
    taken = mac0 <= 0
    if taken:
        return {
            "mac0": mac0,
            "blez_taken": True,
            "primitive_stored": False,
            "control": FETCH,
            "next_missing": None,
        }
    return {
        "mac0": mac0,
        "blez_taken": False,
        "primitive_stored": None,
        "control": SPACE_BRANCH,
        "next_missing": (
            f"word at {SPACE_WORD:#x} minus (s1+0x68), "
            f"tested by bltz at {SPACE_BRANCH:#x}"
        ),
    }


def greensarge_nclip() -> dict[str, object]:
    """NCLIP for command 0x0000003a. The three screen words are unstated."""
    return {
        "sxy0": None,
        "sxy1": None,
        "sxy2": None,
        "sxy0_slot": SXY0_SLOT,
        "sxy1_slot": SXY1_SLOT,
        "sxy2_slot": SXY2_SLOT,
        "mac0": None,
        "blez_taken": None,
        "primitive_stored": None,
        "control": None,
        "next_missing": (
            f"screen words at {SXY0_SLOT}, {SXY1_SLOT}, and {SXY2_SLOT} "
            f"for NCLIP at {NCLIP:#x}"
        ),
    }


def report_text() -> str:
    result = greensarge_nclip()
    lines = [
        f"nclip {NCLIP:#x}",
        f"sxy0 {result['sxy0_slot']} unstated",
        f"sxy1 {result['sxy1_slot']} unstated",
        f"sxy2 {result['sxy2_slot']} unstated",
        "mac0 unknown",
        f"blez {BLEZ:#x} not decided",
        "primitive not on a known path",
        f"next {result['next_missing']}",
    ]
    return "\n".join(lines) + "\n"


def write_report(path: Path = REPORT) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(report_text(), encoding="utf-8")
    return path


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Report the greensarge NCLIP MAC0.")
    parser.add_argument("--report", type=Path, default=REPORT)
    args = parser.parse_args(argv)
    text = report_text()
    write_report(args.report)
    print(text, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
