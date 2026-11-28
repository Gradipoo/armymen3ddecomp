# VSync hardware ports

`VSync` at `0x8008549c` reads two addresses in the hardware page `0x1f801000` through `0x1f801fff`. That page is I/O. It is not the 2MB image and it is not the scratchpad. A load or store of any other address in the page stops. The access does not complete as 0.

The call at `0x80088b04` is `VSync`. The delay slot sets `a0` to -1.

## GPU status `0x1f801814`

`lui` at `0x8008549c` and `lw` at `0x800854a0` load `v0` from `0x800b63f0`. The image word is `0x1f801814`. `lw` at `0x800854bc` reads `0(v0)`.

The returned word is `0x84000000`. That is a host stand-in, not a retail capture. Bit 31 is the published even/odd field in interlace mode (1 = odd). Bit 26 is the published ready-to-receive-command flag. No command has been stored, so the idle GPU is ready and that bit is set. Bit 22, vertical interlace, stays clear. A word store to this address is counted as a GPU control write. The store does not change the status word and is not decoded as a command.

This load has to return before the timer sample. `bne` at `0x800854d8` compares the two timer reads and does not test the status word. Mode -1 does not reach `and` at `0x8008557c`, which tests bit 22 of the saved sample, or the bit 31 compare that follows when that bit is set. There is no command FIFO.

## Timer 1 count `0x1f801110`

`lui` at `0x800854a4` and `lw` at `0x800854a8` load `a1` from `0x800b63f4`. The image word is `0x1f801110`.

`lw` at `0x800854c0` reads the count. `sw` at `0x800854c8` stores that word at `16(sp)`. `lw` at `0x800854cc` reloads it into `v1`. `lw` at `0x800854d0` reads the count again into `v0`. `bne` at `0x800854d8` is `bne v1, v0, 0x800854c0`. The branch goes back to the first read while the two values differ. It falls through when they match.

The count is a host stand-in, not a retail trace. There is no captured timer value in the fixture. Two loads return the same low 16 bits. After the second load the count increases by 1 and wraps at `0x10000`. The first pair is 0 and 0, so this `bne` leaves once. The stand-in then holds 1. A ninth load stops with `timer-cap` and does not spin the translator.

## This continuation

The same full image ran again. `VSync` returned. `timer_reads=2` and `timer=0x00000001`. No store wrote `0x1f801810` or `0x1f801814`. The next load is `lw` at `0x80088a38` of `0x1f8010a8`, from the pointer at `0x800b76dc`.

## DMA2 CHCR `0x1f8010a8`

`0x1f8010a8` is DMA channel 2 (GPU) CHCR. The [DMA channel control](https://psx-spx.consoledev.net/dmachannels/) bit 24 is start/busy: 0 means stopped or completed, and 1 means start or busy. A word load returns the stored word. Nothing in this run stored the register, so the word is 0 and bit 24 is clear. `lui` at `0x80088a3c` loads `0x01000000`. `and` at `0x80088a40` keeps that bit. `bne` at `0x80088a44` branches to `0x80088a1c` while the bit is set. Bit 24 clear falls through. The busy loop exited.

A word store is accepted. If that store sets bit 24, later reads return the stored word, so the bit stays set. Eight busy reads succeed. The ninth stops with `dma-cap` and does not spin. The check is the address, not `pc` `0x80088a38`. The store does not clear bit 24 and does not transfer the block. Word loads and stores of MADR `0x1f8010a0` and BCR `0x1f8010a4` are below. A word load of `0x1f80109c` still stops. A byte or halfword of MADR or BCR still stops. The access does not complete as 0.

## GPU status bit 26

After the busy test, `lw` at `0x80088a50` loads the pointer at `0x800b76d0`. That word is `0x1f801814`. `lw` at `0x80088a58` reads it. `lui` at `0x80088a5c` loads `0x04000000`. `and` at `0x80088a60` keeps that bit. `beq` at `0x80088a64` branches to `0x80088a1c` when the result is 0. The delay slot writes 0 to `v0`.

The [GPU status register](https://psx-spx.consoledev.net/graphicsprocessingunitgpu/#gpu-status-register) calls bit 26 ready to receive a command word (0 = no, 1 = ready). The published note says the bit is set when the GPU wants a command, and clear when it wants parameters or is busy executing. The status word is a host stand-in, not a retail capture. No command has been stored, so the idle GPU is ready and bit 26 is set. The `and` result is `0x04000000`. `beq` at `0x80088a64` falls through. The delay slot still writes 0 to `v0`. `j` at `0x80088a6c` goes to the epilogue at `0x80088aec`. A word store to `0x1f801814` does not change the status word and is not decoded as a command. There is no command FIFO.

The other side, `0x80088a1c`, calls `0x80088b30`. That function calls `VSync` with `a0` -1. This run does not take that side. `0x80088b30` is not entered. `timer_reads` stays 2.

## Interrupt mask `0x1f801074`

`SetIntrMask` at `0x80085848` is 24 bytes. `lui` at `0x80085848` and `lw` at `0x8008584c` load `v1` from `0x800b74f0`. The image word is `0x1f801074`. That address is I_MASK, the interrupt mask. `nop` is at `0x80085850`. `lhu` at `0x80085854` reads the old halfword into `v0`. `jr ra` at `0x80085858` returns. The delay slot `sh` at `0x8008585c` stores `a0` at the same address.

No retail mask was captured. A halfword load returns the low 16 bits held for this address. The first read is 0. That 0 is an uncaptured stand-in. It is not a retail mask. A halfword store replaces those bits. A later halfword read returns the stored halfword. `lhu` zero-extends. `lh` sign-extends. The same halfword is visible through the `0xbf801074` mirror.

A word load, a word store, a byte load, and a byte store of `0x1f801074` still stop. The access does not complete as 0. A halfword of any other address in the hardware page still stops. `0x1f801070` is one of those. The check is the address and the width. It is not `pc` `0x80085854`. `mask_reads` and `mask_stores` are separate from `gpu_data` and `gpu_ctrl`.

## DMA2 MADR `0x1f8010a0` and BCR `0x1f8010a4`

`0x1f8010a0` is DMA channel 2 (GPU) MADR, the base address. `0x1f8010a4` is BCR, the block control. The same [DMA channel](https://psx-spx.consoledev.net/dmachannels/) page names both. A word store remembers the whole word. A later word read returns that word. The `0xbf8010a0` and `0xbf8010a4` mirrors see the same words. Nothing has been stored yet, so the first read is 0.

The store does not read the bytes at the stored address and does not copy them. A host probe writes `0x800e160c` to MADR, then a non-zero BCR, then CHCR `0x01000401`. The bytes at `0x800e160c` stay in place, the rest of the 2MB image stays in place, and `gpu_data` does not increase. CHCR bit 24 stays set. No block is transferred.

A byte load, a halfword load, a byte store, and a halfword store of either address still stop. The stored word stays. The check is the address and the width. It is not `pc` `0x800882e4`. A word load of `0x1f80109c` still stops.

## This continuation

RAM and scratch were not recaptured. `sw` at `0x800882d4` stores `0x04000002` at `0x1f801814`. That is the fifth GPU control store. `sw` at `0x800882e4` stores `a0` at `0x1f8010a0`. `a0` is `0x800e160c`. `sw` at `0x800882f4` stores 0 at `0x1f8010a4`. The delay of `jr` at `0x80088304` stores `0x01000401` at `0x1f8010a8`. That word sets bit 24. No bytes were copied from `0x800e160c`. `gpu_data` stays 0. Bit 24 stays set. The busy cap is eight reads. This run completes two. `busy_reads=2`. The ninth busy read does not run.

`0x800882c4` returns. `SetIntrMask` runs again. The earlier call stored its return, 0, at `0x800b76f8`. This call loads that 0, so it stores 0 as well. `mask_reads=2` and `mask_stores=2`. `mask` stays 0. That 0 is still the uncaptured stand-in, not a retail mask.

`jal` at `0x80024fcc` enters `0x8007c19c`. `sw` at `0x8007c19c` stores `a0` at `gp+12`. `jr ra` returns. `jal` at `0x80024fd8` enters `0x8007c11c`, which calls `DrawSync`. `lw` at `0x80088a38` reads CHCR. Bit 24 is set, so `bne` at `0x80088a44` goes to `0x80088a1c`. `jal` there enters `0x80088b30`. `jal` at `0x80088b38` calls `VSync`. The delay slot sets `a0` to -1. A completed call returns 0, so `bne` at `0x80088a24` is not taken and the busy test runs again. The next timer read stops. `timer_reads=8` and `timer=0x00000004`. `DrawSync` does not return. `DrawOTag` at `0x80086bbc` is not entered.

Entered 91. 784 calls return. `FUN_800216e0` had already returned. `VSync` had already returned once. `sp` is `0x80010b04`. There are 2643 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b1c`. No store writes the GPU data port `0x1f801810`. Five stores write the control port `0x1f801814`. CHCR is `0x01000401`. MADR is `0x800e160c`. BCR is 0. The line in `build/recomp-pilot/unresolved.txt` is `0x800854c0 0x1f801110 lw`. `0x800882e4 0x1f8010a0 sw` is absent.

`step image pass entered=91 returned=1 stop=lw why=timer-cap target=0x1f801110 pc=0x800854c0 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b04 stores=2643 store=0x80010b48 last=0x80010b1c scratch=1 back=784 bug=0 gpu_data=0 gpu_ctrl=5 timer_reads=8 timer=0x00000004 chcr=0x01000401 madr=0x800e160c bcr=0x00000000 busy_reads=2 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=2 mask_stores=2 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8007c19c`, `0x8007c11c`, and `0x80088b30` after the previous 88. `0x800882c4` returns.

The next gap is that timer read. CHCR bit 24 stays set, so the ready check does not fall through. The wait calls `VSync`, and the timer cap stops it before the DMA busy cap. The data port `0x1f801810` was not stored.
