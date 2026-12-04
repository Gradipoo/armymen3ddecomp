# Native CD command dispatch

`CdControl` at `0x80081a68` calls `CD_cw` at `0x80082af0` with
command `2`, the BCD location pointer, the result pointer, and flag
zero. The call at `0x80081b48` returns to `0x80081b50`. The wrapper
turns `CD_cw`'s zero into a success return. `CD_cw` and `CdControlB`
now share the native drive state, location parser, and response
bytes. Their return conventions stay distinct.

After `Setloc`, the boot reached the original table jump at
`0x800751fc`. Slot 16 of the 17-word table at `0x800c3f10` selects
`0x80075404`. The [original block note](call-80075404.md) records
the same location. The whole-program generator reads that bounded
table from the verified USA image. Cases after the first split
receive dispatch entries. Earlier cases continue as local labels.

On macOS, cold entry then reached the controller interrupt routine
at `0x800955a0` and stopped reading SIO0 control at `0x800955b0`.
The run read 13 sectors from the owner data track and passed
1,983,295 translated instructions. The synthetic test checks both
`Setloc` return conventions and a transfer after an invalid location.

## Setloc completion

The file command loop at `0x800751fc` repeated while it waited for the
callback registered at `0x800b5fb0`. The native `CD_cw` service now
queues one completion for an accepted `Setloc` with a registered
handler. After the command returns and IRQ 2 is enabled, the service
supplies `CdlComplete` and the SDK result buffer at `0x800e1c58` to
the registered handler. It preserves the interrupted CPU context.
The 256-cycle delay orders events on the runtime clock. Retail drive
timing has yet to be compared.

The original handler at `0x80074a90` reaches `CdControlB(Setmode)`
through `0x8005c11c`. The native service stores its mode byte at
`0x800b5fcc`. The handler then calls `CdControl(ReadN)`. Native
`CD_cw` accepts command `0x06`. It queues `CdlComplete` on the sync
slot, then `CdlDataReady` on the ready slot, and holds one raw sector
until `CdGetSector` at `0x800834dc` copies it. `Getstat` reports
`0x22` while the stream is open. `Pause` (`0x09`) ends it.

Each successful `CdGetSector` latches DMA channel 3 completion. After
the initiating call returns, and once IRQ 3 is enabled, the original
`startIntrDMA` handler at `0x80085fc8` runs. That path reaches the
ready handler's data callback at `0x8007490c`, which copies 512 words
from the same pending sector. The synthetic test plants that handler
and checks the 12-byte header plus the 2,048-byte payload. The
owner-disc probe copies 264 `CdGetSector` calls (132 header and
payload pairs, 67,980 words) starting at LBA 20497 (`LEGAL.BG`). It
then hits the 5,000,000 step cap inside `strlen` at `0x80080140`
after two `ResetGraph` prints and 13 `CdRead` sectors. See
[NOTES.md](../../../NOTES.md) for earlier retail and host traces,
including the callbacks that consume the sector header.

The first `ReadN` asks for logical LBA 20497 (`LEGAL.BG`) in mode
`0xa0`. All 2,048 user bytes at that LBA match the first sector of
the local `LEGAL.BG` extract. See
[PSX-SPX CD-ROM read commands](https://psx-spx.consoledev.net/cdromdrive/#cdrom-read-commands).

## Flush, seek and volume

`0x80081964` calls `CD_flush` at `0x80082f84`. The native body clears
the CD completion latch and the SDK bytes at `0x800b5fcc` through
`0x800b5fce`. It drops any unread part of the exposed FIFO sector.
An active stream can continue at the next sector. `SeekL` (`0x15`)
checks the saved location against the mounted data track. It stops
the stream and completes through the existing CD command path.
`0x80081e24` calls `CD_vol` at `0x80082efc`. It loads four guest bytes
into the same mix matrix used by CD startup. Host mixing remains open.

`0x8007b3e4` starts another `ReadN` and waits on bit zero at
`0x800e181c`. Its wait at `0x8007b54c` has no function calls. Polling
pending interrupts after the translated backward branch lets the
original ready and DMA callbacks run. The data callback is
[0x8007b370](call-8007b370.md).

## ReadS

The startup movie path issues `ReadS` (`0x1b`) from `CdControl` at
`0x80081b4c`. Native `CD_cw` treats that command as the same stream
as `ReadN`: one pending raw sector, `CdlComplete` then `CdlDataReady`,
`Getstat` `0x22`, and `Pause` to stop. The INT3 acknowledge byte stays
`0x02`. See
[PSX-SPX CD-ROM read commands](https://psx-spx.consoledev.net/cdromdrive/#cdrom-read-commands).

The disc-free test issues `ReadS` after `Pause`, then copies the same
12-byte MODE2 header through `CdGetSector`. With
`AM3D_RECOMP_BOOT_STEPS=200000000`, the owner-disc probe leaves
`ReadS` and hits the step cap inside `StGetNext` at `0x80084934`.
`StGetNext` returns 1 unless the current ring slot halfword is 2.
`CdGetSector` stays at 273 calls from LBA 20497. The movie ring does
not use that copy path. `StCdInterrupt` at `0x800849ac` has to mark
the slot.
