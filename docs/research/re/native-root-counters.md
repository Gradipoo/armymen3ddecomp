# Native root counters and VSync

`ResetRCnt(1)` at `0x8007fd94` stores halfword 0 at
`(word at 0x800b5e3c) + 16`. The USA image word is `0x1f801100`, so
the store is Timer 1 count at `0x1f801110`. The instruction is `sh`
at `0x8007fdb8`. `GetRCnt` loads that halfword. `SetRCnt` stores the
mode at `+4` and the target at `+8`. `StartRCnt` and `StopRCnt` write
the interrupt mask as a word at `(word at 0x800b5e38)+4`. That image
word is `0x1f801070`, so the store is I_MASK at `0x1f801074`.
[Timer registers](https://psx-spx.consoledev.net/ps1/timers/).

The runtime keeps count, mode and target for timers 0 through 2.
Halfword and word accesses use those 16 bits. A captured-image run
keeps the Timer 1 pair-matching stand-in and still stops on the ninth
word load. Fresh startup starts a display clock in `startIntrVSync`.
Timer 1 mode `0x100` counts HBlanks from that clock. A due VBlank
toggles GPUSTAT bit 31 and raises IRQ0.

`VSync` waits in `0x80085614` until the tick at `0x800b7528` reaches
`a0`. The native wait advances the clock and dispatches the original
IRQ0 handler at `0x80085eb4` when I_MASK bit 0 and COP0 Status IE plus
IM2 are set. That handler increments the tick. The host saves the full
guest CPU around that dispatch. It does not enter the BIOS ROM
exception vector. A wait of more than 120 frames still fails.

The disc-free checks cover the Timer 1 reset, the mode and target
stores, a word I_MASK write, one native wait that increments the tick
and 263 HBlanks, and preserved `s2`. Capture I/O probes still treat
word I_MASK as implemented.

The macOS cold-entry probe passed `ResetRCnt(1)`. It kept the 13
sector reads. Native `0x80085614` waits no longer print
`VSync: timeout`. The `s2` fill at `lw` `0x8002541c` was a catalog
split that returned before its epilogue. See
[catalog split fall-through](catalog-split-fallthrough.md).
The wait at `FUN_8007d40c` ticks `FUN_8007cc18` once per entry at
`0x8007d45c` while the host VBlank clock is running. Direct ALP1
needs that tick after `Play`.

Clocked DMA waits and full exception entry remain open.
