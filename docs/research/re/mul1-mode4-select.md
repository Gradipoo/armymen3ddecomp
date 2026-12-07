# Two-player mode 4 select

USA SLUS-00491. Direct ALP1 skips `FUN_8005d374`, so this path does not
run on that fixture. The word at `0x8009f820` is the mode. 4 is
two-player. See [mul1-two-player-map.md](mul1-two-player-map.md).

## Record

No `sw` of offset `0x948` exists in the text image. `lw` at
`0x80025a5c` and `0x80025a70` are the only loads of that offset. The
post-`sprintf` write of mode 4 when `0x800a0168` is 2 is a fallback.
The frontend writes mode 4 at `0x8009f820` before that `sprintf`.

The object at `0x800b465c` is the `Choose Map` screen behind the dim
`Load game` item. Word 0 is `FUN_8005ecb0`. The 2 Players screen is
`0x800b4324`. Its title label pointer at `0x800b437c` is `2 Players`
(`0x800c38f4`). The main menu item with label `2 players` (`0x800c388c`)
points at `0x800b4324`. See
[two-player-menu-objects.md](two-player-menu-objects.md).

`FUN_8005ecb0` has no `jal` in the text image. `FUN_8005d374` reaches
these objects through `FUN_80028dd0`.

## `FUN_8005ecb0`

Entry `0x8005ecb0`. Size 288. It opens its own frame and loads `s0`
from `lui 0x800a`. `addiu` at `0x8005ecc0` writes 4 into `v0`. `sw` at
`0x8005ecc4` stores it at `0x8009f820`. `addiu` at `0x8005ecc8` sets
`s0` to that base and copies it to `s2`. Incoming `s2` is not used.
`jal` at `0x8005ece4` targets unnamed `FUN_80065b08` with `a0` 1 and
`ra` `0x8005ecec`. This note does not enter that body.

`lw` at `0x8005ed0c` reads `0x448(s2)`. That address is `0x8009fc68`,
the word after `2Player_ID`. The skip dispatch of this handler does
not need menu object registers.

## Other mode-4 stores

`FUN_8005ec24` writes 4 at `0x8009f820` (`sw` at `0x8005ec34`) and
forms `a0` `0x800b4510`. That object is the New Game `Choose Map`
screen, and `FUN_8005ec24` is its enter function.

The four words at `0x8005ec14` through `0x8005ec20` sit between
`FUN_8005eacc` and `FUN_8005ec24` in the inventory. They write 4 at
`0x8009f820` and `jr ra`. Word `0x800b4390` points at `0x8005ec14`.

`FUN_8005e768` writes 1. `FUN_8005e9f4` writes 3. Those are Bootcamp
and campaign.

## Host

`AM3D_TWO_PLAYER=1` keeps the INI-miss skip of `FUN_8005d374` and
dispatches original `FUN_8005ecb0` from that skip. Mode 4 is then live
before `sprintf` at `0x80025a44`. The ALP1 rewrite of `sprintf` at
`0x80080c6c` and the campaign arm at `0x800259fc` do not run when the
mode word is 4. Do not add `--mission MUL1`.

Disc-free `recomp_runtime` plants a store of 4 at `0x8009f820` for
`FUN_8005ecb0`. The translated program uses the catalog body.
