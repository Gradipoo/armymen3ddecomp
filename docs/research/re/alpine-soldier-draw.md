# Greensarge body submit during Alpine play

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`,
PCSX-Redux, OpenBIOS, USA cue. No button. Actor `0x80139f54` stays at
`0x3b640`, `0x1f29f`, `0x871`. The word at `+0x74` is `0x80135918`,
and those bytes are `greensarge`. That word is not read across the
sampled frames. The frame list is still `DrawOTag` at `0x80086bbc`
with `ra` `0x8007c168`. That call sends the ordering table. It does
not build the body.

## Who builds the packets

`FUN_80035e8c` calls `FUN_800216e0` at `0x80035f60`. On entry `a0` is
`0x80139078`. `lw` at `0x80021728` loads the word at `a0`, and `lw` at
`0x80021730` loads offset `0x1c` of that word. The loaded word is the
actor, and `sw` at `0x8002173c` keeps it at `112(sp)`. Later calls
still show that saved word as `0x80139f54`.

`FUN_800216e0` calls `FUN_8006f19c` twice for this actor:

| Call | Live `a0` | Live `a3` | Selector |
| --- | --- | --- | --- |
| `jal` `0x8002198c` | `0x8006946c` | `0` | word at actor `+0x194` (`0x801399bc`) indexes the 16-byte slots at `0x8009f170` |
| `jal` `0x80021dc4` | `0x8006d530` | `0` | one 28-byte record at `0x8009f310`. The count at actor `+0x1c8` is `1`. `lw` at `0x80021dbc` reads record `+0x14` |

Both pointers are `3MDL`, version `1`, scale `0x1000`. The first
halfwords at `+0x18` are `-43, -2, 2, 0` and `24, -1, -2, 0`. They are
not `35, 64, -56`, and they are not `0, 144, 0`.

## What the submit reads

`FUN_8006f19c` is the packet builder. The inventory size `296` stops
inside the jump table at `0x8006f2a0`. The matching `jr ra` is
`0x80070d70`.

`lw` at `0x8006f254` reads the word at `a0+8`. `addiu` at `0x8006f258`
and `addu` at `0x8006f260` form `a0+0x18+(word<<3)`. For these two
models that address is `0x80069614` and `0x8006d668`. `lw` at
`0x8006f784` reads the word there and adds 4 to the pointer. The low
byte masked with `0xfc` picks a `j` from `0x8006f2a8` or `0x8006f4e8`,
and `jr` at `0x8006f798` enters it. Those handlers store cop2 results
into the packet.

The first words at the two source addresses are `0x00000058` and
`0x01000058`. This note does not treat them as vertices.

No host function. A host test is not agreement with the retail game.
No ledger row is added.

## Next dependency

Name the handler `jr` at `0x8006f798` reaches for the word `0x01000058`
at `0x8006d668`, and which packet words that handler writes for the
one-part record.
