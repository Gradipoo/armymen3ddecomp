# Stage plan (historical)

This is the November coverage record for the legal screen. [PLAN.md](PLAN.md)
is the roadmap. [HANDOFF.md](HANDOFF.md) is the current task. The rows below
do not choose the Alpine phase.

Counts are from `patches/oracle-coverage.cpp`, a copy of the oracle host.
Guest behavior is unchanged. The run stops at the legal-logged bound.
`AM3D_CONTINUE=1`. Stop text: `frame 2649 screen coverage legal logged`.
Sets are `build/coverage-flip.txt` and `build/coverage-legal.txt`.

A function is counted when a `jal`, `jalr`, or callback entry falls in its
span in `docs/functions.csv`.

## What ran

| set | vblank | why | entries | functions | GAME | LIBRARY | UNKNOWN |
|---|---:|---|---:|---:|---:|---:|---:|
| first buffer activity | 0 | `gpu-dma` | 46 | 45 | 14 | 26 | 5 |
| legal screen, before the retag | 2649 | legal logged | 377 | 336 | 150 | 165 | 21 |
| first display flip | 1320 | `DrawSync` / `PutDispEnv` / `SetDispMask` | 174 | 162 | 51 | 111 | 0 |
| legal screen, after the retag | 2649 | legal logged | 377 | 336 | 171 | 165 | 0 |

The coverage copy stops at the legal-screen bound at VBlank 2649. The
earlier translated host's block-DMA stall belongs to G5. See
[ALP1 in the Stage 1 build](#alp1-in-the-stage-1-build).

The direct `jal`/`j` closure from `0x8007f9f8` is 945 functions (642 GAME,
301 LIBRARY, 2 UNKNOWN). That closure is every direct callee, including
functions this run did not enter. The legal-screen set is the functions
that actually ran by vblank 2649. It is smaller, and it includes 21
UNKNOWN functions the jal closure misses because they were entered by
`jalr` or a callback.

`0x8005d374` is not in the legal-screen set. It does not draw this screen.
The direct closure of that function is not the size of the screen.

Of 937 UNKNOWN functions, 916 were not entered by vblank 2649. Twenty
sampled across that unreached list:

| address | class |
|---|---|
| `0x80010000` | pointer word. The first word is `0x800b3b00`, so the row is data |
| `0x800147f0` | a `jal` exists, not taken |
| `0x8001783c` | a `jal` exists, not taken |
| `0x8001eea0` | a `jal` exists, not taken |
| `0x80026a64` | no `jal` and no stored pointer |
| `0x8002bae8` | a `jal` exists, not taken |
| `0x80032070` | no `jal` and no stored pointer. The first word is `jr ra` |
| `0x800362ec` | no `jal` and no stored pointer |
| `0x8003ba0c` | a `jal` exists, not taken |
| `0x8003e5ec` | no `jal` and no stored pointer |
| `0x8003fec8` | no `jal` and no stored pointer |
| `0x800448c0` | no `jal` and no stored pointer |
| `0x800474d8` | a `jal` exists, not taken |
| `0x8004a49c` | no `jal` and no stored pointer |
| `0x8004e934` | no `jal` and no stored pointer |
| `0x80052bdc` | no `jal` and no stored pointer |
| `0x800575ac` | no `jal` and no stored pointer |
| `0x80059844` | no `jal` and no stored pointer |
| `0x8005eefc` | no `jal` and no stored pointer |
| `0x80062780` | a `jal` exists, not taken |

Seven of the twenty have a direct call that this boot did not take.
Twelve have no direct call and no pointer word stored in the executable.
One is data.

## UNKNOWN functions that executed

These stay UNKNOWN in `docs/functions.csv`. The run entered them.

`0x80022c1c`, `0x80059bc8`, `0x8005bf80`, `0x8005c874`, `0x80062194`,
`0x800627c8`, `0x80063208`, `0x800638b8`, `0x80063b08`, `0x80064420`,
`0x8006447c`, `0x80064528`, `0x80065348`, `0x8006ed3c`, `0x8006eeb8`,
`0x80073f10`, `0x80073fb0`, `0x80077680`, `0x8007a750`, `0x8007f04c`,
`0x80097ca8`.

The first-flip set contains five of them: `0x80059bc8`, `0x80062194`,
`0x80063b08`, `0x80064420`, `0x8006447c`.

## Platform calls for the legal screen

Entered by vblank 2649, from the coverage entries and `tools/sdk_names.txt`:

| call | address | software GPU piece |
|---|---|---|
| `VSync` | `0x8008549c` | wait for the next vertical blank |
| `VSyncCallback` | `0x8008575c` | vblank callback slot |
| `SetDispMask` | `0x80086530` | show or hide the display |
| `DrawSync` | `0x800865c8` | wait until GPU DMA is idle |
| `LoadImage` | `0x80086874` | copy a rectangle into VRAM |
| `ClearOTagR` | `0x80086ab4` | build an ordering-table chain |
| `DrawPrim` | `0x80086b60` | submit one primitive |
| `PutDrawEnv` | `0x80086c2c` | set the draw environment |
| `PutDispEnv` | `0x80086df8` | set the display environment |
| `GPU_cw` | `0x8008917c` | write the GPU GP1/GP0 control word |
| `SetDefDrawEnv` | `0x8008aafc` | fill a draw-environment record |
| `SetDefDispEnv` | `0x8008abbc` | fill a display-environment record |
| `ChangeClearPAD` | `0x800856ac` | pad clear flag |
| `PadGetState` | `0x80094fe0` | controller state |
| `PadInitMtap` | `0x800973f4` | multitap init |
| `_padSendAtLoadInfo` | `0x800961e0` | pad init bytes |

## Sets after the flip-call bound

The first row above counted the first GPU DMA, at vblank 0. The display
flip is the first entry of `DrawSync`, `PutDispEnv`, or `SetDispMask`,
at vblank 1320. That set has 162 functions (51 GAME, 111 LIBRARY).
Delta from the vblank 0 set: 117 more functions.

The legal-logged set is still vblank 2649. After the 21 retags it is
171 GAME and 165 LIBRARY, and no UNKNOWN. Delta from the flip set:
174 more functions. The title screen is not reachable in this run.
RAM has no `TITLE` string by vblank 2649, and the earlier run to vblank
47175 never logged a title name. There is no third set.

## Why `0x800452ac` is missing from the boundary log

`build/coverage-legal.txt` contains `800452ac`. The stage-1 trace records
`enter 800452ac a0 800d6a2c` and `leave 800452ac v0 800b0000` at vblank
2422. `build/oracle-bnd.log` does not, because that log only names the
CD boundary calls. It is not a list error and not a missing `jalr`.
The call is `call 80045374 to 800452ac`.

The retained trace is `build/stage1-trace.log`. The early trace had 154
entries. After splitting entries, every row in the current ledger has an
enter line. The batch order is callee first.

## Stage 1 work list

The [Stage 1 ledger](stage1_functions.tsv) lists the current 172 GAME
entries and the LIBRARY calls for each row. It covers 10,244 instructions.
`python3 tools/stage1_replay.py` compares completed rows against the local
trace. `--start` and `--count` select a batch. A replay needs the recorded
return, stores and call order. Unseen branches keep the row at
`verified-partial`. The [journal measurements](../NOTES.md#stage-1-measurements)
record the latest compile and replay rates.

## ALP1 in the Stage 1 build

The current evidence limit is trace coverage and boot integration. The
retained `build/coverage-run.log` ends at `frame 2649 screen coverage legal
logged`. That line comes from the explicit stop in the coverage copy. The
Stage 1 runner compiles selected routines and replays individual calls from
that capture. It has no end-to-end game boot or disc DMA.

`src/cd/file_layer.c` replaces the directory walk with path-table lookups.
The adopted platform boundary supplies loose file reads and CD audio
operations. The local `tests/test_file_layer.c` check passed with explicit
`CdOps` callbacks. It exercises the command-12 wait at `0x80075198`, which
reports `CD_COMMAND12_HANG` if waiting is requested and no pump can advance
the flags. That is an identified callback dependency. The current build
has no observed ALP1 boot that reaches it as a blocker.

The retired translated host is the one that encountered G5's disc DMA
stall. The next ALP1 evidence requires a boot through the maintained file
layer and its real completion callbacks. See the
[oracle handoff](../NOTES.md#session-2026-11-23-d0-oracle-parked).

## Scene plan

Scene 1, the legal screen, is SKIPPED BY DECISION. It does not need a
DuckStation dump. The upload path is checked against the oracle VRAM hash
`020cadb23f99acaa6f469f9794c844bc42a80adc93506581931bdb302df336e9` and the
display rectangle recorded with it. Those hashes are upload-only.

The first DuckStation capture is a later scene that uses textured polygons,
semi-transparent sprites, and dithered gradients. Pick it from the GP0
commands once this build reaches a menu or title screen. Until that dump
exists, the GP0/GP1 parser and the VRAM upload path may be built. The
rasterizer waits.

Rasterizer scenes come later, from the first menu screens this build
reaches. They must include textured polygons, semi-transparent sprites,
and dithered gradients, chosen from the GP0 commands the trace shows.
No rasterizer work starts until scene 1 is supplied.

## What the 61494 GPU words are

By vblank 2649 the oracle had counted 61494 GPU words. The host does
not rasterize them. `run_gpu_dma` reads packet words and counts them.
The coverage copy writes VRAM only for GP0 command `0xA0`, which copies
a rectangle of 16-bit pixels. Polygons, rectangles, lines, dithering,
the mask bit, and semi-transparency are not evaluated. No pixel is
blended.

The VRAM hash is therefore an upload-only target. It changes when an
image rectangle is copied, and it does not change when a primitive
would have been drawn. The display hash is the same buffer cropped to
the 320 by 240 window at `0,240`. It is comparable to another upload-only
buffer. It is not comparable to a screenshot, because a screenshot
includes rasterization this oracle does not do.

The valid comparison is the SHA-256 of the uploaded halfwords, and the
SHA-256 of that display rectangle. A future software GPU that adds
rasterization needs a separate hash. It must not be scored against
these two.

## Stage 2 target

At vblank 2649 the display origin is `0,240` and the size recorded from
GP1 is 320 by 240. The VRAM hash is SHA-256 of the 1024 by 512
halfword buffer. The display hash is SHA-256 of that 320 by 240
rectangle. Hashes only:

```
vram     020cadb23f99acaa6f469f9794c844bc42a80adc93506581931bdb302df336e9
display  0c5cc90b079d0d9c1ded1376357d23a9782a704a83e01731f50ccd162e246492
```

`DrawOTag` (`0x80086bbc`) was not entered. The host had counted 61494 GPU
words by this vblank, from DMA of the packets `LoadImage`, `DrawPrim`,
and the ordering-table setup already submitted. The software GPU for this
screen is image upload, one-primitive submit, environment setup, and a
DMA-complete wait. It is not an ordering-table walk.
