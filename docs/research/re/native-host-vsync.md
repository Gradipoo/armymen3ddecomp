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
ALP1 mover stays on the untranslated `--mission ALP1` path.

The session uses a 64-bit step counter. It keeps the raster drawing
environment across frames and drops consumed GP0 and GP1 words. A
partial GP0 packet and any later GP1 writes remain in the queue.

Disc-free checks cover a released-to-held pad store, precredited waits,
an observed new boundary after each of two credits, and a split GP0
packet with GP1 writes before and after it.

## Owner-disc input comparison

`AM3D_RECOMP_INPUT_TAPE` is a path to whitespace-separated hexadecimal
active-low pad words. Each word represents one connected-pad host frame.
`AM3D_RECOMP_WATCH_WORDS` lists aligned guest RAM addresses in hex.
`AM3D_RECOMP_CHECKPOINT_LOG` writes the frame, input, PC and watched
words as TSV at the next uncredited VBlank. Use `tools/pcsx/replay_pad_tape.lua`
with `PCSX_STATE`, `PCSX_INPUT`, `PCSX_WATCH` and `PCSX_OUT` for reference
captures using the same tape format.

Two macOS cold boots from the original EXE produced byte-identical
209-frame traces. The native tape uses 55 neutral frames, 24 Cross,
35 neutral, 55 Up, then 40 neutral. Two PCSX-Redux `7637751d` runs
with OpenBIOS, the interpreter, empty cards and `after-cross.sstate`
agree on the 130-frame neutral, Up and release suffix. The first Up
is native frame 115 and retail frame 36. The state comparison aligns
those edges. The two runs start with the same stationary actor and
camera positions. At four VBlanks after Up, the original actor moves
to X/Z `0x3b624, 0x1f2ba` natively and `0x3b615, 0x1f2c7` in the
reference. Pad state shows the Up edge and release on both sides.
The original camera follows and settles with the actor on both sides.

On the first movement steps the native loop uses two VBlanks, with
scale `0x21` or `0x22` at `0x8009f874`. The retail loop uses three and
writes `0x32`. At the intervening reference VBlank, the retail PC is
still in the renderer near `0x8006f19c` or its callers. The native PC
has already reached the wait near `0x8007d40c`. Both sides advance
the timer callback once per VBlank. Use the time spent in original
rendering and the GPU synchronization boundary to locate the remaining
divergence. Keep the raw traces and captures under `build/phase6`.

A cycle probe timed `0x80023d54` to the original frame-counter wait at
`0x80024f08`. Early in the Up hold, PCSX-Redux took 1.15 to 1.16 million
cycles. The native clock advanced 0.665 to 0.670 million. The final
`DrawSync` entry at `0x80088a38` came only 82 cycles before the wait
on PCSX-Redux and 36 on native. Start the next timing investigation
in the work before that call.

A local counter charged every GTE command and HI/LO operation its
whole published latency without accounting for overlap. The median
sum was about 208,500 cycles in that span. Even that upper bound
leaves much of the gap. PCSX-Redux `7637751d` uses `BIAS = 2` in the
interpreter, so the PCSX column is emulator timing evidence. Compare
the executed render path and the CPU memory loads before adopting a
native clock change. See the [GTE timings](https://psx-spx.consoledev.net/geometrytransformationenginegte/)
and [CPU load timing tests](https://psx.wiki/tests/cpu-loads/).

A longer tape holds Up for 240 VBlanks. The SDL2 readback places the
native actor at the fence. It holds X/Z at `0x3b84e, 0x1fdbe` for the
last 133 held frames. The reference holds X/Z at `0x3b872, 0x1fdc7`
for the last 140 held frames. The original input still reads Up on both
sides. This is a fence encounter check. Exact contact position and the
full collision route remain open.

The 706-frame tape adds 110 Right frames, 6 neutral, 150 Up and
40 neutral after the fence sequence. The original heading changes to
`0x62b` and the actor walks away from the fence. At the last checkpoint
X/Z is `0x3a796, 0x1ed60` and the velocity words read zero.

Ubuntu 24.04 x86-64 in Docker and macOS ARM64 passed all 839 CTest
checks. The Linux owner-disc runs produced byte-identical 209-frame
and 706-frame TSVs to macOS. Both platforms submitted 1,528,137 and
4,231,248 GP0 words for the two tapes.
The offline container used read-only mounts for the source and retail
data and wrote generated code under the local build directory. Two
CTest entries share a synthetic disc probe file. The resource lock
keeps their parallel runs from truncating each other's fixture.
