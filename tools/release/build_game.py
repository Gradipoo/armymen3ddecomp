# SPDX-License-Identifier: GPL-3.0-or-later
"""Build the playable game from the player's own executable.

    python tools/release/build_game.py --exe DISC/SLUS_004.91 --out WORK

Runs on the player's machine, from the release bundle. Translates the
player's SLUS_004.91 into C++ under WORK/gen, compiles it with the bundled
zig toolchain, and links it with our prebuilt libraries into
WORK/am3d_game. Nothing from the game leaves WORK. The bundle layout:

    zig/                   the zig toolchain from fetch_zig.py
    sdl/include, sdl/lib   SDL2 headers and the shared library
    lib/                   our static libraries, built with the same zig
    target.txt             the zig target the libraries were built for
    components/, src/, tools/, config/, docs/research/re/game-functions.tsv

Progress lines start with "step:" so the launcher can show them.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import hashlib
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

SHARDS = 16
# Link order of the native session (CMakeLists.txt, am3d_native_session).
LIBRARIES = ["am3d_platform_sdl2", "am3d_net", "am3d_platform_core", "am3d_exe", "am3d_disc_data",
             "am3d_recomp_runtime"]
INCLUDES = ["src/platform", "components/platform", "components/exe", "components/recomp", "components/net"]
SESSION_SOURCES = ["src/native_session.cpp", "components/recomp/host_session.cpp"]
# Bumped when the build steps change, so the launcher rebuilds.
BUILD_VERSION = "1"


def step(text: str) -> None:
    print(f"step: {text}", flush=True)


def zig_path(root: Path) -> Path:
    return root / "zig" / ("zig.exe" if os.name == "nt" else "zig")


def exe_name(name: str, target: str) -> str:
    return name + (".exe" if "windows" in target else "")


def build_stamp(exe: Path, root: Path) -> str:
    """Identifies one build: the executable, the bundle and this script."""
    digest = hashlib.sha256()
    digest.update(exe.read_bytes())
    digest.update(BUILD_VERSION.encode())
    digest.update((root / "target.txt").read_bytes())
    # The macOS game finds SDL in the bundle by path, so a moved bundle builds again.
    digest.update(str(root.resolve()).encode())
    for name in LIBRARIES:
        digest.update(hashlib.sha256(library_path(root, name).read_bytes()).digest())
    return digest.hexdigest()


def library_path(root: Path, name: str) -> Path:
    return root / "lib" / f"lib{name}.a"


def translate(exe: Path, gen: Path) -> None:
    import recomp_program
    import recomp_pilot
    if hashlib.sha256(exe.read_bytes()).hexdigest() != recomp_pilot.USA_SHA256:
        raise ValueError(f"{exe} is not the USA release SLUS-00491")
    recomp_program.generate(exe, ROOT / "config" / "function_tags.csv", gen, SHARDS)


def compile_one(zig: Path, target: str, source: Path, obj: Path, root: Path, sdl: Path) -> str:
    command = [str(zig), "c++", "-target", target, "-std=c++17", "-O2", "-DNDEBUG", "-c", str(source),
               "-o", str(obj), "-DSDL_MAIN_HANDLED", "-DAM3D_RECOMP_SESSION", '-DAM3D_RECOMP_EXE_PATH=""',
               "-isystem", str(sdl / "include"), "-isystem", str(sdl / "include" / "SDL2")]
    for folder in INCLUDES:
        command += ["-I", str(root / folder)]
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(f"compile {source.name} failed:\n{result.stderr[-4000:]}")
    return source.name


def link(zig: Path, target: str, objects: list[Path], root: Path, sdl: Path, out: Path) -> None:
    command = [str(zig), "c++", "-target", target, "-o", str(out)] + [str(o) for o in objects]
    command += [str(library_path(root, name)) for name in LIBRARIES]
    if "windows" in target:
        # zig's -l does not look for the mingw import library name.
        command += [str(sdl / "lib" / "libSDL2.dll.a"), "-lws2_32"]
    elif "macos" in target:
        # Load the libSDL2 the launcher itself loads. The player approved that
        # file for Gatekeeper; a copy of the unapproved sdl/lib file is blocked.
        command += ["-L", str(sdl / "lib"), "-lSDL2", "-Xlinker", "-rpath", "-Xlinker", str(root.resolve())]
    else:
        command += ["-L", str(sdl / "lib"), "-lSDL2", "-lpthread", "-Wl,-rpath,$ORIGIN"]
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(f"link failed:\n{result.stderr[-4000:]}")


def copy_sdl(sdl: Path, target: str, out_dir: Path) -> None:
    if "macos" in target:
        # The game loads libSDL2 from the bundle root. Remove copies an older
        # release left here, which would load first or be blocked.
        for path in out_dir.glob("libSDL2*.dylib"):
            path.chmod(0o644)
            path.unlink()
        return
    pattern = "SDL2.dll" if "windows" in target else "libSDL2*.so*"
    folder = sdl / ("bin" if "windows" in target else "lib")
    for path in folder.glob(pattern):
        replace_file(path, out_dir / path.name)


def replace_file(source: Path, target: Path) -> None:
    """Copy over an older file, even a read-only one from a previous release."""
    if target.exists() or target.is_symlink():
        target.chmod(0o644)
        target.unlink()
    shutil.copyfile(source, target)


# Stands in for the translated program in --selftest. No game code.
STUB_PROGRAM = """#include "program.hpp"
namespace am3d::recomp {
CompiledFunction program_lookup(uint32_t) { return nullptr; }
RuntimeConfig program_runtime_config() { return RuntimeConfig{}; }
}
"""


def selftest(root: Path, sdl: Path, target: str, zig: Path, out: Path) -> int:
    """Compile and link the session against a stub program. Needs no disc."""
    out.mkdir(parents=True, exist_ok=True)
    stub = out / "stub_program.cpp"
    stub.write_text(STUB_PROGRAM, encoding="ascii")
    sources = [stub] + [root / name for name in SESSION_SOURCES]
    for source in sources:
        compile_one(zig, target, source, out / (source.stem + ".o"), root, sdl)
    game = out / exe_name("am3d_selftest", target)
    link(zig, target, [out / (source.stem + ".o") for source in sources], root, sdl, game)
    copy_sdl(sdl, target, out)
    step(f"selftest linked {game.name}")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--exe", type=Path, help="the player's SLUS_004.91")
    parser.add_argument("--selftest", action="store_true",
                        help="link the session against a stub program, without a disc")
    parser.add_argument("--out", type=Path, required=True, help="work folder outside the bundle")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    parser.add_argument("--check", action="store_true",
                        help="exit 0 when WORK already holds a build of this executable and bundle")
    args = parser.parse_args(argv)
    if args.selftest:
        try:
            return selftest(ROOT, ROOT / "sdl", (ROOT / "target.txt").read_text(encoding="ascii").strip(),
                            zig_path(ROOT), args.out.resolve())
        except (OSError, RuntimeError) as exc:
            print(f"error: {exc}", file=sys.stderr, flush=True)
            return 1
    if args.exe is None:
        parser.error("--exe is required")
    if args.check:
        stamp = args.out / "build.stamp"
        current = stamp.is_file() and stamp.read_text(encoding="ascii").strip() == build_stamp(args.exe, ROOT)
        print("up to date" if current else "build needed")
        return 0 if current else 1
    root = ROOT
    sdl = root / "sdl"
    target = (root / "target.txt").read_text(encoding="ascii").strip()
    zig = zig_path(root)
    out = args.out.resolve()
    gen, objs = out / "gen", out / "obj"
    for folder in (gen, objs):
        folder.mkdir(parents=True, exist_ok=True)
    try:
        step("translating the game executable")
        translate(args.exe, gen)
        sources = [gen / "dispatch.cpp"] + [gen / f"functions_{i}.cpp" for i in range(SHARDS)]
        sources += [root / name for name in SESSION_SOURCES]
        done = 0
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
            futures = [pool.submit(compile_one, zig, target, source, objs / (source.stem + ".o"), root, sdl)
                       for source in sources]
            for future in concurrent.futures.as_completed(futures):
                future.result()
                done += 1
                step(f"compiling {done}/{len(sources)}")
        step("linking")
        game = out / exe_name("am3d_game", target)
        link(zig, target, [objs / (source.stem + ".o") for source in sources], root, sdl, game)
        copy_sdl(sdl, target, out)
        (out / "build.stamp").write_text(build_stamp(args.exe, root) + "\n", encoding="ascii")
        step("ready")
        return 0
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"error: {exc}", file=sys.stderr, flush=True)
        return 1


if __name__ == "__main__":
    sys.exit(main())
