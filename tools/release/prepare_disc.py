# SPDX-License-Identifier: GPL-3.0-or-later
"""Read the player's disc image into a work folder for the launcher.

    python tools/release/prepare_disc.py IMAGE --out WORK

IMAGE is a .cue (with its .bin files) or a .iso. Writes:

    WORK/disc/       the ISO9660 files, SLUS_004.91 and DATA/
    WORK/track.txt   the data track the game reads, one name=value per
                     line: path, first sector, sector count and toc

A .cue is used in place. A .iso holds only 2048-byte user data, so it is
rewritten once as WORK/track01.bin, MODE2/2352 with form 1 headers. An
ISO has no CD audio tracks.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from disc import DiscError, Mode2Image, extract_iso, open_data_track  # noqa: E402

ISO_SECTOR = 2048
RAW_SECTOR = 2352
LEAD_IN = 150


def bcd(value: int) -> int:
    return (value // 10) << 4 | value % 10


def raw_sector(lba: int, user: bytes) -> bytes:
    """MODE2 form 1 frame around 2048 user bytes. EDC and ECC stay 0."""
    position = lba + LEAD_IN
    minutes, rest = divmod(position, 75 * 60)
    seconds, frames = divmod(rest, 75)
    sync = b"\x00" + b"\xff" * 10 + b"\x00"
    header = bytes([bcd(minutes), bcd(seconds), bcd(frames), 2])
    subheader = bytes([0, 0, 0x08, 0]) * 2
    return sync + header + subheader + user + bytes(RAW_SECTOR - 24 - ISO_SECTOR)


def convert_iso(iso: Path, out: Path) -> int:
    size = iso.stat().st_size
    if size == 0 or size % ISO_SECTOR:
        raise DiscError(f"{iso} is not a whole number of 2048-byte sectors")
    sectors = size // ISO_SECTOR
    with iso.open("rb") as source, out.open("wb") as target:
        for lba in range(sectors):
            target.write(raw_sector(lba, source.read(ISO_SECTOR)))
    return sectors


def prepare(image: Path, work: Path) -> dict:
    work.mkdir(parents=True, exist_ok=True)
    if image.suffix.lower() == ".iso":
        track = work / "track01.bin"
        sectors = convert_iso(image, track)
        info = {"path": str(track.resolve()), "first": 0, "count": sectors,
                "toc": [LEAD_IN + sectors, LEAD_IN]}
        data = Mode2Image(track, 0, sectors)
    else:
        data = open_data_track(image, include_toc=True)
        info = {"path": str(data.path.resolve()), "first": data.start, "count": data.count,
                "toc": data.track_positions}
    with data:
        extract_iso(data, work / "disc")
    if not (work / "disc" / "SLUS_004.91").is_file():
        raise DiscError("no SLUS_004.91 on this disc. The alpha needs the USA release.")
    lines = [f"path={info['path']}", f"first={info['first']}", f"count={info['count']}",
             "toc=" + ",".join(str(value) for value in info["toc"])]
    (work / "track.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return info


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("image", type=Path, help=".cue or .iso")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args(argv)
    try:
        print("step: reading the disc", flush=True)
        prepare(args.image, args.out)
        print("step: disc ready", flush=True)
        return 0
    except (DiscError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr, flush=True)
        return 1


if __name__ == "__main__":
    sys.exit(main())
