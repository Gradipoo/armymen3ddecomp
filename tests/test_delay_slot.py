#!/usr/bin/env python3
"""Delay-slot and branch-likely rules for the stage-1 trace.

A normal delay slot runs. A branch-likely delay slot runs only when the
branch is taken. jr records the leave after that slot, so a store there
is part of the function.
"""

import importlib.util
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def likely(word: int) -> bool:
    op = word >> 26
    regimm = (word >> 16) & 31
    return op in (0x14, 0x15, 0x16, 0x17) or (op == 0x01 and regimm in (0x10, 0x11, 0x12, 0x13))


def slot_runs(word: int, taken: bool) -> bool:
    if likely(word) and not taken:
        return False
    return True


def main() -> int:
    # blezl, not taken: the delay store is annulled.
    blezl = 0x5BB93510
    if not likely(blezl) or slot_runs(blezl, False):
        return 1
    # bgez, taken or not: the delay slot runs.
    bgez = 0x0461FFFD
    if likely(bgez) or not slot_runs(bgez, False):
        return 1
    # jr delay store from 0x80045aa8 must satisfy the replay.
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "stage1.tsv").write_text(
            "address\tstatus\tinsns\tplatform\torder\n"
            "0x80045aa8\traw\t11\t-\t1\n"
        )
        (root / "trace.log").write_text(
            "enter 80045aa8 at 80045aa8 a0 800d6a2c a1 0 a2 0 a3 0 vblank 1\n"
            "S32 80045aa8 800d6a94 0\n"
            "S32 80045aa8 800d6a90 0\n"
            "S32 80045aa8 800ae67c 0\n"
            "leave 80045aa8 v0 800b0000 vblank 1\n"
        )
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools" / "stage1_replay.py"),
             "--trace", str(root / "trace.log"), "--tsv", str(root / "stage1.tsv")],
            capture_output=True, text=True,
        )
        if result.returncode != 0 or "pass 0x80045aa8" not in result.stdout:
            print(result.stdout)
            print(result.stderr)
            return 1
    spec = importlib.util.spec_from_file_location("replay", ROOT / "tools" / "stage1_replay.py")
    replay = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(replay)
    empty = replay.uncovered(0x800452AC, set())
    if not empty:
        return 1
    both = set()
    for item in empty:
        pc, side = item.split()
        both.add((int(pc, 16), side))
    if replay.uncovered(0x800452AC, both):
        return 1
    print("delay slot ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
