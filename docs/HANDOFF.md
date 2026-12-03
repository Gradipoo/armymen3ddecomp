# Handoff

Read this, [PLAN.md](PLAN.md), and [AGENTS.md](../AGENTS.md). The manual
greensarge command walk is stopped. Do not reconstruct the next
rendering command by hand. [PLAN.md](PLAN.md) stays the roadmap. The
native runtime remains the execution architecture until a later gate
changes it. `wip/primary-local-edits` stays parked.

The current closeout is the commit that contains this edit, on
`agent/decomp`. The earlier closeout after `8c19b6e8` stays below.
[ApplyMatrixLV](75aa77f2-ee2d-4c66-b806-8212b70d86b2) stays in
`e2b109c5`. Do not restart that rendering walk.

## Continuation

The translator now handles direct entry into the delay slot at
`0x8006fb70`. The fixed replay reaches the soldier packet link at
`0x8006f738`. It links `0x800f18cc` into `0x800ca938` and reaches the
same next command boundary as the retained retail tail. The DMA6 clear
rebuilds the ordering table before its next submission. The current
replay collects 13285 GP0 words, including the soldier packet. See
[vsync-ports.md](research/re/vsync-ports.md#ordering-table-clear-on-reuse).
Presentation of that stream through the native session and retail
packet parity remain open.

The replay passes the signed add at `0x80072060` with the original
packet-buffer calculation. It also passes RTPT at `0x80072884`, enters
221 distinct addresses, and stops at `0x8001f6b4`. The retained retail
trace has no hit at that address. The first observed difference
is earlier, at the twentieth watched entry. Retail calls
`SetColorMatrix` with `ra` `0x80027ae0`. Translation returns from
`0x800278ec` after the branch at `0x80027a70`, then enters
`0x8007abf8` for the next object. Compare the projected center and
extent at `0x80027a6c` before changing the culling path. The retained
retail projection entry has depth `0x386b` where the replay has
`0x34b9`. Both runs agree with the composition calculation for their
inputs. The object matrix matches and the camera matrix already differs.
The camera copy at `0x80018b7c` reads the differing matrix from the
camera object at `0x8013a4c0` plus `0xa0`. Trace the camera update in
`0x80018c28` that writes those source words.
See [boundary-compare.md](research/re/boundary-compare.md#camera-transform-before-composition).

The first accepted DMA list starts with GP0 `0xe3`. The soldier packet
at `0x800f18cc` starts with GP0 `0x3c` and carries 12 words. Use these
observations to choose the next native rendering services.

The missing `0x8007e130` report came from the unfiltered 500-entry
trace limit. A filtered probe matches the retained 14-entry prefix
through `0x8007e130` with `ra` `0x80024224`. PCSX-Redux captures timed
out under `-no-ui` and `-cli`. The visible window captured the camera
and object matrices from the same submit entry as the replay. The
retail culling operands remain open.

### Earlier GTE check

GTE data register 1 is `0x04c0` on both sides at `mfc2` `0x8006f844`.
The last writer is `mtc2` at `0x800707cc`, command `0x8e292610` at
`0x8006d780`. Retail `at` is still 4 because that `mfc2` posts one
instruction later. The previous `andi at, v0, 4` left 4, and `bgez`
at `0x8006f848` was not taken. The translator now delays `MFC2` and
`CFC2` by one instruction. Detail is in
[research/re/boundary-compare.md](research/re/boundary-compare.md).

At that read, `t0` is `0xffffffff` and `t2` is `0x0520f1c0` on both
sides, so `bgez` at `0x8006f848` is not taken. At `blez` `0x8006f7f0`
both sides have `t3` 2 and screen words `0x00d800c6`, `0x00da00c6`,
and `0x00d900c5`, so `MAC0` is 2 and that branch is not taken either.
Retail then returns to `0x8006f7bc` with `a0` `0x8006d7b0` and `t9`
`0x000e0f20`. This is the checkpoint used by the delay-slot check above.

Do not hand-follow the greensarge commands. The automated boundary
compare is the method. One retail run and one translated run. The
compare tool is `tools/boundary_compare.py`. Retail does not execute
break `0x8001f6b4`. The image run still stops later on signed `ADD`
at `0x80072060`. That overflow is after this VZ0 difference. Do not
patch the register. `0x800251f8` is not entered on this path. Its
cut-off epilogue is not the cause.

A host-compiled readable function is not a retail-verified function.
`0x8007d40c`, `0x80032bec`, `0x80037d14`, `0x800380c0`, and
`0x800386e8` have host tests. None of them is a retail differential.
`0x800386e8` returns the first free 16-byte record at `0x800aa298`,
or 0 after 200 records. `0x800380c0` still receives that pointer
through a stand-in. `0x80038758` still does not return the payload
pointer.

[Trace bad VZ0](e8eccf0d-7ce5-408d-a9e9-7e3bfe7e03cd) found the
posting delay above. The image test and `pr_guard` passed on that
change. [Readable node
allocator](95b33ae0-a9cb-4c88-a713-21c834a512f9) finished
`0x800386e8` into the tree above.

## Stop

Do not resume the manual fetch that stopped at `0x8006d698`. The
automated compare has since followed the same command pointer on both
sides past that word. Continue from the packet link and watched
boundary above. Use static recompilation, existing SDK bodies, and
automated reconstruction. Generated game C stays under `build/`. Do
not adopt a MIPS interpreter, a JIT, a PlayStation BIOS, or an
external emulator.

### Command stream

The greensarge fetch is `0x8006f784`. `s6` is scratch `0x1f800380`.
No GPU primitive has been stored.

| Commit | Word | Address | What is stored |
| --- | --- | --- | --- |
| `8ce2ef5f` | `0xab2a5518` | `0x8006d690` | Cop2 rd 4 `0x0540f560` and rd 5 `0x00000aa0`. Handler `0x8007083c`. |
| `b3247ee2` | `0x00300240` | `0x8006d694` | Records 3 and 2 into cop2 rd 12, 17, 13, and 18, plus scratch flags. Handler `0x80070970`. |
| `8c19b6e8` | `0x0000003a` | `0x8006d698` | One record at `a1` into cop2 rd 14 and rd 19, then `NCLIP`. Handler `0x80070a14`. |

Earlier in the same stream, `0xabd65410` wrote VXY0 `0xfac0f560` and
VZ0 `0x00000a80`, and `0x99432114` wrote cop2 rd 2 `0x0860f320` and
rd 3 `0x00000420`. Notes are
[call-8007083c.md](research/re/call-8007083c.md),
[call-80070970.md](research/re/call-80070970.md), and
[call-80070a14.md](research/re/call-80070a14.md).

`0x0000003a` does not return to the fetch. `t9 & 3` is 2, so the three
zero checks fall through. `mfc2` at `0x8006f7e4` reads cop2 rd 24.
`blez` at `0x8006f7f0` tests that value after `NCLIP` at `0x8006f7bc`.
The register is unknown. Neither side was taken. The word after
`0x8006d698` was not read.

### ApplyMatrixLV

`call_8008b98c` is `ApplyMatrixLV` at `0x8008b98c`, committed in
`e2b109c5`. A 15-bit component matches `ApplyMatrix`. A wider
component adds the high product after a left shift of 3. The host
test passed. It is not a byte match. The camera caller then reaches
`0x800272a4`, which still stops on the unknown `bltz`.

## Closeout

Latest gameplay commit before this handoff: `8c19b6e8`. Do not rewrite
[PLAN.md](PLAN.md) for the note at the end of this file. That note is
historical. It is not a roadmap change.

### Chains

Stages are in [PROGRESS.md](PROGRESS.md).

| Chain | Stage | What is integrated |
| --- | --- | --- |
| Player input to movement | 5 for Up, heading, and clip continuation | Not 6. Down, Cross, idle, and stopping are diagnostic or unknown. |
| Assets to the player | 2 | Slot selection only. Nothing is drawn. |
| Camera | 3 for the quarter-step only | The window camera stays diagnostic. |
| Collision | 1 | No blocked step in the native mover. |
| Combat | 0 | Square and R1 did not identify fire. |
| Enemy AI | 0 | No update. |
| Mission victory | 1 | Cross dismisses the objective text in retail captures. Not native. |

### Integrated original behavior

- `RIFLE.LCA` ordinal 1 loads through `read_rifle_walk_clip` and
  `read_lca_clip`. Cursor bytes `1, 7, 2` set animation `+4` to 1,
  `+0xe` to 7, and `+0xf` to 2. When the index becomes 8,
  `call_80011da0` copies it to 2. It does not reset to 0.
  [research/re/call-80011da0-anim4.md](research/re/call-80011da0-anim4.md).
- Up plays that clip through `RotMatrix_gte`, `ApplyMatrixSV`, and
  `call_8004a0d8`. Samples include `(-43, 40, 0)` and the later file
  halves in `tests/test_rifle_lca.cpp`.
- Left is pad bit `0x80` and stores input `-128`. Right is bit `0x20`
  and stores `127`. `call_80044220` writes one 12-bit heading to
  `+0x144` and `+0x146`. The first pair at scale `0x32` is 9 then
  `0x1c`. Later retail samples 221 then 266 need scales `0x22`, `0x21`,
  `0x21` after the `0x32` prefix. Do not treat one captured heading
  list as every run. An aborted Left trace from `alpine-idle.sstate`
  still stored 9, 28, 57, and 96 while actor `+0x28c` was `0x10000004`,
  then stored `0x7f` when the gap fell to two VSyncs. It did not reach
  221. [research/re/heading-ramp.md](research/re/heading-ramp.md).
- `FUN_8007cc18` adds `0x14` when `0x8007f9ac` is `0x32`. Otherwise it
  adds `0x11`, `0x11`, then `0x10`. `vsync_sample(3)` is `0x32`.
  `vsync_sample(2)` is `0x22`, then `0x21`, then `0x21`. The native
  gate still runs every third host frame and consumes three addends.
  That is not frame-rate independence.
  [research/re/call-8007cc18.md](research/re/call-8007cc18.md).
- `call_8002190c` selects embedded model `0x8006946c` from slot 0 at
  `0x8009f170`. `call_80021d48` selects side record `0x8006d530`.
  Actor `+0x74` is the name `greensarge` at `0x80135918`. It is not the
  stream `FUN_8006f19c` submits.
  [research/re/alpine-model-slot.md](research/re/alpine-model-slot.md).
- `call_800197fc` moves the derived pair one arithmetic quarter of the
  way toward its goal. Stores are `0x80019814` and `0x80019830`.
  [research/re/alpine-camera-caller.md](research/re/alpine-camera-caller.md).

### Diagnostic behavior that remains

Down, Cross, and the 5-degree turn still live in
`step_alp1_live_buttons` for buttons the original path does not own.
When the walk clip is loaded, Up, Left, and Right are removed from
that mask. The window camera, terrain follow, and the absence of a
soldier mesh are diagnostic. The signed byte at pad record `+0xa` is
passed as 0.

### Negative findings

Do not repeat these.

- `FUN_8007cbbc` does not choose two VSyncs versus three. Its target
  at `0x800e1974` stayed 0 for 40 VSyncs from `after-cross.sstate`.
  The only store is `FUN_8007d350`, and nothing calls it. Extra VSyncs
  sit inside `FUN_80023c18`, ahead of one `FUN_8007d40c(3)`.
  [research/re/sim-step-dispatch.md](research/re/sim-step-dispatch.md).
- Do not re-derive the `FUN_8007cc18` addends, the `RIFLE.LCA` cursor,
  the heading multiply, the clip copy to index 2, or the Java 25
  Ghidra setup.
- `FUN_800587ac` does not read `TORSO.PAI`. `FUN_8006ebbc` reads a
  different embedded model (`0, 144, 0`).
  [research/re/call-800587ac.md](research/re/call-800587ac.md),
  [research/re/alp1-3mdl-payload.md](research/re/alp1-3mdl-payload.md).
- Command `0x01000058` enters `0x80070c3c` and stores nothing while
  `a3` is 0. Command `0xc000005c` enters `0x80070c0c` and stores no
  primitive. Command `0x80808000` enters `0x8007075c` and writes
  `0x00808080` at scratch `+0x4c` only. Command `0x80808004` enters
  `0x80070764` and writes `0x00808080` at scratch `+0x50` only.
  Command `0x80808008` enters `0x8007076c` and writes `0x00808080`
  at scratch `+0x54` only. Command `0x00000720` enters
  `0x800708fc` and stores halfword `0x0007` at scratch `+0x4`,
  `+0x18`, and `+0x2c`.
  [research/re/call-8006f798.md](research/re/call-8006f798.md),
  [research/re/call-8006d66c.md](research/re/call-8006d66c.md),
  [research/re/call-8007075c.md](research/re/call-8007075c.md),
  [research/re/call-80070764.md](research/re/call-80070764.md),
  [research/re/call-8007076c.md](research/re/call-8007076c.md),
  [research/re/call-800708fc.md](research/re/call-800708fc.md).
- Idle clip selection is unknown. `andi` at `0x80042584` can call
  `FUN_80018aec` with 1, 6, or 11. None of those is shown to replace
  the walk clip. [research/re/alpine-idle-select.md](research/re/alpine-idle-select.md).
- PAD 50, 1252 is the ambush marker, not the player spawn. Do not draw
  a substitute mesh and call it greensarge. Do not arm the VSync frame
  credit before CD-DA play.

### Tools

- Ghidra 12.2 needs Java 25. `tools/ghidra/import.py` uses
  `GHIDRA_INSTALL_DIR` and `JAVA_HOME` when set, otherwise Homebrew
  Ghidra and `openjdk@25`, then the Linux and Windows paths already in
  that script. A bad `JAVA_HOME` is not replaced. See
  [research/re/ghidra-java.md](research/re/ghidra-java.md). Decompiled
  C stays under `build/ghidra/`.
- Static translation: `tools/recomp_translate.py` emits one host C
  function per discovered function under `build/recomp/`. It does not
  import OpenTM2. `m2c` has been used from `build/analysis/venv/bin/m2c`.
  `python3 tools/splat_check.py` checks the splat image hash.
- PCSX-Redux on this machine is
  `/Applications/PCSX-Redux.app/Contents/MacOS/PCSX-Redux`. It is not
  on `PATH`. Fixture: `build/research/behavior/alpine-control/after-cross.sstate`.
  Also `alpine-idle.sstate`, `alpine-moving.sstate`, and
  `alpine-after-movement.sstate`. Scripts under `tools/pcsx/` flush
  `PCSX_OUT` every sample and mark an unfinished run `incomplete`.
  Bounded-trace rules are in `.cursor/skills/verify-retail/SKILL.md`.
- A partial soldier-slot trace is
  `build/research/behavior/alpine-control/soldier-slot-trace.txt`.
  It confirms `+0x74` as `0x80135918` and slot reads at `0x80021730`
  and `0x80035ec4`. The process was aborted. The file is local.

### Blockers

1. `blez` at `0x8006f7f0` after command `0x0000003a`. Cop2 rd 24 after `NCLIP` is unknown.
   Three command words have written GTE vertex registers. No
   primitive yet.
2. Who writes actor `+0x194` and the mode word 3 at `0x8009f820`.
3. The picture load of the derived camera pair, and the half at
   object `+0x14` plus the word at `0x8009e940`.
4. Idle and stopping. Watch actor `+0x28c` while pad word `0x800dd74c`
   is 0. Do not invent a wrap to index 0.
5. The host sim gate is still every third rendered frame. Variable
   gaps are not dispatched. Do not hardcode a captured scale list.
6. Ground probe `0x80027010` is not in the native step. Down and Cross
   are not original movement.

### Verification at closeout

Passed:

- `python3 tools/pr_guard.py`
- `python3 tools/lib_boundary_check.py` (`lib boundary ok`)
- `python3 tools/splat_check.py` (match, 745472 bytes)
- `python3 -m unittest discover -s tests`: 140 tests, 139 passed, 1
  skipped, 0 failed. Skip:
  `test_prepare_function.PrepareTests.test_real_tools_name_sdk_call_without_entering_callee`
  because `AM3D_ANALYSIS_PYTHON` is unset.
- `ctest --test-dir build`: 817 passed.

Failed:

- CTest `call_8008c29c` (`tests/test_call_8008c29c.cpp`) exit 2
  at closeout. The test checked `dest[0]` and `dest[2]` in a
3-word buffer. `TransMatrix` writes words 5, 6, and 7. The test
now uses an 8-word matrix and those three words. Linked against
the existing `libam3d_exe`, that test exited 0. A full CTest rerun
was not started while the function batch owns `build/`.

Unexecuted:

- The SDL `--mission ALP1 --hidden --frames 1 --capture` command. No
  display run was started for this closeout.

### Workers

[function batch 2](bcd7c343-fe22-4e10-8d3d-a93083dee4d9) returned 16 compiled leaves. [function batch 3](d5fcc928-6b3a-498a-9741-412bb61b14de) added `StartRCnt` at `0x8007fd30` and found no further straight-line leaf on these seeds. None of those leaves are differentially verified. [MVMVA](efe2b2cc-9e2f-4321-b997-cb0e8b6e8ad2) runs the seeded camera caller through 9 functions, including `0x800272a4`, and it returns at `0x8001a2c4`. That input is not a retail camera trace. [model RTPS](44b58a35-a833-4bbf-9d86-3e779801f73d) read the embedded vertices and still stored `SXY2` 0. [RTPS matrix](a375d58c-0efe-4924-8e64-4a5103b6f821) found the translation is 0, 0, `0x200`. [MulMatrix input](1d23bac7-36ba-40fb-aaa8-659b9e7f22a3) produced the five rotation words. [known matrix RTPS](ac1c27da-1ed7-4aa1-b79c-cb9b519e8303) loaded that matrix and still stored `SXY2` 0. [screen regs](8d673f83-8aa8-44a3-81b2-534d6fe24a62) found `OFX` and `OFY` for both calls. [H callers](009657ed-f118-4895-b824-4e0748e2a495) found one `SetGeomScreen` site. [H value](031dad6d-f9e2-4331-8edf-64f1211a153c) found its only caller writes `H` as `0x200`. The screen words have not been recomputed with that distance. The native runtime stays. [NCLIP path](ff2e3849-2691-4d1a-a974-aa2aa1a10a71) left `MAC0` unknown. [NCLIP record base](87b71200-cf24-47fd-a461-f0598e593eab) shows `a1` is scratchpad `0x1f800000`. [scratchpad stores](c5560649-eb6d-497b-90ac-4c73b4e116a0) found those words are cop2 register 14 after `RTPS` in `FUN_8007f3c8`, not constants, so `blez` at `0x8006f7f0` is not decided. Do not hand-follow the next fetch word.

Earlier workers are accounted for. [ApplyMatrixLV](75aa77f2-ee2d-4c66-b806-8212b70d86b2)
is in `e2b109c5`. [Command 0xab2a5518](a3da25ce-0f21-43a4-a59f-c293af229b9a),
[command 0x240](6cdf995c-c8d8-4deb-a8f2-8fc8e8849570), and
[command 0x3a](82360f04-923e-4da8-8cc7-a72d63cbde15) are in `8ce2ef5f`,
`b3247ee2`, and `8c19b6e8`. None were still running at this closeout.
The tree had no uncommitted source. Do not assign the next fetch word.

### This session

The strategic direction is assigned. [PLAN.md](PLAN.md) now records
recompilation-first execution, continuous readable decompilation, and
stages A through F. The Stage A gate kept the native runtime.
`tools/recomp_pilot.py` runs the leaf at `0x80030dac` and matches
`call_80030dac`. The caller at `0x80018c28` stops on `rsin`
(`0x8008acac`). psxrecomp and psx-recomp were not adopted. See
[research/re/static-recomp-pilot.md](research/re/static-recomp-pilot.md).
`wip/primary-local-edits` stays parked.

Verified this session:

- Track 1 SHA-256 matches `config/usa_track1.sha256`
  (`50ee4fb811e2bd1e6fe363833d38e777edd0547fb50c1d24837259d454736d7f`,
  78196944 bytes).
- `build/disc/SLUS_004.91` SHA-256 is
  `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`,
  745472 bytes, PC `0x8007f9f8`, load `0x80010000`.

Two-player keys are in
[research/re/multiplayer-entry.md](research/re/multiplayer-entry.md).
`FUN_80022f1c` loads map, facing, and flag keys. The executable has no
`Capture` string. That is not a networking implementation.

`call_80070764` stores the shifted command at scratch `+0x50`. The
test `call_80070764` passed. No primitive is stored.

`tools/function_batch.py` accepted 17 short functions on the camera,
dispatcher, movement, and VSync seeds. Five are compiled host leaves.
`call_batch_leaves` passed. That is not a retail differential. Twelve
addresses remain drafts in
[research/re/function-batch.md](research/re/function-batch.md).

The static recompilation pilot is integrated as a leaf tool. It is not
the gameplay runtime. `rsin` at `0x8008acac` is `call_8008acac`.
It uses the quarter-wave table at `0x800b7718`. `rcos` at `0x8008ad7c` is `call_8008ad7c`. `ApplyMatrixLV` at
`0x8008b98c` is `call_8008b98c`. A 15-bit component matches
`ApplyMatrix`. The caller then reaches `0x800272a4`, which still
stops on the unknown `bltz`.

`call_800708fc` stores halfword `0x0007` at scratch `+0x4`, `+0x18`,
and `+0x2c`. No primitive is stored.

`call_8007090c` stores halfword 0 at scratch `+0x8`, `+0x1c`, and
`+0x30` for command `0x00000024`. `call_8007091c` stores halfword
`0x0f00` at `+0xc`, `+0x20`, and `+0x34`. Command `0xabd65410`
writes GTE VXY0 `0xfac0f560` and VZ0 `0x00000a80`. Command
`0x99432114` writes cop2 rd 2 `0x0860f320` and rd 3 `0x00000420`.
Command `0xab2a5518` writes cop2 rd 4 `0x0540f560` and rd 5
`0x00000aa0`. No primitive is stored.

Command `0x00300240` loads two 8-byte records into cop2 registers and scratch flags. No primitive is stored. Command `0x0000003a` loads one record and jumps to `NCLIP`. The fetch is not reached. `blez` at `0x8006f7f0` needs cop2 rd 24.

`call_8008c29c` failed at closeout because the test checked the wrong
words. The body writes the translation at offsets 20, 24, and 28.
The SDL capture was not run.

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
  marker in `spawn`. Up walks `RIFLE.LCA`. Left and Right update the
  12-bit heading. Down and Cross stay diagnostic.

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

## Earlier next tasks

[PLAN.md](PLAN.md) is the roadmap. [PROGRESS.md](PROGRESS.md) is the
chain dashboard. This file is the current task.

Branch `agent/decomp` at the closeout above. Chain details are in
that section and in [PROGRESS.md](PROGRESS.md).

Up loads `RIFLE.LCA`. The cursor bytes `1, 7, 2` make `step_alpine_forward`
copy the index to 2 when it becomes 8. Left and Right call
`call_80044220`. The derived camera pair uses `call_800197fc`.
The soldier is not drawn.

The primary task is the VZ0 write named in Continuation. Do not
resume the greensarge fetch by hand, and do not assign the next unset
screen register. The seeded camera caller `FUN_80018c28`
returns after 9 entered functions. `FUN_8007f3c8` has been run on
seeded inputs. A retail capture at the first `0x8007f3c8` confirms `H` `0x200`.
`OFX` is `0x01000000` and `OFY` is `0x00780000`. `ra` is
`0x8007b160` in `FUN_8007b150`, so this hit is not the greensarge
submit. The seeded model run is a different call. `FUN_800216e0` entered once with the live global `0x80137e2c` and
stopped at `lw` `0x80021718`. That address is `0x80137eec`, offset
`0xc0`, past the 16-word window. The next capture widens that object.
It does not reconstruct address `0xc0`. The command at `0x8006d698`
stays unread.

Other open items, unchanged by this stop:

1. Extra VSyncs inside `FUN_80023c18`. The step target stayed 0.
2. The picture load of the derived pair.
3. Idle clip selection is still unknown. Do not hardcode a scale list.
4. CTest after the `TransMatrix` correction and function batch 2:
   832 passed, 0 failed. `call_8008c29c` and `call_batch_leaves2`
   passed. The SDL capture was not run.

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
