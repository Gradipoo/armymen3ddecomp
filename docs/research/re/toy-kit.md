# Toy kit: new models and objects in any multiplayer level

USA SLUS-00491. What the toy mods ([toy-kit.md](../../mods/toy-kit.md))
rely on. Host code: `components/recomp/toy_kit.cpp` (the merge),
`components/recomp/toys_guest.cpp` (objects in the running game).
Tests: `tests/test_toy_kit.cpp`, `tests/test_toys.cpp`. Every finding
below was checked in the translated session on the five two-player
maps, not read from a complete parser.

## Merging packs into a level

A pack is `DATA/<NAME>.TOY` (format in `toy_kit.hpp`). When the disc
mounts, the host reads the packs and serves each `DATA/MUL*.GLB` and
`.TMS` as a merged copy, placed past the disc like any larger mod file
([mod-files.md](mod-files.md)). A mod's own copy of a level file is the
base when it gives one, so the Big Shoe's Cabin Fever files still work
under the toys.

- Model ids 701 to 767 and 788 to 831 are 0 in the GLB tables of
  MUL1 to MUL5. Items use 768 + subtype / 10, at most 787; ids from 832
  are in use. Packs take ids from 701 in name order.
- A pack's texture is appended to the TMS. Its material is the TMS
  count before it. Each model's material command (op 0x58, the top
  byte) for material 0 is rewritten to that index.
- A disc file's bytes from the overlay come in whole sectors. The merge
  cuts them to the file's size. Before it did, a TMS kept 436 bytes of
  zeros before the new texture, and the loader stopped at them: the
  texture never reached VRAM.

## VRAM for toy textures

Dumps of VRAM in a match at VBlank 3300 on each map, OR'd together: the
strip x 256 to 511, y 480 to 511 was 0 on all five, and so was
(864, 64) to (879, 127) used by the Big Shoe. A toy texture is 64 by 31
texels at 4 bits, at (256 + 16 * slot, 480), with its palette at
(256 + 16 * slot, 511). Model UVs stay inside the texture; the game adds
the texture's place in its page, as it did for the Big Shoe's at
(864, 64).

The game's loader rewrote every texel whose palette colour is 0x0000 to
index 15: a dither of index 3 and index 4 (colour 0) came back as 3 and
15. With palette 15 = 0x8000 those texels drew black. Toy palettes keep
0 and 15 as 0x0000, so the rewritten texels stay see-through.

## Room for new objects

The level load gives the primitive buffer every free byte. At
`0x800262c8` it calls `FUN_80077194(-1)`, the heap's largest free block,
and at `0x800262e0` allocates that size through `0x80076ba0`. The
pointer goes to `0x800b5c9c` and the size to `0x800b5ca0`.
`FUN_8007c1e8` splits it into `0x800b5ca4` buffers (2), one a frame. A
Cabin Fever match then had 332 bytes free (the heap's free count is
word +4 of the heap at `0x800c5424`, here `0x800e7d94`), and a second
object made in a match stopped the game in `FUN_8001b17c` ("Out of
memory for new").

So when a pack is on, the host takes 6144 bytes off the size
`FUN_80077194` returns to `0x800262d0`. Peak use of one buffer, from
`0x800e18bc` minus the buffer's start, over 100 seconds of play: Cabin
Fever 48,776 of 147,884 bytes, map 4 105,732 of 139,632. Map 4 is the
tightest: every byte a pack adds to the GLB and TMS, the reserve and
each drawn toy face come out of that margin. Toy models are kept near
100 faces.

## Making an object

`FUN_8004a640` builds each flag of a two-player level from nothing:

1. `FUN_8001b238(0x78)`, the game's malloc. It stops the game when it
   fails.
2. Method table `0x800c005c`, then `FUN_8002fb9c(object)`.
3. Table `0x800be768`, then `FUN_80010c7c(object)`, which zeroes +0x6c
   to +0x77.
4. Table `0x800c2634`, the items' table, then the function at
   `0x800c26e8` with `object + (int16) *0x800c26e4` and a model
   descriptor.

The host does the same and leaves +0x6c at 0, so the object is no
item. Word 0 of an object is its model descriptor: the draw and
`FUN_80030680` (the bounding centre) read it. Writing 0 hides the
object; writing another descriptor shows that model. The descriptors
of the level's models are at `*0x800ae9f0 + 4 * id`.

`PLACEOBJECT` (`FUN_8004ffc8`) with target 0 calls method `+0x8c`,
`FUN_80030dac` for both sarges and items, which only stores x, y and
z, then links the collision cell (`FUN_8002fcbc` the first time,
`FUN_800304fc` after), method `+0xac` and `FUN_80030680`. The ground
height comes from `+0xac`, `FUN_80031854`, which asks `FUN_800272a4`
for the height under each corner of the model's footprint.

The matrix at +4 is 3 by 3 int16, 4096 to one. A turn about the up
axis is written there and `FUN_80030680` run again.

## Ground height

`FUN_800272a4(x, y)` gives the terrain height at a world point from the
level's height grid (`0x800a0238`), 1024 units a cell, bilinear in each
cell's two triangles. It has 56 callers, sarge movement among them
(`0x80043a78`, `0x80043b20`, `0x80043c60`). A host hook that added 1500
or 3000 to its result in a box on the green sarge's path raised him by
that much as he walked through, at the same speed and on the same
path: the game does not stop a sarge at a steep step. A raised floor
therefore needs the host to block the climb itself.

## Static objects block, items do not

Records of class 18 (kind 11) added to `MUL2.OBJ` draw model
`704 + subtype / 10` and stopped the sarge at their box. With the
model's box corners cut to 64 the load hung. Items (class 25) never
block. The toys use item-like objects and leave blocking to the host.

## Text in a match

The small font routine `FUN_8007c4ec` was not called in a two-player
match, only in unit placement. Prompts for toys will be drawn by the
host.

## Placing a hidden object

`FUN_80031854` (method +0xac) does nothing when word 0 is 0, so a
hidden object placed with `PLACEOBJECT` kept height 0. The host shows
the object's own model for the call and hides it again. The same
function rebuilds the matrix at +4 from the ground under the model's
footprint corners: its columns are the model's x, y and up axes in the
world, and `FUN_80030680` applies it as world = matrix times model. A
toy's own turn is written after placing.

## Blows without an explosion

`FUN_8003d4f0`, the blast, reads weapon slot `*(int16) (object + 0x98)`
of the table at `0x800acfd8` (32 bytes a slot): +4 damage, +8 reach.
It visits the collision cells the reach covers, and for each object
with a model inside reach plus the object's own radius (descriptor +8,
word +8, else 100) it calls the object's method +0x5c with the damage,
less towards the edge, and slot word +0x1c. Then `FUN_80045e54` plays
slot word +0x14. No explosion is drawn by the blast itself. A Bowling
Ball blow of 45 took the green sarge from 110 to 65 health.

## Lying on a slope

A lava patch is wider than any ground step, so its matrix comes from
the ground itself: `FUN_800272a4` at the patch's centre and at one
radius along x and y on each side gives the slope, and the matrix is
that shear times a turn about the up axis, all in whole numbers so
peers agree. A skirt 400 units deep hides the gap where the ground
bends under the patch.

## Floors to climb

`FUN_800272a4(x, y)` is the ground height in world units. 56 calls in
the executable reach it, among them the shadow under an object
(`FUN_800115a0`), the camera, projectiles and `FUN_80031354`. The host
runs it and raises the result to a lunchbox floor where one stands.

`FUN_80031354(object)` sets an object down: method +0x9c gives four
corner points, and the object's height at +0x20 moves by the mean
ground under them less the first corner's own z. A corner on a wall
would lift a sarge standing beside it, so while this function runs a
corner that differs from the centre by more than Step counts as the
centre's height.

The game has no climb limit. `FUN_800439d0` writes a sarge's position
to +0x18, +0x1c, +0x20 and again to +0x2c0, +0x2c4, +0x2c8, with the
previous one at +0xb8. Writing only +0x18 back did not hold a sarge;
the next update moved it on from where it would have been. Writing
both copies back held it. In this replayed match a sarge moved up to
370 units in one update, more than a wall is thick, so the host walks
the step in pieces of 64 units.

## Giving a weapon

`FUN_80042b04(sarge, item)`, the pickup, reads the item's type word at
+0x6c. Kind 7 (bits 17 to 20) is a weapon or supply; bits 11 to 16 give
the case and the low 11 bits the count plus one. It calls
`FUN_80060b7c(0, 0x8000, 0, 0, 0, 0x1000)`, which sets the matrix at
`0x800dd2d8` for the message, then per case `FUN_800429d0(sarge,
weapon, shots, 0)`:

| Case | Weapon | Shots | Message |
| --- | --- | --- | --- |
| 4 | 3 | count | MORTAR `0x800c1aa8` |
| 5 | 4 | count | BAZOOKA `0x800c1ad4` |
| 6 | 5 | count times 250 | FLAMETHROWER `0x800c1a98` |
| 7 | 1 | count | AUTOMATIC RIFLE `0x800c1adc` |
| 8 | 6 | count | EXPLOSIVES `0x800c1af8` |
| 9 | 2 | count | GRENADES `0x800c1aec` |
| 12 | 7 | count | MINES `0x800c1acc` |

When that returns non-zero, `FUN_800612d4(0, 0, message, 1, screen)`
shows the name, centred; screen is 4, or in a two-player match 5 for
the sarge with +0x1cc zero and 6 for the other. Then sound 0x19 plays
through `FUN_80045e54`. The host does the same for the lunchbox's
present.

## Carrying a sarge

A bead rider is moved each update by writing both position copies,
+0x18 and +0x2c0 (x, y, z), then `FUN_800304fc` moves it to the
collision cell under it. `FUN_80031354` would set it back down on the
ground, so for a rider the host runs it and puts the height back. The
rider's pad record has Up and Down cleared around `0x80043d18`, so it
turns and fires but does not walk.

## Stretched models

The matrix at +4 is 1.3.12 fixed point, so a column may be up to 8 long.
A wire piece is one model 4096 long on y, with the matrix's y column
set to the piece itself. The bounds the game culls by come from the
model, so the wire model carries two loose points that widen them.

The corner colours of a lit textured face did not tint it: a wire with
corner colour 0xe0, 0x50, 0x40 drew white. The colours come from the
texture instead.

## Spots

The spot list first kept one place every half second for all sarges,
and player 0 is noted first in each update, so player 1 was almost
never kept. Each sarge now has its own half second.

## Text on the screen

`FUN_8007c4ec(x, y, colour, buffer, size, box, text)` is the game's
small font. With buffer 0 it builds its packets in a 0x48 byte local
and draws them at once: `DrawSync(0)`, then `DrawPrim`. Letters are
flat lines and polylines (0x40, 0x48, 0x68 with the colour, 0xBBGGRR),
scaled by the display size from `GetDispEnv`; box non-zero puts a
see-through box behind them. It is not called in a match.

A split screen frame in `FUN_80022c1c` draws three order tables through
`FUN_8007c11c` (`DrawSync`, then `DrawOTag` from the table's end): the
top view (clip 512 by 120), the bottom view (512 by 120 at y 120), then
a full screen pass (512 by 240) that returns to `0x80022e68`. The host
calls the small font after that last pass, so the lines sit on top of
both views. The large letters of a pickup are `FUN_80061000`: up to
256 letters, each a 3D model with its own animation.

## Drawing order

`FUN_8006f19c` draws a model's triangles. Each goes in the order table
at its depth over 16 (`sz >> 2 & 0xfffc` bytes), from one corner. The
fifth argument picks the corner: 4 the farthest (`0x8006fab0` to
`0x8006fb04`), 0 the nearest (`0x8006fb0c` on), 8 slot 0. The ground
draw, `FUN_80072000`, keys each triangle by its farthest corner too.

Objects come to `FUN_80026934(instance, ot, ., kind)` from the draw list
in `FUN_800278ec` (return `0x80027b48`), an entry of an object and a
half word at `+4`, the fourth argument. Below 14 (unsigned) it passes 4,
else 0. The level's scenery has 0 to 12 there; units and items have -1
or -2, so they sort by the nearest corner. The first argument is the
word a model's descriptor points to.

A toy gets -1. A large one then sorts ahead of a hill in front of it,
and ahead of a sarge beside it. The host hooks `FUN_80026934` and passes
kind 0 for toy models that stand up, so they sort as scenery. Flat toys
keep the nearest corner and are cut into short triangles by
`toy_kit.subdivide`. A model here holds at most 255 vertices and faces.

## Ending the match

Writing 4 or 5 to `0x8009f860` in a match is what a flag capture does
(call-8004232c.md); `FUN_80023c18` then shows `Player %d Wins!` with
Replay and Quit. The Jack-in-the-Box host writes 4 plus the winner.
Seen on Cabin Fever: `PLAYER 2 WINS!` after the last life.

## A spinning ball's height

`FUN_80031354` sets an object's height from the ground under the four
corners method `+0x9c` gives, from its turned bounds. As the bowling
ball spun, that height rose by about 1300 within one step, about 3400
units into every roll in a human match, and the host stopped the ball at
a rise that was not there. The host now reads the ground itself
(`FUN_800272a4` through `ground_at`, or the lunchbox floor) for the ball
and for each dash of the aim lane.

## The letter block's squash

The Letter Block mode (the Jack-in-the-Box rules) draws its block with
the object matrix the host writes at `+4` (nine half words, 4096 is 1,
as for every toy). After the drop the host scales x and y up and z down
for 300 ms, so the block squashes and springs back. The landing blast is
the same `blast_at` as the other toys, 300 damage within 600.

## Draw buffer with the lunchbox

The game fills each frame's primitive buffer down from its top: the
pointer at `0x800e18bc` starts at the buffer's end and falls. The least
room left in a frame is the pointer minus the buffer's start (the
buffers are the halves of the block at `0x800b5c9c`, size `0x800b5ca0`).
Map 4, online, all six packs, the recorded pads of `mul1-human-win1`:

| Lunchbox | Faces | Least room left |
| --- | --- | --- |
| big panels | 46 | 32,278 bytes |
| every edge cut to 2000, in two models | 308 | 0 from the drop on |
| inside walls and floor cut to 2000 | 124 | 29,700 bytes |

So the lunchbox keeps its outside in big panels.

## The lunchbox lid

The lid is its own model with its origin on the hinge. The host turns it
with the same matrix as every toy (heading, then a roll about the
model's x axis), roll 0 shut and -190 degrees open, eased. The
dollhouse's matrix scales z from 400/4096 to 1 to pop it up. The open
lid is a floor (rise 2) from the back rim down to its far edge. With
the lid (54 faces), map 4 online had 28,988 bytes of draw buffer left
at the least.

## Finding room for the lunchbox

The host walks the collision cells as the blast does (`FUN_8003d4f0`):
cell `(cx, cy)` of 8192 units at `0x800a03a8 + cx*1024 + cy*32`,
`FUN_8007a3fc(cell)` the first link, a link `(object, next)`, and the
cell's word `+0x10` its last link. It skips an object whose byte `+0x35`
is `0xff`, as the blast does, and the host's own toys and the sarges. On
Cabin Fever the objects that refused spots all had method table
`0x800c2544`: radius 1626 (six in a row, x near 89800), 2309, 1335, 2330,
1043 and 2557. Table `0x800c2f24` (radius 1428) refused twice. With the
whole radius, 12 tries up to 3000 from a walked spot, and the open lid
in the footprint, no spot was clear in a replayed match. With two
thirds of the radius, the box and front stairs only, and 60 tries up to
12000 away, the first drop fell at (26375,141105).
