# Two-player scenario keys

USA SLUS-00491, SHA-256
`21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`.
Track 1 matches `config/usa_track1.sha256`. This note identifies the
original two-player data keys. It does not implement networking.

The bytes `Capture` and `CAPTURE` are not in this executable. Flag
placement keys are present. Treat "Capture the Flag" as the mode those
keys belong to only after a retail run shows the rules.

## Keys

`FUN_80022f1c` (1928 bytes, through `0x800236a4`) loads these strings
with `lui` `0x800c` and `addiu`:

| Address | String | Load site |
| --- | --- | --- |
| `0x800bfb88` | `2Player_ID` | `0x80023274` |
| `0x800bfb94` | `2Player_Map%d_Name` | `0x800232b8` |
| `0x800bfbc0` | `2Player_Map%d_SargeFacing1` | `0x80023310` |
| `0x800bfbdc` | `2Player_Map%d_SargeFacing2` | `0x80023334` |
| `0x800bfc38` | `2Player_Map%d_Flag1_x` | `0x800233f4` |
| `0x800bfc50` | `2Player_Map%d_Flag1_y` | `0x8002341c` |
| `0x800bfc68` | `2Player_Map%d_Flag2_x` | `0x80023440` |
| `0x800bfc80` | `2Player_Map%d_Flag2_y` | `0x80023464` |

The same function also names `2Player_Map%d_DATrack`, `FogZ`, `FogShift`,
and `2Player_Map%d_%s`. One map record has a name, a track, two sarge
facings, fog, and two flag positions.

[call-80023274.md](call-80023274.md) already records the `2Player_ID`
load. `a0` is `0x800bfb88`, `a1` is 0, and the delay slot stores 0 at
`0x8009f8c0`. The callee `0x80063ed8` is not re-entered here.

`ENEMY FLAG` is at `0x800c1b20`. The load is `0x80043028`, inside
`FUN_80042b04`. That is a string use, not a proven scoring rule.

`Campaign` at `0x800bfeb8` is loaded from `0x800257a0` inside
`FUN_800251f8`. That is a different site from the two-player keys.

`Multiplayer ` at `0x800bfe34` has no `lui`/`addiu` pair from `0x800c`
and no stored absolute pointer. Do not call it the menu entry.

## Relationship

The two-player record is scenario data: a map name, two sarge facings,
and two flag positions. It uses the same sarge names as the campaign
actor path. It does not show a second controller, a second camera, or a
second health value yet. Alpine `--mission ALP1` is a Stage E leftover. Do not build a
replacement multiplayer engine from this note.

Map 1 is recovered in [mul1-two-player-map.md](mul1-two-player-map.md).
`2Player_ID=mul` names `DATA/MUL1.*`. Spawns come from `MUL1.TXT`, not
a PAD file.

## Next

A translated boot with `AM3D_TWO_PLAYER=1` formats `mul1.vab`. Local
two-pad tapes and a localhost lockstep pair run on that map. Listen
presents slot 0. Connect presents slot 1. See
[mul1-two-player-map.md](mul1-two-player-map.md). Do not add
`--mission MUL1`. Direct ALP1 still skips `FUN_8005d374` when that
flag is unset. First flag return stores 4 or 5 at `0x8009f860` and
ends with `Player %d Wins!`. MUL1 Start writes event 1 before that
capture. See [call-8004232c.md](call-8004232c.md).
