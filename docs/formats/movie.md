# Movie files

The executable names three streams:

- `\movies\3do.str` at `0x800bfe94`
- `\movies\intro.str` at `0x800bfea4`
- `\movies\win.str` at `0x800bff38`

`0x800251f8` forms the first address at `0x80025640` and calls
`0x8006411c` at `0x8002564c` with the skip mask 0 and the value 30.
It forms the intro path at `0x80025658` and calls `0x8006411c` at
`0x80025664` with mask `0x4008` and the value 15. A later call at
`0x80026564` passes `\movies\win.str` with the same mask and value.
`0x8006411c` calls `0x8007b3e4` at `0x8006417c` with the path pointer.
That function calls `StCdInterrupt` (`0x800849ac`) at `0x8007b69c`.
The same stream cluster also calls `StSetRing` (`0x800814ec`),
`StSetStream` (`0x8008474c`), `StUnSetRing` (`0x8008457c`),
`StGetNext` (`0x800848cc`), and `StFreeRing` (`0x800847dc`).

The intro loop at `0x8006431c` loads the new-press halfword and leaves
when it matches mask `0x4008` (Cross in bit 14, or Start in bit 3).
The 3DO call passes mask 0, so that test cannot leave the logo.
This session did not press the buttons on a retail run.

## Sector header

`config/disc_files.tsv` lists `MOVIES/3DO.STR` at LBA 409, 1622016
bytes, and `MOVIES/INTRO.STR` at LBA 1201, 26673152 bytes. User data is
the 2048 bytes after the 24-byte MODE2 prefix. The counts below are
from those user sectors. No frame bytes are copied here.

A video sector is type `0x0160` in the first little-endian halfword.
The following fields are also little-endian:

| Offset | Width | 3DO first video sector | INTRO first video sector |
| --- | --- | --- | --- |
| 2 | 16 | `0x8001` | `0x8001` |
| 4 | 16 | sector index in the frame, 0 | 0 |
| 6 | 16 | sectors in this frame, 5 | 9 |
| 8 | 32 | frame number 1 | frame number 1 |
| 12 | 32 | frame size `0x16b8` | frame size `0x3fd0` |
| 16 | 16 | width 320 | width 320 |
| 18 | 16 | height 240 | height 240 |

`MOVIES/3DO.STR` has 792 user sectors. 687 are type `0x0160`. The frame
numbers run through 157, all 320 by 240. The other 105 sectors are
interleaved non-video types.

`MOVIES/INTRO.STR` has 13024 user sectors. 11393 are type `0x0160`.
The frame numbers run through 1302, all 320 by 240. The other 1631
sectors are interleaved non-video types.

The logo call passes 30 and the intro call passes 15 into the stream
block at `0x8006423c`. This note does not treat those values as a
measured frame rate. A retail stopwatch time was not taken. Cue track 2,
the Play at LBA 33451, is 92.59 seconds from its INDEX 01 to the next
track. That audio track is much longer than 157 logo frames.
