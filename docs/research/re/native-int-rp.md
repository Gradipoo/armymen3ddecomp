# Native interrupt ready-pointer queues

BIOS `C(02h)` is `SysEnqIntRP`. BIOS `C(03h)` is `SysDeqIntRP`. The
USA wrappers are `0x8009064c` and `0x8009065c`. `a0` is the priority
0 through 3. `a1` is the guest node. Word 0 of the node is the next
pointer. Word 4 is the handler.

Enqueue inserts at the head and writes the old head into the node.
Dequeue unlinks that node. Both return 0. A due VBlank walks each
chain after the IRQ0 handler at `0x80085eb4`. The host restores the
interrupted CPU around those calls. See
[BIOS interrupt functions](https://psx-spx.consoledev.net/psx-spx.pdf#page=778).

The original span at `0x80095744` dequeues and enqueues priority 2
node `0x800e3ab8`, then stores `0xfffffffe` as a word at I_STAT
`0x1f801070`. The native controller already used write-zero-to-clear
on the halfword. Word load and store now use the same bits, as I_MASK
already did.

The disc-free checks cover two-node insert and unlink, one VBlank walk
of a recorded handler, preserved `s2`, and a word I_STAT acknowledge.
The macOS cold-entry probe passed those BIOS calls. It kept the 13
sector reads. It stops at CD command 2 from `0x80081b4c` after
1,630,739 steps. That address is inside `CdControl`, not the existing
`CdControlB` override at `0x80081cd8`.
