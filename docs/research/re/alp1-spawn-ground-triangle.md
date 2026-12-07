# Downed Chopper start ground triangle

The retained PCSX-Redux interpreter capture booted USA `SLUS_004.91`
with OpenBIOS and a copy of the supplied save card in slot 1. The route was
Load Game > Choose Terrain > Alpine > Downed Chopper. Start dismissed the
briefing. The probe resumed the gameplay state with the pad idle for the
control and an Up pulse for the comparison. See
`build/coordination/alp1-b1-replay.P0euFE/` and
`build/coordination/alp1-a11-cell/{idle,up}.tsv`.

At VBlank 28, both runs reached the cell load at `0x80027098` with return
addresses `0x8002f048` and `0x800422cc`. The idle query was
`(0x3b614, 0x1f4c3)`. The index uses column `a3 >> 10` and row
`(a1 >> 10) + 1`, with 256 four-byte words per row. Adding the MAP payload
offset `0x14` gives file offset `0x1fbc8`. The captured live word matches
that file word. Bit 3 is clear, so `0x800270a8` branches to `0x8002717c`.
The idle fractions are `0x214` and `0xc3`. Since `0xc3 < 0x400 - 0x214`,
`0x800271c0` falls through.

The fall-through starts at `0x800271c8`. The slice from that address gives
the two vector operands below. The horizontal components follow the retail
query axes. The third components come from masked MAP fields.

| Vertex in query-cell units | File offset | File field `word & 0x1fe0` |
| --- | --- | --- |
| `(0, 0x400)` | `0x1fbc8` | `0x7e0` |
| `(0, 0)` | `0x1f7c8` | `0x7e0` |
| `(0x400, 0)` | `0x1f7cc` | `0x880` |

The code subtracts the first field from the second and third fields.
The file-derived vectors are therefore `(0, -0x400, 0)` and
`(0x400, -0x400, 0xa0)`. The neighbor fields were checked in the owner
file. The capture logs the selected cell word.

| Call site | SDK name | Arguments | Return |
| --- | --- | --- | --- |
| `0x80027258` | `OuterProduct12` | `sp+0x10`, `sp+0x1c`, `sp+0x28` | `0x80027260` |
| `0x80027264` | `VectorNormal` | `sp+0x28`, `sp+0x28` | `0x8002726c` |

The slice stops at `jr ra` at `0x8002729c`. Its three output halfwords are
stored through the caller's buffer at `s1`.

## Native display

The native window draws this one triangle in a solid color using the three
file fields. The development camera aligns the captured idle query with the
existing PAD marker. It divides horizontal offsets by 16 and subtracts
one eighth of the elevation relative to the idle query from screen Y.
The query elevation is interpolated across the triangle. The retail-to-PAD transform,
texture, and camera are still open. The earlier patch continues to supply
the host movement bounds. Missing or short MAP data and an unsupported
bit-3 branch use a flat synthetic triangle.

The macOS SDL window ran 180 frames with the owner MAP. The renderer
capture showed the sloped triangle at the spawn marker. The local image
is `build/native-session/alp1-ground.png`. The synthetic entry test also
checks the record offsets, field mask, fallback, and projected pixels.
