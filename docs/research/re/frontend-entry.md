# Original frontend from the executable entry

USA SLUS-00491. `FUN_800251f8` calls `FUN_8005d374` from `0x800257e0`
when the INI keys at `0x800257a8` return 0. Direct ALP1 and direct
two-player entry skip that call (see
[native-alp1-boot-select.md](native-alp1-boot-select.md)).
`AM3D_FRONTEND=1` turns the skip off. The original `FUN_8005d374` then
runs as translated code. These direct-entry patches are off with it:

- the `%s%d.pad` rewrite at `sprintf` (`0x80080c6c`),
- the two-player event patch after `FUN_8001b870`,
- the Continue return after `FUN_80065fb8`.

Host pacing starts at `0x8005d374` instead of the mission frame routine
at `0x80023c18`, so the menus read the host pad once per VBlank.

## Observed path

Captures from a hidden session with a pad tape. They stay under
`build/frontend/`.

| Screen | Input | Result |
| --- | --- | --- |
| `NO MEMORY CARD IN MEMORY CARD SLOT 1`, `RESCAN`, `CONTINUE WITHOUT LOADING` | Down, Cross | Main menu |
| `1 PLAYER`: `BOOTCAMP`, `NEW GAME`, `OPTIONS`, `2 PLAYERS`, `LOAD GAME` | Down twice, Cross | 2 Players menu |
| `2 PLAYERS`: `NEW GAME`, `LOAD GAME` (dimmed) | Cross | Map list |
| `CHOOSE MAP`: `TANKS A LOT!`, `CABIN FEVER`, `SNAKE CANYON`, `CLEAN UP THIS MESS!`, `SANTA PLASTICO` | Cross on the first | Split-screen unit placement |

With pad 2 unplugged, the cursor stopped at `OPTIONS` and did not move
to `2 PLAYERS`. With `AM3D_TWO_PLAYER=1` pad 2 is plugged in and idle,
and the cursor reached `2 PLAYERS`. The menu code that makes that check
is not traced. Cross on `OPTIONS` opens `AUDIO`, `DIFFICULTY`,
`CREDITS`, `CONTROLLER 1` and `CONTROLLER 2`.

The first map loads as the same MUL1 split screen as the direct entry.
Both halves show `PLACE THESE UNITS` with Rifleman 1, Grenadier 0 and
Bazookaman 2, and `PRESS SELECT BUTTON FOR HELP`. The event word at
`0x8009f860` is 6 from frame 1163 on, the value the direct entry
patched to 0.

No translated stop, unresolved call or runtime failure occurred on this
path. The menus first ran at about one scene per ten VBlanks. That was
the GPU upload charge, now fixed (see
[native-host-vsync.md](native-host-vsync.md#image-upload-charge)).

## Open

- The lower lines of the main and options menus overlap. Compare with
  a retail capture before treating that as a draw bug.
- No movie played on this path. MDEC is not needed yet.
- The `2 PLAYERS` menu object at `0x800b465c` and its handler
  `FUN_8005ecb0` are where Stage C2 step 4 adds the online entry.

## NEW GAME mission

`1 PLAYER` opens with `NEW GAME` selected. On PCSX-Redux `7637751d`
from a cold boot, Cross on `NEW GAME` plays the intro, saves, and loads
Depot Run (`Campaign1_Mission1` in `MISSION.INI`, desert terrain, the
crate at the start). The table index `0x8009f87c` is 1, Normal.

Ours loaded Alpine. The direct ALP1 shortcut in `am3d_step` writes
campaign 1 and mission 0 at `0x8009f824` and `0x8009f828` when `pc` is
`0x80025858` or `0x800259fc`. It ran on the frontend too, so it
replaced the frontend's choice. It now runs only for the direct entry.
With that change our `NEW GAME` loads Depot Run with mode 3, campaign
and mission 0, and index 1, and `BOOTCAMP` loads mode 2, mission 7.
The menu screens and retail dumps stay under `build/phase6/idle-period/`.

The owner played the old build and saw Alpine, on Normal, as the first
mission. Enemy fire there felt much faster than the original's first
mission.
