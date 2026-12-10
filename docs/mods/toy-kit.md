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
aims: a dashed lane shows the way, Left and Right turn it, and X or
Square lets go (after 8 seconds the ball goes by itself). A giant
bowling ball rolls out along the lane, over the hills, and knocks over
everyone near it with a small blow every quarter second: 45 damage at
the centre, so one pass takes a sarge down to 65. It stops after 40
cells, at a rise too steep to climb, or at the map's edge, and a new
pin turns up 45 seconds later.

| Key | Default | Meaning |
| --- | --- | --- |
| FirstPinMs | 40000 | match time before the first pin |
| PinGapMs | 45000 | after a roll, before the next pin |
| Pickup | 450 | how near a sarge takes the pin |
| AimMs | 8000 | the ball goes by itself after this |
| TurnSpeed | 1400 | aim turn a second, 4096 to a circle |
| Speed | 5200 | ball travel a second |
| Range | 40000 | how far it rolls |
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
