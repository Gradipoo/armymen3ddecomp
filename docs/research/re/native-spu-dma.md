# Native SPU DMA

`_spu_Fw` at `0x80092b18` calls `_spu_t` at `0x80092898` with mode 2,
then 1, then 3. Mode 1 writes SPUCNT transfer bits `0x20`. Mode 3
programs DMA4 MADR, BCR `(word_count >> 6) << 16 | 0x10`, and CHCR
`0x01000201`. See
[SPU DMA](https://psx-spx.consoledev.net/soundprocessingunitspu/).

The native device accepts DMA write and read modes on SPUCNT. It still
rejects IRQ enable bit `0x40`. DMA4 copies 32-bit RAM words into SPU
RAM as halfword pairs from the current transfer address, and the
reverse for CHCR `0x01000200`. Helpers `0x80092d7c` and `0x80092da4`
enable DPCR bit 19 and skip SPU delay `0x1f801014`.

The disc-free test checks a two-word copy both ways and a rejected IRQ
bit. With `AM3D_RECOMP_BOOT_STEPS=200000000`, the owner-disc probe
leaves `_spu_t` after this service.
