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

A word store is accepted. If that store sets bit 24, later reads return the stored word, so the bit stays set. Eight busy reads succeed. The ninth stops with `dma-cap` and does not spin. The check is the address, not `pc` `0x80088a38`. A load or store of any other address in the hardware page still stops. The access does not complete as 0. Neighbor `0x1f8010a0` is one of those.

## GPU status bit 26

After the busy test, `lw` at `0x80088a50` loads the pointer at `0x800b76d0`. That word is `0x1f801814`. `lw` at `0x80088a58` reads it. `lui` at `0x80088a5c` loads `0x04000000`. `and` at `0x80088a60` keeps that bit. `beq` at `0x80088a64` branches to `0x80088a1c` when the result is 0. The delay slot writes 0 to `v0`.

The [GPU status register](https://psx-spx.consoledev.net/graphicsprocessingunitgpu/#gpu-status-register) calls bit 26 ready to receive a command word (0 = no, 1 = ready). The published note says the bit is set when the GPU wants a command, and clear when it wants parameters or is busy executing. The status word is a host stand-in, not a retail capture. No command has been stored, so the idle GPU is ready and bit 26 is set. The `and` result is `0x04000000`. `beq` at `0x80088a64` falls through. The delay slot still writes 0 to `v0`. `j` at `0x80088a6c` goes to the epilogue at `0x80088aec`. A word store to `0x1f801814` does not change the status word and is not decoded as a command. There is no command FIFO.

The other side, `0x80088a1c`, calls `0x80088b30`. That function calls `VSync` with `a0` -1. This run does not take that side. `0x80088b30` is not entered. `timer_reads` stays 2.

## Interrupt mask `0x1f801074`

`SetIntrMask` at `0x80085848` is 24 bytes. `lui` at `0x80085848` and `lw` at `0x8008584c` load `v1` from `0x800b74f0`. The image word is `0x1f801074`. That address is I_MASK, the interrupt mask. `nop` is at `0x80085850`. `lhu` at `0x80085854` reads the old halfword into `v0`. `jr ra` at `0x80085858` returns. The delay slot `sh` at `0x8008585c` stores `a0` at the same address.

No retail mask was captured. A halfword load returns the low 16 bits held for this address. The first read is 0. That 0 is an uncaptured stand-in. It is not a retail mask. A halfword store replaces those bits. A later halfword read returns the stored halfword. `lhu` zero-extends. `lh` sign-extends. The same halfword is visible through the `0xbf801074` mirror.

A word load, a word store, a byte load, and a byte store of `0x1f801074` still stop. The access does not complete as 0. A halfword of any other address in the hardware page still stops. `0x1f801070` is one of those. The check is the address and the width. It is not `pc` `0x80085854`. `mask_reads` and `mask_stores` are separate from `gpu_data` and `gpu_ctrl`.

## This continuation

RAM and scratch were not recaptured. `jal` at `0x800883cc` calls `SetIntrMask`. The delay slot is `addu a0, zero, zero`, so `a0` is 0. `ra` is `0x800883d4`. The halfword read is 0. The halfword store writes 0. `mask_reads=1` and `mask_stores=1`. The written 0 is that argument. It is not a captured retail mask. `SetIntrMask` returns.

`jalr` at `0x80088464` enters `0x800882c4`. `sw` at `0x800882d4` stores `0x04000002` through the pointer at `0x800b76d0`, which is `0x1f801814`. That is the fifth GPU control store. `sw` at `0x800882e4` then stores `a0` through the pointer at `0x800b76d4`. That word is `0x1f8010a0`. The store stops. It does not complete. No store writes the GPU data port `0x1f801810`. `gpu_data=0` and `gpu_ctrl=5`.

The next gap is that `sw` of `0x1f8010a0`.
