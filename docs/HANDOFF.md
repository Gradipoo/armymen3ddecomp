# Handoff

Read this, [PLAN.md](PLAN.md), and [AGENTS.md](../AGENTS.md). Then continue.
Do not stop after one commit. A checkpoint is not the end of the session.

## Objectives

Long-term: native decompilation of Army Men 3D, USA SLUS-00491, on macOS,
Linux, and Windows. No MIPS interpreter. No PS1 BIOS.

Short-term: a playable Alpine mission. Direct `--mission ALP1` is enough.
The original menu path is later.

## Repository

Branch `agent/decomp`. Do not merge, rewrite, or delete parked branches.
Ask before a GitHub issue, pull request, or push. Stop if `tools/STOP`
exists or git is read-only, and say which one.

The USA disc, the executable, and extracted files stay local under
`build/` or the owner's cue folder. Do not commit them.

## What is done

Diagnostic, not playable:

- Hybrid legal screen. GP1 mode `0x02` shows 512 by 240 at origin 0,0.
  The frozen hash crop is 320 by 240 at 0,240 and is black.
- Menu music at LBA 33451 loops on purpose after Pause. See
  [research/re/menu-datrack-replay.md](research/re/menu-datrack-replay.md)
  and [research/re/post-am3dpal-cd.md](research/re/post-am3dpal-cd.md).
- Movies `MOVIES/3DO.STR` and `MOVIES/INTRO.STR` open. The intro mask
  `0x4008` can skip on Cross or Start. The 3DO mask is 0. MDEC is deferred.
  See [formats/movie.md](formats/movie.md).
- File-layer wait at `0x8005e1e0` waits until counter 3 at `0x800e1980`
  changes. The instruction budget expires inside that tick. Do not spend
  another session on that clock unless it blocks Alpine.
- Suffix walk `.tms .mdl .glb .obj .ai .map .scn .txt`.
- TMS: 64 length-prefixed TIMs. Flags `0x8` (61), `0x9` (2), `0x2` (1).
- MAP: 256 by 256 words at file `+0x14`. Cell is 1024 world units (`>> 10`).
  Elevation field is `word & 0x1fe0`. Texture slot is `(word >> 13) & 0x3f`,
  then minus 1. See [formats/alp1-map-tms.md](formats/alp1-map-tms.md).
- GLB's six dwords point into that same MAP file. They are not a second mesh.
  See [research/re/alp1-glb-map-index.md](research/re/alp1-glb-map-index.md).
- PAD index 1 is 50, 1252, heading 50. That is the ambush marker, not the
  placed actor. See [research/re/alp1-pad-spawn.md](research/re/alp1-pad-spawn.md).

Actor facts, not yet a rendered body:

- Type 5 with bit 15 set, after `0x8001d434` lowercases the name, matches
  `greensarge`, `greensarge1`, `tansarge`, or `tansarge1`.
- GreenSarge1 is at SCN offset `0x64`. World x is `(raw << 5) + 0x200`
  (`0x3b640`). World z is `0x3fdff - (raw << 5)` (`0x1f29f`). Cell 237, 124.
- That match calls `0x80034210`. The model string stored for greensarge1
  is `greensarge` at `0x800c0170`, copied by `0x80010d38` to actor `+0x74`.
- `0x80030dac` writes x at `+0x18`, z at `+0x1c`, and a third word at `+0x20`.
  The four retail words match that assignment. See
  [research/re/call-80030dac-diff.md](research/re/call-80030dac-diff.md).
  That compare is not a ledger promotion.
- `0x80034210` compares the name with `greensarge1`. A match passes
  `greensarge` at `0x800c0170` to `0x80010d38`. Any other name passes
  that name. See [research/re/call-80034260.md](research/re/call-80034260.md)
  and [research/re/call-8003426c.md](research/re/call-8003426c.md).
  When the next stack word is 0, `0x80034290` calls the word at offset
  `0x8c`. That target is unnamed. See
  [research/re/call-80034290.md](research/re/call-80034290.md).
- `0x80010d8c` stores `v0` at actor `+0x74` and `strcpy` copies the
  source name into that buffer. `v0` is whatever `0x8001b17c` left.
- Stores that can write `+0x18`, `+0x1c`, and `+0x20` are listed in
  [research/re/actor-frame-position.md](research/re/actor-frame-position.md).
  No one of them is shown to run every frame. `0x80030ba4` adds three
  words. The caller inside `0x80018724` stops at unknown branches before
  `0x80018828`. The caller at `0x800378b0` stops at the unknown `beq`
  at `0x800378e4`, before `0x80037a64`.
- The reader at `0x80033218` `strcmp`s the stack name with the word at
  `+0x74`. A match with a nonzero count continues at `0x80033320`. That
  side calls `0x80010d38`, then calls the word at offset `0x8c`. That
  target is unnamed. See
  [research/re/call-80033320.md](research/re/call-80033320.md).
- The third caller of `0x80030ba4` is inside `0x8003dd70`. It stops at
  the unknown `beq` at `0x8003dda4`, on the word at offset `0x9c`.
- `0x800272a4` samples ground height. `0x80031354` calls it during init.
- `JEEP.PAI` is a name in `ALP1.MDL`. It is not the type-5 model string.
- The flag byte in the scenario record is not a proven heading.
- `--mission ALP1` uses the scenario position as `world` and keeps the PAD
  marker in `spawn`. The button step is still diagnostic.

## What is not verified

The 16-byte placement leaf at `0x80030dac` and the 40-byte add at
`0x80030ba4` match `tools/diff_leaf.py`. See
[research/re/call-80030dac-verified.md](research/re/call-80030dac-verified.md)
and [research/re/call-80030ba4-verified.md](research/re/call-80030ba4-verified.md).
Those checks are leaves. They do not name a live caller. Arithmetic tests
and owner-file reads are not this check. There is no new retail gameplay
screenshot from a moving actor.

## Do not repeat

- Do not arm the VSync frame credit before CD-DA play. That misses the
  legal pad window.
- Do not treat PAD 50, 1252 as the player spawn.
- Do not draw a substitute mesh and call it greensarge.
- Do not spend the session on another terrain preview or on startup timing.
- Do not keep walking only forward from the scenario loader if the
  per-frame update is the goal. Watch stores to actor `+0x18` during play.

## Next tasks

[PLAN.md](PLAN.md) is the roadmap. This file is the current task.

The unknown compares and the indirect call are missing live values. Do not
open another static prologue that stops on actor offset `0x9c`.

A. `sh tools/pcsx/run_alpine_probe.sh` loads the Alpine savestate. The
   picture is the mission. The counter at `0x800b7528` advances once per
   VSync. Pad override 4 reads back as Up. The scenario actor at
   `0x80139f54` does not move. The word at `0x8013a524` does. It is
   written by `sw v0, 0x64(s1)` at `0x80019084` in `FUN_80018c28`.
   `s1` is `0x8013a4c0`. It keeps the scenario position at `+0x1c` and
   `+0x20` and adds a signed half to the base at `+0x3c`. The sum is the
   word that moves. That sum is `ApplyMatrixSV` at `0x8008c23c` of the
   short vector `(0, 0x1c00, 0)`. Directional buttons match a neutral
   replay. A tap of Cross removes the objective text. From that state,
   Up moves the scenario actor from `0x3b640`, `0x1f29f` to `0x3b899`,
   `0x1fdd1`. The pad word at `0x800dd74c` becomes `0x10`. The add is
   `0x8004a0ec`. The halves come from an animation vector at
   `0x80139dbc`, rotated by `RotMatrix_gte` at `0x8008d44c` and
   `ApplyMatrixSV` in `FUN_8004a1b8`. The rotation matches the captured
   matrices, including heading `0` and `0x400`. The animation frame
   picker in `FUN_80011da0` is still open, so the diagnostic mover stays.
   See [research/re/call-8008d44c.md](research/re/call-8008d44c.md) and
   [research/re/alpine-velocity.md](research/re/alpine-velocity.md).
B. `tools/diff_leaf.py` executes `0x80030dac` and `0x80030ba4` against
   the native functions. Both are ledger `verified` as leaves only.
C. `python3 tools/sdk_report.py --around 0x8008c23c` lists the libgte
   neighbors. `TransMatrix` at `0x8008c29c` copies three words and is
   verified. `ApplyMatrix` at `0x8008c1ec` is the 32-bit form of the
   same multiply. `RotMatrixZYX` is named and not reconstructed.
   `0x8007ab9c` stays game code. The moving pair is still a rotated
   offset, not confirmed player translation.
D. Replace the diagnostic mover only after the authoritative player
   position is identified. Model loading stays behind that.

## Checks

```
python3 tools/pr_guard.py
python3 tools/lib_boundary_check.py
python3 tools/splat_check.py
python3 -m unittest discover -s tests
cmake -S . -B build && cmake --build build
ctest --test-dir build -C Release --output-on-failure
```

SDL mission window, when a display or the dummy driver is available:

```
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software \
  ./build/am3d_native_session --mission ALP1 --disc-root build/disc \
  --hidden --frames 1 --capture
```

The capture stays in `build/platform/`. Do not commit it.

## Notes

Research index: [research/re/alpine-slice-deps.md](research/re/alpine-slice-deps.md),
[formats/alp1-scn-map-spawn.md](formats/alp1-scn-map-spawn.md),
[PROGRESS.md](PROGRESS.md). Platform calls stay the four CD entries in
[platform_api.md](platform_api.md) until an evidenced new entry is approved.
