# NCLIP record base for the greensarge calls

Traced fact from the USA PS-X EXE, [alpine-soldier-draw.md](alpine-soldier-draw.md), and [call-80070a14.md](call-80070a14.md). Re-check on a disc you own. The executable stays in `build/`.

`a1` at the `NCLIP` loads is the scratchpad base `0x1f800000`. It is not the model pointer and it is not the command stream. The words at `a1+0`, `a1+0x10`, and `a1+0x18` are runtime scratchpad. They are not in the executable. `MAC0` is not computed. `blez` at `0x8006f7f0` stays undecided.

## Where `a1` is set

`sw` at `0x8006f1d8` saves the arriving `a1` at `0x14(sp)`. `lw` at `0x8006f240` reloads that word into `a1`. No instruction from `0x8006f244` through the `lwc2` at `0x80070a28` writes `a1`. The handlers read that reloaded pointer.

Both greensarge calls of `FUN_8006f19c` copy `s0` into `a1` and do not write `a1` again before the `jal`:

| Call | `move a1, s0` | Live `a0` | Count at `a0+8` |
| --- | --- | --- | --- |
| `jal` `0x8002198c` | `0x80021974` | `0x8006946c` | `0x32` at `0x80069474` |
| `jal` `0x80021dc4` | `0x80021dac` | `0x8006d530` | `0x24` at `0x8006d538` |

The delay of each `jal` writes `a2`, not `a1`. `a2` is `s7-0x60`. That is a different pointer.

`s0` comes from the same compare on both calls. `jal` `0x8006444c` is `lw v0, 8(a0)`. `sltiu` at `0x80021938` and `sltiu` at `0x80021d70` test that word against `0x71`. Both counts are below `0x71`, so both `bnez` instructions are taken (`0x80021950` and `0x80021d88`). The delay of each `bnez` is `lui s0, 0x1f80` (`0x80021940` and `0x80021d78`), so `s0` is `0x1f800000`. The untaken side would `jal` `0x8007e124` and replace `s0` with the word at `gp+0x3c`. That side does not run.

`jal` `0x8007f3c8` sits between the `lui` and the `move`. Its body and the two callees `0x8007e198` and `0x8007e1a8` do not write `s0`. The `move` still copies `0x1f800000`.

## Words

`0x1f800000` is scratchpad (`docs/research/re/hardware.md`). The executable image starts at `0x80010000`. The three screen words are not file words. `tools/render_nclip.py` is not run. `MAC0` stays unknown. `blez` at `0x8006f7f0` has no taken side. The word after `0x8006d698` is not read.

## Next dependency

The three scratchpad words at `0x1f800000`, `0x1f800010`, and `0x1f800018` on this submit. Those are `SXY2`, `SXY1`, and `SXY0` for this `NCLIP`.
