# Catalog split fall-through

The cold-entry probe stopped at `lw` `0x8002541c` of `0x55554efd`
because `s2` was the RAM fill `0x55555555`. `F_800251f8` set `s2` to
`0x80080000` at `0x80025228`. `jal` `0x8007a628` at `0x800252a4` saved
that value at `sp+24` (`0x80010c0c`). The saved word was still
`0x80080000` at restore. Restore ran with `sp` 24 bytes low, so
`lw s2, 24(sp)` read fill RAM at `0x80010bf4`.

The last constructor `jalr` from `0x8007a628` entered `0x8007e208`.
That catalog start is a split-boundary. The generated body subtracted
24 from `sp`, set `a0` and `a1`, and returned. The epilogue lives in
the next start, `0x8007e220`.

`tools/recomp_translate.py` now dispatches to the next catalog start
when a translated chunk ends on a plain instruction. `F_8007e208`
continues at `0x8007e220`, which restores `sp` and `s2`. The
captured-image replay still matches all 249 watched entries. The step
limit moved from `0x8002b67c` to `0x8002b6a4`. Four extra stores. The
host tests cover a two-start addiu frame that returns with `sp`
unchanged.

The macOS cold-entry probe then passed that load. It kept the 13
sector reads. Native `SysDeqIntRP` and `SysEnqIntRP` follow in
[native interrupt ready-pointer queues](native-int-rp.md).
