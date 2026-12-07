# Native IRQ startup and critical sections

The USA wrapper at `0x80085d94` jumps to BIOS `A(72h)` `_96_remove`.
The BIOS also exposes it at `A(56h)`. Retail has a dequeue bug. The
native kernel starts with no BIOS CD handlers, so there is no chain to
remove. The call leaves the controller's pending IRQs in place.
[BIOS CD-ROM functions](https://psx-spx.consoledev.net/psx-spx.pdf#page=770).

The wrapper at `0x8007fbfc` selects `SYS(01h)` `EnterCriticalSection`.
The wrapper at `0x8007fc0c` selects `SYS(02h)` `ExitCriticalSection`.
Both use `a0` as the selector. Enter clears Status bits 0 and 10 on
return and reports whether both bits were set. Exit sets the same
bits and preserves `v0`. The native calls update the Status mode
history and leave pending IRQs visible in Cause. The initial Status
matches the prior hybrid host's `0x0000ff01`. Exception delivery and
the BIOS handler's effects on temporary registers remain open.
[BIOS interrupt functions](https://psx-spx.consoledev.net/psx-spx.pdf#page=778).

The macOS cold-entry probe advanced from `_96_remove` to the syscall
at `0x8007fc10` after 1,325,622 steps. With both cold-entry calls
handled it stopped at BIOS `A(49h)` `GPU_cw` from `0x80089184`
after 1,325,642 steps. The host tests cover the two removal aliases,
repeated entry, exit, Status, and preserved pending IRQs.
