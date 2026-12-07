# Screen registers before the greensarge calls

Traced fact from the USA PS-X EXE. SHA-256 `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`. Re-check on a disc you own. The executable stays in `build/`.

`FUN_8007f3c8` reads cop2 control registers 26, 24, and 25. The reads are `cfc2` at `0x8007f410`, `0x8007f500`, and `0x8007f538`. It does not write them. Those registers are `H`, `OFX`, and `OFY`.

`SetGeomOffset` at `0x8008c4dc` is the write of `OFX` and `OFY`. `sll` at `0x8008c4dc` shifts `a0` left by 16. `sll` at `0x8008c4e0` shifts `a1` left by 16. `ctc2` at `0x8008c4e4` writes `a0` to control register 24. `ctc2` at `0x8008c4e8` writes `a1` to control register 25.

`SetGeomScreen` at `0x8008c4fc` is `ctc2` of `a0` to control register 26. No instruction on this path reaches that `jal`, or any other `ctc2` of register 26. `H` is not written here.

Both calls go through `FUN_8007e130`. Its `jal` at `0x8007e138` targets `SetGeomOffset`. The delay is `nop`. `a0` and `a1` pass through.

## Before `jal` `0x8002196c`

`jal` at `0x8002188c` calls `FUN_8007e130`. `addiu` at `0x80021888` sets `a0` to `0x80`. `addiu` at `0x80021858` sets `s2` to `0xd2`. The delay at `0x80021890` copies `s2` into `a1`.

`lw` at `0x80021874` loads `0x8009f820` into `v1`. `bne` at `0x8002187c` skips `addiu s2, zero, 0x5a` when `v1` is not 4. This function does not store `0x8009f820`. The callees reached before either `jal` `0x8007f3c8` do not store it. The path that reaches `0x80021da4` has that word equal to 3, from `bne` at `0x80021c30`. Nothing between the two loads changes it, so `v1` is not 4 and `s2` stays `0xd2`.

| Register | Write | Value in the register |
| --- | --- | --- |
| `OFX` | `ctc2` at `0x8008c4e4` | `0x00800000` (`0x80` shifted left by 16) |
| `OFY` | `ctc2` at `0x8008c4e8` | `0x00d20000` (`0xd2` shifted left by 16) |

## Before `jal` `0x80021da4`

`addiu` at `0x80021c40` sets `s1` to `0x8009f310`. The traced count at actor `+0x1c8` is 1, so the loop uses that record. `lw` at `0x80021ce8` loads the word `0x000000c8`. `lw` at `0x80021cec` loads the word `0x000000db`. `jal` at `0x80021d00` passes those words as `a0` and `a1`.

The word at `0x8009f820` is 3 on this path. `bne` at `0x80021cf0` therefore skips `addiu s2, s2, -0x78`.

| Register | Write | Value in the register |
| --- | --- | --- |
| `OFX` | `ctc2` at `0x8008c4e4` | `0x00c80000` (`0xc8` shifted left by 16) |
| `OFY` | `ctc2` at `0x8008c4e8` | `0x00db0000` (`0xdb` shifted left by 16) |

## H

No instruction on this path writes `H`.

## Next dependency

The store that writes cop2 control register 26 before these calls.
