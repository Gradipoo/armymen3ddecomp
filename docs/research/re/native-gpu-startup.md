# Native GPU startup commands

`ResetGraph` calls the USA wrapper at `0x8008917c` with the GP0 word
in `a0` and a return address of `0x800862ec`. The wrapper selects
BIOS `A(49h)` `GPU_cw` at `0x80089184`. The native call submits to
the same ordered GP0 stream as translated stores and linked-list DMA.
It reports successful synchronization when no DMA transfer is pending.
An unresolved busy DMA channel remains a hard stop.
[BIOS GPU functions](https://psx-spx.consoledev.net/dev/ps1/kernelbios/gpu-functions/).

The SDK routine at `0x80088c74` sends `GP1(10h)` with index 7 at
`0x80088c84` and reads the result at `0x80088c94`. The host selects
the retail v2 GPU profile and latches its version. The original SDK
code consumes the result and chooses its own return code. Info command
mirrors and repeated reads work. Queries that need a GP0 drawing state
remain unresolved. GP0 submission invalidates info readback until the
next supported query, so unsupported VRAM reads cannot reuse an old
reply. GPU status and display handling still use the existing pilot
behavior. The stream has no rasterizer attached.
[GPU control commands](https://psx-spx.consoledev.net/graphicsprocessingunitgpu/).

The macOS cold-entry probe passed `GPU_cw`, then reached the version
query at step 1,351,330. With the query in place it ran past two
`ResetGraph` calls and stopped at BIOS `B(56h)` from `0x8008d9f8`
after 1,381,365 steps. Host tests cover command order, a busy transfer,
the information latch, mirrors, and an unresolved drawing-state read.
