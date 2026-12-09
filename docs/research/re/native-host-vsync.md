# Host-paced VSync and pad snapshots

The native session applies `PadState` to the digital pad bytes the
SIO0 exchange already returns. Up is bit 4. A disconnect forces
`0xffff` and clears the connected flag. See
[native-pad-boundary.md](native-pad-boundary.md) and
[native-pad-serial.md](native-pad-serial.md).

`VSync` at `0x80085614` still waits until the tick at `0x800b7528`
reaches its target. Cold startup and the boot probe use the autonomous
device clock. The live session starts accepting host credits when it
dispatches the original Alpine frame routine at `0x80023c18`. Each
VBlank then consumes one credit, including VBlanks reached inside
loops with no explicit `VSync` call. A wait with an outstanding credit
cannot be mistaken for the next frame. The host writes a pad snapshot
only while the guest is parked. The guest keeps its C stack.

The startup shortcut at `0x8007d45c` executes the timer callback once
per wait. During gameplay the registered IRQ0 callback advances the
counter instead. Shutdown wakes a parked guest and also stops a guest
that is still translating instructions before a VBlank.

`--translated` on `am3d_native_session` starts the EXE entry on a
guest thread and uses that credit loop. It needs `AM3D_RECOMP_EXE` at
configure time. Mount the data track with the same
`AM3D_RECOMP_TRACK_*` variables as the cold probe. The diagnostic
ALP1 mover stays on the untranslated `--mission ALP1` path. The
summary line prints the last presented crop (`display=` and `slot=`
when `AM3D_LOCAL_SLOT` is 0 or 1). The translated window is 1280 by 720.
Nearest sampling. The GPU rectangle is 4:3, so 16:9 pillarboxes it.

The session uses a 64-bit step counter. It keeps the raster drawing
environment across frames and drops consumed GP0 and GP1 words. A
partial GP0 packet and any later GP1 writes remain in the queue.

Disc-free checks cover a released-to-held pad store, precredited waits,
an observed new boundary after each of two credits, and a split GP0
packet with GP1 writes before and after it.

## Owner-disc input comparison

`AM3D_RECOMP_INPUT_TAPE` is a path to whitespace-separated hexadecimal
active-low pad words. Each word represents one connected-pad host frame.
`AM3D_RECOMP_INPUT_TAPE2` is the second pad when `AM3D_TWO_PLAYER=1`.
`AM3D_RECOMP_INPUT_PADS` is both slots in player-slot order (pad 1 then
pad 2) as hex pairs. `AM3D_RECOMP_RECORD_PADS` writes the applied pair
at the VBlank input boundary, after lockstep slot assignment. Disc-free
`pad_tape` checks a short press, hold, and release on each slot.
`AM3D_LOCKSTEP_LISTEN`, `AM3D_LOCKSTEP_CONNECT`, and `AM3D_LOCKSTEP_HASH`
run a private pair on that same session. Listen is a port on loopback
or `host:port`. The handshake carries the version (5, or 6 with full view), the map
index (`AM3D_LOCKSTEP_MAP`, default 0, `any` takes the peer's map), and
the 32-byte file hash. `AM3D_MODS` overlays ISO user
bytes for indexed files.
`AM3D_RECOMP_WATCH_WORDS` lists aligned guest RAM addresses in hex.
`AM3D_RECOMP_CHECKPOINT_LOG` writes the frame, both applied pad words,
PC and watched words as TSV at the next uncredited VBlank. Two-player scoring watches
are `0x8009f860` and `0x800a0200`. MUL1 idle leaves those at 6 and 0.
Pad 1 Start (`fff7`) after `0x800d1594 >= 124` writes 1 and 2. `AM3D_LOCAL_SLOT` crops one split
half. Lockstep listen uses slot 0. Connect uses slot 1. Use `tools/pcsx/replay_pad_tape.lua`
with `PCSX_STATE`, `PCSX_INPUT`, optional `PCSX_INPUT2`, `PCSX_WATCH` and
`PCSX_OUT` for reference captures using the same tape format.
`tools/pcsx/record_two_pad.lua` and `tools/pcsx/run_mul1_record.sh`
record both live pads once per VBlank.

Two macOS cold boots from the original EXE produced byte-identical
209-frame traces. The native tape uses 55 neutral frames, 24 Cross,
35 neutral, 55 Up, then 40 neutral. Two PCSX-Redux `7637751d` runs
with OpenBIOS, the interpreter, empty cards and `after-cross.sstate`
agree on the 130-frame neutral, Up and release suffix. The first Up
is native frame 115 and retail frame 36. The state comparison aligns
those edges. The two runs start with the same stationary actor and
camera positions. After GPUSTAT bit 26 occupies submitted GP0 words,
four VBlanks after Up both write actor X/Z `0x3b615, 0x1f2c7` and
scale `0x32` at `0x8009f874`. Pad state shows the Up edge and release
on both sides. The original camera follows and settles with the actor
on both sides. Keep the raw traces and captures under `build/phase6`.

A cycle probe timed `0x80023d54` to the original frame-counter wait at
`0x80024f08`. Early in the Up hold, PCSX-Redux took 1.15 to 1.16 million
cycles. The native clock advanced 0.665 to 0.670 million while GPUSTAT
bit 26 stayed set. DMA2 still copies the list in one store and clears
CHCR busy. Native now charges 96 cycles per submitted GP0 word. Bit 26
stays clear until that budget elapses, so `DrawSync` takes `0x80088b30`.
A 125-frame owner-disc Up tape then writes scale `0x32` and the retail
first-step X/Z. A 209-frame tape keeps that match for the first 15
held frames, then drops to scale `0x21` while retail stays `0x32`.
128 cycles per word delayed the first Up step by one host frame. Leave
the charge at 96. `AM3D_RECOMP_SPAN_LOG` writes one line per
`0x80023d54` to `0x80024f08` span. Do not change `FUN_8007cc18` or
`vsync_sample` for this gap. See the
[GTE timings](https://psx-spx.consoledev.net/geometrytransformationenginegte/)
and [CPU load timing tests](https://psx.wiki/tests/cpu-loads/).

A longer tape holds Up for 240 VBlanks. After the drain change the
native actor holds X/Z at `0x3b856, 0x1fdc0` for the last 134 held
frames. The reference holds X/Z at `0x3b872, 0x1fdc7` for the last
140 held frames. The original input still reads Up on both sides.
This is a fence encounter check. Exact contact position and the full
collision route remain open.

The 706-frame tape adds 110 Right frames, 6 neutral, 150 Up and
40 neutral after the fence sequence. After the drain change the last
checkpoint is X/Z `0x3a78d, 0x1ed1c` and heading `0x866`.

Ubuntu x86-64 in Docker (`am3d-phase6:x86-64`) and macOS ARM64 passed
all 839 CTest checks. The Linux owner-disc runs produced byte-identical
209-frame and 706-frame TSVs to macOS. Both platforms submitted
1,292,129 and 3,709,241 GP0 words for the two tapes after GPU drain.
The offline container used read-only mounts for the source and retail
data and wrote generated code under the local build directory. Two
CTest entries share a synthetic disc probe file. The resource lock
keeps their parallel runs from truncating each other's fixture.

Original `FUN_80038b00` interned 55 ALP1 names during these sessions.
`greenwins` is registered. No tape has set it. See
[alp1-script-intern.md](alp1-script-intern.md).

## Image upload charge

The 96-cycle charge applies to drawing commands. Pixel data of a CPU to
VRAM transfer is now charged 2 cycles per word. That covers block DMA2
(`LoadImage`) and `0xa0` data inside a linked list. The original
frontend uploads its 512 by 240 backdrop, 61,440 data words, every
frame. At 96 cycles per word `DrawSync` at `0x800889c0` waited about
ten VBlanks per menu frame: 117 scenes in 1,300 VBlanks. Short presses
were lost. With the copy rate the menu drew 684 scenes in 700 VBlanks.
The 2-cycle rate is not measured on retail.

The change moves startup timing, so every owner-disc tape shifts from
frame 1. The 209-frame and 706-frame Alpine tapes, rebuilt from the
applied pads of the logs above, now submit 1,365,094 and 3,211,223 GP0
words. After the same Up edge at native frame 115:

| Check | 96 for uploads | 2 for uploads | Retail |
| --- | --- | --- | --- |
| First X/Z change | frame 119 | frame 121 | 4 VBlanks after Up |
| X/Z at Up + 4 | `0x3b615, 0x1f2c7` | `0x3b640, 0x1f29f` (not moved) | `0x3b615, 0x1f2c7` |
| Held frames at scale `0x32` before `0x21` | 15 | 32 | stays `0x32` |

The game loop takes two to three VBlanks, so where Up lands in that loop
can move the first step by a loop. The faster startup changes that
phase. A retail capture aligned on the same loop phase is needed before
either first-step result counts as a match or a miss. The owner chose
one timing model for all paths on December 6, 2026. The MUL1 tapes
`build/mul1-human-win1.pads` and `build/mul1-keyboard2.pads` replay
consistently but no longer reach the flag return. They need a new
owner recording.
