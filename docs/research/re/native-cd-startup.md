# Native CD startup

The cold-entry launcher reuses the cue parser behind `tools/disc.py`
to find the MODE2/2352 data track start and length. The native reader
checks the file extent and the ISO 9660 descriptor at LBA 16. Each
sector uses the 2048 bytes starting 24 bytes into its raw sector.
`AM3D_DISC` selects the cue. The synthetic launcher test exercises a
nonzero track start, a path with spaces, and descriptor rejection.

`CD_init` at `0x80083194` runs after the card startup. The native
body requires access to LBA 16, clears the SDK result and callback
fields, and calls the original `ResetCallback` with return address
`0x800831f4`. It calls `InterruptCallback` at `0x800856fc` with
channel 2 and callback `0x800836d4`, returning to `0x80083204`.
It records completion and returns 0 to the original `CdInit` path.
The mounted data track supplies the bytes for the original sector
requests described below.

The macOS cold-entry probe passed `CD_init` with the owner's cue.
It stopped in `CD_initvol` at `0x80083064`, reading SPU current
master volume at `0x1f801db8`, after 1,416,509 translated steps.

## Drive ready check

Native `CD_initvol` at `0x80083058` preserves the original fixed-volume
check, sets the CD input volume and enable bit in the SPU, and records
the stereo routing. Volume sweeps and audio mixing remain open.
[SPU volume mode](https://psx-spx.consoledev.net/psx-spx.pdf#page=95).

`CdControlB` at `0x80081cd8` now answers `Getstat` and `GetTN` for
the initialized data source. `GetTN` uses the last track number from
the original cue. Original `CdDiskReady` consumes the result. The
probe now names unsupported commands at `CD_cw`. After 1,417,696
translated steps, the next call is command `0x02` `Setloc` from
`0x80081db4`.
[CD status commands](https://psx-spx.consoledev.net/psx-spx.pdf#page=147).

## Original sector requests

The original game call at `0x8005c21c` invokes `CdRead` at
`0x80083f0c` with the sector count, guest buffer, and read mode.
Its return address is `0x8005c224`. `CdReadSync` at `0x800840a8`
then reports completion to the original caller at `0x8005c238`.
`CdControlB(Setloc)` decodes the three-digit-group BCD position
and subtracts the 150-sector lead-in. The native read fills guest RAM
from the file-backed data track and dispatches the original startup
callback at `0x80081888`. That callback delivers event class
`0xf0000003`, spec `0x40`, with return address `0x800818a0`.
The fixture checks real bytes, completions, a rejected BCD frame, and
an out-of-range read that leaves the guest buffer intact.

The cold-entry probe received 13 sectors from original code. The first
request starts at LBA 16 and guest address `0x800e54e0`. The probe then
reached command `0x14` `GetTD` from `0x80081db4` after 3,452,211
steps. Four original `VSync` calls timed out before the first read.
Timed disc transfers, other read modes, and other read callbacks remain
open.

## Track start times

`CdGetToc2` at `0x80081540` calls `CdControlB(GetTD)` for track zero
and each numbered track. Track zero is the lead-out. The file-backed
TOC comes from the same cue offsets as `tools/seed_symbols.py`.
The owner's cue yields 21 tracks. The lead-out and the first three
absolute positions are 306089, 150, 33547, and 40641, matching the
prior [CD observations](post-am3dpal-cd.md). `GetTD` reports BCD
minutes and seconds, truncating the frame.
[CD track commands](https://psx-spx.consoledev.net/psx-spx.pdf#page=150).

The next macOS stop is an invalid load at `0x80075520` after
3,452,190 steps. The catalog contains a start at `0x80081640` inside
`CdGetToc2`. Its generated entry ends before the original epilogue.
The translated caller reaches the load with `s2` equal to 1 instead
of the address it loaded before the SDK call.
