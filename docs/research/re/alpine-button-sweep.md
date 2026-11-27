# Alpine button sweep

`tools/pcsx/run_alpine_fixtures.sh` reloads
`before-input.sstate` once per button and holds it from VSync 12
through 90. Reports stay in `build/research/behavior/alpine-buttons/`.
The counter at `0x800b7528` advances by 72 on every run, including
neutral. The disc id is `SLUS00491`.

Button indexes are the ones `getButton` already named: 4 Up, 5 Right,
6 Down, 7 Left, 14 Cross, 15 Square, 12 Triangle, 13 Circle, 10 L1,
11 R1, 3 Start.

## What does not move

Up, Down, Left, and Right match the neutral report on every watched
word. The scenario actor `0x80139f54` stays at `0x3b640`, `0x1f29f`
for every button. The anchor at `0x8013a4dc` and `0x8013a4e0` stays
there too. Directional input in this window is not player translation.

Neutral still changes the derived pair at `0x8013a524` and
`0x8013a528`, and the angles at `0x8013a4f0` and `0x8013a4f8`. That
drift happens with no button held.

## What Cross changes

Cross, Square, Triangle, Circle, and Start match each other. They
copy the words at object `+0x4c` and `+0x50` onto the base at `+0x3c`
and `+0x40`. The base becomes `0x3b640`, `0x1e69f`. The derived pair
becomes `0x3b640`, `0x2029f`.

A write watch on `0x8013a4fc` during Cross hits `sw v0, 0x3c(s1)` at
`0x800198b4`. The preceding `lw` reads `s1+0x4c`. The next store,
`0x800198bc`, writes `s1+0x50` to `s1+0x40`. `s1` is `0x8013a4c0`.
This copies one saved pair over the base. It is not a walk step.

`jal` at `0x80019890` targets `0x8007fdcc`, which `tools/sdk_names.txt`
names `abs`. The branch after that `abs` chooses this copy. The other
side is not taken in the captured hits.
