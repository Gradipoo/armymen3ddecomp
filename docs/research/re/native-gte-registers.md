# Native GTE data register widths

Runtime subsystem: GTE data register moves in
[runtime.cpp](../../../components/recomp/runtime.cpp). Reference:
[psx-spx GTE registers](https://psx-spx.consoledev.net/geometrytransformationenginegte/).

## Hardware rule

`mtc2` and `lwc2` keep only the stored width of each data register.

| Register | Width | Read |
| --- | --- | --- |
| VZ0, VZ1, VZ2, IR0 to IR3 (1, 3, 5, 8 to 11) | signed 16 | sign extended |
| OTZ, SZ0 to SZ3 (7, 16 to 19) | unsigned 16 | zero extended |
| SXYP (15) | write pushes SXY0 to SXY2 | reads SXY2 |
| IRGB (28) | write sets IR1 to IR3 to each 5-bit field times 0x80 | reads ORGB |
| ORGB (29) | read only | IR1 to IR3 divided by 0x80, saturated to 0 to 0x1f |
| LZCR (31) | read only | unchanged |

NCLIP clears FLAG like the other commands. MAC0 keeps the low 32
bits. FLAG bits 16 and 15 mark a positive or negative overflow.

## Retail evidence

The runtime used to store the whole word in SZ1 to SZ3. The
hand-written packet builder at `0x8006f19c` loads those registers and
sorts each polygon by the largest SZ (`0x8006fac4` to `0x8006fb4c`,
`srl t4, 2; andi t4, 0xfffc`). The ordering table base in MUL1 pose A
is `a2 = 0x800ca918`. With `SZ2 = 0x0303205c` the index was `0xc7b4`.
The link stores at `0x8006fdf0` and `0x8006f774` then wrote packet
pointers into the terrain tile records at `0x800d6fd8`.

Stores at `0x8004eec0` to `0x8004ef08` write each 16-byte tile record
at map load. Tile
`0x0f` held CLUT `0x7e60`, tpage `0x8e` and UVs `(0x78..0x8f,
0x18..0x2f)`. After the stray link, word 1 read `0x000ec774`. The
terrain writer at `0x80072d34` selects a record by the cell word
`s4 >> 24` and copies its UV, CLUT and tpage words into GT4 packets
through the orientation table at `0x80072d70`.

Corrupt records produced the reported symptoms:

- tpage `0x0e` (the 8-bit tileset read as 4-bit) and tpage `0x11` (a
  framebuffer page) gave the 1-pixel ground and snow zebra;
- CLUT `0x7e11` and `0x7e0e` selected transparent entries, so the
  clear color `0x746870` showed through as missing terrain;
- polygons sorted into stray slots were dropped from the chain.

## Retail DMA lists

The captured-image Alpine replay in `tools/recomp_pilot.py` now
submits the four retail lists from
`build/research/behavior/alpine-dma-compare/retail-six.txt.1` to `.4`
word for word: 6, 8,958, 6 and 9,003 words, 0 differences. Before
this change list 4 had 5,483 words and first differed at payload word
378 ([recomp-program.md](recomp-program.md),
[boundary-compare.md](boundary-compare.md)). The replay fingerprint
in `tests/test_recomp_pilot.py` now ends at the step limit at
`0x8008c8f4` with 17,973 GP0 words.

## Checks

- `tests/recomp_gte_probe.hpp` (run by `tools/recomp_pilot.py
  --synthetic`) checks each width, the lwc2 path into SZ2, the SXYP
  push, IRGB to IR and ORGB, and the FLAG reset by NCLIP.
- MUL1 pose A (`build/mul1-flag2ai.tape`, 1400 frames): 0 tile records
  with a wrong tpage or CLUT. 272 of 275 GT4 packets are rectangular
  tiles or carry page 142, 143, 158 or 159. The other 3 are page-9
  model quads. Before the change 210 of 471 were not. Distant trees,
  barrels and mounds draw out to the fog line at frame 2400.
- The same tape now reaches a different pose. The stray links had
  changed guest RAM. MUL1 tapes recorded before this change do not
  replay to the same place.

## Alpine timing

The 209-frame Alpine tape now submits 1,368,376 GP0 words (was
1,292,129). Measured against `build/phase6/retail-tape-a.tsv`, aligned
on the Up edge:

| Run | First step after Up | Distinct held positions equal to retail |
| --- | --- | --- |
| Before, 96 cycles per word | same frame as retail | 5 of 20 |
| After, 96 cycles per word | 2 frames later | 10 of 20 |
| After, 72 or 80 cycles per word | same frame | 5 of 20 |
| After, 88 cycles per word | 1 frame later | 5 of 20 |

The charge stays 96. It was tuned against the old, under-filled
stream. Retuning it is a separate calibration task for the parked
Alpine lane. `build/phase6/gpu-drain-209.tsv` and `gpu-drain-706.tsv`
are pre-change baselines.
