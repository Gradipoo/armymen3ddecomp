# Matrix words before the greensarge `ctc2`

Traced fact from the USA PS-X EXE. SHA-256 `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`. Re-check on a disc you own. The executable stays in `build/`.

`FUN_8007f3c8` reads eight words at `a0` and `ctc2` copies them into the rotation matrix and the translation. Both calls from `FUN_800216e0` set `a0` with `addiu a0, sp, 0x20` (`0x8002195c` and `0x80021d94`). The caller never stores `0x20(sp)` through `0x3c(sp)`. Its halfword stores are `0x40(sp)` through `0x50(sp)`.

`SetColorMatrix` and `SetLightMatrix` load five words and `ctc2` them. On both paths `a0` is `sp+0x40`. They do not store the eight words. `FUN_8007afa0` reads `sp+0x20` as `a1` and stores through `a2`, which is `sp+0x40`. `ApplyMatrixLV` stores through its `a2` (`sp+0x54`). `FUN_8007af74` stores `a1`, `a2`, and `a3` on its own frame.

The stores below are the ones still in those eight words when each `jal` `0x8007f3c8` runs. Branches after the stores can skip the `jal`. No branch reaches the `jal` without the stores.

## Translation, both calls

`FUN_8007abf8` runs first with `a0` = `sp+0x20` (`jal` `0x80021838` and `jal` `0x80021c98`). It writes the three translation words with zero:

| Address | Store | Word |
| --- | --- | --- |
| `0x8007ac28` | `sw zero, 0x14(a0)` | `sp+0x34` |
| `0x8007ac20` | `sw zero, 0x18(a0)` | `sp+0x38` |
| `0x8007ac1c` | `sw zero, 0x1c(a0)` | `sp+0x3c` |

`MulMatrix` and `ScaleMatrix` do not store `a0+0x14` through `a0+0x1c`. `FUN_8007b128` then adds its arguments (`jal` `0x80021868` and `jal` `0x80021cd4`). Both calls set `a1` to 0, `a2` to 0, and `a3` to `0x200` in the delay slot.

| Word | Store | Value |
| --- | --- | --- |
| `sp+0x34` | `sw v0, 0x14(a0)` at `0x8007b134` | 0 |
| `sp+0x38` | `sw v0, 0x18(a0)` at `0x8007b14c` | 0 |
| `sp+0x3c` | `sw v1, 0x1c(a0)` at `0x8007b140` | `0x200` |

Those three values are constants.

## Rotation before `jal` `0x8002196c`

`FUN_8007af74` does not run on this path. `FUN_8007abf8` also writes the five rotation words, with halfwords `0x1000`, 0, `0xa00`, 0, and `0x1000`. `MulMatrix` (`0x8008bfcc`) replaces all five. `FUN_8007acb0` calls it with `a0` still `sp+0x20` (`jal` `0x8007acfc`).

| Word | Store | Value |
| --- | --- | --- |
| `sp+0x20` | `sw t6, 0x0(a0)` at `0x8008c08c` | `t6` from `or` at `0x8008c088` |
| `sp+0x24` | `sw t0, 0x4(a0)` at `0x8008c0b4` | `t0` from `or` at `0x8008c0b0` |
| `sp+0x28` | `sw t1, 0x8(a0)` at `0x8008c0c4` | `t1` from `or` at `0x8008c0c0` |
| `sp+0x2c` | `sw t8, 0xc(a0)` at `0x8008c09c` | `t8` from `or` at `0x8008c098` |
| `sp+0x30` | `swc2` at `0x8008c0c8` | cop2 data register 11 |

None of these five is a constant.

## Rotation before `jal` `0x80021da4`

The same `FUN_8007abf8` and `MulMatrix` stores run (`jal` `0x80021c98`, `jal` `0x80021cac`). `FUN_8007af74` then calls `ScaleMatrix` (`jal` `0x8007af88`) with `a0` still `sp+0x20`. `ScaleMatrix` replaces the five rotation words. `a1`, `a2`, and `a3` at that call are `0xaaa`.

| Word | Store | Value |
| --- | --- | --- |
| `sp+0x20` | `sw t1, 0x0(a0)` at `0x8008c314` | `t1` |
| `sp+0x24` | `sw t1, 0x4(a0)` at `0x8008c354` | `t1` |
| `sp+0x28` | `sw t1, 0x8(a0)` at `0x8008c394` | `t1` |
| `sp+0x2c` | `sw t1, 0xc(a0)` at `0x8008c3d4` | `t1` |
| `sp+0x30` | `sw t1, 0x10(a0)` at `0x8008c3f8` | `t1` |

Each `t1` is the register at that store. None of the five is a constant. The translation constants above still hold. `FUN_8007b128` does not store the rotation words.

## Next dependency

The five rotation words at each `jal`. The translation words are 0, 0, and `0x200`.
