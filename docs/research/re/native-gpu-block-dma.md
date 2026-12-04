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

The next cold run passes the GPU wait, native `DecDCTReset`,
`ReadS`, `StCdInterrupt`, and MDEC output DMA. It then stops in
`StUnSetRing` at `0x800845d4` writing CD index `0x1f801800`.
The GPU stream has yet to be presented and compared against a
retail screen.
