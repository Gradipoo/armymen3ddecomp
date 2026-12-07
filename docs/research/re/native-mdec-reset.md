# Native MDEC reset

`DecDCTReset` at `0x80090d9c` calls `ResetCallback` when its mode is
0, then the helper at `0x8009105c`. That helper stores `0x80000000`
through the pointer at `0x800bcf6c`, which holds MDEC control
`0x1f801824`. It clears DMA0 and DMA1 channel control at
`0x1f801088` and `0x1f801098`, then stores `0x60000000` to enable
data-in and data-out requests. See
[MDEC I/O ports](https://psx-spx.consoledev.net/macroblockdecodermdec/#mdec-io-ports).

A control write with bit 31 set leaves status `0x80040000`: data-out
FIFO empty and command idle. `0x80091268` waits on status bit 29. That
bit stays clear after reset, so the wait returns. The helper then
starts a RAM-to-MDEC block on DMA0 with CHCR `0x01000201`. The native
channel copies the programmed words, advances MADR, clears the block
count and busy bit, and signals DMA IRQ 0. Quantizer decode remains
open.

The disc-free test checks the reset status, a DMA1 clear, a four-word
DMA0 copy, and a rejected transfer past the guest image. With
`AM3D_RECOMP_BOOT_STEPS=200000000`, the owner-disc probe leaves
`DecDCTReset` and stops at CD command `0x1b` from `CdControl` at
`0x80081b4c` after 106,062,095 steps. That is `ReadS` on the startup
movie path. See [movie files](../../formats/movie.md).
