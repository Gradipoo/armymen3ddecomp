# FUN_80018aec clip table copy

`FUN_80018aec` (`0x80018aec`, 88 bytes) copies one 24-byte row from
`0x8009e948` into the child record at `a0`. `a1` is the row index.

USA SLUS-00491. This body is not a byte match.

Reached from `FUN_80018c28` through the idle selector at `0x800425ec`.
When the mode word at `0x8009f820` is 4, that caller passes 11 instead
of 1. See [alpine-idle-select.md](alpine-idle-select.md).

## Stores

`v1 = a1 * 24`. Table base is `lui 0x800a` / `addiu -0x16b8` =
`0x8009e948`.

| Destination | Source |
| --- | --- |
| record + `0xc` (half) | `a1` |
| record + 8 (word) | entry + 0 |
| record + `0xe` (half) | entry + 4 |
| record + `0x14` (half) | entry + 8 |
| record + `0x12` (half) | entry + `0xc` |
| record + `0x10` (half) | entry + `0x10` |

The last half is the delay slot of `jr ra`. No `jal`.

## Our code

`call_80018aec`. Disc-free `test_call_80018aec`. Same-RAM check is
`tools/batch_diff.py` tier 8.
