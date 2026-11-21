# ALP1.GLB offsets into ALP1.MAP

Owner `build/disc/DATA/ALP1.GLB` is 31560 bytes. Owner `ALP1.MAP` is 262164
bytes (`0x40014`). This note cites only the measured dword table at the start
of GLB. It does not implement retail terrain decode or collision.

## Measured GLB dword table (ALP1)

| Index | File offset | Value | Span start in MAP |
| --- | --- | --- | --- |
| 0 | `0x0` | `0x00000e00` | `0xe00` |
| 1 | `0x4` | `0x0000100c` | `0x100c` |
| 2 | `0x8` | `0x00001220` | `0x1220` |
| 3 | `0xc` | `0x0000144c` | `0x144c` |
| 4 | `0x10` | `0x00001678` | `0x1678` |
| 5 | `0x14` | `0x0000186c` | `0x186c` |
| 6 | `0x18` | `0x00000000` | end marker |

Span byte length is the next table value minus the current value, except the
final span runs to the MAP end. For ALP1, span 5 length is `262164 - 0x186c`
(255912 bytes).

Sibling Alpine maps share the 262164 byte MAP size and the same table shape.
Byte `0xb` in MAP header differs per mission (`37` on ALP1).

## MAP header (not decoded here)

| MAP offset | Measured ALP1 |
| --- | --- |
| `0x0` | `0x000534a0` |
| `0x4` | `0x00847d76` |
| `0x8` | `0x25000000` |
| `0xc` | `0xf7c20262` |
| `0xb` | `0x25` (`37` decimal) |

Dword `0x0` is not the file byte length. No loader address is cited in this
change.

## Host API

`parse_alp1_glb_map_spans` walks the GLB table and returns span start offsets
and sizes against a MAP byte length. `load_alp1_glb_map_spans_from_disc_root`
reads owner `DATA/ALP1.GLB` and `DATA/ALP1.MAP`.

## Limits

- Table parsing only. Payload meaning stays open.
- One mission id (`ALP1`) and measured owner sizes.
- No retail draw equivalence.