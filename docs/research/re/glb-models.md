# Level models, textures and objects

What a mod needs to add a model to a level. Learned while building the
Big Shoe ([big-shoe.md](../../mods/big-shoe.md)). The writer is
`tools/big_shoe_mod.py`. Every rule below was checked on Cabin Fever's
files (`DATA/MUL2.*`) in the translated session, not read from a
complete parser.

## GLB

`<MAP>.GLB` starts with 896 words, one per model id. A word is the file
offset of that model, or 0 for none. The models follow, each a `3MDL`
block. At load the game rewrites the table in RAM to point at a
descriptor per model. Descriptor `+8`, `+0xc` and `+0x10` point into the
model's bounds block at `+0x6c`, `+0x2c` and `+0x0c`.

An item (object class 25) draws GLB model `768 + subtype / 10`.

## 3MDL

| Offset | Field |
| --- | --- |
| 0 | `3MDL` |
| 4 | 1 |
| 8 | vertex count |
| 12 | face count |
| 16 | 0x1000 |
| 20 | offset of the bounds block |
| 24 | vertices, 8 bytes each: x, y, z, w as int16. The last has w = -32768. z is up, 0 is the ground. |

The command stream follows the vertices, one word a command, and ends
with 0x68 at the bounds block. `op = word & 0xfc`, `a = word >> 8`, and
`word & 3` is the emit code.

| op | Meaning |
| --- | --- |
| 0x00, 0x04, 0x08, 0x0c | corner colour 0 to 3, `(b << 24) \| (g << 16) \| (r << 8)` |
| 0x10, 0x14, 0x18 | corner normal 0 to 2, signed bytes `(nx << 24) \| (ny << 16) \| (nz << 8)` |
| 0x20, 0x24, 0x28, 0x2c | corner UV, `(v << 16) \| (u << 8)`, inside the material's texture |
| 0x30 to 0x3c | vertex slot 0 to 3 = a |
| 0x40 | slot 0 = a >> 12, slot 1 = a & 0xfff |
| 0x44 | slot 1 = a >> 12, slot 2 = a & 0xfff |
| 0x48 | slots 2 and 3 |
| 0x4c | slot 2 = a & 0xfff, slot 0 = a >> 12 |
| 0x58 | material = a >> 16 |
| 0x5c | primitive kind = word >> 28. Every disc model uses 12: lit, textured, coloured triangles. |
| 0x68 | end |

Emit codes: 3 draws both sides, 1 draws when the corners' cross product
points along the face's outward normal, 2 when it points the other way.
Stored normals point inward. The stream keeps its state between faces:
the disc's 44 Cabin Fever models set the colours once each and a normal
or UV only where it changes. The grammar held for all 44: each stream
ends at its bounds offset and emits as many triangles as the face count.

The bounds block is 0x78 bytes: half words 0 and 0xaa, 8 header bytes,
then 4 ground corners and 8 box corners of `(x, y, z, 0xcdcd)`, then a
centre and an int16 radius. The writer keeps the 4 ground corners at 64
by 64 around the origin, in case they are a footprint units keep out
of. That is not tested: the one run with full corners also hit the slow
load below.

## Materials

The material number is the texture's index in `<MAP>.TMS`. The live
table is at `0x800af2d8`, 32 bytes an entry: word 0 the image's VRAM
place, word 1 its palette's place, the low 2 bits of `+24` its depth
(0 is 4 bits a pixel). Cabin Fever fills entries 0 to 70. A 72nd TIM
appended to the TMS became material 71.

`<MAP>.TMS` is a count, the names (16 bytes each), then each texture as
a size word and a TIM. In a Cabin Fever match VRAM at (864,64), 16 by
64 half words, and the palette row at (512,480) were free.

Palette colour 0x0000 is see-through, as the GPU draws it.

## OBJ

`<MAP>.OBJ` is `MODL`, a count, and 20-byte records
`(class, subtype, x, y, z)`. Then `OATT`, a count, and name entries
`(index, 0, length, name)` with the name padded to the length. A script
names an object through `OATT`. A new entry for an existing record, or
a new record with its entry, is found by `PLACEOBJECT`.

Cabin Fever's records 33 to 52 are one item of each subtype 0 to 190.
`FUN_80042b04`, the pickup, has no case for subtypes 0, 20 and 150, so
those items do nothing when touched.

## Larger files

A level file that outgrows its disc sectors moves past the disc
([mod-files.md](mod-files.md)). Cabin Fever reads its TMS one sector
past the end. Until the host served zeros there, that read failed and
the load waited 11 seconds, so a recorded tape fell out of step and the
match seemed to stop in unit placement. It looked like a heap limit
at first. It was not. `FUN_800251f8` sums the level files' sizes from
`0x80025b3c` before it loads them, but no limit on that sum is known.
With the fix the Big Shoe files (GLB 6,084 bytes and TMS 2,132 bytes
larger, both moved) load in 186 VBlanks against the disc's 185.
