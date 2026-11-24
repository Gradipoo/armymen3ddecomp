#!/usr/bin/env python3
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "stage1_replay.py"


def main() -> int:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        trace = root / "trace.log"
        tsv = root / "stage1.tsv"
        tsv.write_text(
            "address\tstatus\tinsns\tplatform\torder\n"
            "0x800452ac\traw\t22\t-\t1\n"
            "0x80045aa8\traw\t11\t-\t2\n"
        )
        trace.write_text(
            "enter 800452ac at 800452ac a0 800d6a2c a1 0 a2 0 a3 80010b28 vblank 1\n"
            "S32 800452ac 800d6aa0 ffffffff\n"
            "S32 800452ac 800d6aa4 0\n"
            "S32 800452ac 800ae680 ffffffff\n"
            "S32 800452ac 800ae684 0\n"
            "S32 800452ac 800d6a9c 18\n"
            "S32 800452ac 800d6a98 18\n"
            "leave 800452ac v0 800b0000 vblank 1\n"
            "enter 80045aa8 at 80045aa8 a0 800d6a2c a1 0 a2 0 a3 0 vblank 1\n"
            "S32 80045aa8 800d6a94 0\n"
            "S32 80045aa8 800d6a90 0\n"
            "S32 80045aa8 800ae67c 0\n"
            "leave 80045aa8 v0 800b0000 vblank 1\n"
        )
        result = subprocess.run(
            [sys.executable, str(TOOL), "--trace", str(trace), "--tsv", str(tsv)],
            capture_output=True,
            text=True,
        )
        if result.returncode != 0 or "passed 2" not in result.stdout:
            print(result.stdout)
            print(result.stderr)
            return 1
    print("stage1 replay ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
