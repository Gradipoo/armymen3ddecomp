# CPU cycle model

The native runtime charged one cycle per translated instruction. The
retail game runs its mission loop every 3 VBlanks. Ours ran it every 2.
The game scales movement by a frame-time word, so units walked at the
right speed. Enemy fire did not scale. The owner saw the AI shoot about
half again as fast and the game was much harder.

## Retail evidence

`build/phase6/retail-cycle-breakpoints.txt` is a PCSX-Redux capture of
the Alpine mission loop, from `0x80023d54` to `0x80024f08`. Each pass
takes about 1.15M cycles. `CYCLES_PER_FRAME` is 564,480, so a pass
spans 3 VBlanks. The frame-time word `0x8009f874` reads `0x32` there.

Native, before this change, the same loop took about 0.81M cycles. It
was bound by the GPU draw charge (96 cycles per GP0 word). DrawSync
returned within 2 VBlanks and `0x8009f874` read `0x21`.

## Costs added

All are in `components/recomp/runtime.cpp`.

| Cost | Cycles | Source |
| --- | --- | --- |
| Data load from main RAM | 4 extra | psx-spx: main RAM reads stall the R3000A. The scratchpad does not. |
| `mult`, `multu` | 8 extra | psx-spx: 6 to 13 cycles. |
| `div`, `divu` | 35 extra | psx-spx: 36 cycles. |
| GTE command | psx-spx time less 1 | RTPS 15, NCLIP 8, OP 6, MVMVA 8, NCS 14, SQR 5, RTPT 23, GPF 5, GPL 5. Others 0. |
| Instruction fetch | 24/32 per instruction | Calibrated, see below. Not measured per instruction. |

## Interrupts are free

A cost charged inside the VBlank interrupt broke libpad. The RAM stall
alone left the pad word `0x800dd74c` at 0, so the Alpine briefing never
skipped. `_padChkVsync` measures its exchange against the VBlank, and
the extra cycles pushed it past its window. Widening the pad ACK window
did not help. `charge_cpu` now adds nothing while `vsync_dispatching`
is set. Interrupt handlers still pay one cycle per instruction.

## Calibration

With the stall, GTE, MULT and DIV costs the loop became CPU bound at
about 0.85M cycles, still 2 VBlanks. The fetch cost was then raised in
steps of 1/32 cycle. At 24/32 the native Up walk on Alpine matches
`build/phase6/retail-final.tsv` for 19 consecutive X, Z and heading
states of the actor at `0x80139f6c`, `0x80139f70` and `0x80139f74`. The
loop runs every 3 VBlanks and `0x8009f874` reads `0x32`, as on retail.

## Known differences

- The first Up step lands at +6. Retail's lands at +4.
- A standing loop costs about 0.86M cycles and finishes within 2
  VBlanks. Retail does the same at the checked spot (below).
- Loading is slower. The frontend tape `fe-tool` still navigates the
  menus but is still on LOADING MISSION at frame 1200.
- Every owner tape moves, because guest timing changed. The tapes
  replay consistently but no longer reach their recorded milestones.

## Idle check against PCSX-Redux

On December 7, 2026 the owner still saw enemy fire as very fast. The
same idle tape ran 3,000 VBlanks natively and on PCSX-Redux `7637751d`
from `after-cross.sstate` (79 frames later on the retail side). Both
read `0x32` for the first walk, then `0x21` and `0x22` from about
VBlank 480 on, in the same proportions. The last actor X/Z is
`0x3a78d, 0x1ed1c` natively and `0x3a774, 0x1ed2f` on retail. So at
that spot the loop period matches the reference. Traces are under
`build/phase6/idle-period/`.

The enemy delays are milliseconds, not loop counts:

- `TrooperMinDelay` and `TrooperMaxDelay` in `MISSION.INI` are
  milliseconds per difficulty. Normal is 500 and 2,000. The loaded
  tables at `0x8009fef8` and `0x8009ff04` match the file.
- The key `difficulty` (`0x800bfd08`) is read by `FUN_800236a4` into
  `0x800a018c`. It falls back to 1, Normal. Native direct entry and the
  frontend both leave 1.
- The millisecond clock at `0x800e196c` gains `0x7d0` every 120
  VBlanks natively, the same rate as retail (`FUN_8007cc18` adds
  `0x11`, `0x11`, `0x10`).
- Our NEW GAME started Alpine, the mission the owner played. The
  original starts Depot Run (see
  [frontend-entry.md](frontend-entry.md#new-game-mission)). That was the
  cause of the owner's report.

The table index the game uses is `0x8009f87c` (`0x8009f820` plus
`0x5c`), not `0x800a018c`. `0x800255d8` copies the INI value into it.
`after-cross.sstate` holds 0 there (Easy, Sarge health 120). Ours held 1
(Normal, 110). The savestate is mode 3 and its history is not recorded,
so Easy was likely chosen in Options when it was made.

The owner's recording `build/alp-fire.pads` (44,108 frames, sha256
`adfa907a...7adf`) died at frame 43,707 natively after ten 10 point
hits. Replayed from `after-cross.sstate` the actor took another route
and was never hit. That run is not a like for like comparison.

## Open

- The fetch cost is one average. A per-region i-cache model is not
  written.
- Not compared with retail fire rate directly. The claim is the loop
  period and the 19 matched states.
