# DMA2 block upload

The owner-disc trace records CHCR `0x01000201` written at
`0x80087fa0`. MADR points to guest address `0x800e6570`. BCR
`0x0f000010` describes 3,840 blocks of 16 words for an image upload.
The next wait at `0x80088628` reads DMA2 CHCR until busy clears.

The native libgpu path now copies forward RAM-to-GPU blocks into
the GP0 stream used by linked lists and programmed writes. It checks
alignment, the block size, DMA channel enable and guest memory bounds.
On completion it advances MADR, clears BCR's remaining block count
and CHCR's busy bit, and signals the DMA interrupt controller. The
synthetic test checks the word order, all three register effects and
an invalid transfer with no partial submission. See
[the DMA registers](https://psx-spx.consoledev.net/dmachannels/#dma-registers).

A linked-list store at CHCR `0x01000401` now walks more than 4,096
nodes and 16,384 payload words. The disc-free test chains 5,000 empty
tags plus one packet and checks that busy clears. The owner-disc
`DrawSync` at `0x80088a38` then returns. The next cold run hits the
step cap inside `FUN_8006f19c` with command `3MDL`. See
[native ALP1 boot select](native-alp1-boot-select.md).
The GPU stream has yet to be presented and compared against a
retail screen.

DMA2 still copies the list or block into the GP0 stream in one store
and clears CHCR busy. GPUSTAT bit 26 stays clear for 96 cycles per
submitted word. `DrawSync` tests that bit and, while it is clear,
calls `0x80088b30`. The disc-free test submits one packet, reads a
clear bit, then sees the bit return after that delay. See
[GPU status bit 26](vsync-ports.md#gpu-status-bit-26) and
[native-host-vsync.md](native-host-vsync.md).
