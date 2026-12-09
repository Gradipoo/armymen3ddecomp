# Big Shoe

A two-player mod for Cabin Fever (map 2). It is the first weapon from
[plastic-arsenal.md](plastic-arsenal.md).

*"Sarge, I've got the kid on the line."*

## In play

- 30 seconds into the match a radio drops halfway between the bases,
  at cell (126,185).
- Whoever picks it up gets the game's `INFORMATION` banner. A marker
  appears under the other sarge.
- 3 seconds later the shoe comes down on the marker. A sarge still
  standing there is squished (200 damage against 110 health) and
  respawns. Anyone else near it is hurt, either side.
- 60 seconds after the shoe, a second radio drops in the same place and
  works the same way.

The marker stays where it was placed, so a sarge who runs gets away.
The shoe uses the game's explosives blast, so for now it looks like an
explosion, not a shoe.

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

## How it works

`tools/big_shoe_mod.py` copies `DATA/MUL2.TXT` from the extracted disc
and adds rules after it:

- the radios are Cabin Fever's unused `note` and `key` items, the only
  items whose pickup raises a script event
- the markers are the unused `baz5` and `baz4`
- `get_GreenSarge_note` places the marker on `TanSarge1`, and the other
  way round; `EXPLODE` twice on the marker is the shoe

`EXPLODE` is empty on the disc. The host fills it with the game's own
blast ([mod-explode.md](../research/re/mod-explode.md)). `MISSION.INI`
is not changed, so the campaign and the other maps play as before.

## Checked

On the owner's MUL1 tape replayed over Cabin Fever's files (a test
setup: MUL2 files served as MUL1, one rifleman and two bazookamen, the
radios moved onto green's path):

- green picked up the note at frame 4853; the shoe hit tan's sarge at
  frame 5120 (110 to 0); he respawned at frame 5359
- green picked up the key at frame 11008; the second shoe hit at
  frame 11290 and tan respawned at frame 11523
- frame 5150 shows the blast throwing tan's sarge

Not checked: a real Cabin Fever match with the radio at (126,185), the
tan side calling the shoe, and an online match.

## Limits

- Cabin Fever only. Map 1 has no `note` or `key`. Maps 3 and 4 have
  other special items (`key1`, `gnote`, `tnote`) not tried yet.
- Two shoes a match. A rule fires once, so a radio cannot come back.
- The marker is a bazooka pickup. The marked sarge picks it up and gets
  a bazooka.
- No shoe model or shadow yet. That needs an `MDL` writer.
