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

The count is a host stand-in, not a retail trace. There is no captured timer value in the fixture. Two loads return the same low 16 bits. After the second load the count increases by 1 and wraps at `0x10000`. The first pair is 0 and 0, so this `bne` leaves once. The stand-in then holds 1. Eight loads in one wait succeed. The ninth stops with `timer-cap` and does not spin the translator.

The read count belongs to one wait. `bne` at `0x800854d8` falls through at `0x800854e0` when the two samples match. When `VSync` then returns, the count goes back to 0. The next `VSync` does not spend the reads from the wait that already returned. A wait whose two samples never match does not return, and the ninth load of that wait still stops. The cap stays 8.

The direct caller of `VSync` is the frame that contains the `jal`. `0x80088afc` and `0x80088b30` each call it once and return. A loop in the caller of those functions enters the same direct caller again. After four returns of that direct caller, while the outer frame has not returned, the run stops with `vsync-loop`. A later call from a different frame starts the count again.

## This continuation

The same full image ran again. `VSync` returned. `timer_reads=2` and `timer=0x00000001`. No store wrote `0x1f801810` or `0x1f801814`. The next load is `lw` at `0x80088a38` of `0x1f8010a8`, from the pointer at `0x800b76dc`.

## DMA2 CHCR `0x1f8010a8`

`0x1f8010a8` is DMA channel 2 (GPU) CHCR. The [DMA channel control](https://psx-spx.consoledev.net/dmachannels/) bit 24 is start/busy: 0 means stopped or completed, and 1 means start or busy. A word load returns the stored word. Nothing in this run stored the register, so the word is 0 and bit 24 is clear. `lui` at `0x80088a3c` loads `0x01000000`. `and` at `0x80088a40` keeps that bit. `bne` at `0x80088a44` branches to `0x80088a1c` while the bit is set. Bit 24 clear falls through. The busy loop exited.

A word store is accepted. If that store sets bit 24, later reads return the stored word, so the bit stays set. Eight busy reads succeed. The ninth stops with `dma-cap` and does not spin. The check is the address, not `pc` `0x80088a38`. The store does not clear bit 24 and does not transfer the block. Word loads and stores of MADR `0x1f8010a0` and BCR `0x1f8010a4` are below. A word load of `0x1f80109c` still stops. A byte or halfword of MADR or BCR still stops. The access does not complete as 0.

## GPU status bit 26

After the busy test, `lw` at `0x80088a50` loads the pointer at `0x800b76d0`. That word is `0x1f801814`. `lw` at `0x80088a58` reads it. `lui` at `0x80088a5c` loads `0x04000000`. `and` at `0x80088a60` keeps that bit. `beq` at `0x80088a64` branches to `0x80088a1c` when the result is 0. The delay slot writes 0 to `v0`.

The [GPU status register](https://psx-spx.consoledev.net/graphicsprocessingunitgpu/#gpu-status-register) calls bit 26 ready to receive a command word (0 = no, 1 = ready). The published note says the bit is set when the GPU wants a command, and clear when it wants parameters or is busy executing. The status word is a host stand-in, not a retail capture. No command has been stored, so the idle GPU is ready and bit 26 is set. The `and` result is `0x04000000`. `beq` at `0x80088a64` falls through. The delay slot still writes 0 to `v0`. `j` at `0x80088a6c` goes to the epilogue at `0x80088aec`. A word store to `0x1f801814` does not change the status word and is not decoded as a command. There is no command FIFO.

The other side, `0x80088a1c`, calls `0x80088b30`. That function calls `VSync` with `a0` -1. This run does not take that side. `0x80088b30` is not entered. `timer_reads` stays 2.

A later DMA2 or GP0 submit copies the words immediately and still
clears CHCR busy. Bit 26 stays clear for 96 cycles per submitted word
so this `beq` can take `0x80088b30`. See
[native-gpu-block-dma.md](native-gpu-block-dma.md).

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

## Linked-list DMA start

CHCR bits 9-10 are the sync mode. Value 2 is linked-list mode. `0x01000401` has bit 0 set, bit 10 set, and bit 24 set, so the mode is 2. BCR is unused in that mode.

A word store that sets bit 24 in linked-list mode reads one header word when MADR points at a word inside the 2MB image. The physical address is the low 29 bits. The address is word-aligned, and the word sits inside the 2MB image. The read does not follow the next pointer. It does not write `0x1f801810`. Bit 24 is then clear. That clear is a host completion. It is not a retail transfer and it is not a decoded primitive. A later word read of CHCR returns the stored word with bit 24 clear.

A linked-list store whose MADR is outside the image, or is not a word address, leaves bit 24 set. Sync mode 1 stays busy. The probe stores `0x01000201` and reads CHCR eight times. The ninth read stops with `dma-cap`. Modes other than linked list take that same busy path.

The host probe writes `0x800e160c` to MADR and fills that word with `0xa3a2a1a0`. The CHCR store `0x01000401` records that header and a later read returns `0x00000401`. The 64 bytes stay in place. `gpu_data` does not increase. The same header is read through MADR `0xa00e160c`, and that read also returns `0x00000401`. MADR `0x80200000` and MADR `0x800e160d` leave the stored `0x01000401` in place. The header word stays `0xa3a2a1a0`.

## This continuation

RAM and scratch were not recaptured. The store in `0x800882c4` still writes MADR `0x800e160c`, BCR 0, and CHCR `0x01000401`. The header word at `0x800e160c` is `0x06ffffff`. Bit 24 is cleared. A later read of CHCR returns `0x00000401`. `busy_reads` stays 0. No store writes `0x1f801810`. `gpu_data` stays 0. `gpu_ctrl` is still 5 at this point.

`0x800882c4` returns. The next `SetIntrMask` stores 0 again. `jal` at `0x80024fcc` enters `0x8007c19c` and returns. `jal` at `0x80024fd8` enters `0x8007c11c`. `jal` at `0x8007c134` calls `DrawSync` with `a0` 0. `jal` at `0x800889d0` enters `0x80088afc`, which calls `VSync`. `timer_reads` becomes 6. `lw` at `0x80088a38` reads CHCR. Bit 24 is clear, so `bne` at `0x80088a44` falls through. The ready check falls through. `DrawSync` returns. `0x80088b30` is not entered.

`lw` at `0x8007c13c` loads `gp+12`. The word is not 0, so `beq` at `0x8007c144` is not taken. `jal` at `0x8007c150` calls `DrawSyncCallback` (`0x800864d0`). That call returns. `jal` at `0x8007c160` calls `DrawOTag` (`0x80086bbc`).

The same run then enters `DMACallback` (`0x8008572c`), `0x80086148`, `0x80088610`, `0x8007c00c`, `0x80022dc0`, `0x8007c03c`, and `ClearOTagR` (`0x80086ab4`). A later linked-list start uses MADR `0x800ccd14`. Its header word is `0x000e7e28`. Bit 24 is clear again. `gpu_ctrl` is 6. `gpu_data` stays 0.

`jalr` at `0x80086b10` enters `0x80087a80`. `lui` at `0x80087a8c` and `lw` at `0x80087a90` load the pointer at `0x800b76ec`. The image word is `0x1f8010f0`. `lw` at `0x80087a9c` reads that address and stops. The load does not complete as 0. [call-800834dc.md](call-800834dc.md) records that this word is not stated.

Entered 100. 802 calls return. `FUN_800216e0` had already returned. `DrawSync` returned. `DrawOTag` was entered. `sp` is `0x80010b44`. There are 2699 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b58`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. CHCR is `0x00000401`. MADR is `0x800ccd14`. BCR is 0. The recorded header is `0x000e7e28`. `busy_reads` stays 0. `timer_reads=8` and `timer=0x00000004`. The timer cap is not the stop. `mask_reads=6` and `mask_stores=6`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x80087a9c 0x1f8010f0 lw`. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=100 returned=1 stop=lw why=unimplemented target=0x1f8010f0 pc=0x80087a9c planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b44 stores=2699 store=0x80010b48 last=0x80010b58 scratch=1 back=802 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=8 timer=0x00000004 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses keep `0x8007c19c` and `0x8007c11c`. `0x80088b30` stays out. The new addresses are `0x800864d0`, `0x80086bbc`, `0x8008572c`, `0x80086148`, `0x80088610`, `0x8007c00c`, `0x80022dc0`, `0x8007c03c`, `0x80086ab4`, and `0x80087a80`.

The next gap is that `lw` of `0x1f8010f0`. The data port `0x1f801810` was not stored.

## DMA control `0x1f8010f0`

`0x1f8010f0` is the DMA control register. The [DMA channels](https://psx-spx.consoledev.net/dmachannels/) page names it DPCR. Bit 27 is the published DMA6 (OTC) master enable. `0x08000000` is that bit.

`lui` at `0x80087a8c` and `lw` at `0x80087a90` load the pointer at `0x800b76ec`. The image word is `0x1f8010f0`. `lw` at `0x80087a9c` reads it. `lui` at `0x80087aa0` loads `0x08000000`. `or` at `0x80087aa4` sets that bit. `sw` at `0x80087aa8` writes the result.

There is no captured value. The first word read is 0. That 0 is an uncaptured stand-in. This sequence stores `0x08000000`. A later word read returns the stored word. The `0xbf8010f0` mirror sees the same word.

A byte load, a halfword load, a byte store, and a halfword store still stop. The stored word stays. A word load of `0x1f8010f4` still stops. The store does not set an IRQ flag and does not call a handler. The check is the address and the width. It is not `pc` `0x80087a9c`.

## This continuation

RAM and scratch were not recaptured. `lw` at `0x80087a9c` reads 0. `sw` at `0x80087aa8` stores `0x08000000`. The next store is `sw` at `0x80087ab8`. It writes 0 through the pointer at `0x800b76e8`. The image word is `0x1f8010e8`, DMA channel 6 CHCR. The store stops. The header at `0x800e160c` is still `0x06ffffff`. Those six command words stay unsent. No store writes the GPU data port `0x1f801810`.

Entered 100. 802 calls return. `FUN_800216e0` had already returned. `DrawSync` returned. `DrawOTag` was entered. `sp` is `0x80010b44`. There are 2700 stores. The first is still the saved return address at `0x80010b48`. The last is `0x1f8010f0`. Six stores write the control port `0x1f801814`. CHCR is `0x00000401`. MADR is `0x800ccd14`. BCR is 0. The recorded header is `0x000e7e28`. The DMA control word is `0x08000000`. `busy_reads` stays 0. `timer_reads=8` and `timer=0x00000004`. The timer cap is not the stop. `mask_reads=6` and `mask_stores=6`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x80087ab8 0x1f8010e8 sw`. `0x80087a9c 0x1f8010f0 lw` is absent.

`step image pass entered=100 returned=1 stop=sw why=unimplemented target=0x1f8010e8 pc=0x80087ab8 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b44 stores=2700 store=0x80010b48 last=0x1f8010f0 scratch=1 back=802 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=8 timer=0x00000004 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses stay as they were. `0x80087a80` stays entered. `0x80088b30` stays out.

The next gap is that `sw` of `0x1f8010e8`. The data port `0x1f801810` was not stored.

## DMA6 OTC `0x1f8010e0`, `0x1f8010e4`, and `0x1f8010e8`

`0x1f8010e0` is DMA channel 6 (OTC) MADR. `0x1f8010e4` is BCR. `0x1f8010e8` is CHCR. The [DMA channels](https://psx-spx.consoledev.net/dmachannels/) page names channel 6 the OTC. Bit 24 of CHCR is start/busy.

`lui` at `0x80087aac` and `lw` at `0x80087ab0` load the pointer at `0x800b76e8`. The image word is `0x1f8010e8`. `sw` at `0x80087ab8` stores 0. A word store of 0 leaves CHCR at 0.

`sw` at `0x80087ad0` stores the address formed at `0x80087acc` through the pointer at `0x800b76e0`. That pointer is `0x1f8010e0`. The stored word is `0x800ca914`. `sw` at `0x80087ae0` stores `s0` through the pointer at `0x800b76e4`. That pointer is `0x1f8010e4`. The stored word is `0x00000900`.

`lui` at `0x80087adc` loads `0x11000000`. `or` at `0x80087aec` makes `0x11000002`. `jal` at `0x80087af0` calls `0x80088afc`. The delay `sw` at `0x80087af4` stores that word at CHCR. The word sets bit 24. The host records `0x11000002`, then clears bit 24. A later read returns `0x10000002`. The clear writes no ordering-table links and changes no main RAM. The `0xbf8010e0`, `0xbf8010e4`, and `0xbf8010e8` mirrors see the same words.

A byte load, a halfword load, a byte store, and a halfword store of these three addresses still stop. The stored word stays. A word load of `0x1f8010ec` still stops. The check is the address and the width. It is not `pc` `0x80087ab8`. DMA2 CHCR, MADR, and BCR stay on their own words. The store does not write `0x1f801810`.

## This continuation

RAM and scratch were not recaptured. The store of 0 at `0x80087ab8` completes. MADR becomes `0x800ca914` and BCR becomes `0x00000900`. The start word is `0x11000002`. Bit 24 is cleared, so the readable CHCR is `0x10000002`. `otc_ram` stays 0. The header at `0x800e160c` stays `0x06ffffff`. Those six command words stay unsent. `gpu_data` stays 0. `gpu_ctrl` stays 6.

`0x80088afc` calls `VSync` with `a0` -1. The delay slot at `0x80088b08` stores that -1. Eight timer reads have already completed. `lw` at `0x800854c0` is the next read and stops. The call does not return. `lw` at `0x80087b04` does not run, so the bit 24 test at `0x80087b10` does not run. `0x80088b30` is not entered.

Entered 100. 802 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `sp` is `0x80010b04`. There are 2708 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b1c`. Six stores write the control port `0x1f801814`. DMA2 CHCR is `0x00000401`. DMA2 MADR is `0x800ccd14`. DMA2 BCR is 0. The recorded header is `0x000e7e28`. The DMA control word is `0x08000000`. `busy_reads` stays 0. `timer_reads=8` and `timer=0x00000004`. `mask_reads=6` and `mask_stores=6`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x800854c0 0x1f801110 lw`. `0x80087ab8 0x1f8010e8 sw` is absent. `0x80087a9c 0x1f8010f0 lw` is absent.

`step image pass entered=100 returned=1 stop=lw why=timer-cap target=0x1f801110 pc=0x800854c0 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b04 stores=2708 store=0x80010b48 last=0x80010b1c scratch=1 back=802 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=8 timer=0x00000004 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses stay as they were. `0x80087a80` stays entered. `0x80088b30` stays out.

The next gap is that timer read. The OTC start is recorded and bit 24 is clear, and `VSync` inside `0x80088afc` stops before the call returns. The data port `0x1f801810` was not stored.

## Timer budget after a returned wait

The read count is no longer one budget for the whole run. `bne` at `0x800854d8` falls through at `0x800854e0` when the two samples match. When `VSync` returns after that, the count goes back to 0. The next `VSync` does not spend those reads. A wait whose two samples never match does not return, and the ninth load of that one sequence still stops. The cap stays 8.

`0x80088afc` and `0x80088b30` each call `VSync` once and return. If the same one of those callers is entered again while its caller is still in the frame, the run stops after four of those returns, with `why=vsync-loop`. That is the bound for a busy loop. It is not a higher timer cap.

## This continuation

RAM and scratch were not recaptured. `jal` at `0x80087af0` calls `0x80088afc`. `jal` at `0x80088b04` calls `VSync` with `a0` -1. The two timer reads match, `bne` at `0x800854d8` falls through, and `VSync` returns. The count is then 0. The stand-in holds `0x00000005`, one step past the previous four completed waits. `0x80088afc` returns.

`lw` at `0x80087b04` reads DMA6 CHCR. The word is `0x10000002`. Bit 24 is clear, so `beq` at `0x80087b10` goes to the epilogue. `0x80088b30` is not entered. `0x80087a80` returns. `ClearOTagR` returns.

`jal` at `0x80023e24` enters `0x8007c25c`. `jal` at `0x80023e2c` enters `0x800644a8`. `jal` at `0x80023e44` enters `0x80064d6c`. `bne` at `0x80023e54` is taken. `0x8001be8c` is not entered. `jal` at `0x80023ea8` enters `0x80057794`. `0x80012318` calls `0x8006eaac`.

The cop2 word at `0x8006eaf0` is `0x4b98003d`. The low 6 bits are `0x3d`, the published GPF command. `sf` is set. The runtime handles command `0x01`, `0x06`, `0x12`, and `0x1e`. This command stops. `mtc2` at `0x8006ead8` through `0x8006eae4` already wrote `t7`, `t0`, `t1`, and `t2` to cop2 registers 8 through 11.

Entered 113. 821 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010aec`. There are 2830 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010afc`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. DMA2 CHCR is `0x00000401`. DMA2 MADR is `0x800ccd14`. DMA2 BCR is 0. The recorded header is `0x000e7e28`. The DMA control word is `0x08000000`. DMA6 CHCR is `0x10000002`. `busy_reads` stays 0. `timer_reads=0` and `timer=0x00000005`. `mask_reads=6` and `mask_stores=6`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x8006eaf0 0x4b98003d cop`. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=113 returned=1 stop=cop why=unsupported-cop target=0x4b98003d pc=0x8006eaf0 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010aec stores=2830 store=0x80010b48 last=0x80010afc scratch=1 back=821 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8007c25c`, `0x800644a8`, `0x80064d6c`, `0x80094fe0`, `0x80097c04`, `0x8006471c`, `0x800645a8`, `0x80057794`, `0x8003291c`, `0x80034050`, `0x8004232c`, `0x80012318`, and `0x8006eaac` after the previous 100. `0x80088b30` stays out.

The next gap is that GPF command. The data port `0x1f801810` was not stored.

## Linked-list payload delivery

The transfer started at `0x80088304` (the delay slot of the return in
`0x800882c4`) reaches the same ordering-table reader used by the native
menu submission. The reader checks each link and its payload size.
It collects the list in order and rejects cycles before publishing
any words. The pilot appends accepted DMA words to the GP0 stream and
clears CHCR bit 24. Direct stores to GP0 use the same stream.

The captured Alpine image submits two complete lists. MADR
`0x800e160c` has one tag and six words. MADR `0x800ccd14` has 3286 tags
and 8958 words, including the packet at `0x800f18cc`. Both end at
`0x00ffffff`. The replay reports 8964 GP0 words. The synthetic check
compares each delivered word and verifies that a cycle leaves the
stream unchanged and CHCR busy. The native menu submission reuses
the reader and its existing display checks. Alpine's packet bytes
still need a retail differential and presentation through the host.

## Ordering-table clear on reuse

The observed start word `0x11000002` at `0x80087af4` clears backward
from the programmed MADR. Each word links to the preceding physical
address. The final word is `0x00ffffff`. The bounded host service uses
the DMA6 enable and the low half of BCR. It makes the cleared table
readable from guest RAM before returning. The register shadow still
uses the pilot's existing control-bit timing.
[PSX-SPX DMA channels](https://psx-spx.consoledev.net/dmachannels/)

Before the clear, the later GPU submission at `0x800ca914` visited two
tags and looped at `0x00105ff4`. The replay now clears two tables of
2304 entries each. The later GPU submission completes and the replay
collects 13285 GP0 words. The first divergence in the retained retail
call sequence remains the culling decision in `0x800278ec`.
[Render culling after RTPT](boundary-compare.md#render-culling-after-rtpt)

The host test checks all 16 words of a synthetic reverse table,
its terminator, and sentinel words on both sides. It also checks the
mirrored channel registers and the unchanged GP0 word count during
the clear.
