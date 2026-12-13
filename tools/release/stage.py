# SPDX-License-Identifier: GPL-3.0-or-later
"""Assemble the release bundle for one platform. Used by CI.

    python tools/release/stage.py --target aarch64-macos.13.0 --zig build/tools/zig \\
        --libs build/zig-libs --launcher build/zig-libs/am3d_launcher \\
        --relay build/zig-libs/am3d_relay \\
        --sdl-include /opt/homebrew/include --sdl-lib /opt/homebrew/lib --out build/release/am3d

The bundle holds our code and tools, and with --python a Python to run
them. No game file goes in. Each
player builds the game from their own disc with tools/release/build_game.py.
"""

from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))

from build_game import LIBRARIES  # noqa: E402

SOURCE_TREES = ["components", "src"]
SOURCE_SUFFIXES = {".h", ".hpp", ".c", ".cpp", ".inc"}
FILES = ["LICENSE", "LEGAL.md", "config/function_tags.csv", "docs/research/re/game-functions.tsv",
         "docs/RELEASE.md"]


def copy_tree(src: Path, dst: Path, suffixes: set[str] | None = None) -> None:
    for path in src.rglob("*"):
        if path.is_file() and (suffixes is None or path.suffix in suffixes):
            target = dst / path.relative_to(src)
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, target)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--target", required=True, help="zig target the libraries were built for")
    parser.add_argument("--zig", type=Path, required=True)
    parser.add_argument("--libs", type=Path, required=True, help="folder with our static libraries")
    parser.add_argument("--launcher", type=Path, required=True)
    parser.add_argument("--relay", type=Path, help="am3d_relay, which Host game starts for online play")
    parser.add_argument("--sdl-include", type=Path, required=True, help="folder that holds SDL2/")
    parser.add_argument("--sdl-lib", type=Path, required=True, help="SDL2 link library folder")
    parser.add_argument("--sdl-bin", type=Path, help="SDL2.dll folder on Windows")
    parser.add_argument("--python", type=Path, help="Python from fetch_python.py, run by the launcher first")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args(argv)
    out = args.out
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    windows = "windows" in args.target

    shutil.copytree(args.zig, out / "zig", symlinks=False)
    if args.python:
        shutil.copytree(args.python, out / "python", symlinks=False)
    for tree in SOURCE_TREES:
        copy_tree(ROOT / tree, out / tree, SOURCE_SUFFIXES)
    (out / "tools").mkdir()
    for path in (ROOT / "tools").glob("*.py"):
        shutil.copy2(path, out / "tools" / path.name)
    copy_tree(ROOT / "tools" / "release", out / "tools" / "release", {".py"})
    for name in FILES:
        (out / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / name, out / name)

    (out / "lib").mkdir()
    for name in LIBRARIES:
        shutil.copy2(args.libs / f"lib{name}.a", out / "lib" / f"lib{name}.a")
    (out / "target.txt").write_text(args.target + "\n", encoding="ascii")

    sdl = out / "sdl"
    copy_tree(args.sdl_include / "SDL2", sdl / "include" / "SDL2")
    (sdl / "lib").mkdir(parents=True)
    patterns = ["libSDL2.dll.a"] if windows else ["libSDL2*.dylib", "libSDL2*.so*", "libSDL2.so"]
    for pattern in patterns:
        for path in args.sdl_lib.glob(pattern):
            shutil.copy2(path, sdl / "lib" / path.name, follow_symlinks=True)
    if windows:
        (sdl / "bin").mkdir()
        shutil.copy2(args.sdl_bin / "SDL2.dll", sdl / "bin" / "SDL2.dll")
        shutil.copy2(args.sdl_bin / "SDL2.dll", out / "SDL2.dll")
    else:
        for path in (sdl / "lib").iterdir():
            if path.suffix == ".dylib" or ".so" in path.name:
                shutil.copy2(path, out / path.name)

    launcher_name = "am3d_launcher" + (".exe" if windows else "")
    shutil.copy2(args.launcher, out / launcher_name)
    if args.relay:
        shutil.copy2(args.relay, out / ("am3d_relay" + (".exe" if windows else "")))
    print(f"staged {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
