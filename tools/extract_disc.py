#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Dump ISO9660 files from the USA disc and check the data-track hash.

The expected hash is the SHA-256 of Army Men 3D (USA), serial SLUS-00491,
track 1 (MODE2/2352). The bin and the extracted tree stay on the machine
that owns the disc. They are not committed.

    python3 tools/extract_disc
    python3 tools/extract_disc --cue PATH --out build/files
    python3 tools/extract_disc --check
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HASH_FILE = ROOT / "config" / "usa_track1.sha256"
DEFAULT_CUE = ROOT / "Army Men 3D (USA)" / "Army Men 3D (USA).cue"


def _load_disc():
    path = Path(__file__).resolve().parent / "disc.py"
    spec = importlib.util.spec_from_file_location("am3d_disc", path)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"cannot load {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def track1_bin(cue_path: Path) -> Path:
    disc = _load_disc()
    tracks = disc.parse_cue(cue_path)
    track1 = next((item for item in tracks if item.number == 1), None)
    if track1 is None:
        raise disc.DiscError("cue has no track 1")
    if not track1.path.is_file():
        raise disc.DiscError(f"bin not found: {track1.path}")
    return track1.path


def expected_track1() -> str:
    if not HASH_FILE.is_file():
        raise ValueError(f"missing disc hash: {HASH_FILE}")
    text = HASH_FILE.read_text(encoding="utf-8").strip().lower()
    if len(text) != 64 or any(ch not in "0123456789abcdef" for ch in text):
        raise ValueError(f"bad disc hash in {HASH_FILE}")
    return text


def require_track1(path: Path, expected: str | None = None) -> str:
    wanted = expected_track1() if expected is None else expected
    got = sha256_file(path)
    if got != wanted:
        raise ValueError(f"track 1 hash {got} != {wanted}")
    return got


def cue_path_from(text: str | None) -> Path:
    chosen = text or os.environ.get("AM3D_DISC")
    if not chosen:
        chosen = str(DEFAULT_CUE)
    return Path(chosen)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Extract the USA disc after checking its hash.")
    parser.add_argument("--cue", help="Cue path. Defaults to AM3D_DISC, then the local USA cue.")
    parser.add_argument("--out", type=Path, help="Output directory. Default: build/files")
    parser.add_argument("--check", action="store_true", help="Check the hash and do not write files.")
    args = parser.parse_args(argv)
    disc = _load_disc()
    try:
        cue_path = cue_path_from(args.cue)
        if not cue_path.is_file():
            raise disc.DiscError(f"cue not found: {cue_path}")
        data = track1_bin(cue_path)
        digest = require_track1(data)
        print(f"track 1 {digest}")
        if args.check:
            return 0
        out = args.out if args.out is not None else ROOT / "build" / "files"
        names = disc.extract_cue(cue_path, out)
        print(f"files {len(names)} out {out}")
        return 0
    except (disc.DiscError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
