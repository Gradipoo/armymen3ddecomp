# Native SPU startup transfer

`_SpuInit` at `0x80092194` calls `_spu_init` at `0x800922f4`.
The call at `0x800921a8` passes the startup mode in `a0` and returns
to `0x800921b0`. Original code clears main volumes, sets the transfer
control to 4, and sets the startup sample address to `0x200` in SPU
address units. It calls the manual transfer at `0x80092574` with
the 16-byte sample in guest RAM and returns to `0x8009248c`.

The native startup device stores voice and mixer settings and uses a
32-halfword FIFO. The manual-write selection in SPUCNT drains into
512 KiB of SPU RAM from the address set by the guest. The byte address
is eight times the address register and wraps at the end of RAM.
Status reports the applied control bits and completed transfer. The
host tests check the control and transfer readback, FIFO order, wrap,
and unchanged control on an unsupported DMA request.
[SPU transfer registers](https://psx-spx.consoledev.net/soundprocessingunitspu/).

On macOS, the original sound startup passed the first volume write
at `0x80092340` and its manual transfer. The cold-entry probe stopped
at BIOS `B(08h)` `OpenEvent` from `0x8007fbe4` after 1,401,951 steps.
Sound DMA, IRQ delivery, and host mixing remain open.

## Reverb configuration

The call at `0x8009221c` passes register index `0xd1` and the work-area
address in `a1` to `_spu_FsetRXX` at `0x80092c00`. It returns to
`0x80092224`. The write at `0x80092c1c` goes to `0x1f801da2`.
The native device stores the work-area address and the 32 reverb
parameters independently. The test writes and reads all 32 slots.
Sound rendering and the reverb calculation remain open.
[SPU reverb registers](https://psx-spx.consoledev.net/psx-spx.pdf#page=105).

The macOS cold-entry probe passed the work-area write and stopped at
BIOS `B(4Ah)` `InitCARD2` from `0x80090784` after 1,403,119 steps.
