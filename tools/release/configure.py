# SPDX-License-Identifier: GPL-3.0-or-later
"""Configure a CMake build that compiles with the bundled zig. Used by CI.

    python tools/release/configure.py --zig build/tools/zig --target aarch64-macos.13.0 \\
        --build build/zig-libs --prefix /path/to/sdl2 --version v0.1.0-alpha

The libraries and the launcher must come from the same zig the player gets,
so the player's build of the game links against them. CMake takes the
archiver as one program, so this writes small `zig ar` and `zig ranlib`
wrappers into the build folder.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def zig_program(zig: Path) -> Path:
    name = "zig.exe" if os.name == "nt" else "zig"
    return (zig / name).resolve() if zig.is_dir() else zig.resolve()


def write_wrapper(folder: Path, name: str, zig: Path, command: str) -> Path:
    folder.mkdir(parents=True, exist_ok=True)
    if os.name == "nt":
        path = folder / f"{name}.cmd"
        path.write_text(f'@"{zig}" {command} %*\r\n', encoding="ascii")
    else:
        path = folder / name
        path.write_text(f'#!/bin/sh\nexec "{zig}" {command} "$@"\n', encoding="ascii")
        path.chmod(0o755)
    return path


def cmake_command(zig: Path, target: str, build: Path, prefix: Path | None, version: str,
                  sdl: bool, system: str | None, sdl_dir: Path | None = None) -> list[str]:
    tools = build / "zig-tools"
    archiver = write_wrapper(tools, "zig-ar", zig, "ar")
    ranlib = write_wrapper(tools, "zig-ranlib", zig, "ranlib")
    command = [
        "cmake", "-S", str(ROOT), "-B", str(build), "-G", "Ninja",
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_C_COMPILER={zig}", f"-DCMAKE_C_COMPILER_ARG1=cc -target {target}",
        f"-DCMAKE_CXX_COMPILER={zig}", f"-DCMAKE_CXX_COMPILER_ARG1=c++ -target {target}",
        f"-DCMAKE_AR={archiver}", f"-DCMAKE_RANLIB={ranlib}",
        f"-DAM3D_WITH_SDL2={'ON' if sdl else 'OFF'}",
        f"-DAM3D_VERSION={version}",
    ]
    if prefix is not None:
        command.append(f"-DCMAKE_PREFIX_PATH={prefix.resolve()}")
    if sdl_dir is not None:
        # zig reports no multiarch folder, so CMake misses lib/x86_64-linux-gnu/cmake.
        command.append(f"-DSDL2_DIR={sdl_dir.resolve()}")
    if system is not None:
        # A cross build on the developer machine, to compile another platform's code.
        command.append(f"-DCMAKE_SYSTEM_NAME={system}")
    return command


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--zig", type=Path, required=True, help="zig folder or program")
    parser.add_argument("--target", required=True, help="zig target, such as x86_64-windows-gnu")
    parser.add_argument("--build", type=Path, required=True, help="CMake build folder")
    parser.add_argument("--prefix", type=Path, help="SDL2 install prefix for find_package")
    parser.add_argument("--sdl-dir", type=Path, help="folder that holds SDL2Config.cmake")
    parser.add_argument("--version", default="dev", help="shown in the launcher corner")
    parser.add_argument("--no-sdl", action="store_true", help="skip SDL2 targets")
    parser.add_argument("--system", help="CMAKE_SYSTEM_NAME for a cross build")
    args = parser.parse_args(argv)
    command = cmake_command(zig_program(args.zig), args.target, args.build.resolve(), args.prefix,
                            args.version, not args.no_sdl, args.system, args.sdl_dir)
    print(" ".join(command), flush=True)
    return subprocess.call(command)


if __name__ == "__main__":
    sys.exit(main())
