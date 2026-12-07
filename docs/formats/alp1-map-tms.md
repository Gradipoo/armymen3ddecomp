# ALP1.MAP and ALP1.TMS

The scenario reader at `0x8004c124` appends `.scn` (`0x800c2508`) onto
the path at `0x8009f82c` and opens that path. It does not open the map
or the texture set.

Those two files are opened earlier, in `0x800251f8`. At `0x80025a44`
the path is built with `%s%d.xxx` (`0x800bfecc`). `0x80063700` walks
back to `.`, `\`, or `:`. `0x80063780` writes the next suffix there.
`0x80063668` returns the file size and closes the file. The suffix
order is `.tms`, `.mdl`, `.glb`, `.obj`, `.ai`, `.map`, `.scn`, `.txt`.
A later branch uses `.mis` only when the word at `0x8009f820` is 2.
Otherwise it appends `.mi` and takes its length. The stem is not a
literal in the executable. The disc names `ALP1.*` match stem `ALP`
and index 1. The exe suffixes are lowercase. This disc's directory
entries are uppercase.

## MAP

`DATA/ALP1.MAP` is 262164 bytes. The first words and the GLB span table
are already recorded in
[alp1-glb-map-index.md](../research/re/alp1-glb-map-index.md). This
loader records the file size. It does not decode terrain.

## TMS

`DATA/ALP1.TMS` is 296992 bytes. The first little-endian word is 64.
Each of the next 64 slots is 16 bytes and holds one TIM name. The first
slot is `ROCKS.TIM`. All 64 slots are non-empty.

After the names, each texture is a little-endian byte length and then
that many bytes. There are 64 such records and they consume the file.
Every record is a TIM (`0x10`). 61 use flag `0x8` (4-bit, color table).
Two use flag `0x9` (8-bit, color table). One uses flag `0x2` (16-bit,
no color table). The block lengths inside each TIM match the record
length. `decode_psx_tim` expands those three depths. A palette index of
0 is left unpainted.

## MAP cells

The bytes at file offset `0x14` are a 256 by 256 grid of words.
`0x80026d04` walks all 65536 words. Bits 5 through 12 are the field it
scales. `0x8001ddf0` reads bits 13 through 18 as `(word >> 13) & 0x3f`
and subtracts 1. A stored 0 means no texture. Values 1 through 64 select
TMS images 0 through 63. On this file that field has 64 distinct values.

`0x80027010` turns a world position into a cell with `>> 10`, so one
cell is 1024 units on X and Z. It rejects a coordinate above `0x3ffff`,
which is the far edge of a 256 by 1024 map. The PAD numbers 50 and 1252
fall in cell column 0, where every height sample is 17. The heights
that change are nearer the middle of the grid.

`0x80026d04` multiplies bits 5-12 by a factor and writes them back.
The native copy of that arithmetic is `map_scale_height_bits`. The
window does not apply it, because the caller that passes the factor
was not found. The picture uses the file bits.

The window projects cells 112,112 through 144,144. Each cell is two
triangles. Y is the masked field `word & 0x1fe0`, the value
`0x8002708c` subtracts, so the surface is not flat.
The color is the center texel of the TMS image selected by bits 13-18.
UV orientation, polygon winding, and the gameplay camera are not
established. GLB's six dwords still are not a second mesh. They point
into this same file, and span 0 is the flat corner already measured.
