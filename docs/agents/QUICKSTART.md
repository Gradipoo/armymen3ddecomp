# Agent quick start

A map for a fresh session. It does not replace [AGENTS.md](../../AGENTS.md)
or [PLAN.md](../PLAN.md). It saves the searches every new context repeats.

## Read in this order

1. [AGENTS.md](../../AGENTS.md). Coding agents usually load it already.
2. [HANDOFF.md](../HANDOFF.md), the `Continuation` section first. It
   names the active stage, the next task and the regression tapes.
3. [PLAN.md](../PLAN.md), `Product stages` and `Current position`.
4. The task's own notes. Find them by address, not by reading folders:

```sh
git grep -l 8005d374 -- docs/research/re
```

Do not read [NOTES.md](../../NOTES.md) (about 140 KB),
[delegation.md](delegation.md) (about 60 KB) or
[HANDOFF-history.md](../HANDOFF-history.md) (about 28 KB) whole.
Search them.
ROADMAP.md, docs/NEXT.md and docs/stage_plan.md are historical.

## Build directories

| Directory | What | Configure |
| --- | --- | --- |
| `build/program` | Translated game from the local executable, SDL2 on. The one to play and test the game with. | `cmake -S . -B build/program -DAM3D_WITH_SDL2=ON -DAM3D_RECOMP_EXE="$PWD/build/disc/SLUS_004.91"` |
| `build` | Disc-free build and most CTest tests. | `cmake -S . -B build` |
| `build/host-sdl` | SDL2 platform test without the game. | see [PLATFORM.md](../PLATFORM.md) |

On Windows the game build needs `-G "Visual Studio 17 2022" -T ClangCL`.
MSVC crashes on the generated shards. See the README.

A single-config build with no type is Release. An unoptimized session
runs about four times slower, which skews any timing conclusion.
An incremental `am3d_native_session` build takes seconds. A clean
`build/program` build takes about 20 s on an Apple M3.

Tests: `ctest --test-dir build -j8` and `ctest --test-dir build/program -j8`.
Retail tests skip without the disc files. Then `python3 tools/pr_guard.py`.

## Run the game

`tools/session.py` fills the disc track variables from `AM3D_DISC` and
starts `build/program/am3d_native_session --translated`.

```sh
export AM3D_DISC="/path/to/Army Men 3D (USA).cue"
python3 tools/session.py --hidden --frames 209 --tape TAPE --log build/run.tsv --watch 8009f860
python3 tools/session.py --frontend --two-player            # window, original menus
python3 tools/session.py --print-env                        # exports for manual runs
```

`--hidden` runs as fast as the host: about 2.5 s for 209 VBlanks and
38 s for 6,265. Hidden runs never pace, present per VBlank, or blend.
A visible run in a shell with no display needs `SDL_VIDEODRIVER=dummy`.
Run anything over two minutes in the background.

`python3 tools/env_vars.py` lists every `AM3D_` variable the code reads,
with its source line. The variables `tools/session.py` sets:

| Variable | Meaning |
| --- | --- |
| `AM3D_RECOMP_TRACK_FILE`, `AM3D_RECOMP_TRACK_FIRST`, `AM3D_RECOMP_TRACK_COUNT`, `AM3D_RECOMP_TRACK_TOC` | The data track and table of contents from the cue. |
| `AM3D_RECOMP_CUE` | The cue itself. A window session reads the CD audio tracks from it. |
| `AM3D_RECOMP_INPUT_TAPE`, `AM3D_RECOMP_INPUT_TAPE2`, `AM3D_RECOMP_INPUT_PADS` | Pad input, one word per VBlank. The pads file holds both pads. |
| `AM3D_RECOMP_RECORD_PADS` | Record the applied pad words. |
| `AM3D_RECOMP_CHECKPOINT_LOG`, `AM3D_RECOMP_WATCH_WORDS` | One TSV row per VBlank, with the watched guest words as columns. |
| `AM3D_FRONTEND`, `AM3D_TWO_PLAYER` | Start at the original menus. Plug in pad 2. |
| `AM3D_ONLINE_MENU` | `0` leaves out the Online entry in 2 Players. It is on by default with the frontend. |
| `AM3D_ONLINE_MATCH_TAPE` | Pad 1 tape for the match after Host game or Join game. Without it the match takes live input. |
| `AM3D_SPEED` | Game speed for one run, 100 to 200 percent. Without it a window uses `[game] speed` and a replay uses `TAPE.speed` or 100. See [cpu-speed.md](../research/re/cpu-speed.md). |
| `AM3D_FULL_VIEW` | `1` turns on the online full view for a lockstep peer or an `AM3D_LOCAL_SLOT` run. The Online entry sets it from `[online] full_view`. See [online-full-view.md](../research/re/online-full-view.md). |

The release launcher (`src/launcher/`, see [RELEASE.md](../RELEASE.md))
reads `AM3D_PYTHON`, the Python it runs the release scripts with, and
`AM3D_LAUNCHER_SHOT=PATH`, which saves a BMP of the idle menu and quits.
With it, `AM3D_LAUNCHER_SCREEN=mods` shots the mods screen instead.
`AM3D_LAUNCHER_WORK=DIR` uses DIR as the work folder, so a test does not
touch the player's own.
`AM3D_LAUNCHER_TEST` is only set by `test_launcher_core`.

Release bundle by hand on macOS, after `tools/release/fetch_zig.py --out
build/tools/zig`: `tools/release/configure.py --zig build/tools/zig
--target aarch64-macos.13.0 --build build/zig-ci --prefix /opt/homebrew`,
build the targets `.github/workflows/release.yml` names, then
`tools/release/stage.py`. `build_game.py --selftest` links the session
against a stub program without a disc. A Homebrew SDL2 keeps its
absolute install name, so only the CI bundle is portable.

Diagnostic only: `AM3D_RECOMP_GTE_TRACE`, with
`AM3D_RECOMP_GTE_TRACE_FIRST` and `AM3D_RECOMP_GTE_TRACE_LISTS`, logs GTE projections, screen XY stores and list nodes. See
[frame-blend.md](../research/re/frame-blend.md). The boot probe writes
`AM3D_RECOMP_VRAM_OUT`, `AM3D_RECOMP_FRAME_OUT`, `AM3D_RECOMP_GP0_OUT`
and `AM3D_RECOMP_GP1_OUT`, and `AM3D_RECOMP_SHOW_FRAME=1` opens a window.

## Regression checks

- `python3 tools/mul1_native.py check OUT` replays a recorded match
  twice from a cold start and compares milestones. HANDOFF names the
  current tape. Any change to guest timing (GPU cost, DMA, VBlank)
  moves every tape. Say so and ask the owner to record again.
- `python3 tools/mul1_native.py online OUT` plays the Online entry on
  a localhost pair. Each peer goes through the original menus, then
  feeds its column of `OUT.pads`. Pass `--menu` and `--at` for a
  frontend tape other than `build/frontend/fe-tool.pads` at frame 700.
- `python3 tools/mul1_native.py lockstep OUT --side listen --address
  0.0.0.0:PORT` on one machine and `--side connect --address IP:PORT`
  on another run one peer each. `mul1_native.py compare A B` then
  compares their logs. The Linux Docker image can be the second
  machine (see `mul1-two-player-map.md`, macOS and Linux pair).
- Compare two builds or two changes by writing a checkpoint log from
  each and running `cmp`. Identical logs over a long tape are strong
  evidence that a host change did not touch the guest.

## Tools by question

| Question | Tool |
| --- | --- |
| What is this function? | `python3 tools/analyze_function.py`, then `git grep` the address |
| Is the call an SDK or BIOS name? | `python3 tools/sdk_match.py`, `docs/research/re/bios.md` |
| Which code gaps are open? | `python3 tools/gaps.py` |
| What is the function status? | `python3 tools/progress.py` |
| Which environment variables exist? | `python3 tools/env_vars.py` |

## Facts that cost a session to learn

- The display flips at the start of a scene batch. The new scene draws
  into the buffer that was shown before the batch.
- The game projects frame N+1 after it sends list N, before the next
  VBlank. Projections belong to the list sent after them.
- Screen XY reaches packets through scratchpad copies, so a store
  address does not tag a packet word. Match by value.
- The `2 PLAYERS` menu entry needs pad 2 plugged in.
- Direct-entry and frontend tapes do not replay in each other's mode.
  `mul1_native.py` writes `OUT.entry` to keep them apart.
- `Path("build/x.online-listen").with_suffix(".pads")` is
  `build/x.pads`. A tool once overwrote an owner tape that way. Build
  output names with `with_name`.
- Image uploads are charged at a copy rate, not the draw rate. Drawing
  rate made the menus ten times slow.

Add a line here when a fact took more than one attempt to find.
