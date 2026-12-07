# SPDX-License-Identifier: GPL-3.0-or-later
"""Download the pinned zig toolchain for one host and check its sha256.

    python tools/release/fetch_zig.py --host aarch64-macos --out build/tools/zig

The archive and checksum come from ziglang.org/download/index.json. The
release bundles this toolchain so a player can compile the game from their
own executable without installing a compiler. Zig is MIT licensed. Its
bundled LLVM, clang and libc++ keep their own licenses, which ship inside
the archive.
"""

from __future__ import annotations

import argparse
import hashlib
import io
import json
import platform
import shutil
import sys
import tarfile
import urllib.request
import zipfile
from pathlib import Path

ZIG_VERSION = "0.14.1"
INDEX_URL = "https://ziglang.org/download/index.json"


def host_key() -> str:
    machine = platform.machine().lower()
    arch = {"arm64": "aarch64", "aarch64": "aarch64", "x86_64": "x86_64", "amd64": "x86_64"}[machine]
    system = {"darwin": "macos", "linux": "linux", "windows": "windows"}[platform.system().lower()]
    return f"{arch}-{system}"


def fetch(url: str) -> bytes:
    request = urllib.request.Request(url, headers={"User-Agent": "am3d-release"})
    with urllib.request.urlopen(request, timeout=120) as response:
        return response.read()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--host", default=None, help="zig host key, default this machine")
    parser.add_argument("--out", type=Path, required=True, help="folder that receives the toolchain")
    args = parser.parse_args(argv)
    key = args.host or host_key()
    entry = json.loads(fetch(INDEX_URL))[ZIG_VERSION][key]
    url, expected = entry["tarball"], entry["shasum"]
    data = fetch(url)
    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        print(f"error: {url} sha256 {actual}, index says {expected}", file=sys.stderr)
        return 1
    if args.out.exists():
        shutil.rmtree(args.out)
    staging = args.out.with_name(args.out.name + ".staging")
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir(parents=True)
    if url.endswith(".zip"):
        zipfile.ZipFile(io.BytesIO(data)).extractall(staging)
    else:
        with tarfile.open(fileobj=io.BytesIO(data), mode="r:xz") as archive:
            archive.extractall(staging, filter="tar") if hasattr(tarfile, "data_filter") else archive.extractall(staging)
    (top,) = list(staging.iterdir())
    top.rename(args.out)
    staging.rmdir()
    print(f"zig {ZIG_VERSION} {key} sha256 {actual} -> {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
