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
and drops weapons on `on_power`. Flag cells come from INI keys.

## Scoring

`FUN_80042b04` stores 1 at object `+0x1c0` on the `ENEMY FLAG` pickup.
`FUN_8004232c` then tests mode 4. While that word is 1, the actor AABB
is compared with own Flag1 or Flag2 from the INI words at `0x8009fd58`
and `0x8009fda8`. A hit stores 4 at `0x8009f860` for carry slot 0, else
5. `FUN_80023c18` treats that edge as match end: 4 writes screen 5 at
`0x800a0200`, 5 writes screen 6. `FUN_8005e380` formats
`Player %d Wins!`. The first flag return ends the match. See
[call-8004232c.md](call-8004232c.md). This is the original path. It is
not a live retail recording.

### Native human win

On December 6, 2026 the owner played one MUL1 match in the translated
window with `tools/mul1_native.py record`. Pad 1 was a live
controller. Pad 2 stayed neutral. The tape is 8,362 frames
(`build/mul1-human-win1.pads`, sha256 `d58c99fb...6d52`, local only).
GreenTank2 first moves at frame 1497. Past the y=122 ridge the tank
reached about `(28.7, 110)` by frame 4000. GreenSarge was on foot near
`(32..34, 102..103)` between frames 4000 and 6000, then drove back. The
sarge walked the last leg through `(87, 197)`. At frame 8064 it stood
at `(92.3, 198.1)` inside the Flag1 window and `0x8009f860` became 4.
At frame 8068 `0x800a0200` became 5, the Player 1 win screen.
`tools/mul1_native.py check` replayed the tape twice from cold entry
without a window. Both checkpoint logs matched each other and the live
log, with the same two frames. This is native evidence for the
original flag return and match end. It is not a retail comparison.

### Windows replay

On December 6, 2026 the owner built the translated session on a Windows
x64 PC with Visual Studio 2022 Build Tools, the ClangCL toolset and
vcpkg SDL2, at `agent/decomp` `7a203f4c`. `tools/mul1_native.py check
build/mul1-keyboard2` replayed the owner's 6,265-frame keyboard and
mouse tape (sha256 `d8f7cda2...3d`) twice from cold entry, and both
replays matched. Its `replay1.tsv` matched the macOS ARM64 reference log
(sha256 `9c37782c...23bb` there) on every line. Only the line endings
differ. Under the current GPU timing this tape no longer reaches the
flag return, so the comparison covers 6,265 frames of input, position
and event words, not the win. The same comparison with a tape that
reaches the win is still open.

### Linux replay

On December 8, 2026 the translated session was built for Linux x86-64
in Docker (`am3d-phase6:x86-64`, Ubuntu 24.04, GCC 13.3, Release,
`-DAM3D_WITH_SDL2=ON`) at `agent/decomp` `668f4205`. The host was
macOS ARM64, so the container ran under x86-64 emulation.
`tools/mul1_native.py check` replayed the owner's frontend tape
`build/mul1-frontend.pads` (sha256 `3f9837fc...ea64`) twice from the
original menus. Both replays matched each other and the live recording
milestones. The flag return was at frame 12154 and the win screen at
12158. The Linux `replay1.tsv` is byte identical to the macOS ARM64 log
at the same commit (sha256 `513d96a8...825c`), pc column included, on
all 12,832 frames. ctest in the container passed 850 tests. 11 tests
that need extracted retail files were skipped, because that build tree
had no extracted disc.

### macOS and Linux pair

The same day a lockstep pair ran across the two builds. `lockstep
--side listen --address 0.0.0.0:47391` ran the macOS ARM64 build on the
Mac. `lockstep --side connect` ran the Linux x86-64 build in the Docker
container and dialed the Mac at `192.168.65.254:47391`, the address
`host.docker.internal` resolves to there. The TCP connection left the
Linux VM through Docker Desktop's network. It did not use loopback in
either process. The listener fed pad 1 of `build/mul1-frontend.pads`
and the connector pad 2, from the original menus. `tools/mul1_native.py
compare` found both checkpoint logs equal on all 12,832 frames, and
equal to the single-process `replay1.tsv`. Both applied pad logs equal
the tape. Both peers saw the flag return at 12154 and the win screen at
12158. This is two CPU types and two compilers in step. It is not two
physical computers, and nobody played live.

The join address must be a numeric IPv4 address. `lockstep_connect_wait`
parses it with `inet_pton`, so a host name such as
`host.docker.internal` fails.

MSVC `CL.exe` crashed with an access violation (`-1073741819`) while
generating code for the generated `functions_*.cpp` shards, so the
Windows game build uses `-T ClangCL`. The disc-free CI build still uses
MSVC.

A 60-frame idle tape keeps `0x8009f860` at 6 and `0x800a0200` at 0.
Flag1 words are `0x5d, 0xc7` (93, 199). Flag2 words are `0x23, 0x75`
(35, 117). Player records at `0x800a8408` / `0x800a840c` point at
actors whose cells are GreenSarge `(93, 196)` and TanSarge1
`(33, 113)`. Camera table pointer `0x8009eaf0` stays 0, so
`FUN_8001b870` stores 6. Event 6 skips `FUN_80057794`. The inverted
pad half at `0x800dd74e` treats Start as bit 8. After
`0x800d1594 >= 124`, pad 1 Start (`fff7`) writes 1 at `0x8009f860`
and 2 at `0x800a0200`. Cross then restores the saved 6. Up during
event 1 leaves the sarge cells unchanged. `SETUSERCONTROL` is on the
tanks. GreenTank1 is object `0x80134ed8` at `(87, 187)`. GreenTank2 is
`0x80134a94` at `(81, 193)`. TanTank1 is `0x801340a8` at `(24, 108)`.
TanTank2 is `0x80133e28` at `(19, 108)`. Pad 1 Up does not change those
XY words in event 6 or event 1. Occupancy count stays 1.

`FUN_8005ecb0` and `FUN_80065fb8` run. Dummy NewCard lets Continue
`FUN_80059de4` return 7. `FUN_8001b870` still stores 6 when
`0x8009eaf0` is 0. The skip writes event 0 so `FUN_80057794` runs.
Pad 1 Up (bit 4, `ffef`) and Down (bit 6, `ffbf`) move GreenSarge
along spawn facing. 200 Down frames walk `(93, 196)` to `(94, 192)`.
Left (`ff7f`) stores `-128` at actor `+0x298` through `FUN_80043d18`.
Right (`ffdf`) stores `127`. Heading halves at `+0x144` change.
80 Left frames take heading `0x733` to `0xdb3`. `0` is south in the
12-bit heading, increasing counterclockwise. West is `0xC00`. Spawn
`0x733` is NNE. Down walks facing. Up walks the reverse.
SETUSERCONTROL ran: opcode 6 in `FUN_80038be4` calls `FUN_8004ff70`,
which stores 0 at object `+268`. Live tanks `uc=0`. Sarge `uc=1`.
`FUN_80056920` is occupancy cell-claim, not pad drive. Player
wrappers stay the sarges after `FUN_80041d20` on the last DEPLOY.
Height map at `0x800a023c` (`0x801a6b40`) uses index
`((y>>10)+1)<<8+(x>>10)`. Flag1 plateau is boxed by height 240
along x=87 y=201-190 except gap `87,197` (height 0). Tape
`mul1-gapw2` walks west through `87,198` to `85,198`. Inner `+440`
fills with `0x801349f4` at `(82, 192)` next to GreenTank2
`(81, 193)` when `FUN_80042b04` runs. `FUN_80034050` calls
`FUN_800343cc` when that list is set and pad `& 0xB000`. A held
Square teleports to `(79, 193)` and clears the list.

Mounted pad drives GreenTank2. Watch tank XY `0x80134aac` /
`0x80134ab0`, not the sarge wrap cell. From north, `ff9f` curves
west and `ff3f` curves east. Height-64 at `(73, 162)` blocks north
from `(72, 162)`. Open around it is x=74-77. Host cell-scan
`hflag` dumps y=175-110 x=30-80. `#` is height 240. `x` is
medium. Tanks stop on both. Ridge y=122 x=31-35 is `#`. x=30 at
y=122 is open. Closest tape `build/mul1-flag2ai.tsv` ends tank
`(35, 126)` manhattan 9 from Flag2. Next: west to x=30 on y=123-126,
north on x=30, east onto `(35, 117)`, carry 1, return Flag1.
`build/mul1-flag2aj.tape` was interrupted.
A scored two-pad replay is still open. The recorder writes both pads
once per VBlank (`pads.tape`, optional `pad1.tape` / `pad2.tape`).
Native replay uses `AM3D_RECOMP_INPUT_PADS`. Run
`sh tools/pcsx/run_mul1_record.sh` for a retail match. Fill
`session.txt`. Keep tapes under `build/`.

Watch `0x8009f860` and `0x800a0200` on that replay. Do not add
`--mission MUL1`.

## Lockstep

Peers hash `DATA/MUL1.TXT` and `DATA/MUL1.MAP` through `resolver_hash`
(mods first). The handshake also sends version `1` and map index 0.
Since December 8, 2026 Join takes the host's map, and the hash covers
every file under `DATA`, `MISSION.INI` and the executable. The version
is 5 (6 with full view). See
[two-player-maps.md](two-player-maps.md#gameplay-inputs).
A hash, version, or map mismatch rejects the join. `AM3D_LOCKSTEP_LISTEN`
is a port on `127.0.0.1`, or `host:port` for an explicit bind.
`AM3D_LOCKSTEP_CONNECT` is `host:port`. A dropped peer ends the session.
A 20-frame localhost idle pair matched 21 TSV lines and `gp0` 396466.
Listen presented `0,240,512x120` slot 0. Connect presented
`0,360,512x120` slot 1. Listen Up and connect idle left inverted pad 1
`0x10` at `0x800dd74c` and pad 2 `0` at `0x800dd7c8` on both peers.
Both peers with one shared `AM3D_MODS` overlay matched the same 20
frames. A mismatched hash printed `lockstep gameplay hash mismatch`
and exited 2. Disc-free `test_lockstep` covers match, hash mismatch,
version mismatch, map mismatch, and disconnect.

The owner's 8,362-frame win tape also ran through a localhost pair
(`tools/mul1_native.py lockstep`). The listener fed pad 1 and
presented slot 0. The connector fed pad 2 and presented slot 1. Both
peers logged identical checkpoints on every frame, submitted 27,306,157
GP0 words each, and applied the recorded pads. Event, screen, sarge
and tank words matched the single-process replay on every frame. Both
peers stored event 4 at frame 8064 and screen 5 at frame 8068. The
tool hashes the extracted files in the `resolver_hash` layout. A C
call of `resolver_hash` gave the same digest. This is one machine on
loopback, not two computers.

Launch on this machine from `build/program/am3d_native_session` with
`AM3D_TWO_PLAYER=1`, `AM3D_LOCKSTEP_HASH` of resolved `DATA/MUL1.TXT`
and `DATA/MUL1.MAP`, `AM3D_LOCKSTEP_MAP=0`, and `AM3D_RECOMP_TRACK_*`.
One process sets `AM3D_LOCKSTEP_LISTEN=127.0.0.1:PORT`. The other sets
`AM3D_LOCKSTEP_CONNECT=127.0.0.1:PORT`. Same `AM3D_MODS` on both peers
for a shared overlay. Two computers bind a private address instead of
loopback. That pair is not run here.

## Mods overlay

`AM3D_MODS` replaces ISO user bytes for indexed files. A same-size
`DATA/MUL1.TXT` overlay interned one extra name. Intern count at
`0x800abeac` became 9. Disc-free `cd_overlay` checks `DATA/A.BIN`.
