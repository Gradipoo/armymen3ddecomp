# Draft: Plastic Arsenal, a weapon mod

Status: design draft. Nothing here is built or tested yet.

The idea: new pickups that are a little silly but each fill a real gap
in a match. Every one should remind the player that the soldiers are
toys on a kid's floor. They melt, they snap, they get stepped on, and
the kid's house is the battlefield.

## What a mod can reach today

The host serves a mods folder laid out like the disc
([mod-files.md](../research/re/mod-files.md)). A file can replace a
disc file at any size, or be new. From the disc and the executable:

- **Weapon stats.** `MISSION.INI` has damage, blast damage, blast
  radius and reload time for each weapon class, per difficulty. For
  example `BazookaDamageNormal`, `MortarExplosionRadiusNormal`,
  `MineTriggerRadiusNormal`, `MineSweeperRadiusNormal`,
  `MedKitHPNormal`. These are per class, not per pickup. A change to
  the bazooka changes every bazooka, the enemy's too.
- **Pickups placed by script.** A mission's `TXT` places pickups by
  name at a map cell: `PLACEOBJECT baz1 (41,129)` in `MUL1.TXT`. The
  names come from the mission's `OBJ` file.
- **Script events.** The executable's event prefixes are `get_`,
  `drop_`, `hit_`, `killed_`, `axed_`, `on_` (a pad), `done_`, `go_`,
  `stop_`, `off_`, `vison_` and `visoff_`. So a script can react when a
  player picks up a named item.
- **Unused script commands.** The parser's word table (120 words at
  `0x800ad2c8`) includes `airstrike` (word 40), `explode`, `nuke`,
  `heal`, `resurrect`, and `setsargeweapon` with the slots `primary`,
  `secondary` and `special`. Its weapon words include `detonator` and
  `lure`, which no pickup on the disc uses. No shipped mission script
  uses any of these. Whether they still work is unknown.
- **Pictures.** Item and HUD pictures are `TIM` files in `DATA`
  (`BAZ.TIM`, `MINE.TIM`, `TNT.TIM`, `GRENADE1.TIM`, ...). `PLANE.TIM`
  is a plane skin loaded at boot with the shared textures, likely the
  airstrike plane.

What a mod cannot do yet:

- Add a weapon class. The item classes are fixed in the executable:
  rifle, automatic rifle, grenades, bazooka, flamethrower, mortar,
  mines, mine sweeper, explosives, medical kit and pack.
- Add a 3D model. The `MDL` reader is partly understood
  ([alp1-3mdl-reader.md](../research/re/alp1-3mdl-reader.md)), but
  there is no writer.
- Add a pickup name without editing the `OBJ` file. Its records are
  not documented yet (`MUL1.OBJ` starts with `MODL`, and names such as
  `baz1` map to object numbers).
- Aim a script effect. Script commands act on fixed cells and pads,
  not where a player points.

So each weapon below is a **costume** (an existing class with new
pictures, new stats and a new briefing name) and maybe a **trick** (a
script that fires on pickup or on a pad). Each lists what it needs.

## Tested: the unused commands

A bootcamp test mod (`DATA/ALP8.TXT`, one line added under
`IF TIMEABSOLUTE 1` or `IF TIMEABSOLUTE 4`), run with the bootcamp tape
to frame 1900:

| Line | Result |
|------|--------|
| `PLAYBRIEFING 1` (control) | loads and plays |
| `SETSARGEWEAPON SPECIAL MORTAR` | loads |
| `EXPLODE GreenHalftrack1` | loads, nothing happens |
| `AIRSTRIKE (207,145)`, `AIRSTRIKE GreenHalftrack1`, `AIRSTRIKE middle`, `AIRSTRIKE 16`, `AIRSTRIKE` | stays on the loading screen |
| `NUKE GreenHalftrack1`, `HEAL GreenSarge`, `RESURRECT GreenSarge` | stays on the loading screen |

Why `EXPLODE` does nothing: a call log with and without the line
showed the extra calls. The script executor `FUN_80038be4` runs
actions from 64 byte records. Its explode case (from `0x80039034`)
finds the named object (`FUN_80038bb0`, `FUN_8003352c`) and calls
`FUN_8004ffc0` with the record at `+32` and the object. That body is
`jr ra; nop` in the retail executable. The command was cut before
release and left as an empty body.

So on the disc as shipped there is no script way to blow up a spot.
The host now fills that body with the game's own explosives blast
([mod-explode.md](../research/re/mod-explode.md)), so a mod's `EXPLODE`
works.

## The weapons

### 1. The Big Shoe (radio)

Built for Cabin Fever: [big-shoe.md](big-shoe.md). It differs from this
sketch: the radio is the map's unused `note`, and the caller aims the
shoe inside a ring around them instead of it landing on the flag.

*"Sarge, I've got the kid on the line."*

- **In play.** A field radio. Pick it up and, a few seconds later, a
  giant sneaker comes down on a marked zone and flattens every soldier
  and vehicle in it, either side. A shadow grows on the ground first,
  so anyone paying attention can run.
- **Purpose.** Breaks a turtle. In capture the flag, a defender camping
  on the flag with a squad is hard to crack. The shoe zone sits on
  that spot. It is a timed threat, not free kills, because the shadow
  gives warning.
- **Plastic.** Soldiers are left as flat green cutouts.
- **Build, first cut.** The radio is a placed pickup (a costume on the
  medical pack, with `MedPackHP` set low, so it is not also a full
  heal). The script:

  ```
  // sketch: argument forms of EXPLODE and AIRSTRIKE are unverified
  IF get_radio1 THEN
      TRIGGERDELAY 150 shoe1

  IF shoe1 THEN
      AIRSTRIKE (93,199)
  ```

  `AIRSTRIKE` or `EXPLODE` at the flag cell stands in for the shoe.
  The flag cells are in `MISSION.INI` (`2Player_Map1_Flag1_x = 93`).
- **Needs.** A check that `AIRSTRIKE` or `EXPLODE` works and of their
  arguments. A shoe model (`MDL` writer) for the real look. An aimed
  shoe needs new game code.

### 2. Magnifying Glass

*"Sunny day. Bad day to be plastic."*

- **In play.** A thin, slow, steady beam with a long reach. Hold it on
  a soldier and they sag and melt. Weak against a moving target,
  deadly against one standing still.
- **Purpose.** Punishes campers and turrets that never move. Gives a
  reason to keep moving.
- **Plastic.** Melting is the toy soldier's worst fear.
- **Build.** A costume on the flamethrower: a new flame picture, and a
  longer, thinner beam if its range can be changed.
  `FlameThrowerDamage` goes down; a melt is a slow burn.
- **Needs.** Find out whether flame range or width is a stat. If not,
  it is only a reskin with tuned damage.

### 3. Rubber Band Sniper

*"Twang."*

- **In play.** One shot, long reload, hits hard at long range. A
  visible band flies.
- **Purpose.** A long range pick that the base game lacks.
- **Plastic.** A kid's weapon of choice against toys.
- **Build.** A costume on the automatic rifle pickup, so the AI
  rifleman's weapon stays as is. `AutoRifleDamage` up a lot,
  `AutoRifleReloadTime` up a lot.
- **Needs.** A check that no enemy unit carries the automatic rifle.
  If one does, it changes too.

### 4. Firecracker String

*"Pop pop pop pop pop."*

- **In play.** A thrown string of firecrackers. Small blasts, but a
  wide spray. Soldiers hit are knocked about more than they are hurt.
- **Purpose.** Clears a crowd out of cover. It is a herding tool, not
  a killer.
- **Plastic.** Every kid with toy soldiers has blown one up with a
  firecracker.
- **Build.** A costume on grenades: `GrenadeExplosionDamage` down,
  `GrenadeExplosionRadius` up. New `GRENADE1.TIM` and `GRENADE2.TIM`.
- **Needs.** Data only. Global to grenades, the enemy grenadier's too.

### 5. Wind-up Mouse (lure)

*"It squeaks. They can't help it."*

- **In play.** Drop a clockwork mouse. It rattles and squeaks. Enemy
  soldiers nearby turn to shoot at it and walk toward it.
- **Purpose.** Pulls defenders off the flag, or into a minefield.
- **Plastic.** The house cat's toy wins the war.
- **Build.** The unused `lure` weapon word, set with
  `SETSARGEWEAPON SPECIAL LURE` in the map script, or a costume on a
  placed item if `lure` turns out to be a pickup class.
- **Needs.** A check of what `lure` does in the code. It may be dead.

### 6. Dustbuster

*"Picks up dust. And tacks. And mines."*

- **In play.** A handheld vacuum. Sweep it ahead to clear mines in a
  wide arc, with a loud hum the other player can hear.
- **Purpose.** Makes mines a counterable tool instead of a coin toss.
- **Plastic.** Toys get vacuumed up when the kid's mom cleans.
- **Build.** A costume on the mine sweeper with
  `MineSweeperRadius` doubled.
- **Needs.** Data only.

### 7. Thumbtack Carpet

*"Don't walk here in socks."*

- **In play.** Scatter a patch of tacks. Small hidden damage zones.
  Each tack hurts a little; several hurt a lot.
- **Purpose.** Area denial that rewards a choke point.
- **Plastic.** A floor hazard from the kid's world.
- **Build.** A costume on mines: `MineExplosionDamage` down,
  `MineTriggerRadius` up. New `MINE.TIM`.
- **Needs.** Data only. Global to mines.

### 8. Model Glue

*"Good as new. Mostly."*

- **In play.** A tube of model cement. Glues Sarge back together.
- **Purpose.** A healing pickup worth fighting over in the middle of a
  map.
- **Plastic.** Broken toys get glued.
- **Build.** A costume on the medical kit, `MedKitHP` tuned. A script
  places it on a timer at a contested cell, with a briefing line when
  it appears.
- **Needs.** Data only.

### 9. Party Popper Charge (detonator)

*"Surprise!"*

- **In play.** Plant a party popper, walk away, set it off with a
  button. A blast and a burst of confetti.
- **Purpose.** A trap for a flag carrier's known route.
- **Plastic.** Birthday party leftovers.
- **Build.** The `detonator` and `explosive` words, with
  `ExplosiveExplosionDamage` and `ExplosiveExplosionRadius`.
- **Needs.** A check of `detonator` in the code.

## Rules for the whole set

- One costume per class. Two weapons cannot share a class, because
  stats are per class. The nine weapons use: medical pack (Big Shoe),
  flamethrower, automatic rifle, grenades, `lure`, mine sweeper, mines,
  medical kit (Model Glue) and explosives. The rifle and the mortar
  stay as they are.
- The enemy uses the same classes. Tune with that in mind, or keep a
  costume on a class only players pick up.
- Each new weapon gets a briefing line in the mission's `MI` files the
  first time it appears, so players learn what it does.
- Online, both players need the same mod. The handshake hashes every
  file the mod changes or adds, so a mismatched peer cannot join.
- New pickup names use upper case 8.3 file names if they need files.

## Build order

1. **Check the unused commands.** A bootcamp test mod that calls
   `AIRSTRIKE`, `EXPLODE`, `NUKE`, `HEAL`, `SETSARGEWEAPON` with
   `LURE` and `DETONATOR` on pads, recorded with a short tape. Read the
   parser (`FUN_80039c44`) for each command's arguments. This settles
   the Big Shoe, the Wind-up Mouse and the Party Popper.
2. **Data only costumes.** Firecracker String, Dustbuster, Thumbtack
   Carpet, Model Glue, Rubber Band Sniper: new `MISSION.INI` values,
   new `TIM` pictures of the same size, briefing lines. Play one
   two-player map with them.
3. **Named pickups.** Learn the `OBJ` records well enough to copy one
   and rename it (`radio1`), so a script can place it and react to
   `get_radio1`.
4. **New models.** An `MDL` writer, for the shoe, the radio and the
   magnifying glass.
5. **Aimed effects.** A shoe that lands where the player points needs
   new game code. That is a question for the owner: today one
   simulation owns actor state, and the mod system only changes files.

## Open questions

- Do `airstrike`, `nuke`, `lure` and `detonator` still run, and what
  do they take?
- Is flame range a stat, or fixed in code?
- Does any enemy carry the automatic rifle?
- Does `get_` fire for a placed pickup by its name?
- Can a costume change a pickup's name in the HUD, or only its
  picture?
