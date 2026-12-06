# SPDX-License-Identifier: GPL-3.0-or-later
"""Record a native MUL1 match, then check that it replays the same way.

record: opens the translated two-player window. Play with a controller.
The applied pads go to OUT.pads and the checkpoints to OUT.tsv.

check: replays OUT.pads from cold entry twice without a window. Both
checkpoint logs must match. Reports the flag return (event 4 or 5 at
0x8009f860) and the win screen (5 or 6 at 0x800a0200).

The cue comes from --disc or AM3D_DISC. Outputs stay under build/.
"""

import argparse
import os
from pathlib import Path
import subprocess
import sys

from disc import DiscError, open_data_track

REPO = Path(__file__).resolve().parent.parent
SESSION = REPO / "build" / "program" / "am3d_native_session"
EVENT_WORD = 0x8009F860
SCREEN_WORD = 0x800A0200
# Capture event and win screen (call-8004232c.md), then GreenSarge and
# GreenTank2 X/Y on the cold MUL1 load (mul1-two-player-map.md).
WATCH = [EVENT_WORD, SCREEN_WORD, 0x8013A4D0, 0x8013A4D4, 0x80134AAC, 0x80134AB0]
PLAYER_WINS = {4: 1, 5: 2}


def session_env(cue: Path, watch_file: Path) -> dict:
    env = os.environ.copy()
    with open_data_track(cue, include_toc=True) as track:
        env["AM3D_RECOMP_TRACK_FILE"] = str(track.path.resolve())
        env["AM3D_RECOMP_TRACK_FIRST"] = str(track.start)
        env["AM3D_RECOMP_TRACK_COUNT"] = str(track.count)
        env["AM3D_RECOMP_TRACK_TOC"] = ",".join(map(str, track.track_positions))
    env["AM3D_TWO_PLAYER"] = "1"
    env["AM3D_RECOMP_WATCH_WORDS"] = str(watch_file)
    for name in ("AM3D_RECOMP_INPUT_TAPE", "AM3D_RECOMP_INPUT_TAPE2", "AM3D_RECOMP_INPUT_PADS",
                 "AM3D_RECOMP_RECORD_PADS", "AM3D_RECOMP_CONTROL_STATE",
                 "AM3D_RECOMP_CONTROL_PADS", "AM3D_LOCAL_SLOT"):
        env.pop(name, None)
    return env


def write_watch(out: Path) -> Path:
    path = out.with_suffix(".watch.txt")
    path.write_text("".join(f"{address:08x}\n" for address in WATCH), encoding="ascii")
    return path


def read_log(path: Path) -> list[list[str]]:
    rows = path.read_text(encoding="ascii").splitlines()
    return [row.split("\t") for row in rows[1:]]


def milestones(rows: list[list[str]]) -> dict:
    found = {}
    for row in rows:
        frame = int(row[0])
        event = int(row[5], 16)
        screen = int(row[6], 16)
        if event in PLAYER_WINS and "flag_return" not in found:
            found["flag_return"] = (frame, event)
        if screen in (5, 6) and "win_screen" not in found:
            found["win_screen"] = (frame, screen)
    return found


def record(args) -> int:
    out = args.out
    out.parent.mkdir(parents=True, exist_ok=True)
    env = session_env(args.disc, write_watch(out))
    env["AM3D_RECOMP_RECORD_PADS"] = str(out.with_suffix(".pads"))
    env["AM3D_RECOMP_CHECKPOINT_LOG"] = str(out.with_suffix(".tsv"))
    print(f"recording to {out.with_suffix('.pads')}. Close the window to stop.")
    status = subprocess.run([str(SESSION), "--translated"], cwd=REPO, env=env, check=False).returncode
    found = milestones(read_log(out.with_suffix(".tsv")))
    print_milestones(found)
    print(f"check it with: python3 tools/mul1_native.py check {out}")
    return status


def print_milestones(found: dict) -> None:
    if "flag_return" in found:
        frame, event = found["flag_return"]
        print(f"flag return: frame {frame}, event {event} (Player {PLAYER_WINS[event]})")
    else:
        print("flag return: not reached")
    if "win_screen" in found:
        frame, screen = found["win_screen"]
        print(f"win screen: frame {frame}, screen {screen}")
    else:
        print("win screen: not reached")


def check(args) -> int:
    out = args.out
    pads = out.with_suffix(".pads")
    frames = sum(1 for line in pads.read_text(encoding="ascii").splitlines() if line.strip())
    if frames == 0:
        print(f"error: {pads} is empty", file=sys.stderr)
        return 2
    watch = write_watch(out)
    logs = []
    for run in (1, 2):
        env = session_env(args.disc, watch)
        env["AM3D_RECOMP_INPUT_PADS"] = str(pads)
        log = out.with_name(f"{out.name}.replay{run}.tsv")
        env["AM3D_RECOMP_CHECKPOINT_LOG"] = str(log)
        env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software")
        status = subprocess.run([str(SESSION), "--translated", "--hidden", "--frames", str(frames)],
                                cwd=REPO, env=env, check=False,
                                stdout=subprocess.DEVNULL).returncode
        if status != 0:
            print(f"replay {run} failed with status {status}", file=sys.stderr)
            return 1
        logs.append(read_log(log))
    # Column 4 is the guest pc at the frame boundary. It is not a gameplay checkpoint.
    first, second = ([row[:4] + row[5:] for row in rows] for rows in logs)
    if first != second:
        frame = next(i for i, (a, b) in enumerate(zip(first, second)) if a != b) + 1
        print(f"replays differ first at frame {frame}")
        return 1
    print(f"two replays of {frames} frames match")
    found = milestones(logs[0])
    print_milestones(found)
    recorded = out.with_suffix(".tsv")
    if recorded.exists():
        live = milestones(read_log(recorded))
        if live != found:
            print(f"live recording milestones differ: {live}")
            return 1
        print("live recording milestones match")
    return 0 if "flag_return" in found and "win_screen" in found else 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--disc", type=Path, default=os.environ.get("AM3D_DISC"),
                        help="the owner's cue file (default AM3D_DISC)")
    sub = parser.add_subparsers(dest="command", required=True)
    for name, func in (("record", record), ("check", check)):
        command = sub.add_parser(name)
        command.add_argument("out", type=Path, nargs="?", default=REPO / "build" / "mul1-human",
                             help="output stem, default build/mul1-human")
        command.set_defaults(func=func)
    args = parser.parse_args()
    if args.disc is None:
        print("error: pass --disc or set AM3D_DISC to the cue file", file=sys.stderr)
        return 2
    if not SESSION.exists():
        print(f"error: build {SESSION} first", file=sys.stderr)
        return 2
    try:
        return args.func(args)
    except (DiscError, OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
