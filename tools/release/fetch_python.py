# SPDX-License-Identifier: GPL-3.0-or-later
"""Download the pinned standalone Python for one platform, check its sha256,
and trim it for the release bundle.

    python tools/release/fetch_python.py --target aarch64-macos.13.0 --out build/tools/python

The launcher runs tools/release/*.py with this Python first, so a player
needs no Python of their own. The builds come from python-build-standalone
(github.com/astral-sh/python-build-standalone), release PBS_RELEASE, the
install_only_stripped archives. The checksums below were read from that
release's SHA256SUMS and from GitHub's own asset digests, which agree.

CPython is under the PSF License, which ships as lib/python3.12/LICENSE.txt
(LICENSE.txt at the top on Windows). The libraries the build links keep their own
licenses. NOTICE.txt in the output names the source.

The trim removes what our scripts never load: pip, the Tk GUI, IDLE, the
test suite and the C headers. On macOS and Linux, bin/ keeps only the
interpreter, as python3, so a zip holds no symlinks and no second copy.
"""

from __future__ import annotations

import argparse
import hashlib
import io
import shutil
import sys
import tarfile
import urllib.request
from pathlib import Path

PBS_RELEASE = "20261211"
PYTHON_VERSION = "3.12.16"
BASE_URL = f"https://github.com/astral-sh/python-build-standalone/releases/download/{PBS_RELEASE}"

# zig target prefix -> (python-build-standalone triple, sha256 of its archive)
PINS = {
    "aarch64-macos": ("aarch64-apple-darwin",
                      "3bd0bed8be496ce15ab7cd4e6d0426a43d72c238c3e101a618f078b8204ce937"),
    "x86_64-windows": ("x86_64-pc-windows-msvc",
                       "7e10570ab4d0c7b21560f86ddf8b2214f4192a9ec4428c57b8250adab68755cd"),
    "x86_64-linux": ("x86_64-unknown-linux-gnu",
                     "cd332a11067f6b347839bc5f88a350b0bc00437a1e1db7629d66e03a7d4fba56"),
}

# Paths under python/ that our scripts never load.
TRIM_UNIX = ["include", "share", "lib/itcl*", "lib/thread*", "lib/tcl*", "lib/tk*", "lib/libtcl*",
             "lib/libtk*", "lib/python3.12/lib-dynload/_tkinter*"]
TRIM_WINDOWS = ["include", "libs", "Scripts", "tcl", "pythonw.exe", "DLLs/_test*", "DLLs/_tkinter*",
                "DLLs/tcl*", "DLLs/tk*"]
TRIM_LIBRARY = ["ensurepip", "idlelib", "lib2to3", "test", "tkinter", "turtle.py", "turtledemo",
                "site-packages/pip", "site-packages/pip-*"]


def archive_name(triple: str) -> str:
    return f"cpython-{PYTHON_VERSION}+{PBS_RELEASE}-{triple}-install_only_stripped.tar.gz"


def pin_for(target: str) -> tuple[str, str]:
    for prefix, pin in PINS.items():
        if target.startswith(prefix):
            return pin
    raise SystemExit(f"error: no pinned Python for target {target}")


def fetch(url: str) -> bytes:
    request = urllib.request.Request(url, headers={"User-Agent": "am3d-release"})
    with urllib.request.urlopen(request, timeout=300) as response:
        return response.read()


def remove(path: Path) -> None:
    if path.is_dir() and not path.is_symlink():
        shutil.rmtree(path)
    else:
        path.unlink()


def trim(python: Path, windows: bool) -> None:
    library = python / ("Lib" if windows else "lib/python3.12")
    patterns = (TRIM_WINDOWS if windows else TRIM_UNIX) + [
        str((library / name).relative_to(python)) for name in TRIM_LIBRARY]
    for pattern in patterns:
        for path in python.glob(pattern):
            if path.exists() or path.is_symlink():
                remove(path)
    if not windows:
        bin_dir = python / "bin"
        interpreter = bin_dir / "python3.12"
        for path in bin_dir.iterdir():
            if path != interpreter:
                remove(path)
        interpreter.rename(bin_dir / "python3")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--target", required=True, help="zig target of the bundle, such as x86_64-windows-gnu")
    parser.add_argument("--out", type=Path, required=True, help="folder that receives the Python")
    args = parser.parse_args(argv)
    triple, expected = pin_for(args.target)
    name = archive_name(triple)
    url = f"{BASE_URL}/{name.replace('+', '%2B')}"
    data = fetch(url)
    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        print(f"error: {url} sha256 {actual}, pinned {expected}", file=sys.stderr)
        return 1
    if args.out.exists():
        shutil.rmtree(args.out)
    staging = args.out.with_name(args.out.name + ".staging")
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir(parents=True)
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as archive:
        archive.extractall(staging, filter="tar") if hasattr(tarfile, "data_filter") else archive.extractall(staging)
    python = staging / "python"
    trim(python, "windows" in args.target)
    (python / "NOTICE.txt").write_text(
        f"CPython {PYTHON_VERSION} from python-build-standalone release {PBS_RELEASE},\n"
        f"{url}\n"
        f"sha256 {actual}\n\n"
        "CPython is under the PSF License, in lib/python3.12/LICENSE.txt (LICENSE.txt\n"
        "beside python.exe on Windows). The libraries it links keep their own licenses, listed by\n"
        "python-build-standalone. pip, Tk, IDLE, the tests and the headers were removed.\n",
        encoding="ascii")
    python.rename(args.out)
    staging.rmdir()
    print(f"python {PYTHON_VERSION} {triple} sha256 {actual} -> {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
