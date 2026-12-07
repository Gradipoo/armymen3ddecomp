# FUN_80011da0 object update

`FUN_80011da0` (1400 bytes, `jr` at `0x80012310`) walks one actor object.
`FUN_80011cd4` (204 bytes) dequeues a queued clip when `+0x21` is nonzero.

USA SLUS-00491. Not a byte match.

## Object

| Offset | Field |
| --- | --- |
| 0 | table pointer |
| `+8` | end jalr, skipped when 0 |
| `+0x10` | per-frame jalr, skipped when 0 |
| `+0x14` `+0x16` `+0x18` | xyz halves, cleared on entry |
| `+0x1c` | time half |
| `+0x1e` | slot byte |
| `+0x1f` | signed index |
| `+0x20` | flags: bit 0 reverse, bit 1 done, bit 2 |
| `+0x21` | queue count |

Animation is `[[a0]+0]+(slot<<2)+0x28`. Budget is the word at `0x8009f874`.
After a dequeue the original `s1` animation pointer is kept.

## Our code

`anim_object_80011da0` and `call_80011cd4`. The forward helper `call_80011da0`
is unchanged. Disc-free `test_call_80011da0`. Same-RAM is
`tools/batch_diff.py --tier 8`.
