# Direct ALP1 boot selection

`FUN_800251f8` formats the mission pad name with `%s%d.pad` at
`0x800bfdcc`. `sprintf` is `0x80080c6c`. The destination is
`0x8009f82c`. Terrain 0 and mission 0 produce `des1.pad`. Terrain 1
and mission 0 produce `alp1.pad`. The prefix table at `s1+196` holds
`des`, `alp`, and `bay` after the original INI parse.

The host `--mission ALP1` entry rewrites `a2` and `a3` on that
`sprintf` so the original formatter requests `alp1.pad`. It does not
replace the formatter or invent a menu index.

When the INI keys at `0x800257a8` return 0, `jal` `0x8005d374` at
`0x800257e0` enters a frontend scene that submits the embedded `3MDL`
at `0x80067de0` through `FUN_8006f19c`. Direct ALP1 returns from that
call immediately so `FUN_800251f8` can continue to the `%s%d.xxx`
suffix walk. See [alpine-slice-deps.md](alpine-slice-deps.md).

The catalog includes the `jalr` comparator at `0x80075eec`. Cold entry
then enters `0x8004c124` and `0x80023c18`. The path buffer holds
`alp1.vab`. After linked-list DMA2 clears busy, `DrawSync` returns and
the original walker submits ALP1 packets from guest RAM.
