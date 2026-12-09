# Big Shoe in the host

How the host aims and drops the Big Shoe ([big-shoe.md](../../mods/big-shoe.md)).
The rules are `components/recomp/big_shoe.cpp`. The glue is
`big_shoe_dispatch` in `components/recomp/runtime.cpp`. It is on only
when a mod supplies `DATA/BIGSHOE.INI` (`read_cd_mod_file` in
`cd_track.cpp`), and acts only while the mode word `0x8009f820` is 4,
the two-player match. It reads guest state and never the host's own
pads, so both peers of an online match do the same.

## Calls it watches

| Address | What it is | What the host does |
| --- | --- | --- |
| `0x8002b31c` | first call of a level load in `FUN_800251f8` | forgets the pieces |
| `0x8004ffc8` | `PLACEOBJECT` with coordinates (`a2` 0) | runs it, then keeps the object if it is a piece |
| `0x80042b04` | pickup, `(sarge, item)` | after a `note` or `key` (cases 0xe, 0xf), starts aiming |
| `0x80043d18` | copies a pad record into a sarge | moves the cursor, and the sarge sees no buttons |
| `0x80018c28` | camera update, once a player each game update | runs out the aim time, moves the shoe |

The pieces are items the mod's `MUL2.OBJ` adds or parks
([glb-models.md](glb-models.md)). The pickup handler reads an item's
type word at `+0x6c`: kind `(w >> 17) & 0xf` is 7, case `(w >> 11) &
0x3f` is subtype / 10 + 1. Aim ring case 1, shadow 3, shoe 16, reach
ring 21. The first `PLACEOBJECT` of each, by the mod's script, gives
the host its address and its park spot.

## Pads

`FUN_80043d18(actor)` reads the actor's pad index at `+0x1cc`. When
`+0x1e4` is 0 it copies record `0x800dd748 + 0x7c * index`: `+4` held,
`+6` pressed, `+8` released, `+0xa` and `+0xb` the stick. Bits: Up 0x10,
Right 0x20, Down 0x40, Left 0x80, X 0x4000, Square 0x8000. The host
reads `+4`, writes 0 to the words at `+4` and `+8` for the call, and
puts them back. So the aiming sarge stands still and the other sarge
plays on.

The heading is the first row of the sarge's matrix at `+4`: half words
m00 at `+4` and m01 at `+6`, forward `(m01, m00)`. On the owner's MUL1
tape the sarge's steps followed it, for example m00 2460, m01 -3275
with a step of (-228, 171).

## Moving a piece

`PLACEOBJECT` (`FUN_8004ffc8`) takes the coordinates as two half words
in units of 32. The host writes them below the guest stack pointer and
calls it. It sets the object on the ground, links its collision cell
(`FUN_800304fc`) and calls `FUN_80030680`.

`FUN_80030680` sets `+0x28` to `+0x30` to the model's centre, rotated,
plus the position `+0x18` to `+0x20`. The draw culls by that centre. A
shoe whose height `+0x20` was raised without it stayed culled where it
was first linked. The host calls `FUN_80030680` after each height.

## Time

The game keeps milliseconds in `0x800e196c`, the word `FUN_8007d234(2)`
returns. It grew 6,666 in 400 VBlanks. The aim time, the fall and the
landed time use it. Game updates come about every 9 VBlanks in a
two-player match on this host, so ticks would not give seconds.

## The blast

As `EXPLODE` ([mod-explode.md](mod-explode.md)): `+152` set to 6 and
`FUN_8003d4f0` called on the shoe, with slot 6's blast damage (word 1)
and radius (word 2) of the table at `0x800acfd8` set to `ShoeDamage` and
`ShoeRadius` for the call. A blast whose cells reach cell (0,0) is
skipped.

## The fall

The shoe first fell as under gravity from 9,000. Captures showed no
shoe until it landed. A split-screen camera looks down from about a
sarge's height, and under gravity the shoe was above the view until the
last frames. It now falls at a steady speed from 5,000 in 2 seconds and
is in view for the last part.

## Checks

On the owner's MUL1 tape (`build/mul1-frontend.pads`) with Cabin
Fever's files served as MUL1 and the radio on green's path (cell
(88,205)). Green picks it up at VBlank 4852, clock 83,950 ms.

- Aim: Up for 40 VBlanks moved the ring ahead of green and Right for 40
  moved it to the right (window captures). X dropped it at
  (93962, 52672), 3,744 from the caller.
- Tan: with the radio on tan's cell (163,162), tan picked it up at
  VBlank 4539 as pad 1 (`+0x1cc` 1). Up for 51 VBlanks moved the cursor
  3,071 ahead while tan stood still, X dropped it, and tan kept 110.
- Taps: X held for 4 VBlanks was missed on tan's side. The game copies
  the record about every 9 VBlanks, so the game itself misses a tap that
  short. Tapes hold X for 16.
- Fall: frames 5790 to 5806 show the shoe coming down onto the shadow;
  it stays on the ground after the blast.
- Centre, standing: X at once dropped the shoe on green. His health
  `+468` went from 110 to 0 at 86,284 ms, 2,034 ms after the shadow.
- Centre, running: the same drop, then Up from 500 ms after the shadow.
  At impact green was 3,574 from the centre, health 110.
- Centre, backing: Down from 500 ms. 884 from the centre, health 0.
- Online: `tools/mul1_native.py lockstep` with `AM3D_MODS` set replayed
  the green aim tape through a localhost pair. Both peers matched for
  5,600 frames.

The cursor first moved a fixed step a call. `FUN_80043d18` runs about
twice an update for each sarge, so the cursor moved twice as far as
planned. It now moves `CursorSpeed` units a second of the clock.

On Cabin Fever itself, from the menus with `build/mulmaps/fix2.pads`
and the radio moved onto green's start (83,208): green picked it up at
VBlank 2704, the tape's X dropped it at 3242, 6,144 ahead, and frames
3352 and 3370 show the shoe coming down onto the shadow.

Not checked: a person playing it, the radio at its own cell (126,185),
and an online match between two machines.
