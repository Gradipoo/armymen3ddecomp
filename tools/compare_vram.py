#!/usr/bin/env python3
"""Compare two 1024x512 little-endian 16-bit VRAM dumps.

Prints hashes and the first differing pixel. Does not write an image.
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


def rect_hash(data: bytes, x: int, y: int, w: int, h: int) -> str:
    blob = bytearray()
    for row in range(y, y + h):
        start = (row * WIDTH + x) * 2
        blob += data[start:start + w * 2]
    return hashlib.sha256(blob).hexdigest()


def pixel(data: bytes, x: int, y: int) -> int:
    off = (y * WIDTH + x) * 2
    return struct.unpack_from("<H", data, off)[0]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--x", type=int, default=0)
    parser.add_argument("--y", type=int, default=0)
    parser.add_argument("--w", type=int, default=WIDTH)
    parser.add_argument("--h", type=int, default=HEIGHT)
    args = parser.parse_args()
    ref = load(args.reference)
    cand = load(args.candidate)
    print(f"reference {shade(ref)}")
    print(f"candidate {shade(cand)}")
    print(f"rect {args.x},{args.y} {args.w}x{args.h}")
    print(f"reference-rect {rect_hash(ref, args.x, args.y, args.w, args.h)}")
    print(f"candidate-rect {rect_hash(cand, args.x, args.y, args.w, args.h)}")
    regions = 8
    band = HEIGHT // regions
    for index in range(regions):
        y0 = index * band
        diffs = 0
        for y in range(y0, y0 + band):
            for x in range(WIDTH):
                if pixel(ref, x, y) != pixel(cand, x, y):
                    diffs += 1
        print(f"region {index} y {y0}-{y0 + band - 1} diffs {diffs}")
    for y in range(args.y, args.y + args.h):
        for x in range(args.x, args.x + args.w):
            a = pixel(ref, x, y)
            b = pixel(cand, x, y)
            if a != b:
                print(f"first pixel {x},{y} reference {a:04x} candidate {b:04x}")
                return 1
    print("display rectangle matches")
    return 0


if __name__ == "__main__":
    sys.exit(main())
