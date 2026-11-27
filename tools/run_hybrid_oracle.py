#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Build the working host against the retained local F6 objects and run its legal gate."""

import argparse
import hashlib
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
OWNER_EXE_SHA = "21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4"
VRAM_SHA = "020cadb23f99acaa6f469f9794c844bc42a80adc93506581931bdb302df336e9"
DISPLAY_SHA = "0c5cc90b079d0d9c1ded1376357d23a9782a704a83e01731f50ccd162e246492"


def hexdigest(data):
    return hashlib.sha256(data).hexdigest()


def verify_gate(directory):
    dump = directory / "build" / "coverage-vram-legal.bin"
    if not dump.is_file():
        raise ValueError("the guest stopped before producing the legal upload buffer")
    vram = dump.read_bytes()
    metadata = dict(line.split() for line in
                    (dump.parent / "coverage-disp.txt").read_text().splitlines())
    if len(vram) != 1024 * 512 * 2 or any(metadata.get(k) != v for k, v in (
        ("disp_set", "1"), ("disp_x", "0"), ("disp_y", "240"),
        ("disp_w", "320"), ("disp_h", "240"),
    )):
        raise ValueError(f"unexpected VRAM size or legal display metadata: {metadata}")
    crop = b"".join(vram[row * 2048:row * 2048 + 640] for row in range(240, 480))
    vram_hash, display_hash = hexdigest(vram), hexdigest(crop)
    print(f"VRAM    {vram_hash}\ndisplay {display_hash}", flush=True)
    if (vram_hash, display_hash) != (VRAM_SHA, DISPLAY_SHA):
        raise ValueError("legal upload hash mismatch")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--show", action="store_true", help="hold the legal frame in an SDL2 window")
    mode.add_argument("--probe-past-legal", action="store_true",
                      help="log a bounded headless continuation with resolver-backed file payloads")
    parser.add_argument("--zero-swaps", action="store_true", help="use all recompiled guest functions")
    parser.add_argument("--resolve-files", action="store_true",
                        help="read named file payloads through the resolver")
    args = parser.parse_args()
    try:
        if (ROOT / "tools" / "STOP").exists():
            raise ValueError("tools/STOP is present")
        disc = ROOT / "build" / "disc"
        if hexdigest((disc / "SLUS_004.91").read_bytes()) != OWNER_EXE_SHA:
            raise ValueError("unexpected USA executable SHA-256")
        object_dir = ROOT / "build" / "f6" / "obj"
        retained = [object_dir / f"fn_{n:02d}.o" for n in range(25)]
        retained += [object_dir / name for name in ("main.o", "table.o", "unaligned.o")]
        include = ROOT / "build" / "f3"
        if not (include / "host.hpp").is_file() or not all(p.is_file() for p in retained):
            raise ValueError("the compatible local F3 header and F6 translation objects are required")
        base = ROOT / "build" / "hybrid-oracle"
        base.mkdir(parents=True, exist_ok=True)
        run = Path(tempfile.mkdtemp(prefix="run-", dir=base))
        (run / "build").mkdir()
        for dst, src in (
            ("docs", ROOT / "docs"),
            ("config", ROOT / "config"),
            ("build/disc", disc),
            ("Army Men 3D (USA)", ROOT / "Army Men 3D (USA)"),
        ):
            (run / dst).symlink_to(src, target_is_directory=True)

        for source in ("src/game/fn_80045aa8.c", "src/cd/file_layer.c",
                       "src/platform/path_table.c", "src/platform/resolver.c"):
            obj = run / (Path(source).stem + ".o")
            subprocess.run(["clang", "-std=c11", "-O2", "-Isrc/mem", "-Isrc/platform",
                            "-c", source, "-o", obj], cwd=ROOT, check=True)
            retained.append(obj)
        compile_flags = ["-std=c++17", "-O2", f"-I{include}", "-Isrc/mem"]
        sources = ["patches/hybrid-host.cpp"]
        libraries = []
        if args.show:
            compile_flags += ["-DAM3D_HYBRID_SDL"] + shlex.split(
                subprocess.check_output(["sdl2-config", "--cflags"], text=True))
            sources.append("patches/hybrid-sdl.cpp")
            libraries = shlex.split(subprocess.check_output(["sdl2-config", "--libs"], text=True))
        binary = run / "am3d_hybrid"
        subprocess.run(["clang++", *compile_flags, *sources, *retained, *libraries,
                        "-o", binary], cwd=ROOT, check=True)
        if (ROOT / "tools" / "STOP").exists():
            raise ValueError("tools/STOP is present")

        env = {k: v for k, v in os.environ.items() if not k.startswith("AM3D_")}
        env["AM3D_CONTINUE"] = "1"
        if args.probe_past_legal:
            env["AM3D_PROBE_PAST_LEGAL"] = "1"
        if args.resolve_files or args.probe_past_legal:
            env["AM3D_RESOLVE_FILES"] = "1"
        if args.zero_swaps:
            env["AM3D_ZERO_SWAPS"] = "1"
        print(f"Run logs and upload evidence: {run}", flush=True)
        timeout = None if args.show else 300 if args.probe_past_legal else 150
        result = subprocess.run([binary], cwd=run, env=env, timeout=timeout)
        if result.returncode not in (0, 2):
            raise ValueError(f"hybrid exited {result.returncode}")
        verify_gate(run)
        if args.show and not (run / "build" / "window-legal.txt").is_file():
            raise ValueError("SDL did not present the earlier legal frame")
        return 0
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
