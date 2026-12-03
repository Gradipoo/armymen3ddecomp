# Native kernel console write

`ResetGraph(0)` at `0x8008624c` calls the game's `printf` at
`0x8008031c`. Its console path reaches the SDK `write` stub at
`0x80080c5c`. The stub selects BIOS B(35h). The delay slot at
`0x80080c64` supplies the selector.

The runtime serves console descriptor 1 for B(35h) and its A(03h)
alias. It bounds the guest buffer to main RAM and copies the bytes
to host stdout. It returns the write count in `v0`. See
[PlayStation BIOS file functions](https://psx-spx.consoledev.net/ps1/kernelbios/file-functions/).

The disc-free test writes from an unaligned byte buffer and checks
the count and a range extending past guest RAM. In the local
`ResetGraph(0)` probe, the original formatted line now reaches the
console. The probe uses the executable's initial `sp` and `gp`
setup. It next stops at the store to I_STAT, `0x1f801070`, at
`0x800858a4` under `ResetCallback`. The callback initializer also
sets up exception, VSync and DMA hooks. This probe does not run
fresh game initialization.
