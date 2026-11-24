#!/usr/bin/env python3
"""Library calls in replay come from the trace, not from platform_stubs.c."""

import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "stage1_replay.py"


def run(trace: str) -> subprocess.CompletedProcess:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "stage1.tsv").write_text(
            "address\tstatus\tinsns\tplatform\torder\n"
            "0x80000001\traw\t1\t-\t1\n"
        )
        (root / "trace.log").write_text(trace)
        return subprocess.run(
            [sys.executable, str(TOOL), "--trace", str(root / "trace.log"),
             "--tsv", str(root / "stage1.tsv")],
            capture_output=True, text=True,
        )


def main() -> int:
    ok = run(
        "enter 80000001 at 80000001 a0 0 a1 0 a2 0 a3 0 vblank 1\n"
        "libret 80000001 8008549c v0 2a vblank 1\n"
        "leave 80000001 v0 2a vblank 1\n"
    )
    if ok.returncode != 0 or "label verified" not in ok.stdout:
        print(ok.stdout, ok.stderr)
        return 1
    bad = run(
        "enter 80000001 at 80000001 a0 0 a1 0 a2 0 a3 0 vblank 1\n"
        "libret 80000001 8008ef2c v0 1 vblank 1\n"
        "leave 80000001 v0 1 vblank 1\n"
    )
    if bad.returncode == 0 or "call expected" not in bad.stderr + bad.stdout:
        print(bad.stdout, bad.stderr)
        return 1
    print("replay calls ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
