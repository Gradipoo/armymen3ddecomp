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
- `0x80034210` saves the actor and the coordinates, then `strcmp`s the
  name with `greensarge1`. The `bne` at `0x80034258` is unknown. The
  `greensarge` choice is past that branch. See
  [research/re/call-80034210.md](research/re/call-80034210.md).
- Stores that can write `+0x18`, `+0x1c`, and `+0x20` are listed in
  [research/re/actor-frame-position.md](research/re/actor-frame-position.md).
  No one of them is shown to run every frame. `0x80030ba4` adds three
  words. One caller is inside `0x80018724`, at `0x80018828`.
- `strcpy` at `0x80010d94` copies the model name into the buffer at
  actor `+0x74`. The load at `0x80033280` passes that word to `strcmp`.
  The branch at `0x80033264` is unknown. See
  [research/re/actor-model-name-reader.md](research/re/actor-model-name-reader.md).
- `0x800272a4` samples ground height. `0x80031354` calls it during init.
- `JEEP.PAI` is a name in `ALP1.MDL`. It is not the type-5 model string.
- The flag byte in the scenario record is not a proven heading.
- `--mission ALP1` uses the scenario position as `world` and keeps the PAD
  marker in `spawn`. The button step is still diagnostic.

## What is not verified

The 16-byte placement leaf at `0x80030dac` matches its retail stores.
No other reconstructed body has been compared with MIPS execution.
Arithmetic tests and owner-file reads are not retail differential
verification. There is no new retail gameplay screenshot from a moving
actor.

## Do not repeat

- Do not arm the VSync frame credit before CD-DA play. That misses the
  legal pad window.
- Do not treat PAD 50, 1252 as the player spawn.
- Do not draw a substitute mesh and call it greensarge.
- Do not spend the session on another terrain preview or on startup timing.
- Do not keep walking only forward from the scenario loader if the
  per-frame update is the goal. Watch stores to actor `+0x18` during play.

## Next tasks

Model loading does not block movement reconstruction.

A. Repeatable retail Alpine run, with a watch on actor `+0x18` and `+0x1c`.
B. Differential check of one reconstructed function against MIPS.
C. Continue `0x80034210` from `0x80034260` when `strcmp` returns 0, and from `0x8003426c` when it does not. One side per note.
D. Note the caller at `0x80018724` that reaches `0x80030ba4`. Replace the diagnostic mover only after that update is shown to run every frame.
E. Reconstruct `0x8001b258`, then the `strcpy` at `0x80010d94`. The reader at `0x80033280` is already cited. Do not invent a mesh.
F. Camera, then collision, using the same coordinates as the actor.
G. Combat, AI, objectives, failure, and victory.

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
