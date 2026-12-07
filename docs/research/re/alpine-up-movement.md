# Alpine Up hold

The local savestate `before-input.sstate` from the earlier Alpine session
loads in PCSX-Redux with OpenBIOS. `PCSX.loadSaveState` returns true. The
disc id is `SLUS00491`. The picture is the mission. One frame shows a
snowy field, a standing figure, and objective text that includes
"SECOND KEY" and "THE AREA." A later frame, after Up is held, shows the
same text over darker ground.

`tools/pcsx/run_alpine_probe.sh` is the repeatable entry. The report
stays in `build/`. It is not committed.

## Time and input

The word at `0x800b7528` is the counter a negative `VSync` reads. At probe
frame 30 it is `0xd2f`. At frame 180 it is `0xdc5`. The difference is 150,
the same as the number of frames between the samples. The guest counter
advances once per VSync. A VSync count by itself is not that check. The
word change is.

Pad override 4 is read back as `UP` by `getButton`. Before the override
the pad sample is `none`.

## The scenario actor does not move

File offset `0x139f54` is `0x80139f54`. Its word at `+0x18` stays
`0x3b640`. The word at `+0x1c` stays `0x1f29f`. The word at `+0x20` stays
`0x871`. The word at `+0x74` stays `0x80135918`. Up for 120 frames does
not change those four words. `0x80030ba4`, `0x80030dac`, and `0x8003d030`
do not execute in this window.

## A coordinate that does move

Between the frame-30 RAM image and the frame-180 RAM image, the word at
`0x8013a524` changes from `0x3b06b` to `0x3c6db`. The next word,
`0x8013a528`, changes from `0x21027` to `0x226e1`. The same pair is
copied at `0x8013a534` and `0x8013a54c`.

A write watch on `0x8013a524` hits `sw v0, 0x64(s1)` at `0x80019084`.
`v0` on the first hits is `0x3b06b`. `s1 + 0x64` is `0x8013a524`, so
`s1` is `0x8013a4c0` on those hits. The instruction is inside
`FUN_80018c28` at `0x80018c28` (5792 bytes). `ra` in the hit record is
`0x80019074`.

Two other pairs also move: `0x800b38d8` with `0x800b38dc`, and
`0x800d6fc8` with `0x800d6fcc`. The second pair is mirrored at
`0x8014111c`. This note does not call any of them the player actor yet.
It does record that the store at `0x80019084` writes one of the words
that changes while Up is held.

## Watches

A write breakpoint on `0x800b7528` fires 39 times in 40 frames. While it
is installed, a later read of that word stays `0xd2f`. Without the
breakpoint the word advances. The cached address is the one written.
The uncached alias `0xa00b7528` is not written. A screenshot taken on
every sampled VSync stopped later VSyncs. The probe now saves one frame
at the end.

## Sampled PC

Every tenth VSync, the PC is most often `0x8007d2d8`, the epilogue of
`FUN_8007d234`. The counter still advances between those samples, so the
machine is not stuck on that one instruction.
