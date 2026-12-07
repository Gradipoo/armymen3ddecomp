# CdGetToc2 translation boundary

`CdGetToc2` starts at `0x80081540`. The whole-function inventory
covers 548 bytes. The catalog's string reference at `0x80081640`
falls inside the body. `0x8008163c` falls through into that block,
and the loop calls `CdControlB(GetTD)` at `0x8008167c` with return
address `0x80081684`. Treating the block as a function stopped the
generated caller before the original epilogue restored saved registers.
The outer caller then tried to load from `0x29` at `0x80075520`.

The generator excludes that entry for the verified USA image. It
now translates the loop and epilogue in the same function. On macOS
the program linked 2,239 entries with no missing direct target.
The cold-entry probe retained its 13 sector reads and passed the
track table. It stopped on the Timer 1 count reset in `ResetRCnt(1)`
at `0x8007fdb8`, after 3,455,591 steps. The retained Alpine replay
still matches all 249 watched entries and emits 19,927 GP0 words.

The original root-counter callers use `SetRCnt`, `ResetRCnt`,
`StartRCnt`, and `StopRCnt` together. Reuse the existing
[counter behavior evidence](function-batch-tier2.md) and connect it
to native counter progression. Check the four startup `VSync` waits
against retail timing before using the counter to pace a scene.
