# Big Shoe

A two-player mod for Cabin Fever (map 2). It is the first weapon from
[plastic-arsenal.md](plastic-arsenal.md).

*"Sarge, I've got the kid on the line."*

## In play

- 30 seconds into the match a radio drops halfway between the bases,
  at cell (126,185).
- Whoever picks it up aims the shoe, the way units are placed at the
  start of a round. Their sarge stands still. A dashed ring shows how
  far they can reach (6 cells). An orange ring with a cross shows where
  the shoe lands and how wide it hits.
- The D-pad moves the orange ring: Up is the way the sarge faces, Right
  is to their right. X or Square drops the shoe. After 12 seconds it
  drops where the ring is.
- A black shadow appears where it will land, and the sarge can move
  again. Two seconds later the shoe comes down out of the sky with an
  explosives blast: 200 damage at the centre against a sarge's 110,
  falling off to nothing at the shadow's edge. Either side is hurt.
- A sarge in the middle of the shadow who starts running half a second
  after it appears gets out.
- 60 seconds after the first radio is picked up, a second one drops in
  the same place and works the same way.

## Build and run

The mod is made from your own disc. Nothing from the game is in the
repository.

```bash
python3 tools/big_shoe_mod.py
```

```bash
AM3D_MODS="$PWD/build/mods/big-shoe" python3 tools/session.py --frontend --two-player
```

Pick Cabin Fever. Online, both players need the same mod, or the
handshake refuses the match.

In the launcher, choose MODS, then INSTALL MOD, and pick the
`build/mods/big-shoe` folder, or drop it on the window. A zip of that
folder works too. It clashes with other mods that change Cabin Fever's
files.

## Tuning

`DATA/BIGSHOE.INI` in the mod folder holds the numbers. A world cell is
1024 units. Times are milliseconds.

| Key | Default | Meaning |
| --- | --- | --- |
| `AimRadius` | 6144 | how far from the caller the shoe can go |
| `ShoeRadius` | 2000 | blast reach; full damage within half of it |
| `ShoeDamage` | 200 | blast damage at the centre |
| `FallMs` | 2000 | shadow to impact |
| `DropHeight` | 5000 | where the shoe starts above the ground |
| `AimMs` | 12000 | aiming time before the shoe drops by itself |
| `CursorSpeed` | 4096 | ring movement a second |
| `LandMs` | 1500 | how long the shoe stays down |

The rings are drawn the size the tool gives them. Change `AimRadius` or
`ShoeRadius` in `tools/big_shoe_mod.py` and run it again so the rings
match.

## How it works

`tools/big_shoe_mod.py` writes five files from the disc's own:

- `MUL2.GLB` with four models of ours: the sneaker, its shadow, the aim
  ring and the reach ring. They take the slots of three Cabin Fever
  items whose pickup does nothing, and one new item.
- `MUL2.TMS` with one more texture, `SNEAKER.TIM`.
- `MUL2.OBJ` with those items moved out of sight and named `shoe`,
  `shadow`, `aim` and `reach`.
- `MUL2.TXT` with rules that place each piece once, out of sight, and
  drop the radios (`note` and `key`).
- `BIGSHOE.INI`, which turns the host part on.

The host ([big-shoe-host.md](../research/re/big-shoe-host.md)) watches
the pickup, takes the aiming player's pad away from their sarge, moves
the pieces with the game's own `PLACEOBJECT`, and runs the game's
explosives blast at the impact. It reads only the game's state, so both
peers of an online match agree. `MISSION.INI` is not changed, so the
campaign and the other maps play as before.

The formats are in [glb-models.md](../research/re/glb-models.md).

## Checked

- A real Cabin Fever match from the menus (`build/mulmaps/fix2.pads`)
  with the radio moved onto green's start: green picked it up, aimed
  with the tape's buttons, and the shoe fell and landed. The level
  loaded as fast as without the mod.
- The owner's MUL1 tape replayed over Cabin Fever's files (MUL2 files
  served as MUL1, the radio moved onto a sarge):
  - green and tan each aimed and dropped the shoe; the aiming sarge
    stood still
  - a sarge left in the centre went from 110 to 0; one that ran from
    half a second after the shadow was 3,574 units out at impact and
    unhurt
  - a localhost lockstep pair stayed in step with the mod on

Not checked: a person playing it, the radio at its own cell (126,185),
and an online match between two machines.

## Limits

- Cabin Fever only. Map 1 has no `note` or `key`. Maps 3 and 4 have
  other special items (`key1`, `gnote`, `tnote`) not tried yet.
- Two shoes a match. A rule fires once, so a radio cannot come back.
- One shoe at a time. A radio picked up while a shoe is falling is used
  up without a shoe.
- The shadow is drawn solid, not see-through, and big triangles near
  the camera can sort over other models.
- A tap of X shorter than a game update (about 9 VBlanks in a split
  screen) is missed, as the game misses it.
