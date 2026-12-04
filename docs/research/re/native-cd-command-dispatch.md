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
