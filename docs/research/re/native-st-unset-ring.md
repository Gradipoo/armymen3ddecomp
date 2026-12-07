# Native StUnSetRing

`StUnSetRing` at `0x8008457c` is 128 bytes. It enters a critical
section, then branches on the word at `0x800b5fd0`. When that word is
1 it stores 0 at `0x800e1c94` through `0x80084610` and calls
`DsDataCallback` with 0. Otherwise it calls `CdDataCallback` and
`CdReadyCallback` with 0. Both sides then store 0 through the pointers
at `0x800b6328` and `0x800b6334`, which hold CD index `0x1f801800` and
CD interrupt enable `0x1f801803`.

The native body does the RAM stores and skips those ports. The movie
closer at `0x8007b854` restores the previous SDK callbacks after the
return. See
[CD-ROM registers](https://psx-spx.consoledev.net/cdromdrive/#cd-rom-register-summary).

The disc-free test checks both slots. With
`AM3D_RECOMP_BOOT_STEPS=200000000`, the owner-disc probe leaves
`StUnSetRing` and stops on `jalr` `0x8007728c` from `0x80062f04` after
110,975,159 steps. That site sits in `FUN_80062e8c`. `CdGetSector` is
274 calls from LBA 20497.
