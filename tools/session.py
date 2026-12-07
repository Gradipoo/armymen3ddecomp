#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run the translated native session from the owner's disc in one command.

The session reads its disc track from AM3D_RECOMP_TRACK_* variables. This
tool fills them from the cue, sets the optional tape, log and entry
variables, and starts build/program/am3d_native_session --translated.

Examples:
  python3 tools/session.py                                  # play Alpine
  python3 tools/session.py --frontend --two-player          # original menus
  python3 tools/session.py --hidden --frames 209 --tape build/frontend/alp/t209.tape
  python3 tools/session.py --pads build/mul1-keyboard2.pads --hidden --log build/k2.tsv
  python3 tools/session.py --print-env > build/session.env  # for manual runs
  python3 tools/session.py -- --fps 144 --scaling integer   # session options

The cue comes from --disc or AM3D_DISC. Logs and tapes stay under build/.
Run tools/env_vars.py for every variable the session reads.
"""
from __future__ import annotations

import argparse
import os
import shlex
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from disc import DiscError, open_data_track  # noqa: E402

REPO = Path(__file__).resolve().parent.parent

# Variables this tool owns. They are cleared first so a stale shell
# value cannot change a run.
OWNED = (
    "AM3D_FRONTEND", "AM3D_TWO_PLAYER", "AM3D_RECOMP_INPUT_TAPE", "AM3D_RECOMP_INPUT_TAPE2",
    "AM3D_RECOMP_INPUT_PADS", "AM3D_RECOMP_RECORD_PADS", "AM3D_RECOMP_CHECKPOINT_LOG",
    "AM3D_RECOMP_WATCH_WORDS", "AM3D_RECOMP_CONTROL_STATE", "AM3D_RECOMP_CONTROL_PADS",
    "AM3D_LOCAL_SLOT",
)


def find_session(build: Path) -> Path:
    """The session executable in a build folder. Single-config builds put it
    at the top. Visual Studio and Xcode builds put it under the config."""
    name = "am3d_native_session.exe" if os.name == "nt" else "am3d_native_session"
    for folder in (build, build / "Release", build / "RelWithDebInfo", build / "Debug"):
        if (folder / name).is_file():
            return folder / name
    return build / name


def track_env(cue: Path) -> dict[str, str]:
    with open_data_track(cue, include_toc=True) as track:
        return {
            "AM3D_RECOMP_TRACK_FILE": str(Path(track.path).resolve()),
            "AM3D_RECOMP_TRACK_FIRST": str(track.start),
            "AM3D_RECOMP_TRACK_COUNT": str(track.count),
            "AM3D_RECOMP_TRACK_TOC": ",".join(map(str, track.track_positions)),
            "AM3D_RECOMP_CUE": str(cue.resolve()),
        }


def session_env(args) -> dict[str, str]:
    env: dict[str, str] = {}
    env.update(track_env(args.disc))
    if args.frontend:
        env["AM3D_FRONTEND"] = "1"
    if args.two_player:
        env["AM3D_TWO_PLAYER"] = "1"
    paths = {
        "AM3D_RECOMP_INPUT_TAPE": args.tape,
        "AM3D_RECOMP_INPUT_TAPE2": args.tape2,
        "AM3D_RECOMP_INPUT_PADS": args.pads,
        "AM3D_RECOMP_RECORD_PADS": args.record,
        "AM3D_RECOMP_CHECKPOINT_LOG": args.log,
    }
    for name, value in paths.items():
        if value is not None:
            env[name] = str(value.resolve())
    if args.watch:
        if args.log is None:
            raise DiscError("--watch needs --log, the watched words are columns of that log")
        watch = args.log.with_suffix(".watch.txt")
        words = [int(word, 16) for word in args.watch.split(",") if word]
        watch.parent.mkdir(parents=True, exist_ok=True)
        watch.write_text("".join(f"{word:08x}\n" for word in words), encoding="ascii")
        env["AM3D_RECOMP_WATCH_WORDS"] = str(watch.resolve())
    return env


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=__doc__.split("\n\n")[0],
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="\n".join(__doc__.split("\n\n")[1:]),
    )
    parser.add_argument("--disc", type=Path, default=os.environ.get("AM3D_DISC"),
                        help="cue path, default AM3D_DISC")
    parser.add_argument("--build", type=Path, default=REPO / "build" / "program",
                        help="build directory, default build/program")
    parser.add_argument("--frontend", action="store_true", help="start at the original menus")
    parser.add_argument("--two-player", action="store_true",
                        help="plug in pad 2 (MUL1, and the 2 PLAYERS menu entry)")
    parser.add_argument("--tape", type=Path, help="pad 1 tape, one word per VBlank")
    parser.add_argument("--tape2", type=Path, help="pad 2 tape")
    parser.add_argument("--pads", type=Path, help="two-pad tape from a recording")
    parser.add_argument("--record", type=Path, help="record both applied pads here")
    parser.add_argument("--log", type=Path, help="checkpoint TSV, one row per VBlank")
    parser.add_argument("--watch", help="comma-separated hex guest words to add to --log")
    parser.add_argument("--frames", type=int, help="stop after N VBlanks")
    parser.add_argument("--hidden", action="store_true",
                        help="no window pacing or blending, as fast as the host runs")
    parser.add_argument("--print-env", action="store_true",
                        help="print export lines instead of running")
    parser.add_argument("session_args", nargs="*", help="after --, passed to the session")
    args = parser.parse_args(argv)

    try:
        if not args.disc:
            raise DiscError("pass --disc or set AM3D_DISC")
        if not Path(args.disc).is_file():
            raise DiscError(f"cue not found: {args.disc}")
        args.disc = Path(args.disc)
        env = session_env(args)
    except DiscError as error:
        print(f"error: {error}", file=sys.stderr)
        return 2

    if args.print_env:
        for name, value in env.items():
            print(f"export {name}={shlex.quote(value)}")
        return 0

    exe = find_session(args.build)
    if not exe.is_file():
        print(f"error: build {exe} first, see README.md", file=sys.stderr)
        return 2
    command = [str(exe), "--translated"]
    if args.hidden:
        command.append("--hidden")
    if args.frames is not None:
        command += ["--frames", str(args.frames)]
    command += args.session_args

    run_env = {name: value for name, value in os.environ.items() if name not in OWNED}
    run_env.update(env)
    if args.hidden:
        run_env.setdefault("SDL_VIDEODRIVER", "dummy")
        run_env.setdefault("SDL_AUDIODRIVER", "dummy")
    start = time.monotonic()
    status = subprocess.run(command, cwd=REPO, env=run_env, check=False).returncode
    print(f"session exited {status} after {time.monotonic() - start:.1f} s", file=sys.stderr)
    return status


if __name__ == "__main__":
    sys.exit(main())
