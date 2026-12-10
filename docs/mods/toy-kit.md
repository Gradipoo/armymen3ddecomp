# Toy mods

Two-player mods where the army men find themselves in a kid's house:
normal sized toys and shoes are giants to them. Each mod is one file,
`DATA/<NAME>.TOY`, with its own models, a small texture and its
settings. It changes no level file, so any number of toy mods can be on
together, and they work on all five two-player maps. Nothing from the
game is in a pack.

The host merges every pack into each level when the disc mounts and
runs the toys. How: [toy-kit.md](../research/re/toy-kit.md).

## Build

```bash
python3 tools/toy_mods.py
```

That writes `build/mods/<toy>/DATA/<NAME>.TOY` for each toy. To play
with one:

```bash
AM3D_MODS="$PWD/build/mods/stampede" python3 tools/session.py --frontend --two-player
```

To install one in the launcher, zip its folder (the zip holds
`DATA/<NAME>.TOY`) and pick it with INSTALL MOD. Several can be on at
once.

## Online and other maps

The toys run the same on both computers of an online match. Each
decision comes from the game's own state and a fixed seed, with whole
number arithmetic, so both peers place the same toys at the same time.
Both peers need the same packs; the lockstep handshake hashes them.

To check a pair on this computer, with the packs in one folder:

```bash
AM3D_MODS="$PWD/build/mods/all" python3 tools/mul1_native.py online build/toyonline/win1 --map 2
```

`online` replays a recorded match through the original Online menu,
host and join, on map 1 to 5. Besides the checkpoint logs it compares
the `toys:` lines each peer printed, kept in `OUT.online-SIDE.err`.

Checked on 2026-12-10 with all six packs and a replayed 8362 frame
match on all five two-player maps: both peers matched every frame and
logged the same 31 to 38 toy events, and pictures of maps 2, 3 and 4
showed the lunchbox, lava, the bead wire and the Jack-in-the-Box (now Letter Block) lines.
Not yet tried between two computers.

## Drawing

The PlayStation has no depth buffer. The game puts each triangle in an
order table by the depth of one corner. A toy that stands up (the
lunchbox, the beads and wire, the slippers, the letter block) is
drawn by its farthest corner, as the level's trees and rocks are, so a
hill or a sarge in front of it covers it. A flat toy on the ground
(lava, shadows, tiles, the bowling lane) is drawn by its nearest corner,
so it stays over the ground, and it is cut into pieces no longer than
1100 units so it does not show through a hill in front.

The dollhouse, and the lunchbox's inside walls and floor, are cut into
pieces no longer than 2000 units, so a sarge beside a wall sorts on the
right side of it more often. Once the dollhouse is up, the lunchbox and
its lid lift away, so only the dollhouse is climbed. The lunchbox's outside and lid stay
in big panels: cut as finely, the lunchbox fills the whole draw buffer
on map 4. Inside the lunchbox a wall can still draw over a sarge, or
a sarge show through one, now and then.

## Settings

Each pack ends with its settings as text, `Key = Value` lines. Times
are milliseconds of game time, distances world units (1024 to a map
cell). A sarge has 110 health.

## Slipper Stampede

`DATA/STAMPEDE.TOY`. Sudden death: three minutes into a match, giant
slippers and sneakers start stomping near the players. A dithered
shadow grows where a foot will land, then the foot drops and blasts
everything under it, rests a moment and lifts away. Stomps come every
6 seconds at first and every 1.5 seconds two minutes later, up to three
at once.

| Key | Default | Meaning |
| --- | --- | --- |
| StartMs | 180000 | match time before the first stomp |
| FirstGapMs | 6000 | between stomps at first |
| LastGapMs | 1500 | between stomps at the end of the ramp |
| RampMs | 120000 | how long the gap takes to shrink |
| WarnMs | 1600 | shadow before the fall |
| FallMs, RestMs, RiseMs | 350, 700, 600 | the foot's fall, rest and rise |
| DropHeight | 6000 | where the foot starts |
| Near | 2500 | how far from a sarge a foot may land |
| Radius | 1400 | blast reach |
| Damage | 150 | at the centre |

Limits: "sudden death" starts on match time, not on the score. The feet
fall on whoever is near, either side.

## Bowling Ball

`DATA/BOWLING.TOY`. Forty seconds into a match a bowling pin turns up
where a sarge has walked. The sarge who reaches it stands still and
aims: a lane of yellow dashes, each laid on the ground so it shows over
the hills, points the way. Left and Right turn it, and X or Square lets
go (after 8 seconds the ball goes by itself). A giant bowling ball rolls
out along the lane, over the hills, and knocks over everyone near it
with a small blow every quarter second: 45 damage at the centre, so one
pass takes a sarge down to 65. It stops after 70 cells, at a rise too
steep to climb, or at the map's edge, and a new pin turns up 45 seconds
later.

| Key | Default | Meaning |
| --- | --- | --- |
| FirstPinMs | 40000 | match time before the first pin |
| PinGapMs | 45000 | after a roll, before the next pin |
| Pickup | 450 | how near a sarge takes the pin |
| AimMs | 8000 | the ball goes by itself after this |
| TurnSpeed | 1400 | aim turn a second, 4096 to a circle |
| Speed | 5200 | ball travel a second |
| Range | 70000 | how far it rolls |
| Climb | 450 | a rise this steep in one step stops it |
| Start | 900 | the ball starts this far ahead of the sarge |
| HitEveryMs | 250 | between blows |
| Radius | 900 | reach of each blow |
| Damage | 45 | each blow, at the centre |
| RestMs | 1200 | the stopped ball stays this long |
| BallSize | 650 | the ball's radius; rebuild the pack to change it |

Limits: the blows hurt the thrower too if the ball is sent back past
them. Seen on Cabin Fever with a replayed match, not yet in a match
played by hand.

## Lava

`DATA/LAVA.TOY`. Thirty seconds into a match a patch of glowing lava
opens where the sarges have walked, at least 2.5 cells from where
either stands. Another opens every 25 seconds, up to six. Each keeps
growing, every 12 seconds, from 0.6 cells across to 3.2, and lies on
the slope of the ground under it. The crust drifts slowly. Anyone in a
patch is burned every half second, 10 at the middle and less towards
the edge, so paths through the map close as the match goes on.

| Key | Default | Meaning |
| --- | --- | --- |
| FirstMs | 30000 | match time before the first patch |
| GapMs | 25000 | between new patches |
| GrowMs | 12000 | between sizes of one patch |
| Most | 6 | patches at once, up to 8 |
| KeepAway | 2500 | a new patch opens this far from every sarge |
| BurnEveryMs | 500 | between burns |
| Damage | 10 | each burn at a patch's middle |
| Radius1 to Radius6 | 600 to 3200 | burn reach of each size; rebuild the pack to change the models |

Limits: lava burns soldiers and vehicles of both sides; it does not
block anyone. Seen on Cabin Fever with a replayed match: a sarge
standing in a patch went from 110 to 19 in about 5 seconds.

## Lunchbox Drop

`DATA/LUNCHBOX.TOY`. A minute into a match a shadow spreads near where
the sarges have walked, at least 4 cells from either and clear of the
level's own buildings and trees, and a giant lunchbox falls into it,
crushing whoever is under it. It lands shut: a painted tin lunchbox
with a carry handle on the lid and a latch at the front. Over 5 seconds
the lid swings open on its hinge at the back and rests on the ground
behind. Then a pink dollhouse pops up inside like a pop-up book, with a
present on its roof, and a hand lifts the lunchbox away, leaving the
dollhouse standing on the ground. Walk up the wide stairs at the front
to the first roof, then up the second stairs along it to the top. The
sarge who reaches the present gets a flamethrower with the game's own
pickup message. The dollhouse folds back down 8 seconds later, or after
a minute if nobody gets there, and the next lunchbox falls a minute and
a half after that.

The walls are real: a sarge cannot walk up a rise of more than Step,
so the way up is the stairs. Keep pushing against a ledge no higher
than ScaleUp for a second and the sarge scrambles up it. Jumping down
is fine.

A spot is clear when no object of the level stands within two thirds of
its radius of the lunchbox or the stairs. Near busy paths that can take
many tries; the lunchbox then falls up to 12 cells from where the
sarges walked.

| Key | Default | Meaning |
| --- | --- | --- |
| FirstMs | 60000 | match time before the first drop |
| GapMs | 90000 | from one lunchbox leaving to the next drop |
| WarnMs | 2500 | the shadow before it falls |
| FallMs, LeaveMs | 700, 1500 | the fall and the lift away |
| DropHeight | 9000 | where it falls from |
| StandMs | 60000 | the lunchbox stays this long at most |
| AfterPrizeMs | 8000 | and this long after the present is taken |
| Damage, Radius | 120, 3000 | the crush where it lands |
| OpenMs | 5000 | it lands shut; the lid swings open this long |
| UnfoldMs | 1500 | then the dollhouse pops up; the floors and the weapon after |
| AwayMs | 1500 | then the lunchbox lifts away, leaving the dollhouse |
| HingeY, HingeZ | 1800, 700 | the lid's hinge in the lunchbox's frame; rebuild the pack to change it |
| Step | 320 | the highest step a sarge can climb |
| ScaleUp | 1300 | pushing against a ledge this high or lower |
| ScaleUpMs | 1000 | this long climbs it |
| KeepAway | 4000 | it falls this far from every sarge |
| Flat | 400 | the ground under it may vary this much |
| Prize | 6 | 4 mortar, 5 bazooka, 6 flamethrower, 7 rifle, 8 explosives, 9 grenades, 12 mines |
| Ammo | 10 | shots in the prize |
| Pickup | 450 | how near the present a sarge takes it |
| PrizeX, PrizeY | -900, 950 | the present, in the lunchbox's frame |
| Floor | (12 lines) | the floors, see below |

Each `Floor = x0, y0, x1, y1, low, high, rise` line is a rectangle in
the lunchbox's frame (x across, y from front to back, z up from the
highest ground under it). Rise 0 is flat at `high`. Rise 1 climbs from
`low` at `y0` to `high` at `y1`, 2 the other way, 3 from `low` at `x0`
to `high` at `x1`, 4 the other way. A later line covers an earlier one.
The floors and the models come from the same list in
`tools/toy_mods.py`, so change them there and rebuild the pack.

Limits: one floor height for each spot, so nothing can be walked under.
Shots and grenades pass through the walls. The pickup message is the
game's own spinning text, so it reads backwards for part of its turn.
Seen on Cabin Fever in two human matches with the earlier lunchbox: a
sarge climbed in, up both stairs and onto the roof, took the present
and got the flamethrower. The standalone dollhouse, its new stairs and
the lift away are checked by the rule tests only so far.

## Bead Maze

`DATA/BEADS.TOY`. Twenty seconds into a match a red wire loops across
the map through eight stops, spread as far apart as the places the
sarges have walked. At each stop it dips nearly to the ground; between
stops it climbs high into the sky over the hills. Six big wooden beads,
red, yellow, blue and green, run along it. An empty bead stops at each
stop for 4 seconds, like a bus. Walk into a bead there and you ride on
top of it, fast, along the wire. You can still turn and fire. Press
Down to let go and drop to the ground, or Square to jump off forward. After 20 seconds the bead lets
you off at the next stop by itself.

Every 90 seconds, when nobody is riding, the wire moves: it is built
again over everywhere the sarges have been, so it spreads across the
map as the match goes on.

| Key | Default | Meaning |
| --- | --- | --- |
| FirstMs | 20000 | match time before the wire appears |
| Stops | 8 | where the wire dips to the ground, 3 to 8 |
| High | 2600 | the wire above the ground between stops |
| Low | 300 | the wire above the ground at a stop |
| Clear | 700 | and at least this elsewhere |
| Piece | 8000 | the longest straight piece, 1000 to 12000 |
| Beads | 6 | 1 to 8 |
| Slow | 1500 | an empty bead, a second |
| PauseMs | 4000 | an empty bead waits this long at each stop |
| RebuildMs | 90000 | then the wire moves to where the sarges have been since; 0 never |
| Fast | 4200 | a bead with a rider, a second |
| Board | 700 | how near a bead a sarge gets on |
| Reach | 900 | the highest a bead can be above a sarge's feet to get on |
| HopMs | 2000 | after letting go, before riding again |
| RideMs | 20000 | after this, the bead lets its rider off at the next stop |
| BeadSize | 280 | the bead's radius; rebuild the pack to change the models |

The wire waits until the sarges have walked to three places far apart.
A wire longer than 24 pieces uses longer pieces.

Limits: the camera stays near the ground, so a rider high on the wire
is at the top of the screen, and on a long ride the view can show only
sky. Letting go drops a sarge straight down,
with no fall damage. Seen on Cabin Fever with a replayed match: a sarge
rode a bead about 3.5 seconds and let go with Down.

## Letter Block

`DATA/JACKBOX.TOY` (it was a jack-in-the-box; the file keeps the name).
A game of hot potato for two players. Each starts with 3 lives. Fifteen
seconds in, a child's wooden letter block, A, B and C on its faces,
hangs over one sarge's head with a 40 second fuse. Touch the other
sarge to pass it; it cannot come straight back for 3 seconds. It sinks
lower in the last 10 seconds and shakes in the last 5. When the fuse
runs out it drops, faster and faster, onto wherever its holder is, and
squashes them: they lose a life, the block squashes down and springs
back, and a new block goes to the other sarge. The last sarge with
lives wins.

The sarge without the box can play events. Every 12 seconds a gold
star turns up where the sarges have walked:

- Combo: the sarge stands still and presses the buttons shown, in
  order (Up, Down, Left, Right, X, O). One wrong button loses.
- Simon Says: four coloured tiles lie round the star. Walk onto the
  named tiles in order. A wrong tile loses.

A won event takes 8 seconds off the fuse, so the box goes off sooner on
the other sarge. A lost one mixes up the loser's controls for 12
seconds: Up is Down and Left is Right.

Each player's half of the screen shows its lives, the fuse, and what
to do, in the game's own small font.

| Key | Default | Meaning |
| --- | --- | --- |
| Lives | 3 | each player's, 1 to 9 |
| StartMs | 15000 | match time before the first box |
| FuseMs | 40000 | a new box |
| PassReach | 700 | how near the other sarge the box passes |
| PassBackMs | 3000 | the box cannot come straight back |
| PopMs | 3000 | after a squash, before the next block |
| FallMs | 400 | the block's drop onto its holder |
| Hover | 1700 | it hangs this high over its holder, and sinks to half in the last 10 seconds |
| Damage | 300 | where the block lands |
| EventGapMs | 12000 | between events |
| EventReach | 600 | stepping on the star |
| BonusMs | 8000 | a won event takes this off the fuse |
| ComboLength, ComboMs | 5, 7000 | buttons in a combo, and its time |
| SimonLength, SimonMs | 3, 15000 | tiles in Simon Says, and its time |
| SimonSpread | 1500 | the tiles this far from the star |
| TileSize | 450 | half a tile's width; rebuild the pack to change the models |
| ScrambleMs | 12000 | a lost event mixes up the controls this long |

When a sarge loses its last life the match ends the way a flag capture
ends it: the game's own `PLAYER 2 WINS!` screen with Replay and Quit.

Limits: the lines are drawn for split screen, top half player
1, bottom half player 2. Seen on Cabin Fever with a replayed match:
the box, a pass-free pop that cost a life, and a Simon Says event, and
with a short fuse the letter block falling onto its holder; the
combo and the mixed-up controls are checked by the rule tests only.
