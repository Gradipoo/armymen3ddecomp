# TORSO.PAI bytes after the `3MDL` header

Source: `build/disc/DATA/ALP1.MDL`. Raw dump: `build/alp1-torso-section-dump.txt`.

## Placement

| Item | File offset | Payload offset |
|------|-------------|----------------|
| Chunk size word | `0xb5c` | |
| Payload (`3MDL` magic) | `0xb60` | `0x0` |
| End of six-word header | `0xb78` | `0x18` |
| Section table (`section_offset` `0x16c`) | `0xccc` | `0x16c` |

Part: **TORSO.PAI**. Payload size `0x1e4`. Header counts: `count_a` 9, `count_b` 14, `scale` `0x1000`.

## First fields after the header (payload `+0x18`)

The header is 24 bytes (`3MDL` plus five little-endian `u32` words). The next `0x154` bytes are not the section; they sit before the section at `+0x16c`.

No `cd cd` marker appears in this gap. Those bytes start only in the section block.

The opening bytes repeat as **three signed 16-bit little-endian values every six bytes** (no length prefix on the first group):

| Payload offset | Bytes (hex) | Three `i16` |
|----------------|-------------|-------------|
| `+0x18` | `23 00 40 00 c8 ff` | 35, 64, -56 |
| `+0x1e` | `00 00 e3 ff 3f 00` | 0, -29, 63 |
| `+0x24` | `30 00 00 00 e6 ff` | 48, 0, -26 |
| `+0x2a` | `05 00 b6 ff 00 00` | 5, -74, 0 |
| `+0x30` | `b5 ff 06 00 05 00` | -75, 6, 5 |
| `+0x36` | `00 00 3c 00 4c 00` | 0, 60, 76 |

Further groups through the gap keep the same 6-byte shape until the last four bytes before the section.

The gap length is `0x154` (340). That is `56 × 6 + 4`. The trailing four bytes are `80 06 00 00` at payload `+0x168` (`u32` 0x680 in the low half, or `i16` pair 104, 0). The role of that tail is not fixed from file layout alone.

## Section start (for contrast only)

At payload `+0x16c` the section matches [alp1-mdl-pai.md](alp1-mdl-pai.md):

- `u16` `0x0000`
- `u16` `0x00aa`

The following bytes mix halfword-sized values with `cd cd` separators and triplets of signed halves. That block is not expanded here.

## Unknown

- What `count_a` 9 and `count_b` 14 size inside the gap or section.
- Whether the 6-byte groups are mesh data, indices, or another table (not named from bytes alone).
- How the gap relates to the section halfword table.
- Which retail function consumes the gap versus the section (`read_mdl_payload_header` stops at the header).

## Next dependency

Retail code that expands a `3MDL` body-part payload past the six-word header. That callee must cite which offsets it reads before `section_offset`.