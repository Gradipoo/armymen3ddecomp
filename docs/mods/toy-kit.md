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
