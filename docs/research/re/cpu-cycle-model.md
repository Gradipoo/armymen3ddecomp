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
- An idle loop costs about 1.11M cycles, so it can still finish within
  2 VBlanks where retail needs 3.
- Loading is slower. The frontend tape `fe-tool` still navigates the
  menus but is still on LOADING MISSION at frame 1200.
- Every owner tape moves, because guest timing changed. The tapes
  replay consistently but no longer reach their recorded milestones.

## Open

- The fetch cost is one average. A per-region i-cache model is not
  written.
- Not compared with retail fire rate directly. The claim is the loop
  period and the 19 matched states.
