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
Original sector requests and the device completion callbacks remain
open. The mounted data track supplies the bytes for that next path.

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
