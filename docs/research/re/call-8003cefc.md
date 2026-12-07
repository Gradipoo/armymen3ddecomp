# Call at 0x8003cefc

`docs/research/re/game-functions.tsv` lists `0x8003cefc` with size 460. That range runs through `0x8003d0c7` and covers the store at `0x8003d030`. No traced entry reaches this address. `a0` is not stated. The arriving `ra` is not stated.

Sixty-four instructions from `0x8003cefc` end at `0x8003cff8`. The store at `0x8003d030` is the 78th instruction. This prefix cannot reach that store.

`addiu` subtracts `0x28` from `sp`. The prologue saves `s0` at `sp+0x20` and `ra` at `sp+0x24`. `addu` copies `a0` into `s0`. `lw` loads the word at `s0+0x9c` into `a1`.

`beq a1, zero, 0x8003cf40` at `0x8003cf14` compares that word with 0. The delay sets `a2` to `s0+0xa0` and does not choose the side. `a0` is unstated, so the word is unstated. This note does not take a side.

The store at `0x8003d030` was not reached. `jal` `0x80022b9c` was not reached.

## Gap

`beq` at `0x8003cf14` is unknown. The next note waits on the word at `a0+0x9c`.
