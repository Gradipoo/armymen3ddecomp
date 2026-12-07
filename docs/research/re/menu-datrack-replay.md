# Menu_DATrack replay

The second Setloc and Play of LBA 33451 is the menu-music loop. It is not
an initialization retry, and it is not the gate that opens the 3DO movie.
The movie loader has already run by the time this Play repeats.

## Call chain

`0x800463b8` stores its track argument at `0x800ae688` and calls
`0x800759f4` with callback `0x80046388`. The queue stores that callback
at `0x800e15a8` (`0x80075a8c`) and installs `0x800759c8` and `0x800758f0`.
It then issues Play (`0x80075b0c`, command 3).

`0x800758f0` reads report bytes 3 and 4 as minute and second, forces the
frame to 0, and converts with `CdPosToInt`. Past the end word `0x9d9f`,
or more than 300 frames before the start, it calls `0x8007569c` with
argument 2. That function issues Pause through `0x8005be9c` (return
`0x8005bed8`, the logged site) and then calls `0x800e15a8` with argument
1. Argument 1 is produced only when the Pause argument was 2
(`0x800756f8`).

`0x80046388` requeues when its argument is nonzero. It loads the saved id
from `0x800ae688` and calls `0x800759f4` again with itself as the
callback. Argument 0 returns without a new Play. The ready callback
`0x800759c8` ignores status 2. Any other status also reaches
`0x8007569c`, but not with argument 2, so that path does not requeue.

The corrected probe shows the guest sequence: Pause at LBA 40594 with
status `0x02` on IRQ 3 and IRQ 2, then Setloc `07 26 01` and Play at
LBA 33451. That matches this loop. No retail button trace was required
for the branch. The instructions are unconditional once the report is
outside the window.

## What opens the movie

`\movies\3do.str` is not opened from CD completion. `0x800251f8` reaches
it at `0x80025640` after one counter-3 wait (`0x800255a4`) and a sample
of counter 2. If the word at `0x8007f9a8` is nonzero, it skips the
following wait. Otherwise it waits until counter 2 has advanced by
`0xbb8` (3000) from the sample at `0x8009f458`. It then calls
`0x8006411c`. The intro path is the next call, with skip mask `0x4008`.

The same probe resolves `MOVIES/3DO.STR` and later `MOVIES/INTRO.STR`.
The 3DO check at `0x80064328` sees mask 0 (VBlank 2711). The intro check
sees mask `0x4008` and takes the scripted Cross edge (VBlank 2837).
After that the resolver opens `DATA/FRONT.TIM` and the front-end models.
None of `DATA/ALP1.*` is opened. The `ALP1` bytes at LBA 548 are inside
`MISSION.INI`.

The scripted pad edge skips the intro. It does not block the front end.
The 3DO call cannot take that edge because its mask is 0. Full MDEC
playback stays deferred. A separate movie-skip switch is not required
for this run: the intro already returned through the retail mask check.

## Where the budget ends

After `DATA/AM3DPAL.BG`, the frame waits at `0x8005e1e0`. That site
calls `0x8007d40c` with argument 3, then `0x80076164` at `0x8005e1e8`.
`0x8007d40c` returns when the counter-3 word at `0x800e1980` changes.
`0x8007cc18` adds 1 to that word when `0x800e197c` is 0. The wait is
one tick of that counter between file work. The music loop runs while
the main thread is inside it. The 170 million instruction bound expires
before the tick is observed. This is the file-layer pace, not a missed
CD event and not the movie gate. A single clock for instructions,
vblanks, and root counters is still open. The legal pad script stays
on vblank numbers.

## Timing debt

A negative `VSync` adds one to `0x800b7528` without spending 564480
cycles. CD audio counts instructions, at 451584 cycles per frame. The
host now adds one NTSC frame of device time per such step, and per the
64-spin VSync shortcut, only while CD-DA play is active.

Arming that credit from boot changes when sectors complete relative to
the vblank-numbered pad script and misses the legal image. The pad edge
is tied to VBlank 2818 through 2828, not to CD time. That is the
remaining scheduling debt: frame number, instruction count, and CD time
are still three clocks, and the credit joins CD time to the frame step
only after Play. Data reads before Play stay on the instruction clock.
The legal upload hashes still match with the credit armed only during
play. No broader clock change is in this note.
