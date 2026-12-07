# Walk velocity after the objective text

`after-cross.sstate` is the unrestricted Alpine state. Regenerate it
from `build/coordination/alp1-b1-gameplay.sSbt2Y/before-input.sstate`
by holding Cross (pad index 14) from VSync 12 through 28, then saving.
`alpine_fixture.lua` does that when `PCSX_PAD_FROM` is 12,
`PCSX_PAD_UNTIL` is 28, and `PCSX_SAVE` is set. The savestate stays
under `build/`.

From `after-cross.sstate`, the same script wrote three more local
states. Neutral for 40 VSyncs leaves the actor at `0x3b640`, `0x1f29f`.
That file is `alpine-idle.sstate`. Up (index 4) from VSync 12 through
80 moves it to `0x3b6c9`, `0x1fd5d`, and the pad word at `0x800dd74c`
is `0x10`. That file is `alpine-moving.sstate`. Up from 12 through 50,
then no button through 100, leaves it at `0x3b61a`, `0x1fa56` with the
pad word back at 0. That file is `alpine-after-movement.sstate`.
Square and R1 left the actor unmoved and left that pad word at 0.
There is no firing savestate yet.

## One step is three VSyncs

`0x8004a1f0` and `0x800422fc` run on VSyncs 1, 4, 7, and 10. The
position add is that step, not every blank.

## Who writes the halves

The actor link at `+0x134` is `0x80139da8`. `FUN_80011da0` clears the
three halves at that object `+0x14`, `+0x16`, and `+0x18`. It then adds
`(animation half * quotient) >> 16` at `0x80012030` and `0x80012050`.
One Up step multiplied half `-56` by quotient `0xc1f0` and stored
`0xffffffd5`. The next step multiplied `-56` by `0x3e0f` and stored
`0xfffffff2`. `call_8001201c` is that multiply, shift, and add. The
destination half had been cleared. `ra` at the store is `0x80042498`,
inside `FUN_8004232c`. The animation tables are not copied here.

`FUN_8004a1b8` reads the heading half at actor `+0x146`, calls
`RotMatrix_gte` at `0x8008d44c`, then `ApplyMatrixSV` at `0x8008c23c`
on the animation vector. It stores the three result halves at actor
`+0x19c`, `+0x19e`, and `+0x1a0`. During Up the heading half stayed 0
and one result was `6`, `195`, `0`. During Left the heading half became
`221`, then `266`, and the actor velocity stayed 0. Down stored a
negative z half and moved the actor the other way. Neutral left both
halves at 0.

`FUN_800421ac` copies those halves back to `+0x19c` and `+0x19e` unless
the probe at `0x80027010` returns a third half below the word at
`0x800a015c`. That path stores 0. During Up the stored half stayed
nonzero. `FUN_8002f008` multiplies the probe by the word at
`0x800ad69c` (`0x80`) and shifts right 12 only when the probe half is
below the word at `0x800a0160` (`0xea6`). The sampled probe halves were
`4003`, `4064`, and `4096`, so that multiply did not replace the
animation velocity.

`FUN_8004a06c` then adds the halves to the position. That add is
`call_8004a0d8`.

## Heading

Left writes actor `+0x144` and `+0x146` at `0x80044418` and
`0x80044420`. The stored half is the old half plus
`(turn word * word at 0x8009f874) >> 8`, masked with `0xfff`. `ra` is
`0x800424a8`. The first nonzero stored values were `9` and `0x1c`.

The diagnostic mover stays. `RotMatrix_gte` is reconstructed. The step
length still comes from the animation frame chosen inside
`FUN_80011da0`, and that picker is not reconstructed.
