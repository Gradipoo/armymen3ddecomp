# Native MDEC output DMA

`DecDCTout` at `0x80090f7c` calls the helper at `0x800911dc`. That
helper enables DPCR `0x88`, stores the destination in DMA1 MADR,
programs BCR as `(word_count >> 5) << 16 | 0x20`, and starts CHCR
`0x01000200`: busy, block sync, and to RAM. See
[DMA registers](https://psx-spx.consoledev.net/dmachannels/#dma-registers).

The native DMA1 store fills that destination, advances MADR, clears
the remaining block count and busy bit, and signals DMA IRQ 1.
`am3d_poll_interrupts` drains any DICR completion flag through
`startIntrDMA` at `0x80085fc8`, so the callback registered by
`DecDCToutCallback` at `0x80091038` can run. Quantizer decode remains
open.

The disc-free test checks a four-word fill, a rejected from-RAM
start, and a rejected transfer past the guest image. With
`AM3D_RECOMP_BOOT_STEPS=200000000`, the owner-disc probe leaves the
wait at `0x8007bf04` and stops on `sb` to `0x1f801800` at `0x800845d4`
after 107,584,232 steps. That store sits in `StUnSetRing` at
`0x8008457c`. `CdGetSector` stays at 273 calls from LBA 20497.
Native `StUnSetRing` now leaves that store. See
[native StUnSetRing](native-st-unset-ring.md).
