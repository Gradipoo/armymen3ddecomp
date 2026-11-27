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
slot is `ROCKS.TIM`. All 64 slots are non-empty. The bytes after the
name table are the texture payload. This note does not decode a TIM.
