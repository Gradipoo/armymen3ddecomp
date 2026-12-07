# FUN_800216e0 mode-4 OFY

`FUN_800216e0` (`0x800216e0`, 3688 bytes) is the soldier submit. Two
sites choose `SetGeomOffset` `a1` from the mode word at `0x8009f820`.
Mode 4 is two-player split screen. This note covers that path, not the
whole submit.

USA SLUS-00491. Not a byte match. Campaign Alpine uses mode 3, so both
sites keep the full-frame Y.

## First offset (`0x80021874`)

`addiu s2, zero, 0xd2` then `lw` mode. `bne` skips
`addiu s2, zero, 0x5a` when mode is not 4. `jal` `FUN_8007e130`
(`SetGeomOffset`) with `a0` `0x80` and `a1` `s2`.

| Mode | OFY |
| --- | --- |
| 3 | `0xd2` (210) |
| 4 | `0x5a` (90) |

## Second offset (`0x80021cf0`)

`lw` the side-record Y into `s2`. `bne` skips `addiu s2, s2, -0x78`
when mode is not 4. `0x78` is 120.

| Mode | OFY |
| --- | --- |
| 3 | record Y (`0xdb` on the greensarge path) |
| 4 | record Y minus 120 |

See [nclip-screen-regs.md](nclip-screen-regs.md).

## Our code

`geom_ofy_primary_80021874` and `geom_ofy_secondary_80021cf0`. Disc-free
`test_call_800216e0`. Scene skip and OFY live in `call_800216e0`.
Packet builder `FUN_8006f19c` stays generated.
