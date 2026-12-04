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
