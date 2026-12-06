# ALP1 script intern table

`FUN_80038b00` (`0x80038b00`, 176 bytes) interned 55 names during the
translated Alpine session. This is original mission-script state. It is
not the diagnostic `--mission ALP1` win stub.

## Live words

`FUN_8003b59c` zeros the table, then interns `greenwins` at
`0x800c0b00` and `tanwins` at `0x800c0b0c`. A 120-frame `--translated`
run watches:

| Address | Role | Value after ALP1 init |
| --- | --- | --- |
| `0x800abeac` | intern count | `0x37` (55) |
| `0x800ac6c8` | first record, 8-byte stride | hash from `FUN_80076508`, object from `FUN_80037cf8` |
| `0x800abeb8` | second-table count | 0 |

The first four hashes are `0xe5993d64`, `0x00cd573e`, `0xf7768eae`,
`0xe62e1920`. The matching objects start at `0x186a0`. Count stays
`0x37` through the 120-frame tape.

## Call chain

`FUN_800251f8` calls `FUN_8003b7f0`, which calls `FUN_8003b59c`. That
body `memset`s 2048 bytes at `0x800ac6c8` and stores 0 at
`0x800abeac`. `jal` at `0x8003b64c` passes `greenwins`. `FUN_80038b00`
hashes `a0` through `FUN_80076508`, walks the table, and on a miss
calls `FUN_80037cf8` and appends the pair.

`FUN_80039c44` parses TXT keywords (`killed_`, `hit_`, `allof`,
`butnot`, `oneof`, `.txt`) with `strncmp` and `strcmp`. It also calls
`FUN_80038b00`.

## ALP1 victory cite

Owner `DATA/ALP1.TXT`:

- `IF on_rescuepad THEN TRIGGERDELAY 2 letsgo`
- `IF letsgo` places the helicopter, follows Sarge, sets `winbit`
- `IF ALLOF on_pickup winbit THEN` boards the squad
- `IF endstream THEN PLAYSTREAM 1006` and `TRIGGERDELAY 2 finished`
- `IF finished THEN TRIGGER greenwins`
- `IF ONEOF killed_GreenSarge nosurvivors THEN TRIGGER tanwins`

Pad `rescuepad` is TXT index 20. Pad `pickup` is index 33.
`DEPLOY rfinish1 (215, 72)` runs under `IF lastguys`, which `letsgo`
triggers. That cell is the chopper, not the pad. `ALP1.PAD` record 20
at file `0x150` is `030000c8 43000064 03000032 03200096` (low halves
200, 100, 50, 150). Pad 33 is four zero words. Actor spawn is cell
`(237, 124)`.

MAP height at `(213, 105)` drops west into the 17-valued void. A
ridge of high cells at `z=104` blocks due south. Tan `GOTO (233, 98)`
is south of that ridge on the east pass. A tape reaches the west
saddle at `(217, 103)` with heading `0x0a67`. 50 Right turns to
`0x0685` and pushes `z` to `0x19c01`, one unit north of cell 102.
The north face of `(218, 102)` is a collision wall. 32 Left from
`(233, 123)` heading `0x082d` walks the east corridor `(234, 122)`
through `(234, 113)` and stops at `(233, 113)` `h=105` before the
height spike at `(233, 111)`. 30 Left slides west to `(224, 104)`.
31 Left matches 32 Left at `(233, 113)`. 33 Left hits `(235, 115)`.
15 Left heading `0x06ab` still slides west
into the west wall at `z=0x19c00`. 25 Right stays on `z=103` facing
east. 100 Right walks north into the void at `(212, 109)`. Dwelling
180 frames at `(215, 105)` leaves `0x800ab020` and `0x800aaf3c` at 0.
Occupancy is not that cell.

`FUN_80036ce4` encodes 12 occupancy records at `0x800a84a0` stride 28.
`lui 0x800b` / addiu `-31584` is `0x800a84a0`, not `0x800b84a0`. Count
`0x800a849c` is `0xc`. Record 8 is `rescuepad`: `lh +2` is 20, hash
`0xfe677a28` at `0x800a9cc0`. Parse-done `0x800abebc` is 1. `PAD`
tokens are lowercase in the 24-byte array at `0x800fbc6c`.

`FUN_8001312c` enters a pad when the actor cell overlay byte changes.
`ALP1.AI` is the 256 by 256 overlay (low byte per cell, index
`(z+1)<<8+x`). Overlay 20 has 86 cells: `(116-121, 110-118)`,
`(173, 203)`, and `(45-51, 215-219)`. Spawn overlay is 0. Overlay 10
is the 6 by 3 start strip at `(236-241, 125-127)`. A tape that walks east of that strip then north from `(242, 128)`
reaches `(237, 141)`, turns, and continues to `(247, 152)` heading
`0x0dcc`. `(243, 130)` is a trap. Direct Up from spawn still stops at
the 209 fence `(238, 127)`. MAP height 17 is not actor collision.
Overlay 20 at `(173, 203)` is a column `(170-173, 203)` plus
`(173, 203-210)`. The north face of `(246, 154)` heading `0xf1f` is a
wall. 62 Left (heading `0x404`, due west) stops at `(243, 154)`. 70 Left
(heading `0x4cc`) walks through overlay 8 at `(235-238, 153)` to
`(231, 152)` and stops on a west wall. 27 Right (heading `0x329`)
continues to `(220, 160)`, the east face of a MAP ridge. Turn input is
ignored once boxed there. Turn at `(220, 159)` heading `0x3f` walks to `(217, 173)`. 35 Right heading `0xdd9` holds `(218, 173)`. MAP h>=20 BFS from spawn
to overlay 20 goes east to `(253, 159)`, north to `(253, 193)`, then
west along z=203. The `(217, 173)` north face is a cliff. 50 Right at `(219, 171)` heading
`0x7e4` walks south to `(218, 163)`. 80 Left
(heading `0x5c3`) stops earlier at `(241, 153)`. More Right from
`(245, 149)` walks south. 15 Left still stops at `(247, 152)`.
n38 heading `0x8e2` reaches `(222, 152)`. n39 25 more Left heading
`0xa45` boxes at `(228, 154)`. n40 Right from `(244, 148)` heading
`0xb98` boxes at `(247, 145)`; the `(248, 148)` to `(249, 148)` MAP
height jump 43 to 96 is an actor wall. Nearest overlay-20 cluster is
`(116-121, 110-118)`. h>=16 BFS is west along z=124 to `(121, 124)`
then south. n41 52 Left heading `0x43c` boxes at `(228, 123)`. n42 49
Left heading `0x3d9` walks through that cell to `(223, 125)`.
n43 6 more Left heading `0x3ee` still boxes there. n44 30 Left
heading `0x5aa` boxes at `(223, 124)`. The west face of `x=223` at
`z=124-125` is an actor wall. MAP `(222, 125)` is height 17.
n45 south on x=224 heading `0x814` then Right to `0x3e5` walks west
to `(220, 121)`. `(219, 121)` is height 17. n46 22 Left heading
`0x4fe` holds `(221, 121)`. The near overlay-20 cluster sits across
that void. n47 52 Right heading `0xbae` walks to `(241, 123)` and
boxes. n48 48 Right heading `0xc14` stays on z=124 to the east edge
of `(242, 124)`. n49 8 Right heading `0xbe9` still boxes there.
`(243, 124)` is height 105 vs 92. `(243, 123)` is 101 vs 100.
n52 20 Left heading `0xcee` walks north into the `(243, 130)` trap.
n53 38 Right heading `0xc6c` at `(245, 150)` walks east to `(247, 150)`
then drifts north into `(247, 152)`. n54 44 Right heading `0xbd4`
touches `(248, 150)` then boxes; `(249, 150)` is height 96 vs 42. A
climb cap of 16 cannot reach overlay 20 on MAP. Climb 30 can, via
`(243, 129)` then east. n55-n57 at that cell still slide into the
`(243, 130)` trap. n54 east contact is `(248, 150)`. n63 35 Left
heading `0xf38` walks through `(243, 130)` to `(249, 137)`. n64 20 Right
heading `0xb63` enters `(249, 136)`. n65 40 Right heading `0x96a`
reaches `(248, 135)` then overshoots south. n66 heading `0xca9` bounces
on the east face of `(248, 135)`. n67 extra Right at `(249, 136)` is
ignored while boxed. n68 heading `0xad9` walks south on x=248. n71 heading `0x048b` walks
west through the h=17 corridor to `(228, 132)`. n74 reaches `(228, 133)`
then drops to `(228, 132)`. n76 heading `0x03f4` holds z=137 and boxes
at `(231, 137)`. n79-n81 hold `(228, 133)` and cannot enter `(227, 133)`. n82 turns
south at `(230, 133)` heading `0x07e1` and walks to `(214, 105)`.
n83 continues to `(212, 106)`. n87 heading `0x0028` walks x=213 to
`(213, 109)`. n90 heading `0xf2c` holds x=214 through `(214, 110)`
then boxes on the north face. n96 heading `0x03ff` holds z=105 from
x=222 to x=215 then boxes at `(212, 106)`. n101 enters `(212, 107)`
and cannot enter `(211, 107)`. n100 heading `0x59c` reaches `(218, 103)`.
n103 10 extra Right heading `0xb23` and n104 12 extra Right heading
`0xb08` both enter `(249, 136)` south lip and box east. n105 30 Left
at `(248, 135)` heading `0xca7` never enters `(249, 135)`. n106 20
Right in place at `(249, 137)` reaches the west lip of `(249, 136)`
(`wx=0x3e411`) then walks back to 248. n108 50 Left heading `0x857`
on the south lip of `(212, 106)` cannot enter `(212, 105)`. n109 50
Left heading `0x855` walks `(228, 131)` and `(228, 130)` then south
on x=228/229 to `(228, 108)` without entering x=227. n110 heading
`0x4f0` enters `(227, 129)` and boxes at the west lip of `(226, 129)`.
n111 heading `0x7e1` enters `(226, 128)` then walks south to
`(226, 124)`. n112 heading `0x41b` enters `(225, 128)` and boxes on
`(224, 128)` lo=3. n114 heading `0x3fa` enters `(224, 125)` and
`(223, 125)` and boxes on the n42 west wall `(222, 125)`. n116 heading
`0x453` reaches `(221, 121)`. n117 heading `0x371` enters `(220, 122)`.
n118 heading `0x3d6` enters `(220, 121)` and boxes on `(219, 121)`.
n123 50 Left heading `0x7a5` walks through `(219, 120)` and `(218, 118)`
then south to `(217, 115)`. Overlay-20 cluster `(116-121, 110-118)` is
west of those boxes.

Type-8 list head `0x800a9ff0` holds `0x800aa788`. `FUN_800367e4` runs
at parse only. It compares `lh +6` to `lh +24` with mode `lb +5`, then
passes `lh +0` to `FUN_8003852c`.

## Limits

`FUN_80076508` hashes intern names: `tolower` of each byte times a
31-word table at `0x800b5bf4`. Slot 0 is `greenwins` (`0xe5993d64`,
id `0x186a0`). Slot 3 is `finished`. Slot 44 is `letsgo`. Slot 48 is
`winbit`. Readable `intern_hash_80076508` and `call_80038b00` match
those two hashes on the planted table. See
[call-80038b00.md](call-80038b00.md). `on_rescuepad` is not interned as a combined string. Pad
occupancy uses a different object.

Type-8 list head `0x800a9ff0` points at the win-condition objects.
The `greenwins` intern slot is `0x800aa2b8`. Its payload at
`0x800aaf38` holds `FUN_80038ac8`. Word `0x800aaf3c` stays 0 until
triggered.

A tape has not yet set `greenwins`. Do not treat the diagnostic
`win_finished_diag_fired` marker as this path. Do not raise the GPU
occupy charge to chase later VBlank cadence. The next original check
is a tape that reaches `on_rescuepad`, then `on_pickup` with `winbit`.
