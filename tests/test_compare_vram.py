#!/usr/bin/env python3
import subprocess
import struct
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "compare_vram.py"
WIDTH = 1024
HEIGHT = 512


def dump(pixel_at):
    data = bytearray(WIDTH * HEIGHT * 2)
    for y in range(HEIGHT):
        for x in range(WIDTH):
            off = (y * WIDTH + x) * 2
            struct.pack_into("<H", data, off, pixel_at(x, y))
    return bytes(data)


def main() -> int:
    blank = dump(lambda x, y: 0)
    other = dump(lambda x, y: 0x7C1F if (x, y) == (3, 4) else 0)
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "a.bin").write_bytes(blank)
        (root / "a2.bin").write_bytes(blank)
        (root / "b.bin").write_bytes(other)
        (root / "gp0.txt").write_text("A0 0 0 16 16\n")
        same = subprocess.run(
            [sys.executable, str(TOOL), str(root / "a.bin"), str(root / "a2.bin"),
             "--pair", str(root / "a.bin")],
            capture_output=True, text=True,
        )
        if same.returncode != 0 or "display rectangle matches" not in same.stdout:
            print(same.stdout, same.stderr)
            return 1
        bad = subprocess.run(
            [sys.executable, str(TOOL), str(root / "a.bin"), str(root / "b.bin"),
             "--pair", str(root / "a2.bin"), "--gp0", str(root / "gp0.txt"),
             "--x", "0", "--y", "0", "--w", "16", "--h", "16"],
            capture_output=True, text=True,
        )
        if bad.returncode != 1:
            print(bad.stdout)
            return 1
        if ("display pixels differing: 1/256" not in bad.stdout or
                "first pixel 3,4" not in bad.stdout or "primitive A0 0 0 16 16" not in bad.stdout):
            print(bad.stdout)
            return 1
        mismatch = subprocess.run(
            [sys.executable, str(TOOL), str(root / "a.bin"), str(root / "b.bin"),
             "--pair", str(root / "b.bin")],
            capture_output=True, text=True,
        )
        if mismatch.returncode != 2 or "reference invalid" not in mismatch.stdout:
            print(mismatch.stdout)
            return 1
    print("compare vram ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
