# Native StCdInterrupt

`StGetNext` at `0x800848cc` is 184 bytes. It forms a 32-byte ring slot
from the base at `0x800e1c50` plus the index at `0x800e1c3c` shifted
by 5. The slot halfword must be 2 before it stores the data and header
pointers. Any other value returns 1. The data pointer is the ring base
plus the sector count at `0x800e1c54` shifted by 5, plus the index
times 2016.

Native `StCdInterrupt` copies 32 user bytes into that slot and 2016
bytes into the data area from offset 24 of the pending raw sector. It
then stores 2 in the slot halfword and advances the write index at
`0x800e1c34`. `ReadS` INT1 calls this fill when the ring base is set.
The GAME jal at `0x8007b69c` hits the same body.

The disc-free test plants a two-slot ring, issues `ReadS`, and checks
the ready halfword plus one payload byte. With
`AM3D_RECOMP_BOOT_STEPS=200000000`, the owner-disc probe leaves
`StGetNext` and hits the step cap at `0x8007bf04` after 200,000,001
instructions. That loop waits while bit `0x8` stays set in the word at
`0x800e181c`. `DecDCTin` at `0x80090f00` set the bit. `CdGetSector`
stays at 273 calls from LBA 20497.

Native DMA1 output completion now lets `DecDCToutCallback` at
`0x80091038` leave that wait. See
[native MDEC output](native-mdec-output.md).
