# SPDX-License-Identifier: GPL-3.0-or-later
"""Run the cold-entry probe with the same executable used for generation."""

import argparse
import hashlib
from pathlib import Path
import subprocess
import sys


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
        return subprocess.run([str(args.probe.resolve())], input=image, check=False).returncode
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
