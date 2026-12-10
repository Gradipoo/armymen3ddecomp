# EXPLODE for mod scripts

USA SLUS-00491. Host hook: `mod_script_dispatch` in
`components/recomp/runtime.cpp`. Test: `runs_mod_explode_as_blast` in
`tests/test_recomp_runtime.cpp`. The Big Shoe mod used it first and now
runs the same blast from the host
([big-shoe-host.md](big-shoe-host.md)).

## The command on the disc

The script word table at `0x800ad2c8` (120 words) has `explode`. No
shipped mission script uses it. A bootcamp test mod that adds
`EXPLODE GreenHalftrack1` loads and does nothing.

A log of call pairs with and without that line showed the path. The
script executor `FUN_80038be4` runs actions from 64 byte records. Its
explode case starts at `0x80039034`. It finds the named object with
`FUN_80038bb0` and `FUN_8003352c`, then calls `FUN_8004ffc0` with
`a0` = the record plus 32 and `a1` = the object (`jal` at
`0x80039060`, return `0x80039068`). The body at `0x8004ffc0` is
`jr ra` and `nop`.

The same test with other unused words (`AIRSTRIKE` in five argument
forms, `NUKE`, `HEAL`, `RESURRECT`) leaves the game on the loading
screen. `SETSARGEWEAPON SPECIAL MORTAR` loads.

## The blast

`MISSION.INI` stats go through the table of name and destination pairs
at `0x8009f554` (one word per difficulty). At mission start the code
from `0x8003cb1c` in `FUN_8003c534` copies the current difficulty's
values into a weapon table at `0x800acfd8`, 32 bytes a slot. Word 0 is
damage, word 1 blast damage, word 2 blast radius.

| Slot | Weapon |
|------|--------|
| 0 | rifle |
| 1 | automatic rifle |
| 2 | grenade |
| 3 | mortar |
| 4 | bazooka |
| 5 | flamethrower |
| 6 | explosives |
| 7 | mine |
| 13 | light gun |
| 14 | medium gun |
| 15 | cannon |

A read log of slot words 1 and 2 over the owner's MUL1 tape showed one
reader, at `0x8003d534` and `0x8003d548`, called from `0x8003eb5c`.
That is `FUN_8003d4f0`, 824 bytes, with one argument, the source:

- the slot is the half word at `+152`
- the position is the words at `+24`, `+28` and `+32` (x, y, height,
  1024 units to a map cell, y counted from the far edge)
- it visits the collision cells (8192 units) within the radius plus the
  word at `0x8009f0f0`; cell `(cx, cy)` is `0x800a03a8 + cx*1024 + cy*32`
- each object there whose size and distance are in reach takes blast
  damage, full within half the radius and falling to 0 at the radius,
  through its own damage method (`+88` and `+92` of its table at
  `+104`), with the slot's word 7
- last it calls `FUN_80045e54` with the slot's word 5 and the source,
  which spawns the blast's debris

## The hook

When a mod script reaches `FUN_8004ffc0` with an object, the host sets
the object's `+152` half word to 6, calls `FUN_8003d4f0` with the
object, and puts the half word and `ra` back. So `EXPLODE name` sets off
the game's own explosives blast where that object is, with
`ExplosiveExplosionDamage` and `ExplosiveExplosionRadius`.

The game parks objects that are not placed in collision cell (0,0).
`EXPLODE` of an unplaced `note` on MUL2 stopped the game on an
unaligned read at `0x8015000e`. The hook skips a blast whose cell box
reaches cell (0,0).

No disc script calls `EXPLODE`, so the hook changes nothing a disc
mission does.

Checks:

- Bootcamp, `EXPLODE GreenSarge`: Sarge's word `+468` went from 110 to
  10, the Normal blast damage of 100.
- MUL1, `PLACEOBJECT baz4 (33,113)` then `EXPLODE baz4`: tan's sarge on
  that cell went from 110 to 10, and debris spawned at the cell.
- MUL2, an unplaced `EXPLODE note`: no stop.

## Script rules

Learned while building the Big Shoe. Each is from a test run, not from
reading the parser through.

- `get_UNIT_ITEM` fires when that unit picks up that item. The parser
  (`FUN_80039c44`, from `0x80039f6c`) splits at the last `_` and stores
  event 9. On the disc only `key` and `note` items raise it. Picking up
  a weapon (`auto5` on MUL1) raised nothing.
- `TRIGGERDELAY` and `TIMEABSOLUTE` count seconds.
- `PLACEOBJECT item UNIT` puts the item where the unit stands.
- A trigger that no action sets, or that two actions set, or an event
  named by two rules, made every added rule stop firing. Give each
  trigger one source and one rule.
- A rule fires once. A `note` placed again after its pickup did not
  fire its rule again.
- `EXPLODE` twice in one rule hits twice. A sarge at the centre takes
  200 and dies, then respawns at full health.
