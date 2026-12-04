# Native StCdInterrupt

`StGetNext` at `0x800848cc` is 184 bytes. It forms a 32-byte ring slot
from the base at `0x800e1c50` plus the index at `0x800e1c3c` shifted
by 5. The slot halfword must be 2 before it stores the data and header
pointers. Any other value returns 1. The data pointer is the ring base
plus the sector count at `0x800e1c54` shifted by 5, plus the index
times 2016.

With `AM3D_RECOMP_BOOT_STEPS=200000000`, cold entry after native
`ReadS` hits the step cap at `0x80084934` inside that wait. `CdGetSector`
stays at 273 calls from LBA 20497. The movie ring does not use that
copy.

`StCdInterrupt` at `0x800849ac` is the tagged libcd body. It is 2332
bytes. The GAME site at `0x8007b69c` is the ready-callback
registration, not the fill. The handler calls `CD_ready` at
`0x80081a20`, copies eight words through `0x800852c8`, and starts DMA
channel 3 through `0x800852f4`. After the DMA it checks the copied
halfword against `0x160`, the STR video type. See
[movie files](../../formats/movie.md).

`CD_ready` at `0x80082828` is also tagged libcd. It always samples
`VSync(-1)` and then polls the drive. Original `StCdInterrupt` re-reads
that cause. It does not use the `a0` interrupt code from
`CdReadyCallback`. Native `ReadS` currently delivers `CdlDataReady`
through the callback slot at `0x800b5fb4`. That is not enough for this
handler until `CD_ready` or a native `StCdInterrupt` body fills the
ring.
