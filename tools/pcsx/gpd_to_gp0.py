#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Convert a PCSX-Redux PSXGPUDUMPv1r1 file into GP0, GP1, and start VRAM.

Packet type 0 is GP0 (the first large packet is the initial VRAM blit).
Packet type 1 is GP1. Packet type 2 marks a VSync. Output stays in build/.
Do not commit dumps.
"""

from __future__ import annotations

import argparse
import struct
from pathlib import Path

VRAM_BYTES = 1024 * 512 * 2


def packets(data: bytes):
    if data[:14] != b"PSXGPUDUMPv1r1":
        raise SystemExit("not a PSXGPUDUMPv1r1 dump")
    offset = 16
    while offset + 4 <= len(data):
        header = struct.unpack_from("<I", data, offset)[0]
        length = header & 0xFFFFFF
        kind = header >> 24
        offset += 4
        payload = data[offset : offset + length * 4]
        offset += length * 4
        yield kind, payload


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gpd", type=Path)
    parser.add_argument("out", type=Path, help="prefix for .gp0, .gp1, and -start.vram")
    parser.add_argument("--through-vsync", type=int,
                        help="stop at this one-based VSync in the dump")
    args = parser.parse_args()
    if args.through_vsync is not None and args.through_vsync < 1:
        parser.error("--through-vsync must be positive")
    gp0 = bytearray()
    gp1: list[tuple[int, int]] = []
    start = None
    vsync = 0
    for kind, payload in packets(args.gpd.read_bytes()):
        if kind == 0 and len(payload) >= VRAM_BYTES + 12 and start is None:
            start = payload[12 : 12 + VRAM_BYTES]
            continue
        if kind == 0:
            gp0.extend(payload)
        elif kind == 1:
            offset = len(gp0) // 4
            for index in range(0, len(payload), 4):
                gp1.append((offset, struct.unpack_from("<I", payload, index)[0]))
        elif kind == 2:
            vsync += 1
            if vsync == args.through_vsync:
                break
    if args.through_vsync is not None and vsync < args.through_vsync:
        raise SystemExit(f"dump contains only {vsync} VSync records")
    if start is None:
        raise SystemExit("dump has no initial VRAM packet")
    args.out.with_suffix(".gp0").write_bytes(gp0)
    args.out.with_name(args.out.name + "-start.vram").write_bytes(start)
    args.out.with_suffix(".gp1").write_text(
        "".join(f"{offset} 0x{word:08x}\n" for offset, word in gp1)
    )
    print(f"gp0 words {len(gp0) // 4} gp1 {len(gp1)} vsync {vsync}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
