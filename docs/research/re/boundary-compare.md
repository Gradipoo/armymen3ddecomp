# Boundary compare

One retail run and one translated run. `tools/boundary_compare.py` aligns `enter` lines by function address and first occurrence, then reports the first differing argument, stack pointer, or link register. A later break is not the first mismatch when an earlier watched call differs.

`tools/pcsx/capture_boundaries.lua` logs the watched entries in one PCSX session after `0x800216e0`. It does not quit on the first call and does not follow the BIOS vector. The translator writes the first 500 entries to `boundaries.txt` in its `--output-dir`. The default is `build/recomp-pilot/`. Pass the comparison watch file to `--boundary-watch` so the limit applies to watched entries.

```sh
python3 tools/recomp_pilot.py --output-dir build/recomp-pilot/alpine-watch \
  --boundary-watch tools/pcsx/boundary_watch.txt
python3 tools/boundary_compare.py \
  --retail build/research/behavior/boundaries/retail-depth.txt \
  --translated build/recomp-pilot/alpine-watch/boundaries.txt \
  --watch tools/pcsx/boundary_watch.txt
```

Retail does not execute `0x8001f6b4` within 240 VSyncs from `after-cross.sstate`. That result is in `break-divergence.md`. The translated run does reach that break. The compare treats a retail trace that matches the earlier calls and then lacks the break as `retail-missing 0x8001f6b4` only when no earlier watched field differs.

A test replaces one retail `a0` and requires the compare to name that field. A second test adds a later retail call and requires the compare to name that missing translated call. Agreement between a retail argument and the disassembly is not an input.

One retail run from `after-cross.sstate`, VSync cap 30, logged 200 watched entries and did not execute `0x8001f6b4`. The translated image run logged its first 500 entries and stopped later on signed overflow of `ADD` at `0x80072060`. `tools/boundary_compare.py` reports `translated-missing 0x8007e130`. The first 13 watched entries match, including the second `0x8007afa0` with `ra` `0x80021d40`. Retail's next watched call is `0x8007e130` with `ra` `0x80024224`. A second retail run, VSync cap 8, logged the branches. At `0x800218e4`, retail `v0` is `0x801399bc`, so that `beq` is not taken. The next watched retail instruction is `0x80021bf4`, which is the skip target of the later tests in that block. At `0x80021d50`, retail `a0` is `0x8006d530` and `v0` is 0. `a0` is not zero, so that `beq` is not taken. The translator uses the same `a0` and also falls through. At `0x80021d60`, retail `v0` is `0x8006e9ec`, so that `beq` is not taken either. The translator also falls through: the following entries are `0x8006444c` and `0x8006f19c` with `a0` `0x8006d530` and `a3` `0x8006e9ec`. `0x8006f1c4` then loads `ra` from `72(sp)`. The caller stored 4 there. Command targets from that point are entered with `ra` `0x00000004`, including `a0` `0x8006d698`. The translated image run stops on `ADD` at `0x80072060` inside that walk. Retail's next watched call after `0x80021d50` is `0x8007e130` with `ra` `0x80024224`.

## Extended watches, VSync cap 8

Report: `build/research/behavior/boundaries/retail-interval.txt`. Fixture `after-cross.sstate`, interpreter, OpenBIOS. `capture_boundaries.lua` now also watches `0x8006444c`, `0x8007f3c8`, `0x8006f19c`, and `0x8006f598`.

First hit of each new watch after submit (`0x800216e0`):

| addr | retail n | a0 | a1 | a2 | a3 | sp | ra | v0 | translator n | match |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `0x8006444c` | 9 | `0x8006946c` | `0x80010ad8` | `0x80010af8` | `0x00000200` | `0x80010aa4` | `0x80021938` | `0x800a0000` | 14 | yes |
| `0x8007f3c8` | 11 | `0x80010ac4` | `0x80069484` | `0x1f800000` | `0x00000032` | `0x80010aa4` | `0x80021974` | `0x00000032` | 16 | yes |
| `0x8006f19c` | 12 | `0x8006946c` | `0x1f800000` | `0x800ca8b8` | `0x8006e6cc` | `0x80010aa4` | `0x80021994` | `0xc000005c` | 19 | yes |
| `0x8006f598` | 13 | `0x80069618` | `0x1f800000` | `0x800ca8b8` | `0x8006e6cc` | `0x80010a6c` | `0x00000004` | `0x00000000` | 25 | yes |

After the second `0x8007afa0` (`ra` `0x80021d40`, retail n=20), retail reaches `0x80021d50` and `0x80021d60` with the same fall-through as the translator. The next first hits on the new watches in that submit match `boundaries.txt` n=377 through n=388: `0x8006444c` twice (`ra` `0x80021d70` and `0x80021d94`), then `0x8007f3c8`, `0x8006f19c`, and `0x8006f598` with `a0` `0x8006d66c` and `ra` `0x00000004`. Retail hits a second `0x8006f598` at n=28 with `a0` `0x8006d740`, which matches translator n=441. Retail does reach `0x8006f598` before the next watched `0x8007e130`.

Earliest mismatch after those agreeing calls: retail enters `0x8007e130` at n=29 with `a0` `0x00000100`, `a1` `0x00000078`, `a2` `0x80010b44`, `a3` `0x00000000`, `sp` `0x80010b9c`, `ra` `0x80024224`, `v0` `0x00000005`. The translator log has no `0x8007e130` with `ra` `0x80024224`. Its next entries after n=388 keep walking `0x8006f5xx` with `ra` `0x00000004`. The first differing field against that expected sequence is **addr**: retail takes `0x8007e130` while the translator boundary list continues the command loop.

The pointer at a jump-slot entry has already been advanced by 4. The command that lands on `0x8006f598` with `a0` `0x8006d740` is the word at `0x8006d73c`, `0x00000058`. Retail keeps fetching after it. The command pointers stay together through `0x0020144a` at `0x8006d7a8` (`jr` `t2` `0x8006f578`, handler `0x80070a48`). At `blez` `0x8006f7f0` both sides have `t3` 2, `t1` 0, and the same screen words `0x00d800c6`, `0x00da00c6`, `0x00d900c5`, so `MAC0` is 2 and the branch is not taken. Retail then returns to `0x8006f7bc` with `a0` `0x8006d7b0` and `t9` `0x000e0f20`. The translator's next fetch loads that same word as an ordinary command, `t2` `0x8006f528`. The extra word is consumed on the fall-through after `0x8006f7f8`, before the next fetch. At `bgez` `0x8006f848` both sides have `t0` `0xffffffff` and `t2` `0x0520f1c0`, so that branch is not taken. GTE data register 1 is `0x4c0` on both sides. The last writer is `mtc2` at `0x800707cc`, for command `0x8e292610` at `0x8006d780`. Retail `at` is still 4 at the `bgez` because `mfc2` at `0x8006f844` posts one instruction later. The translator was writing the GPR during the move. `MFC2` and `CFC2` now post after the following instruction.

## Entry into a delay slot

The taken branch at `0x8006fb54` targets `0x8006fb70`, the delay slot
of the branch at `0x8006fb6c`. The old emitter put the target label
inside that second branch. Direct entry reused the first branch's true
condition and jumped to `0x8006f784`. The emitter now gives the slot
an independent entry that continues at `0x8006fb74`. A synthetic
compiled check covers direct entry, explicit resume, and both outcomes
of the branch that owns the delay slot.

The fixed replay takes `0x8006fb54` with `a0` `0x8006d7ac` and reaches
the packet link stores at `0x8006f730` and `0x8006f738`. It links the
packet at `0x800f18cc` into `0x800ca938`. The next observed
`0x8006f7bc` has `a0` `0x8006d7b0` and `t9` `0x000e0f20`, matching
`retail-tail.txt`. Total stores increased from 4714 to 5329. The
replay still records zero GP0 data writes and stops on the later
`ADD` at `0x80072060`. Packet contents and the completed frame still
need a retail check.

The 500 unfiltered translated entries end before the retail trace's
last watched call. A probe filtered to `tools/pcsx/boundary_watch.txt`
found the matching `0x8007e130` call with `ra` `0x80024224` in both
translator versions. All 14 watched entries in the retained retail
prefix match. The filtered translation logs four further entries.
The earlier `translated-missing` report was a trace limit.

## Render culling after RTPT

`0x80072884` uses `0x4a280030`. The pilot projects V0, V1, and V2
through the existing perspective code. The command accumulates flags
across the three vertices and updates the depth cue on V2. The
disc-free check covers the XY and Z FIFOs, the final MAC and IR
values, and a divide flag raised by V0.
[PSX-SPX GTE coordinate commands](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-coordinate-calculation-commands)
and [DuckStation's GTE implementation](https://github.com/stenzek/duckstation/blob/master/src/core/gte.cpp)
describe these command semantics.

The translated image enters 221 distinct addresses. It reaches
`0x8001f6b4` and stops there. It collects 8970 GP0 words. The later DMA
list stays busy after the walker rejects it. This is a bounded replay
from the captured entry image. The packet contents and displayed
frame still need retail agreement.

The longer retained `retail.txt` matches the first 19 watched entries
in `build/recomp-pilot/alpine-rtpt/boundaries.txt`. Entry 20 is
`SetColorMatrix` at `0x8008c46c` with `ra` `0x80027ae0` in retail.
The replay instead calls `0x8007abf8` with `ra` `0x8002793c` for the
next object. On the first translated `0x800278ec` call in this interval,
the projected center x is 583 and the extent is 69. The left bound
514 makes `slt` at `0x80027a6c` false against 513. The branch at
`0x80027a70` returns before the color-matrix call. The retained long
trace has the retail call and its arguments. The retail culling
operands remain unknown. Keep the later break as a diagnostic while
checking that projection and the object state.

## Depth before the first projection

The retained `retail-interval.txt` and translated entry-image replay
agree on both `0x8007f3c8` calls before the first observed cull, with
`ra` `0x8007b160`. Their arguments, stack pointer and incoming `v0`
values `0x0731` and `0x09ad` agree. Those values come from the object
record at `+8` and `+4` before the respective calls.

The separate [retail entry capture](render-entry-capture.md) records
the first call with `a0` `0x80010a3c` and `a1` `0x80010a64`. The replay
agrees on `OFX`, `OFY`, `H`, and the first seven words at `a0`. The
word at `a0+0x1c` is `0x386b` in the retail capture and `0x34b9` in
the replay. `0x8007f458` loads this word to GTE `TRZ` before the
projection. The caller copies it at `0x80027944` from the matrix
written by `CompMatrixLV` at `0x8008bd7c`.

To check the composition, log the two eight-word matrices at
`0x8008bd7c` with `ra` `0x80027924`, then read the three output
translation words at `0x80027924`. An independent signed fixed-point
matrix product using the replay inputs returns the same translations
as the replay for the first two objects, including `0x34b9` for the
first depth word.

## Camera transform before composition

Two bounded PCSX-Redux captures used the visible window, interpreter,
debugger, and `after-cross.sstate`. Both matched the replay entry at
`0x800216e0` on frame 2 and reached the first `CompMatrixLV` with
`ra` `0x80027924` on frame 4. The right input matrix for the first
object matches across all eight words. The left camera matrix differs.
The independent fixed-point calculation gives both observed output
depths from their respective inputs. The difference is already in
the camera matrix before composition.

The replay writes this camera matrix at `0x8009f49c` from the earlier
`CompMatrixLV` with `ra` `0x800579a4`. Retail writes the same destination.
The left scale matrix at that call agrees. The right matrix differs.
The difference is present before that call, in the matrix returned by
the 32-byte camera copy at `0x80018b7c`. The copy reads from the camera
object at `0x8013a4c0` plus `0xa0`. The replay writes those source words
at `0x8001a124` through `0x8001a29c` inside `0x80018c28`. Compare the
camera update entering `0x80018c28` and its matrix stores before
investigating the downstream culling branch again.

Local capture scripts and reports are under
`build/research/behavior/camera-render-compare/`. The culling operands
still need a direct retail check after the camera state agrees.

## Actor matrix normalization and the leading-bit count

The camera object matches at `0x80018c28`. The tracked actor matrix it
receives through `0x80031fd8` differs. The replay had cleared all nine
rotation components at `0x80031048`. That store loop copies the
temporary output of `MatrixNormal`, called at `0x8003101c`.

The visible PCSX-Redux run from `after-cross.sstate` records an identity
rotation entering and leaving `MatrixNormal` for the tracked actor.
The routine writes `0x01000000` to GTE data register 30 at `0x8008b6f4`,
then reads 7 from register 31 at `0x8008b700`, after two instructions.
The replay previously stored the source and left the result unchanged.
The runtime now counts the leading bits equal to the sign bit and
posts the count after two guest instructions for cached code. The
disc-free test covers both signs, uniform words, early reads, and
read-only behavior on both register write paths. Uncached and stall
timing are outside this replay's timing model.

[Register results on SCPH-5501](https://psx.wiki/tests/gte-results/)
and [LZCS timing measurements on SCPH-5501](https://psx.wiki/tests/gte-latency-lzcs/)
record the register behavior and measured timing.

The corrected replay matches the retail leading-bit count, normalized
rotation, copied actor matrix and all eight words in each input to the
first projection composition. The depth returned to the projection
matches at `0x386b`. The first 44 watched entries now agree, including
the prior mismatch at `SetColorMatrix`. At entry 45, retail enters
`0x8007abf8` with `ra` `0x8002793c` for another object. The replay enters
`0x800216e0` with `ra` `0x80035f68` for its next submit. It later reaches
the step cap at `0x8007218c`. The full displayed frame still needs a
retail comparison. Captures and boundary logs for this check are under
`build/research/behavior/camera-lzcr-compare/`.

## Object group traversal

A second watch list starts at the same `0x800216e0` entry and ends at
the next submit. The first 43 watched calls agree on address, arguments,
stack pointer and return address. Both reach the end of group
`0x800a7dc8`. After `0x8007a2b0`, at `0x80057a74`, retail returns 1 and
writes the next group `0x800a7da8` to `sp+0xc0`. The replay returns 0
and writes 0.

The replay initialized the group iterator with one node. All 12 calls
from `0x80079538` had received the same value, `0x80073df8`, from the
allocator callback. The address was the callback entry. Discovery had
split the function at the stack allocation instruction `0x80073e08`,
after its four stores of incoming arguments. The translated call ran
only those stores and returned without setting `v0`. The function
inventory now records the full 120-byte range from `0x80073df8` up to
`0x80073e70`. The body dispatches allocation and release, then returns
at `0x80073e68` with its delay slot at `0x80073e6c`.

The corrected replay matches all 12 group and node pairs at
`0x80079540`, including group `0x800a7da8` and node `0x801f6278`.
It matches all 200 retained entries on address, arguments, stack
pointer and return address. The second submit agrees at entry 119.
The replay records 249 watched entries and reaches the step limit at
`0x8002b67c`. There is no retained retail reference after entry 200.
The packet stream and presented image still need a retail comparison.

Local reports and capture scripts are under
`build/research/behavior/alpine-render-traversal/`.

## DMA payload after the second submit

The PCSX-Redux fixture starts at the matching `0x800216e0` entry.
An execution watch reads the linked-list header and payload words
before the DMA2 MADR store at `0x800882e4`. The translated probe reads
the payload passed to the GP0 stream after validating the list. Both
probes compare the same physical base and order. The retail trace
reaches its eight-VSync cap after four lists.

| List | Physical base | Retail words | Replay words | Matching prefix |
| --- | --- | ---: | ---: | ---: |
| 1 | `0x000e160c` | 6 | 6 | 6 |
| 2 | `0x000ccd14` | 8958 | 8958 | 8958 |
| 3 | `0x000e160c` | 6 | 6 | 6 |
| 4 | `0x000ca914` | 9003 | 5483 | 377 |

List 4 has `0x34000000` in retail and `0x3c1f1f1f` in the replay
at payload word 378, numbered from one. Locate the node contributing
that word on each side and trace the packet writer before changing
the native renderer. The probe does not compare direct GP0 writes,
GP1 control, or the displayed image. Capture scripts and raw local
reports are under `build/research/behavior/alpine-dma-compare/`.
