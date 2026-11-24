#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write the splat symbol seed, the function ledger, and the disc tables.

Named functions come from tools/sdk_names.txt. A repeated name keeps the
first address and later copies gain an _address suffix. The DMA3 callback
is the body noted at 0x8007466c. The file table and CD-DA list come from
the local cue. Absolute LBAs start at 150 because track 1 sector 0 is
timecode 00:02:00.

    python3 tools/seed_symbols.py
"""

from __future__ import annotations

import importlib.util
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAMES = ROOT / "tools" / "sdk_names.txt"
CUE = ROOT / "Army Men 3D (USA)" / "Army Men 3D (USA).cue"
LEAD_IN = 150


def load_disc():
    path = ROOT / "tools" / "disc.py"
    spec = importlib.util.spec_from_file_location("am3d_disc", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def symbols() -> list[tuple[int, str, str]]:
    rows: list[tuple[int, str, str]] = [(0x8007F9F8, "entry_point", "PS-X EXE initial PC")]
    rows.append((0x8007466C, "fn_8007466c", "DMA3 callback"))
    seen: dict[str, int] = {name: addr for addr, name, _note in rows}
    for raw in NAMES.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        addr_text, name = line.split(None, 1)
        addr = int(addr_text, 16)
        if name in seen:
            name = f"{name}_{addr:08x}"
        seen[name] = addr
        rows.append((addr, name, "tools/sdk_names.txt"))
    return rows


def write_symbols(rows: list[tuple[int, str, str]]) -> None:
    lines = [
        "// splat symbols. Visit https://github.com/ethteck/splat/wiki/Adding-Symbols",
        "",
    ]
    for addr, name, note in rows:
        lines.append(f"{name} = 0x{addr:08X}; // type:func")
    text = "\n".join(lines) + "\n"
    (ROOT / "config" / "symbol_addrs.txt").write_text(text, encoding="utf-8", newline="\n")
    ledger = ["address,name,status,notes"]
    for addr, name, note in rows:
        ledger.append(f"0x{addr:08x},{name},,{note}")
    (ROOT / "docs" / "functions.csv").write_text("\n".join(ledger) + "\n", encoding="utf-8", newline="\n")


def write_disc(disc) -> None:
    cue = CUE
    if not cue.is_file():
        raise disc.DiscError(f"cue not found: {cue}")
    tracks = disc.parse_cue(cue)
    cdda = ["track\tmode\tindex01_frames\tabsolute_lba"]
    cursor = LEAD_IN
    opened: dict[Path, int] = {}
    for track in tracks:
        if track.path not in opened:
            opened[track.path] = cursor
            sectors = track.path.stat().st_size // disc.MODE2_RAW
            cursor += sectors
        index01 = track.indexes.get(1, 0)
        cdda.append(f"{track.number}\t{track.mode}\t{index01}\t{opened[track.path] + index01}")
    (ROOT / "config" / "cdda_tracks.txt").write_text("\n".join(cdda) + "\n", encoding="utf-8", newline="\n")

    track1 = next(item for item in tracks if item.number == 1)
    image = disc._open_track(track1, tracks)
    try:
        root, joliet = disc._find_root(image)
        files = ["path\tlba\tsize"]

        def walk(record: dict, prefix: str) -> None:
            data = disc._read_extent(image, record["lba"], record["length"])
            for rec in disc._iter_records(data):
                cleaned = disc._clean_name(rec["name"], joliet)
                if not cleaned:
                    continue
                name = disc._sanitize(cleaned)
                rel = f"{prefix}/{name}" if prefix else name
                is_dir = bool(rec["flags"] & 0x02)
                if not disc._extent_fits(image, rec["lba"], rec["length"]):
                    continue
                if is_dir:
                    walk(rec, rel)
                else:
                    files.append(f"{rel}\t{rec['lba']}\t{rec['length']}")

        walk(root, "")
    finally:
        image.close()
    (ROOT / "config" / "disc_files.tsv").write_text("\n".join(files) + "\n", encoding="utf-8", newline="\n")


def main() -> int:
    rows = symbols()
    write_symbols(rows)
    disc = load_disc()
    write_disc(disc)
    print(f"symbols {len(rows)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
