# Downed Chopper initial ground query

The USA disc booted `SLUS_004.91` in the macOS PCSX-Redux interpreter
with bundled OpenBIOS and Fast Boot off. Slot 1 used a disposable copy
of the supplied save card. The recorded menu route was Load Game,
Choose Terrain, Alpine, Downed Chopper. Cross confirmed the menu choices
on the recorded route. Input stayed idle after the last Cross press.
The executable SHA-256 was
`21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`.
The emulator binary SHA-256 was
`91aa35ff6baade543e8bece08f3ce2303250ba3faff961b65d247ac633daf146`.
The exact button frames are in `build/coordination/alp1-spawn-trace/drive.lua`.

## Scenario position

The scenario loader starts at `0x8004c124`. Its suffix pointer at
`0x8004c13c` addresses the `.scn` string. In its record loop, the
loads at `0x8004c2d4` and `0x8004c2dc` read consecutive 32-bit words.
The `GreenSarge1` record in owner `DATA/ALP1.SCN` begins at `0x64`.
The trace establishes this prefix of the record.

| File offset | Size | Observed use |
| --- | --- | --- |
| `0x64` | 4 | Little-endian selector `0x8005`. The loader tests bit 15 and the remaining value 5. |
| `0x68` | 4 | Little-endian first coordinate input. |
| `0x6c` | 4 | Little-endian second coordinate input. |
| `0x70` | 4 | The loader reads bytes 0, 1 and 3 separately. Byte 3 gives the name length, 12. |
| `0x74` | 12 | The name `GreenSarge1` and its terminating zero. |

The next record observed in the same loop begins at file offset `0x80`.

| File field | Input | Instructions | Result |
| --- | --- | --- | --- |
| `0x68` | `0x1da2` | `0x8004c2fc` through `0x8004c300`, shift left 5 and add `0x200` | `0x3b640` |
| `0x6c` | `0x105b` | `0x8004c304` through `0x8004c308`, shift left 5 and subtract from `0x3fdff` | `0x1f29f` |

In the confirmation run, the loader returned the SCN image at
`0x801372e4` on VBlank 3746. The record loop read the `GreenSarge1`
record at `0x80137348` on VBlank 3747. The difference is `0x64`.
The live input words match the file fields above. The call at
`0x8004c400` forwards the transformed pair in `a1` and `a2` to
`0x80034210`, with return address `0x8004c408`.

At VBlank 3747, the placement writes at `0x80030dac` and
`0x80030db0` use `a0 = 0x80139f54`, `a1 = 0x3b640` and
`a2 = 0x1f29f`. The writes place those coordinates at actor offsets
`+0x18` and `+0x1c`. An earlier placement of the same actor at
VBlank 3745 wrote `0xa000` and `0x3b400`. The gameplay ground queries
below use the later pair.

## First recorded ground cell

The first recorded reads for the tracked callers occur at VBlank 3795.
The load at `0x80027098` uses payload offset `0x1f7b4` for both
`ra = 0x8002f048` and `ra = 0x800422cc`. The cell arithmetic predicts
the same load from the placed coordinates.

| Step | Result |
| --- | --- |
| `0x3b640 >> 10` | Column 237 |
| `0x1f29f >> 10` | Row quotient 124 |
| `(((124 + 1) << 8) + 237) << 2` | Payload offset `0x1f7b4` |
| Payload offset plus `0x14` | File offset `0x1f7c8` |

The word seen at `0x800270a8` is `0x0c0427e0`, which matches the
owner MAP word at that offset. The placement and query reproduced on
both boots. The confirming register logs are
`build/coordination/alp1-spawn-trace/confirm/{scene,spawn}.tsv`.

The low 10 bits of the query pair are `0x240` and `0x29f`.
The derived cell precedes the later gameplay sample at `0x1fbc8`
by one MAP row. Bit 3 is clear in both words. The first query has
`0x29f >= 0x400 - 0x240`, so the operand comparison predicts the
`0x80027208` side of the triangle test. See [the native ground triangle](../research/re/alp1-spawn-ground-triangle.md).

The native PAD index 1 decode is a separate host input. The observed
placement uses the scenario coordinates.
