# SPDX-License-Identifier: GPL-3.0-or-later
"""Run the cold-entry probe with the same executable used for generation."""

import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

from disc import DiscError, open_data_track


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("image_hash", type=Path)
    parser.add_argument("probe", type=Path)
    args = parser.parse_args()
    try:
        image = args.image.read_bytes()
        expected = args.image_hash.read_text(encoding="ascii").strip()
        if hashlib.sha256(image).hexdigest() != expected:
            raise ValueError("the executable differs from the image used for translation")
        env = os.environ.copy()
        cue = env.get("AM3D_DISC")
        if cue:
            with open_data_track(Path(cue), include_toc=True) as track:
                env["AM3D_RECOMP_TRACK_FILE"] = str(track.path.resolve())
                env["AM3D_RECOMP_TRACK_FIRST"] = str(track.start)
                env["AM3D_RECOMP_TRACK_COUNT"] = str(track.count)
                env["AM3D_RECOMP_TRACK_TOC"] = ",".join(map(str, track.track_positions))
        return subprocess.run([str(args.probe.resolve())], input=image, check=False, env=env).returncode
    except (DiscError, OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
