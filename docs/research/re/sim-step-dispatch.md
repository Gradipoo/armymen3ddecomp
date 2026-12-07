# Sim step dispatch

Retail steps land on VSyncs 1, 4, 7, 10 and, on the later hold, 10, 13, 16, 19, 21, 23. The gap is 3, then 2. The scale at `0x80023d54` is the timer-2 difference across that gap. Three `FUN_8007cc18` addends sum to `0x32`. Two sum to `0x22`, then `0x21`, then `0x21`.

## The compare

`FUN_8007cbbc` (`0x8007cbbc`, 92 bytes) is the only compare that turns one addend into a callback.

`a0` is the timer id. The record is `0x800e1940 + id * 0x14`. `a1` is the addend. `addu` at `0x8007cbe4` adds it to the word at record `+8`. `sltu` at `0x8007cbe8` is unsigned. `bne` at `0x8007cbec` skips the call when the sum is below the word at record `+0xc`. Otherwise `jalr` at `0x8007cc00` calls the pointer at record `+0x10`. `a0` is the word at record `+4`. The delay stores `sum - target` back at record `+8`.

`FUN_8007cc18` calls it for id 2 at `0x8007cce8` when `0x800e1968` is 0, the pointer at `0x800e1978` is not 0, and the target at `0x800e1974` is not 0. The addend is the same `s0` stored into `0x800e196c`. A target of `0x32` needs the three-addend sum. A target that the first pair already meets (`0x22`, then the phase leaves `0x21`) fires every two VSyncs.

## Why that is not the live switch

The only store of record `+0xc` on base `0x800e1940` is `sw` at `0x8007d3bc` in `FUN_8007d350`. It writes `a1`. The same function's `sw` at `0x8007d3c4` writes `a2` at `+0x10`. Every `addiu` immediate `0x1940` sits in this timer cluster. No other `sw`/`sh` there uses offset `0xc` or `0x34` (`0x800e1940+0x34` is `0x800e1974`). `sw` at `0x8007d6e4` and `0x8007da3c` use offset `0xc` on `0x800e19b0` and `0x800e19d0`.

Nothing calls `FUN_8007d350`. There is no `jal`, no `j`, no little-endian word `0x8007d350`, and no `lui`/`addiu`/`ori` that builds that address. `jalr` at `0x8007cc00` calls the pointer at `+0x10`, which only this function stores. `jalr` at `0x8007cd4c` calls the pointer at `0x800e19ac` (`FUN_8007d3f8` stores `FUN_80022c1c` there from `0x80025480`). That call gets the timer-3 count and the addend, not the record.

The startup fill from `0x800c5458` through `0x800e44e0` (`0x8007fa4c`) writes 0 at `0x800e1974`. `FUN_8007cfa0` would `memset` the same 0x70 bytes, then pass `FUN_8007cc18` to `VSyncCallback`. Its only reference is the word at `0x800b5db8`, named from the list at `0x80010064`. No `lui 0x8001` in `SLUS_004.91` loads that list. That does not put a nonzero value in the target.

From `after-cross.sstate`, 40 VSyncs, one write watch on `0x800e1974`: the word stayed 0 and the watch logged no store. The PC still left `FUN_8007d40c` (`0x8007d464`, `0x8007d2d8`, and `0x8006fxxx`), so the frame wait was returning while the target stayed 0. `beq` at `0x8007cce0` skips `FUN_8007cbbc`.

The frame that does run is `FUN_80023c18`. Each iteration calls `FUN_8007d40c` once, at `0x80024f08`, with `a0` 3. That returns when `FUN_8007d234(3)` changes, which is one tick of `0x800e1980`. `FUN_8007cc18` adds 1 to that word when `0x800e197c` is 0. Every caller of `FUN_8007d40c` passes 3. None passes 2. This wait does not choose two VSyncs instead of three.

`FUN_8004232c` is the word at `0x800c1be4` (type base `0x800c1bc0` plus `0x24`). `FUN_800228d4` calls the slot at `+0x14` of the pointer at object `+0x68`, from `FUN_80057794` at `0x80023ea8`, once per frame iteration. It does not compare 2 with 3.

## Not implemented

`FUN_8007cbbc` stays unimplemented. A target of 0 never takes the callback, so the compare does not choose two VSyncs or three. `vsync_sample` was left alone.

## Next dependency

The extra VSyncs are inside one `FUN_80023c18` iteration, ahead of the single `FUN_8007d40c` call at `0x80024f08`. The target word is not that choice.
