# Handoff

Current state and the next task. [PLAN.md](PLAN.md) is the roadmap and
[AGENTS.md](../AGENTS.md) the rules. Commands, build folders and tools
are in [agents/QUICKSTART.md](agents/QUICKSTART.md). Older detail, every
past blocker and the Alpine lane are in
[HANDOFF-history.md](HANDOFF-history.md). Search it, do not read it
whole. Keep this file to the present. Move what stops being current
into the history file.

## Continuation

Updated December 7, 2026, on `agent/decomp`. Stage C2 is active (see
[PLAN.md](PLAN.md#product-stages)).

| C2 step | State |
| --- | --- |
| 1. Keyboard and mouse | Done on macOS. See [PLATFORM.md](PLATFORM.md#keyboard-mouse-and-output-settings). |
| 2. Output size, fullscreen, 4:3 scaling | Done. |
| 3. Original frontend from the entry | Runs. `AM3D_FRONTEND=1` reaches MUL1 unit placement with no translated stop. See [frontend-entry.md](research/re/frontend-entry.md). |
| Smooth motion, 60 to 360 Hz | Done. Presentation only. See [frame-blend.md](research/re/frame-blend.md). |
| Keyboard and mouse prompts | After a key or mouse press, the four face button glyphs and words like SELECT, R1 and directional before BUTTON show as key caps. Presentation only. See [keyboard-prompts.md](research/re/keyboard-prompts.md). |
| 4. Online entry in `2 PLAYERS` | Done on localhost. The host picks the map in Choose Map and Join plays it. See [two-player-menu-objects.md](research/re/two-player-menu-objects.md#online-entry). |
| Gameplay inputs | The handshake hashes every file under `DATA`, `MISSION.INI` and the executable, mods first. A localhost pair played the owner's frontend tape through the menus to the win, with and without one shared mod. A shared `MISSION.INI` mod that moves Flag1 kept both peers in step on all 12,832 frames, but it moves the loop timing, so that tape no longer reaches the flag. See [two-player-maps.md](research/re/two-player-maps.md#gameplay-inputs). |
| Big Shoe mod | `EXPLODE` in a mod script runs the game's explosives blast at an object (the disc body is empty). `tools/big_shoe_mod.py` builds a Cabin Fever mod with four new models, a texture and an INI: the player who picks up a radio aims a falling sneaker inside a ring around them, and the host (`components/recomp/big_shoe.cpp`) runs the shadow, the fall and the blast. Checked on test replays and a localhost lockstep pair, not in a real match. See [big-shoe.md](mods/big-shoe.md), [big-shoe-host.md](research/re/big-shoe-host.md) and [glb-models.md](research/re/glb-models.md). |
| Mod files | A mod file can be larger than the disc file or new. The host places it past the disc and serves changed directories. The bootcamp ran from 18 new files. See [mod-files.md](research/re/mod-files.md). |
| Maps 2 to 5 | All five two-player maps load from the original Choose Map and play on synthetic tapes with no translated stop. Online pairs matched on maps 1 and 3. See [two-player-maps.md](research/re/two-player-maps.md). |
| Full view online | Each peer shows its own player's view on the whole screen. On by default, `[online] full_view`. A localhost pair matched on all 8,362 frames of the win tape. It blends like the campaign. In unit placement the help panel sits in the middle and the prompt at the bottom. See [online-full-view.md](research/re/online-full-view.md). |
| Alpha launcher and release workflow | Built and checked on macOS. Windows and Linux compile here by cross build, but run only in CI. See [RELEASE.md](RELEASE.md). |

Next, in order:

1. Done. The owner recorded `build/mul1-frontend.pads` from the
   original menus and `check` passes. See the tape table below.
2. Stage D: the online entry on two computers. Set `[online] listen =
   0.0.0.0:47391` on the host and `join` to its address on the other.
   Full view is on by default. Both players need the same `full_view`.
   `python3 tools/mul1_native.py online OUT [--map N]` is the localhost check, and
   `lockstep OUT --full-view` checks full view on a direct tape. A
   macOS ARM64 host and a Linux x86-64 joiner in Docker already matched
   on all 12,832 frames of `build/mul1-frontend` (see
   [mul1-two-player-map.md](research/re/mul1-two-player-map.md#macos-and-linux-pair)).
   The join address must be numeric IPv4.
3. Replay the new tape on Windows x64. Linux x86-64 is done: its log of
   `build/mul1-frontend` is byte identical to macOS, with the flag at
   12154 and the win at 12158 (see
   [mul1-two-player-map.md](research/re/mul1-two-player-map.md#linux-replay)).
   Windows x64 already matched the macOS log of `build/mul1-keyboard2`
   on every line (see
   [mul1-two-player-map.md](research/re/mul1-two-player-map.md#windows-replay)).
   The Windows game build needs `-T ClangCL`.

## Regression tapes

Tapes and logs stay under `build/`. They are the owner's and are never
trimmed or edited.

| Tape | Entry | What it shows now |
| --- | --- | --- |
| `build/mul1-human-win1.pads` (8,362 frames) | direct | Owner's controller win. Reached the flag return (event 4) at 8064 and the win screen at 8068 before the image upload charge. Now replays consistently but no longer reaches the flag. |
| `build/mul1-keyboard2.pads` (6,265 frames) | direct | Owner's keyboard and mouse win. Reached the flag return at 6033 before the same change. Now replays consistently. Release and unoptimized builds give byte-identical logs. The Windows x64 replay log matches macOS on every line. Its live recording log `build/mul1-keyboard2.tsv` was overwritten on December 6, 2026 by a tool bug, so `check` reports its milestones as different. The tape itself was restored and its sha256 matches. |
| `build/mul1-frontend.pads` (12,832 frames) | frontend | Owner's recording from the original menus on December 7, 2026, after the CPU cycle model change. Controller on pad 1, keyboard on pad 2 for unit placement. Player 1 returned the flag (event 4) at frame 12154 and the win screen showed at 12158. `check` replays it twice with the same log and the same milestones. The Linux x86-64 log is byte identical to macOS ARM64 at `668f4205`. sha256 `3f9837fc4a6d2d56b8e631b9ab9aa264ae35f306873d49f8379deccbb50eea64`. A copy is in `build/owner-tapes/`. This is the Stage C2 regression tape. |
| Alpine 209 and 706 frame owner tapes | direct | Shared runtime regressions. Matched on macOS ARM64 and Linux x86-64 before the image upload charge. Not rechecked since. |

The owner chose one GPU timing model (image uploads at a copy rate,
drawing at 96 cycles per GP0 word). Any later change to guest timing
moves every tape. Say so and ask for a new recording.

On December 7, 2026 the CPU cycle model changed (see
[cpu-cycle-model.md](research/re/cpu-cycle-model.md)). The Alpine loop
now runs every 3 VBlanks while walking, as on retail. The owner still
saw enemy fire as very fast. The cause was our NEW GAME loading Alpine
instead of Depot Run (see
[frontend-entry.md](research/re/frontend-entry.md#new-game-mission)).
That is fixed. The owner has not played Depot Run on this build yet.
Every tape above moved again, including `build/mul1-keyboard2.pads`,
the Alpine 209 and 706 tapes and `fe-tool`. They replay consistently
but do not reach their recorded milestones. The owner records again
with `python3 tools/mul1_native.py record --frontend build/mul1-frontend`.

Run `python3 tools/mul1_native.py check OUT` after any runtime change
that can alter guest behavior. A changed milestone is a regression
unless a note explains it.

## Addresses on the active path

| Address | Meaning | Note |
| --- | --- | --- |
| `0x8009f860` | Event word. 6 at unit placement, 4 or 5 at the first flag return (Player 1 or 2). | [call-8004232c.md](research/re/call-8004232c.md) |
| `0x800a0200` | Screen word. 5 or 6 at the win screen. | [mul1-two-player-map.md](research/re/mul1-two-player-map.md) |
| `0x80134aac`, `0x80134ab0` | GreenTank2 X and Y. | [mul1-two-player-map.md](research/re/mul1-two-player-map.md) |
| `0x8005d374` | Original frontend. Called from `0x800257e0`. | [frontend-entry.md](research/re/frontend-entry.md) |
| `0x8006f19c` | Packet builder. Still generated code. | [native-gte-registers.md](research/re/native-gte-registers.md) |

## Phases

Short form. [PLAN.md](PLAN.md#current-position) has the evidence.

| Phase | State |
| --- | --- |
| 1 Runtime library | Passed on macOS, Linux and Windows. |
| 2 Whole-program translation | Runs Alpine and the MUL1 match. |
| 3 Native PsyQ layer | Covers the routes that run. |
| 4 Boot from the entry | Passed on macOS. |
| 5 First retail frame | Passed on macOS. |
| 6 Playable Alpine | Parked by the owner on December 5, 2026. |
| 7 Online play and an override | Localhost lockstep matched the owner's win on all 8,362 frames. Two computers remain. A Windows x64 replay matches macOS. |
| 8 Readable decompilation | Six starters pass `tools/batch_diff.py --tier 8`. |

## Owner decisions

- December 3, 2026: native C for the BIOS kernel calls the game
  reaches is allowed. No BIOS image and no ROM from `0xbfc00000`. One
  runtime subsystem with tests is one change. The GPU rasterizer is our
  code, written from public hardware docs.
- December 5, 2026: Alpine victory, the campaign lane and the Tiny11
  experiment are parked.
- December 6, 2026, Stage C2: no widescreen. Output resolution now,
  internal resolution later. The mouse steers with d-pad taps to keep
  tank-style movement. The online entry goes inside the original
  frontend. One GPU timing model, and the owner records again.

## Do not repeat

- Do not resume the parked boot lane at `0x80061fe4`, the manual fetch
  at `0x8006d698`, or the greensarge command walk.
- Do not follow the `break` `0x1c00` handler into BIOS ROM.
- Do not extend the diagnostic Alpine mover or draw a substitute mesh.
- Do not raise the GPU draw charge above 96 cycles per word or change
  the timer addends. Loop speed now comes from the CPU cycle model.
- Do not charge CPU cost inside the VBlank interrupt. libpad stops
  reading the pad.
- Do not arm the VSync frame credit before CD-DA play.
- Do not Square after mounting GreenTank2 in MUL1.
- Do not cut GTE projections at the VBlank. A scene list owns the
  projections made before its DMA2 submission.

More negative findings, with notes, are in
[HANDOFF-history.md](HANDOFF-history.md#negative-findings).

## Repository

Branch `agent/decomp`. `wip/primary-local-edits` stays parked. Do not
merge, rewrite or delete parked branches. Ask before a GitHub issue,
pull request or push. Stop if `tools/STOP` exists or git is read-only,
and say which one. The disc, the executable and extracted files stay
local.

## Checks

```
python3 tools/pr_guard.py
python3 tools/lib_boundary_check.py
python3 tools/splat_check.py
python3 -m unittest discover -s tests
cmake -S . -B build && cmake --build build
ctest --test-dir build --output-on-failure
```

With the disc: build `build/program` and run
`ctest --test-dir build/program`. For runtime changes, also run
`python3 tools/recomp_pilot.py --synthetic` and the tape check above.
