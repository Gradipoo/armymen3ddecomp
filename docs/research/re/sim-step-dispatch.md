# Sim step dispatch

Retail steps land on VSyncs 1, 4, 7, 10 and, on the later hold, 10, 13, 16, 19, 21, 23. The gap is 3, then 2. The scale at `0x80023d54` is the timer-2 difference across that gap. Three `FUN_8007cc18` addends sum to `0x32`. Two sum to `0x22`, then `0x21`, then `0x21`.

## The compare

`FUN_8007cbbc` (`0x8007cbbc`, 92 bytes) is the only compare that turns one addend into a callback.

`a0` is the timer id. The record is `0x800e1940 + id * 0x14`. `a1` is the addend. `addu` at `0x8007cbe4` adds it to the word at record `+8`. `sltu` at `0x8007cbe8` is unsigned. `bne` at `0x8007cbec` skips the call when the sum is below the word at record `+0xc`. Otherwise `jalr` at `0x8007cc00` calls the pointer at record `+0x10`. `a0` is the word at record `+4`. The delay stores `sum - target` back at record `+8`.

`FUN_8007cc18` calls it for id 2 at `0x8007cce8` when `0x800e1968` is 0, the pointer at `0x800e1978` is not 0, and the target at `0x800e1974` is not 0. The addend is the same `s0` stored into `0x800e196c`. A target of `0x32` needs the three-addend sum. A target that the first pair already meets (`0x22`, then the phase leaves `0x21`) fires every two VSyncs.

## Why that is not the live switch

The only store of record `+0xc` and record `+0x10` is `FUN_8007d350`. `sw` at `0x8007d3bc` writes `a1` as the target. `sw` at `0x8007d3c4` writes `a2` as the callback. No `jal` and no pointer in `SLUS_004.91` targets `0x8007d350`. `0x800e1974` is past the loaded image (`t_addr` `0x80010000`, size `0xb5800`), so the zero fill leaves the target 0. `beq` at `0x8007cce0` then skips `FUN_8007cbbc`.

The frame that does run is `FUN_80023c18`. Each iteration calls `FUN_8007d40c` once, at `0x80024f08`, with `a0` 3. That returns when `FUN_8007d234(3)` changes, which is one tick of `0x800e1980`. `FUN_8007cc18` adds 1 to that word when `0x800e197c` is 0. Every caller of `FUN_8007d40c` passes 3. None passes 2. This wait does not choose two VSyncs instead of three.

`FUN_8004232c` is the word at `0x800c1be4` (type base `0x800c1bc0` plus `0x24`). `FUN_800228d4` calls the slot at `+0x14` of the pointer at object `+0x68`, from `FUN_80057794` at `0x80023ea8`, once per frame iteration. It does not compare 2 with 3.

## Not implemented

`FUN_8007cbbc` is a leaf, but the 2-vs-3 choice is the target word, and that word is not set by a called function. Implementing the compare would not choose the gap. `vsync_sample` was left alone.

## Next dependency

On the hold that changes at VSync 19 to 21, read `0x800e1974`, `0x800e1978`, and `0x800e197c` at the step and at the VSync in between. A nonzero target means the missing store into `0x800e1974` is the decider. A target that stays 0 means the extra VSyncs are inside the `FUN_80023c18` iteration, ahead of the single `FUN_8007d40c` call.
