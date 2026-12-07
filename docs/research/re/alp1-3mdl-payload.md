# Load of a `3MDL` payload at `+0x18`

Source: `build/disc/SLUS_004.91`. Layout of `TORSO.PAI`: [alp1-3mdl-section.md](alp1-3mdl-section.md). `FUN_800587ac` is not this load.

## Caller

`FUN_80060c30` (`0x80060c30`). `lui` / `addiu` at `0x80060ca4` form the table `0x80066e34`. A byte at least `0x20` is turned into `table[(byte - 0x20)]`. `lw` at `0x80060cfc` puts that pointer in `s0`.

Each reached slot points at bytes `3MDL`, version `1`. One target, `0x80068b14`, has counts `2` and `1`, scale `0x70`, and the word `4` at `+0x14`. Its first six halfwords at `+0x18` are `0, 144, 0, 0, 96, 0`. The image does not contain the `TORSO.PAI` bytes `23 00 40 00 c8 ff`.

`jal` `0x80064464` at `0x80060cfc` is `lw v0, 0x14(a0)` with `a0 = s0`. The delay slot does not change `a0`. `addiu` at `0x80060d08` sets `a1` to `s0 + 0x18`. `a2` is `0x1f800000`. `a3` is that word from `+0x14`. The words at `sp + 0x10` and `sp + 0x14` are `s2` and `s7`.

## Function

**`FUN_8006ebbc`** (`0x8006ebbc`, 384 bytes). One caller: `jal` at `0x80060d18`. No `jal` inside the body.

`a3` is reduced by 3. While `a3` stays non-negative, the body loads three words at `a1 + 0`, `+4`, and `+8`. Each word is split into its low and high half. The low half is increased by the word at `sp + 0x10`. The high half is increased by the word at `sp + 0x14`. Cop2 moves write the packed results to cop2 data registers `0`, `2`, and `4`. `a1` then advances by `0xc`, and `a3` drops by 3. A remainder of one or two words uses the same halfword add.

For the model at `0x80068b14`, the word at `+0x14` is `4`, so the loop takes one 12-byte step from `+0x18` and then the one-word remainder. Those 12 bytes are two file-shaped 6-byte groups, read as three XY pairs. The first pair is `0, 144`, not `35, 64`.

## Not implemented

No host function. The retail call does not pass the `TORSO.PAI` payload, so there is no check against `35, 64, -56`. The body writes cop2 registers and the scratchpad. This note does not draw a mesh.

## Next dependency

A call that passes the file payload at `TORSO.PAI` (`file 0xb60`) and reads `+0x18` as the signed halfwords `35, 64, -56`. `FUN_800266c8` adds the word at `+0x14` to its pointer and passes `pointer + 0x18` to `FUN_800207a0`, which steps by 8. That pointer is the runtime result of `FUN_8004c050`. It is not yet shown to be this file payload.
