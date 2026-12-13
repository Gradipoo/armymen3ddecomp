# SPDX-License-Identifier: GPL-3.0-or-later
"""Record a native MUL1 match, then check that it replays the same way.

record: opens the translated two-player window. Play with a controller
or the keyboard and mouse. The applied pads go to OUT.pads and the
checkpoints to OUT.tsv. With --frontend the game starts from the
original frontend at the executable entry, and you choose 2 Players,
New Game and the map in the original menus. OUT.entry records that, so
check replays the tape the same way.

check: replays OUT.pads from cold entry twice without a window. Both
checkpoint logs must match. Reports the flag return (event 4 or 5 at
0x8009f860) and the win screen (5 or 6 at 0x800a0200).

lockstep: replays OUT.pads through a localhost lockstep pair. The
listener feeds pad 1, the connector pad 2. The handshake hash is the
resolver_hash layout over every file under build/disc/DATA, MISSION.INI
and SLUS_004.91, with AM3D_MODS first when it is set. Both peers get the
same AM3D_MODS. The connector takes the listener's map. A tape recorded
from the frontend plays the menus in lockstep too. --side runs only
one peer, so the two can run on different computers. Its --address is
where the listener binds or the connector dials, as a numeric IPv4
address and port. Compare the two OUT.*.tsv logs afterwards with
compare.

compare: checks two checkpoint logs line by line, skipping the pc
column, and reports the milestones of the first.

online: plays the Online entry of the original 2 Players menu on a
localhost pair. Each peer replays --menu up to --at, the frame where
the 2 Players screen shows with the cursor on New Game, then picks
Online and Host game or Join game. The host then picks --map in Choose
Map. Both restart into that map and feed their column of OUT.pads.
Both logs must match each other and, for map 1 when it exists,
OUT.replay1.tsv from check. Each peer's messages go to
OUT.online-SIDE.err; with toy packs in AM3D_MODS their toys: lines must
match too.

The cue comes from --disc or AM3D_DISC. Outputs stay under build/.
"""

import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import threading
import sys
import time

from disc import DiscError, open_data_track
from session import find_session

REPO = Path(__file__).resolve().parent.parent
SESSION = find_session(REPO / "build" / "program")
RELAY = SESSION.with_name("am3d_relay" + SESSION.suffix)
EVENT_WORD = 0x8009F860
SCREEN_WORD = 0x800A0200
# Capture event and win screen (call-8004232c.md), then GreenSarge and
# GreenTank2 X/Y on the cold MUL1 load (mul1-two-player-map.md).
WATCH = [EVENT_WORD, SCREEN_WORD, 0x8013A4D0, 0x8013A4D4, 0x80134AAC, 0x80134AB0]
PLAYER_WINS = {4: 1, 5: 2}


def session_env(cue: Path, watch_file: Path, frontend: bool = False) -> dict:
    env = os.environ.copy()
    with open_data_track(cue, include_toc=True) as track:
        env["AM3D_RECOMP_TRACK_FILE"] = str(track.path.resolve())
        env["AM3D_RECOMP_TRACK_FIRST"] = str(track.start)
        env["AM3D_RECOMP_TRACK_COUNT"] = str(track.count)
        env["AM3D_RECOMP_TRACK_TOC"] = ",".join(map(str, track.track_positions))
    env["AM3D_TWO_PLAYER"] = "1"
    if frontend:
        env["AM3D_FRONTEND"] = "1"
    else:
        env.pop("AM3D_FRONTEND", None)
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


def entry_path(out: Path) -> Path:
    return out.with_suffix(".entry")


def recorded_from_frontend(out: Path) -> bool:
    path = entry_path(out)
    return path.exists() and path.read_text(encoding="ascii").strip() == "frontend"


def record(args) -> int:
    out = args.out
    out.parent.mkdir(parents=True, exist_ok=True)
    entry_path(out).write_text("frontend\n" if args.frontend else "direct\n", encoding="ascii")
    env = session_env(args.disc, write_watch(out), args.frontend)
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
    frontend = recorded_from_frontend(out)
    if frontend:
        print("entry: original frontend")
    logs = []
    for run in (1, 2):
        env = session_env(args.disc, watch, frontend)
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


def gameplay_hash():
    """Same layout as resolver_hash in src/platform/resolver.c over the files
    gameplay_inputs names (components/recomp/gameplay_inputs.cpp): each
    relative path, its size as 8 little-endian bytes, then its bytes. A
    file under AM3D_MODS wins over the disc copy."""
    disc = REPO / "build" / "disc"
    mods = Path(os.environ["AM3D_MODS"]) if os.environ.get("AM3D_MODS") else None
    names = ["MISSION.INI", "SLUS_004.91"]
    names += [f"DATA/{p.name}" for p in (disc / "DATA").iterdir()
              if p.is_file() and not p.name.startswith(".")]
    digest = hashlib.sha256()
    for name in sorted(names, key=lambda n: n.encode("ascii")):
        source = mods / name if mods and (mods / name).is_file() else disc / name
        payload = source.read_bytes()
        digest.update(name.encode("ascii"))
        digest.update(len(payload).to_bytes(8, "little"))
        digest.update(payload)
    return digest


def lockstep(args) -> int:
    """Replay OUT.pads through a localhost lockstep pair.

    The listener feeds pad 1 and presents slot 0. The connector feeds
    pad 2 and presents slot 1. Both peers must apply the recorded pads,
    log the same checkpoints, and match the single-process milestones.
    """
    out = args.out
    frontend = recorded_from_frontend(out)
    pads_path = out.with_suffix(".pads")
    pairs = [line.split() for line in pads_path.read_text(encoding="ascii").splitlines() if line.strip()]
    if not pairs:
        print(f"error: {pads_path} is empty", file=sys.stderr)
        return 2
    digest = gameplay_hash()
    watch = write_watch(out)
    # Full view changes the game's timing, so its logs get their own names
    # and the recorded milestones are not expected.
    tag = ((".full" if args.full_view else "") + (f".map{args.map}" if args.map != 1 else "")
           + (".mods" if os.environ.get("AM3D_MODS") else "") + (".relay" if args.relay else ""))
    delay = 4 if args.relay else 0
    link_file = out.with_name(f"{out.name}{tag}.online-link.txt")
    link_file.unlink(missing_ok=True)
    peers = {}
    sides = [(side, column) for side, column in (("listen", 0), ("connect", 1))
             if args.side in (None, side)]
    for side, column in sides:
        tape = out.with_name(f"{out.name}{tag}.{side}.tape")
        tape.write_text("".join(pair[column] + "\n" for pair in pairs), encoding="ascii")
        env = session_env(args.disc, watch, frontend)
        env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software",
                   AM3D_LOCKSTEP_HASH=digest.hexdigest(),
                   AM3D_LOCKSTEP_MAP=str(args.map - 1) if side == "listen" else "any",
                   AM3D_RECOMP_INPUT_TAPE=str(tape),
                   AM3D_RECOMP_CHECKPOINT_LOG=str(out.with_name(f"{out.name}{tag}.{side}.tsv")),
                   AM3D_RECOMP_RECORD_PADS=str(out.with_name(f"{out.name}{tag}.{side}.pads")),
                   AM3D_FULL_VIEW="1" if args.full_view else "0")
        address = args.address or f"127.0.0.1:{args.port}"
        env["AM3D_LOCKSTEP_LISTEN" if side == "listen" else "AM3D_LOCKSTEP_CONNECT"] = address
        peers[side] = subprocess.Popen(
            [str(SESSION), "--translated", "--hidden", "--frames", str(len(pairs))],
            cwd=REPO, env=env, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        if side == "listen" and args.side is None:
            time.sleep(1)
    status = 0
    for side, proc in peers.items():
        output, _ = proc.communicate()
        summary = next((line for line in output.splitlines() if line.startswith("Native translated")), "")
        shown = summary[summary.find("display="):] if "display=" in summary else "no summary"
        print(f"{side}: status {proc.returncode}, {shown}")
        status = status or proc.returncode
    if status != 0:
        return 1
    if args.side is not None:
        log = out.with_name(f"{out.name}{tag}.{args.side}.tsv")
        print(f"{args.side} log: {log}")
        print_milestones(milestones(read_log(log)))
        return 0
    logs = {side: read_log(out.with_name(f"{out.name}{tag}.{side}.tsv")) for side in peers}
    first, second = ([row[:4] + row[5:] for row in logs[side]] for side in peers)
    if first != second:
        frame = next(i for i, (a, b) in enumerate(zip(first, second)) if a != b) + 1
        print(f"peers differ first at frame {frame}")
        return 1
    applied = {side: out.with_name(f"{out.name}{tag}.{side}.pads").read_text(encoding="ascii")
               for side in peers}
    if applied["listen"] != applied["connect"] or applied["listen"] != pads_path.read_text(encoding="ascii"):
        print("applied pads differ from the recorded tape")
        return 1
    print(f"both peers match for {len(pairs)} frames and applied the recorded pads")
    found = milestones(logs["listen"])
    print_milestones(found)
    # The recorded milestones belong to map 1 at the split screen timing.
    if args.full_view or args.map != 1:
        return 0
    recorded = out.with_suffix(".tsv")
    if recorded.exists() and milestones(read_log(recorded)) != found:
        print("milestones differ from the live recording")
        return 1
    return 0 if "flag_return" in found and "win_screen" in found else 1


def online(args) -> int:
    """Pick Host game and Join game in the original menus, then compare."""
    out = args.out
    pairs = [line.split() for line in out.with_suffix(".pads").read_text(encoding="ascii").splitlines()
             if line.strip()]
    menu = args.menu.read_text(encoding="ascii").splitlines()[:args.at]
    if len(menu) < args.at:
        print(f"error: {args.menu} has fewer than {args.at} frames", file=sys.stderr)
        return 2
    frames = args.frames or len(pairs)
    idle, down, cross = "ffff ffff", "ffbf ffff", "bfff ffff"
    # Online is the row under New Game. Host game is the first row of the
    # Online screen, Join game the second. Host game opens Choose Map with
    # the cursor on map 1. Presses last 3 VBlanks.
    to_online = [idle] * 20 + [down] * 3 + [idle] * 20 + [cross] * 3 + [idle] * 40
    to_map = ([down] * 3 + [idle] * 20) * (args.map - 1)
    picks = {"listen": [cross] * 3 + [idle] * 40 + to_map + [cross] * 3,
             "connect": [down] * 3 + [idle] * 20 + [cross] * 3}
    if frames > len(pairs) or frames < args.at + len(to_online) + 30:
        print(f"error: --frames must be {args.at + len(to_online) + 30} to {len(pairs)}", file=sys.stderr)
        return 2
    watch = write_watch(out)
    tag = ((".full" if args.full_view else "") + (f".map{args.map}" if args.map != 1 else "")
           + (".mods" if os.environ.get("AM3D_MODS") else "") + (".relay" if args.relay else ""))
    delay = 4 if args.relay else 0
    link_file = out.with_name(f"{out.name}{tag}.online-link.txt")
    link_file.unlink(missing_ok=True)
    config = out.with_name(f"{out.name}{tag}.online.ini")
    full_view = "on" if args.full_view else "off"
    config.write_text(f"[online]\nlisten = 127.0.0.1:{args.port}\njoin = 127.0.0.1:{args.port}\n"
                      f"full_view = {full_view}\n", encoding="ascii")
    peers = {}
    for side, column in (("listen", 0), ("connect", 1)):
        def stem(ext: str, side=side) -> Path:
            return out.with_name(f"{out.name}{tag}.online-{side}.{ext}")
        lines = menu + to_online + picks[side]
        stem("menu").write_text("\n".join(lines + [idle] * (frames - len(lines))) + "\n",
                                             encoding="ascii")
        stem("tape").write_text("".join(pair[column] + "\n" for pair in pairs),
                                             encoding="ascii")
        env = session_env(args.disc, watch, frontend=True)
        env.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software",
                   AM3D_ONLINE_DIRECT="0" if args.relay else "1",
                   AM3D_RECOMP_INPUT_PADS=str(stem("menu")),
                   AM3D_ONLINE_MATCH_TAPE=str(stem("tape")),
                   AM3D_RECOMP_CHECKPOINT_LOG=str(stem("tsv")),
                   AM3D_RECOMP_RECORD_PADS=str(stem("pads")))
        if args.relay:
            # The host's relay skips the router and links to this computer.
            # The joiner reads the link from a file instead of the clipboard.
            env.update(AM3D_RELAY=str(RELAY), AM3D_RELAY_ARGS="--address 127.0.0.1 --port 0",
                       AM3D_LOCKSTEP_LINK_FILE=str(link_file))
        # The session's own messages, such as the toys' events, go to
        # OUT.online-SIDE.err so the two peers can be compared.
        peers[side] = subprocess.Popen(
            [str(SESSION), "--translated", "--hidden", "--frames", str(frames), "--config", str(config)],
            cwd=REPO, env=env, stdout=subprocess.PIPE, stderr=stem("err").open("w"), text=True)
    # The host prints its join link; hand it to the joiner as a player would.
    lines = {side: [] for side in peers}

    def read(side: str) -> None:
        for line in peers[side].stdout:
            lines[side].append(line)
            if line.startswith("online: link "):
                link_file.write_text(line.split(" ", 2)[2].strip() + "\n", encoding="ascii")

    readers = [threading.Thread(target=read, args=(side,)) for side in peers]
    for reader in readers:
        reader.start()
    status = 0
    for reader in readers:
        reader.join()
    for side, proc in peers.items():
        proc.wait()
        output = "".join(lines[side])
        chosen = next((line for line in output.splitlines() if line.startswith("online:")), "no choice")
        print(f"{side}: status {proc.returncode}, {chosen}")
        status = status or proc.returncode
    if status != 0:
        return 1
    logs = {side: read_log(out.with_name(f"{out.name}{tag}.online-{side}.tsv")) for side in peers}
    first, second = ([row[:4] + row[5:] for row in logs[side]] for side in peers)
    if len(first) != frames or first != second:
        frame = next((i for i, (a, b) in enumerate(zip(first, second)) if a != b), len(first)) + 1
        print(f"peers differ first at frame {frame}")
        return 1
    # With input delay the pads read at frame N apply at N + delay.
    expected = "ffff ffff\n" * delay + "".join(f"{a} {b}\n" for a, b in pairs[:frames - delay])
    for side in peers:
        if out.with_name(f"{out.name}{tag}.online-{side}.pads").read_text(encoding="ascii") != expected:
            print(f"{side} applied pads differ from the recorded tape")
            return 1
    print(f"both peers match for {frames} frames and applied the recorded pads")
    toys = {side: [line for line in out.with_name(f"{out.name}{tag}.online-{side}.err").read_text(
        encoding="utf-8", errors="replace").splitlines() if line.startswith("toys:")] for side in peers}
    if toys["listen"] != toys["connect"]:
        print("the toys differ between the peers")
        return 1
    if toys["listen"]:
        print(f"the toys match: {len(toys['listen'])} events on each peer")
    replay = out.with_suffix(".replay1.tsv")
    if replay.exists() and not args.full_view and args.map == 1 and not delay:
        direct = [row[:4] + row[5:] for row in read_log(replay)[:frames]]
        if direct != first:
            print("the match differs from the direct replay")
            return 1
        print("the match equals the direct replay")
    return 0


def compare(args) -> int:
    """Compare two checkpoint logs, as lockstep does for its two peers."""
    first, second = ([row[:4] + row[5:] for row in read_log(path)] for path in (args.out, args.other))
    if first != second:
        frame = next((i for i, (a, b) in enumerate(zip(first, second)) if a != b), min(len(first), len(second))) + 1
        print(f"logs differ first at frame {frame}")
        return 1
    print(f"logs match for {len(first)} frames")
    print_milestones(milestones(read_log(args.out)))
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--disc", type=Path, default=os.environ.get("AM3D_DISC"),
                        help="the owner's cue file (default AM3D_DISC)")
    sub = parser.add_subparsers(dest="command", required=True)
    for name, func in (("record", record), ("check", check), ("lockstep", lockstep), ("online", online),
                       ("compare", compare)):
        command = sub.add_parser(name)
        command.add_argument("out", type=Path, nargs="?", default=REPO / "build" / "mul1-human",
                             help="output stem, default build/mul1-human")
        command.set_defaults(func=func)
        if name == "record":
            command.add_argument("--frontend", action="store_true",
                                 help="start from the original frontend instead of the direct MUL1 entry")
        if name in ("lockstep", "online"):
            command.add_argument("--port", type=int, default=47391, help="loopback port")
            command.add_argument("--full-view", action="store_true",
                                 help="each peer shows its own view at full height (outputs get .full)")
            command.add_argument("--map", type=int, choices=range(1, 6), default=1,
                                 help="two-player map the host picks, 1 to 5 (default 1)")
        if name == "lockstep":
            command.add_argument("--side", choices=("listen", "connect"),
                                 help="run only this peer, for a pair on two computers")
            command.add_argument("--address",
                                 help="IPv4:port to bind (listen) or dial (connect), default 127.0.0.1:PORT")
        if name == "compare":
            command.add_argument("other", type=Path, help="second checkpoint log")
        if name == "online":
            command.add_argument("--menu", type=Path, default=REPO / "build" / "frontend" / "fe-tool.pads",
                                 help="two-pad frontend tape that reaches the 2 Players screen")
            command.add_argument("--at", type=int, default=700,
                                 help="frame of --menu where 2 Players shows with New Game chosen")
            command.add_argument("--frames", type=int, default=0,
                                 help="frames to run, default all of OUT.pads")
            command.add_argument("--relay", action="store_true",
                                 help="host and join through the relay and a join link, as players do, "
                                      "with the internet input delay (outputs get .relay)")
    args = parser.parse_args()
    if args.func is compare:
        return compare(args)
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
