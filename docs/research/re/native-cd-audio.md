# Native CD audio output

The native game had no sound output. The owner noticed during play
tests. CD commands Play (3) and Pause (9) only set the drive status.

## What the game sends

A temporary trace of `control_cd` over the owner's recording
`build/ground-shift.pads` (frontend, 4,500 VBlanks) showed Setmode
`0x05` (CD-DA on, report on), then Setloc and Play. The Setloc
positions were 33,301 and 40,351, which are absolute 33,451 and 40,501.
Those are 96 and 140 sectors before the INDEX 01 of tracks 2 and 3.
`NOTES.md` explains the 96. The byte at the Play parameter pointer was
`07` and `09`. libcd sends Play without a parameter, so play starts at
the Setloc position. At Play the SPU held master volume `0x3fff` on
both sides, CD input volume `0x3fff` on both sides and SPUCNT `0xc001`.

Menus also stream data with Setmode `0xe0` and `0xa0` (XA-ADPCM on in
`0xe0`). XA audio is not rendered.

## Host path

- `mount_cd_audio` reads the cue. Each FILE starts where the one before
  it ends, so a Setloc position falls in one file. Data tracks read as
  silence. `AM3D_RECOMP_CUE` names the cue. `tools/session.py` and the
  launcher set it.
- Play starts streaming at the Setloc position. Setloc, Pause and data
  reads stop it. The game cannot see the stream position.
- At each VBlank, after the guest takes its credit, the runtime mixes
  that VBlank's share of 44,100 Hz stereo (735 or 736 frames, NTSC
  60000/1001). CD samples are scaled by the CD input volume when SPUCNT
  bit 0 and bit 15 are set, then by the master volume when bit 14 is
  set. Fixed mode volume is bits 14 to 0 times two. A sweep volume
  plays silent and is marked `// gap:`. See
  [SPU volume and CD input](https://psx-spx.consoledev.net/soundprocessingunitspu/).
- The host queues each VBlank on an SDL audio device. Play starts at
  about 50 ms queued. Above about 150 ms queued a VBlank is dropped.
  Hidden runs open no device and mix nothing.

Nothing returns to the game, so tapes and lockstep stay as they were.

## Checks

`test_cd_audio` mounts a synthetic cue with a data file and an audio
file. A window run of the owner's recording with SDL's disk audio driver
wrote 39 seconds. It was silent for 2 seconds, then music at RMS 1,300
to 2,200 for 7 seconds, silent during loading, then music to the end.

## Open

- SPU voices are mixed. See [native-spu-voices.md](native-spu-voices.md).
- XA-ADPCM streams are not decoded.
- Report mode position interrupts and the drive's own volume are not
  modelled.
