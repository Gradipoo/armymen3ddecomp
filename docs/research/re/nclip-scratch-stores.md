# Scratch stores for the greensarge screen words

Traced fact from the USA PS-X EXE and [nclip-record-base.md](nclip-record-base.md). Re-check on a disc you own. The executable stays in `build/`.

Both greensarge calls of `FUN_8006f19c` are in `FUN_800216e0`. The store is in `FUN_8007f3c8`, which both calls reach immediately before `jal` `0x8006f19c`. `FUN_800216e0` does not store through `0x1f800000` before those calls.

## Call

| Call of `FUN_8007f3c8` | Then `jal` `0x8006f19c` | `a2` | `a3` (model `+8`) |
| --- | --- | --- | --- |
| `0x8002196c` | `0x8002198c` | `s0` = `0x1f800000` | `0x32` at `0x80069474` |
| `0x80021da4` | `0x80021dc4` | `s0` = `0x1f800000` | `0x24` at `0x8006d538` |

The delay of each `jal` `0x8007f3c8` adds `0x18` to the model pointer and leaves `a2` alone. `a1` on entry is that model plus `0x18`. The body saves `a0` through `a3`, calls `FUN_8007e198` and `FUN_8007e1a8`, then reloads the four arguments. There is no `jr` between that reload and `cfc2` at `0x8007f410`. The loop uses the reloaded `a2`.

`FUN_8007e198` loads `0x800e19ec` and returns it. `FUN_8007e1a8` loads `0x800e19f0` and returns it. Neither stores to the scratchpad.

The other callees reached before `jal` `0x8006f19c` do not form `0x1f800000`. `SetColorMatrix`, `SetLightMatrix`, `FUN_8007abf8`, `FUN_8007acb0`, `FUN_8007af74`, `FUN_8007b128`, and `FUN_8007afa0` write the stack records at `sp+32` and `sp+64`, or GTE control registers. `FUN_8007e130` calls `SetGeomOffset`. `FUN_8006444c` is `lw v0, 8(a0)`. The traced first `jal` `0x8006f19c` requires the word at actor `+440` to be 0, so `jal` `0x80013204` does not run on that path. `jal` `0x8007e124` stays on the untaken side.

## Stores

`cop2` at `0x8007f47c` is `RTPS` (`docs/gte_ops.md`). `swc2` at `0x8007f48c` stores cop2 data register 14 (`SXY2`) at `0(a2)`. That store runs on every pass, before any branch in the loop. The delay of `bne` at `0x8007f588` adds 8 to `a2`. The loop is a countdown of `a3`.

| Pass | Address | Instruction | Value |
| --- | --- | --- | --- |
| 0 | `0x1f800000` | `swc2` `0x8007f48c` | cop2 data register 14 |
| 2 | `0x1f800010` | `swc2` `0x8007f48c` | cop2 data register 14 |
| 3 | `0x1f800018` | `swc2` `0x8007f48c` | cop2 data register 14 |

Both counts are above 3, so passes 0, 2, and 3 run. Cop2 data register 14 is the `RTPS` result. It is not a constant.

`sw` at `0x8007f578` can store `t3` at the same `0(a2)`. `t3` is filled from later cop2 reads in that pass. It is not a constant. The branches that reach this `sw` compare `t0` from `mfc2` at `0x8007f488` (cop2 data register 19) and are not decided. `sw` at `0x8007f4a0` writes `t9` (`-1`) at `a2+4`. That is `0x1f800004`, `0x1f800014`, or `0x1f80001c`, not one of the three words.

## Words

None of `0x1f800000`, `0x1f800010`, and `0x1f800018` is a constant. The word left in each one is cop2 data register 14, or `t3` if that pass reaches `0x8007f578`. `MAC0` stays unknown. The word after `0x8006d698` is not read.

## Next dependency

Cop2 data register 14 on passes 0, 2, and 3, and whether `sw` at `0x8007f578` replaces it.
