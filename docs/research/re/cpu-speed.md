# Game speed

The owner said the split screen still plays badly, worst on Cabin
Fever. This note records why and the `[game] speed` setting that helps.

## Where the time goes

All runs used `build/mulmaps/fix2.pads`, a Cabin Fever match from the
menus, on an Apple M3.

- The host keeps up. 3,600 VBlanks took 61.0 s in a window and 12.8 s
  hidden. Real time is 60 s.
- The game is slow by the clock we charge it. The mission loop
  (`0x80023d54` to `0x80024f08`, the span log) costs about 2.3M cycles
  in the match: 0.95M instructions, 120k RAM loads and 13k GTE
  commands under the model in [cpu-cycle-model.md](cpu-cycle-model.md).
  That is four VBlanks of CPU. DrawSync never waited inside the span.
- A new picture came every 5.1 VBlanks on average, from 3 to 12. That is
  under 12 pictures a second. [frame-blend.md](frame-blend.md#split-screen)
  records 6 or 7 on MUL1. The split screen is not blended.
- The game's millisecond clock (`0x800e196c`) gained 16.6 s per 1,000
  VBlanks, not 16.67. Updates that take long are cut short, so the game
  itself ran slow by up to 7.5 percent over shorter stretches.

The cycle model was matched to retail on Alpine, so the console is
likely as slow here. That is not checked on retail for Cabin Fever.

## The setting

`cpu_speed_percent` in the runtime config, from `[game] speed` in
`settings.ini` (100 to 200, 200 by default). `clock_now()` divides the
CPU's cycles (instructions plus charged stalls) by the speed, and
`occupy_gpu` divides the GPU's word charge the same way. Time the
clock skips to a wait's end (`clock_skipped`) is not CPU time and is not
scaled. VBlank, timer, CD and pad timing stay in console cycles.

The game moves by its millisecond clock, so a faster speed draws more
pictures without making the game faster. For the table a temporary hook
(not committed) changed the speed at tape frame 3000 of the match,
keeping the clock where it was. The CPU only rows changed it at boot
VBlank 3400 instead, and measured VBlanks 3700 to 4700. Green's path
over the next 1,600 VBlanks:

| Speed | VBlanks a picture | Game s per 1,000 VBlanks | Green at 4600 |
| --- | --- | --- | --- |
| 100 | 5.11 | 16.62 | (85303, 58421) |
| 150, CPU only | 4.44 | 16.12 | |
| 200, CPU only | 4.00 | 16.22 | |
| 150 | 3.84 | 16.67 | |
| 200 | 2.84 | 16.62 | (87050, 70503) |

The path is not the same at another speed, because the game samples
the pads at other times. It goes the same way at the same pace.

At 200 percent from boot, the menus, unit placement, the memory card
prompt and the match all ran on the tape with 57 idle frames cut
(`build/perf-shift.pads`). Placement came 57 VBlanks sooner. The game
clock gained exactly 5,000 ms per 300 VBlanks. In a window, 4,700
VBlanks took 79.6 s against 78.3 s of real time, so the host keeps up.
Hidden, a VBlank cost 6.3 ms of host time.

At 300 and 400 percent the match went to screen word `0x800a0200` = 2
and the sarge stopped. The pad library waits for the pad's reply with
a loop of fixed length, and a faster CPU ends that loop before the
reply. That is suspected, not traced. The setting stops at 200.

The game waits for two VBlanks a loop, so 2 is the floor.

## Replays and online

A tape replays only at the speed it was recorded at: the menus repeat a
held button once a loop. A recording at another speed writes
`TAPE.speed` beside the tape, and a replay reads it. Other hidden runs
and replays without it run at 100. `AM3D_SPEED` sets it for one run.
Every existing tape and check runs at 100 as before.

Online, the speed is part of the handshake version (`speed << 16` when
it is not 100), so two players with different speeds get a version
mismatch instead of a match that drifts apart.

## Open

- Retail split-screen timing is not measured.
- The 300 percent failure is not traced to its loop.
- No person has played at 200 yet.
