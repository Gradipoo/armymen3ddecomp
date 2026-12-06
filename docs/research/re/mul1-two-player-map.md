# Two-player map 1 (MUL1)

USA SLUS-00491. `FUN_80022f1c` (1928 bytes, through `0x800236a4`) loads
the `2Player_*` keys with `sprintf` then `FUN_80063ed8`. See
[multiplayer-entry.md](multiplayer-entry.md). This note recovers one
original map from `MISSION.INI` and `DATA/MUL1.*`. It is not a native
body for `FUN_80022f1c`.

## Record

`2Player_ID` is `mul`. The same `%s%d.xxx` formatter used for campaign
`alp` / `des` / `bay` therefore names `mul1` files.

Owner `MISSION.INI` map 1:

| Key | Value |
| --- | --- |
| Name | Tanks a lot! |
| DATrack | 11 |
| SargeFacing1 | -162 |
| SargeFacing2 | 180 |
| FogZ | 24576 |
| FogShift | 3 |
| Rifleman | 1 |
| Grenadier | 0 |
| Bazookaman | 2 |
| Tank | 0 |
| Jeep | 0 |
| Rect1 | 70, 54, 30, 20 |
| Rect2 | 28, 130, 30, 30 |
| Flag1 | 93, 199 |
| Flag2 | 35, 117 |

Five live maps exist (1 through 5). A commented Map 4 block named Via
del fuego sits above the live Map 4 Clean up this mess!. Lines that
start with `;` are comments. `FUN_80022f1c` still formats
`2Player_Map%d_Flag1_x` and the other flag keys.

## Files

`DATA/MUL1.AI`, `.GLB`, `.MAP`, `.MDL`, `.MIS`, `.OBJ`, `.SCN`,
`.TMS`, `.TXT`. There is no `MUL1.PAD` or `MUL1.VAB`. Spawns come from
the script, not a PAD file.

`MUL1.TXT` comment is `Multiplayer alp7`. Startup undeploys then
deploys:

- GreenTank1 `(87, 187)`, GreenTank2 `(81, 193)`
- TanTank1 `(24, 108)`, TanTank2 `(19, 108)`
- GreenSarge `(93, 196)`, TanSarge1 `(33, 113)`

`SETUSERCONTROL` hits both green tanks, both tan tanks. Sarge cells sit
next to Flag1 `(93, 199)` and Flag2 `(35, 117)`.

PAD `power` 4 GREEN. `on_power` then delayed weapon drops. That is
script text, not a proven scoring rule.

## Checks

Disc-free `two_player_ini` parses a synthetic INI with the same key
names. `two_player_ini_retail` reads owner `MISSION.INI` when present
and checks map 1 id `mul`, name, flags, and facings.

## Formatter

`FUN_800251f8` calls `FUN_80023848` then `FUN_80022f1c`. After that
return, `lw` at `0x80025974` reads the mode word at `0x8009f820`.
`bne` at `0x8002597c` skips a mode-2 block when the word is not 2.
`bne` at `0x800259bc` skips to the campaign arm at `0x800259fc` when
the word is not 4.

Mode 4 is two-player. `lw` at `0x800259c8` loads `a2` from
`0x444(s1)`, which is `0x8009fc64`. That word is the `2Player_ID`
pointer stored by `FUN_80022f1c` (`call-80023288.md`). `lw` at
`0x800259c4` loads the map index from `0x8(s1)`. `addiu` at
`0x800259f0` adds 1. `jal` `sprintf` at `0x80025a44` uses format
`0x800bfecc` (`%s%d.xxx`). Map index 0 therefore names `mul1`.

The ALP1 host rewrite at `0x800259fc` is the campaign else arm. Do
not add a second intercept on the mode-4 arm. Do not add
`--mission MUL1`.

Cold start writes 3 at `0x8009f820`. After the first sprintf, `lw` at
`0x80025a70` reads `0x800a0168`. If that word is 2, `sw` at
`0x80025a80` writes mode 4. No `sw` of offset `0x948` exists in the
text image. The frontend writes mode 4 directly. `FUN_8005ecb0` is
the "2 Players" handler at object `0x800b465c`. See
[mul1-mode4-select.md](mul1-mode4-select.md).

## Translated boot

`AM3D_TWO_PLAYER=1` cold entry formats `mul1.vab`. Mode at `0x8009f820`
is 4. `2Player_ID` is `mul`. `%s%d.xxx` ran (`boot xxx=1`). The campaign
`sprintf` rewrite did not run.

A 60-frame `--translated` idle tape on both pads is repeatable. Mode
stays 4, map index 0, intern count 8, occupancy 1, scale `0x32`. Pad 1
Up and pad 2 Up each diverge from idle and from each other. Pad 2 Up
first changes PC on host frame 2. Direct ALP1 still skips `FUN_8005d374`
when `AM3D_TWO_PLAYER` is unset.

`MUL1.TXT` has no `greenwins` or `tanwins` trigger. It deploys units
and drops weapons on `on_power`. Flag cells come from INI keys. Stage C
still needs a retail scoring event and the original match-end rule.

## Lockstep

Peers hash `DATA/MUL1.TXT` and `DATA/MUL1.MAP` through `resolver_hash`
(mods first). `AM3D_LOCKSTEP_LISTEN` and `AM3D_LOCKSTEP_CONNECT` exchange
that hash, then one pad word per frame. A 20-frame localhost pair on
this map matched 21 TSV lines and `gp0` 396466.

## Mods overlay

`AM3D_MODS` replaces ISO user bytes for indexed files. A same-size
`DATA/MUL1.TXT` overlay interned one extra name. Intern count at
`0x800abeac` became 9. Disc-free `cd_overlay` checks `DATA/A.BIN`.
