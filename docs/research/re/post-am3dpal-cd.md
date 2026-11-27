# Post-AM3DPAL CD sequence

Regenerated with `python3 tools/run_hybrid_oracle.py --probe-past-legal`.
The bound is 170000000 guest instructions. The full log stays under
`build/hybrid-oracle/` and is not committed. This note keeps the command
sequence from the Pause at absolute LBA 21134 through the Play loop.

The run stopped at `0x8007d238`, return `0x8007d464`, VBlank 20312,
counter argument 3. Both legal upload hashes still matched.

## Commands

| Step | VBlank | Command | Result |
| --- | --- | --- | --- |
| DMA of the sector at 21134, then Pause (`0x09`) from `0x8005bed8` | after 12703, before the poll at 12714 | Pause | IRQ 3 then IRQ 2, status `0x02` |
| `CdDiskReady` at `0x8005d6c0` | 12728 |  | `v0` 0, flags `0x07` |
| Setloc (`0x02`) `00 02 16` | same stretch | LBA 166 | status `0x02` |
| ReadN (`0x06`) then Pause (`0x09`) | same stretch | LBA 166, then 167 | status `0x02`. The date compare returns 0 |
| Setmode (`0x0e`) | same stretch | mode `0x05` | status `0x02` |
| Setloc (`0x02`) `07 26 01` | before the poll at 12773 | LBA 33451 | status `0x02`. TOC id 2, start `0x8215`, end `0x9d9f` |
| Play (`0x03`) | before the poll at 12773 | LBA 33451, mode `0x05` | IRQ 3, status `0x82` |
| Getstat (`0x01`) and GetTN (`0x13`), repeated | 12787 onward | still LBA 33451, later 33500 | status `0x82` each time |

`CdDiskReady` after Play returns `v0` 1 at VBlanks 12787, 12809, and
12831. The log records only the first eight returns. Status stays `0x82`
through the budget stop. There is no Setloc, ReadN, or Pause after Play.
Four CD-DA reports are logged, at LBA 33461, 33471, 33481, and 33491.
The last Getstat in the log is LBA 33500.

## Callbacks

The data callbacks immediately before the Pause at 21134 are
`0x8007490c` and `0x8007466c`. The sync callback for a Play report is
`0x800758f0`. The queue that accepted Menu_DATrack id 2 is `0x800759f4`.
This run does not log another entry to either address after Play, and
it does not issue a second Play. The report position stays inside the
stored window (`0x8215` through `0x9d9f`), so `0x800758f0` does not take
its Pause branch at `0x8007569c`.

## Play against the track length

LBA 33451 is cue track 2. INDEX 01 of that track is LBA 33547. The next
track starts at LBA 40641. INDEX 01 audio is 6944 frames, 92.59 seconds
at 75 Hz. Play begins 96 frames before INDEX 01, in the pregap. The
probe moves the play position by 49 frames, about 0.65 seconds of audio,
before the instruction budget ends. The guest does not issue Setloc or
ReadN during that play.

`CdDiskReady` in mode 1 stays busy while Getstat is `0x82` rather than
`0x02`. That is the gate. It is not a missing data read.

Classification:

- (a) The play is far longer than this bound. The budget is not a stall
  inside one command.
- (b) The ready gate remains busy for the whole play. Status `0x82` is
  the playing state.
- (c) The guest does not issue Setloc or ReadN during this play.
- (d) The guest is waiting for the track to leave the report window.
  The four platform calls do not deliver that end. See the track-end
  note in `NOTES.md`. This run adds no platform entry.
