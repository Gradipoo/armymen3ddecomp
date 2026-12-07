#!/usr/bin/env python3
"""Compare 1024x512 little-endian 16-bit VRAM dumps.

Prints hashes, per-region diff counts, and the first differing pixel.
An optional GP0 trace names the primitive that covers that pixel.
Does not write an image.
"""

import argparse
import hashlib
import struct
import sys
from pathlib import Path

WIDTH = 1024
HEIGHT = 512
BYTES = WIDTH * HEIGHT * 2


def load(path: Path) -> bytes:
    data = path.read_bytes()
    if len(data) != BYTES:
        raise SystemExit(f"{path} is {len(data)} bytes, expected {BYTES}")
    return data


def shade(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def pixel(data: bytes, x: int, y: int) -> int:
    off = (y * WIDTH + x) * 2
    return struct.unpack_from("<H", data, off)[0]


def primitives(path: Path):
    rows = []
    for line in path.read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) != 5:
            raise SystemExit(f"GP0 line needs op x y w h: {line}")
        op, x, y, w, h = parts
        rows.append((op, int(x), int(y), int(w), int(h)))
    return rows


def primitive_at(rows, x: int, y: int) -> str:
    found = "none"
    for op, px, py, w, h in rows:
        if px <= x < px + w and py <= y < py + h:
            found = f"{op} {px} {py} {w} {h}"
    return found


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--pair", type=Path, help="second capture of the reference scene")
    parser.add_argument("--gp0", type=Path, help="GP0 rectangles: op x y w h")
    parser.add_argument("--x", type=int, default=0)
    parser.add_argument("--y", type=int, default=0)
    parser.add_argument("--w", type=int, default=WIDTH)
    parser.add_argument("--h", type=int, default=HEIGHT)
    args = parser.parse_args()
    ref = load(args.reference)
    cand = load(args.candidate)
    ref_hash = shade(ref)
    print(f"reference {ref_hash}")
    if args.pair:
        pair = load(args.pair)
        pair_hash = shade(pair)
        print(f"pair {pair_hash}")
        if pair_hash != ref_hash:
            print("reference invalid: the two captures differ")
            return 2
        print("captures match")
    print(f"candidate {shade(cand)}")
    rows = primitives(args.gp0) if args.gp0 else []
    band = HEIGHT // 8
    for index in range(8):
        y0 = index * band
        diffs = 0
        for y in range(y0, y0 + band):
            for x in range(WIDTH):
                if pixel(ref, x, y) != pixel(cand, x, y):
                    diffs += 1
        print(f"region {index} y {y0}-{y0 + band - 1} diffs {diffs}")
    display_diffs = 0
    first_diff = None
    for y in range(args.y, args.y + args.h):
        for x in range(args.x, args.x + args.w):
            a = pixel(ref, x, y)
            b = pixel(cand, x, y)
            if a != b:
                display_diffs += 1
                if first_diff is None:
                    first_diff = x, y, a, b
    print(f"display pixels differing: {display_diffs}/{args.w * args.h}")
    if first_diff is not None:
        x, y, a, b = first_diff
        print(f"first pixel {x},{y} reference {a:04x} candidate {b:04x}")
        print(f"primitive {primitive_at(rows, x, y)}")
        return 1
    print("display rectangle matches")
    return 0


if __name__ == "__main__":
    sys.exit(main())
