# Two-player menu objects

USA SLUS-00491. Static words come from the PS-X EXE (load `0x80010000`).
Live words come from RAM dumps of the translated session under `build/`.
This note records the menu objects the online entry uses. It corrects
the object named in [mul1-mode4-select.md](mul1-mode4-select.md).

## Menu state

`0x800d25e0` holds the current screen. [call-80028fb4.md](call-80028fb4.md)
and [call-80028e78.md](call-80028e78.md) read it.

- `+0x0c` halfword: the confirm mask. It read `0x4008` at frame 700 of
  the frontend tape.
- `+0x0e` halfword: the back mask. It read `0x1000`.
- `+0x14`: the sound `FUN_80045e54` plays on confirm.

## Screen object

`FUN_80028dd0(screen a0, back a1)` enters a screen.

- When `a1` is not 0 and the screen's `+0x10` differs from the current
  screen, it stores the current screen at `+0x10` (the parent).
- It stores `a0` at `0x800d25e0` and copies `+0x08` to `0x800d25e4`.
- It stores 1 at `+0xa4` of the state and resets `+0xa0` to `+0xb0`.
  `+0xb8` gets 3072.
- It calls `+0x00` when that word is not 0.

Header, 0x18 bytes:

| Offset | Meaning | Evidence |
| --- | --- | --- |
| `+0x00` | enter function, may be 0 | `FUN_80028dd0` |
| `+0x04` | per-frame function, may be 0 | `lw` at `0x80029510` in `FUN_80029050` |
| `+0x08` | value word pointer | `FUN_80028fb4` |
| `+0x0c` | unlock count pointer | `FUN_80028e88` |
| `+0x10` | parent screen | `FUN_80028dd0`, back at `0x80029540` |
| `+0x14` byte | cursor index | `FUN_80029050` |
| `+0x16` byte | selectable items from the top | `lbu` at `0x8002911c` |
| `+0x17` byte | item count | `FUN_80028e88` loop bound |

Items follow the header, 28 bytes each:

| Offset | Meaning |
| --- | --- |
| `+0x00` | low half x or `0xffff`, high half y |
| `+0x04` | 1 selectable, 3 shown dim, 0 title |
| `+0x08` | label string |
| `+0x0c` | function called on confirm, may be 0 |
| `+0x10` | argument |
| `+0x14` | value |
| `+0x18` | next screen, may be 0 |

`FUN_80029050` runs the menu each frame.

- Up (pad bit `0x10`) lowers `+0x14` when it is not 0. `sb` at `0x800290fc`.
- Down (pad bit `0x40`) raises `+0x14` while it is below `+0x16` minus 1.
  `sb` at `0x80029134`.
- Left and right pick the nearest item by position.
- Confirm plays the sound, calls the item's `+0x0c` when not 0, then
  calls `FUN_80028dd0(next, 1)` when `+0x18` is not 0.
- Back calls `FUN_80028dd0(parent, 0)`.

Rows on screen step by `0xa0` in y. Titles sit above the first row.

## Main menu

Screen `0x800b3f9c`. Enter `FUN_8005e6e0`, per-frame `FUN_8005e768`.
Count word `0x06050000`: 6 items, 5 selectable.

| Item | Label | Next |
| --- | --- | --- |
| 0 | `Bootcamp` `0x800c38ac` | 0 |
| 1 | `New Game` `0x800c38a0` | `0x800b5160` |
| 2 | `Options` `0x800c3898` | `0x800b47dc` |
| 3 | `2 players` `0x800c388c` | `0x800b4324` (word at `0x800b4020`) |
| 4 | `Load Game` `0x800c3880`, dim | `0x800b405c` |
| 5 | title `1 Player` `0x800c3874` | |

## 2 Players screen

Screen `0x800b4324`. Enter `FUN_8005e908`. Per-frame `FUN_8005e930`.
Value word `0x8009f824`. Count word `0x03020000`: 3 items, 2 selectable.
The next object starts at `0x800b4390`, so the item list cannot grow in
place.

| Item | Position | Type | Label | Function | Next |
| --- | --- | --- | --- | --- | --- |
| 0 | `0x00000001` | 1 | `New Game` `0x800c38a0` | `FUN_80028fb4` | `0x800b4510` |
| 1 | `0x00a00001` | 3 | `Load game` `0x800c3900` | 0 | `0x800b465c` |
| 2 | `0xfec00001` | 0 | `2 Players` `0x800c38f4` | 0 | 0 |

`FUN_8005e908` calls `FUN_8005e930`, then `FUN_8006658c`.

`FUN_8005e930` checks the memory card through `FUN_80065fb8`.

- With a save, `sb` at `0x8005e9ac` stores 2 at `0x800b433a`. That is
  `+0x16` of `0x800b4324` by absolute address, not through the current
  screen.
- Without one, it stores 1 there and moves a cursor of 1 back to 0.

`FUN_8005fc54`, the per-frame function of `Loading game...`, enters
`0x800b4090` and stores `0x800b4324` as its parent (`sw` at `0x8005fcac`).

## Screens past 2 Players

- `0x800b4510`: New Game `Choose Map`. Enter `FUN_8005ec24` stores mode 4
  at `0x8009f820`. Value word `0x8009f828`. Count word `0x0b090000`.
- `0x800b465c`: the `Choose Map` reached from the dim `Load game` item.
  Enter `FUN_8005ecb0`, per-frame `FUN_8005edd0`, value word `0x8009f828`.
  Its items lead to `0x800b47a8`, `Loading game...` (enter `FUN_8005fbac`,
  per-frame `FUN_8005fc54`).

Direct two-player entry dispatches `FUN_8005ecb0` from the INI-miss skip.

## Frontend trace

Tape `build/frontend/fe-tool.pads`, frontend from the EXE entry. Watched
`0x800d25e0`.

| Frame | Screen |
| --- | --- |
| 1 | `0x800b3e88` |
| 13 | `0x800b3f14` |
| 341 | `0x800b3f9c` main menu |
| 621 | `0x800b4324` 2 Players |
| 801 | `0x800b4510` Choose Map, mode 4 |
| 1001 | `0x800b4324` |
| 1002 | `0x800b3ee0` |
| 1158 | 0, the match loads |

## Unused RAM

Five dumps stayed 0 over `0x80000000` to `0x80010000`:

- frames 700 and 1199 of the frontend tape,
- frames 2000, 4000 and 6264 of `build/mul1-keyboard2.pads`.

This is the retail kernel area. The native kernel did not write there in
those runs. The online entry puts its objects at `0x8000e000`.

## Online entry

`components/recomp/online_menu.cpp` writes these objects when the
frontend runs. `AM3D_ONLINE_MENU=0` leaves the original menu.

- `0x8000e000`: a copy of the 2 Players screen. Rows are New Game,
  Online, Load game and the title, at y 0, `0xa0`, `0x140` and `-320`.
  The main menu word at `0x800b4020` points here.
- `0x8000e100`: the Online screen. Rows Host game (value 1), Join game
  (value 2) and the title. No enter or per-frame function.
- `0x8000e180`: the labels `Online`, `Host game` and `Join game`.

Three host functions sit at addresses the game never runs. The runtime
dispatches them as overrides.

- `0x8000e1f0`, the copy's enter function, calls `FUN_8005e908`.
- `0x8000e1f4`, the copy's per-frame function, calls `FUN_8005e930`.
- Both then set the copy's `+0x16` to the original's plus 1 and keep
  the cursor below it. With no save, New Game and Online are
  selectable. With a save, Load game is too.
- `0x8000e1f8`, the Join game confirm function, stores the row's
  value. The host ends the session at the next VBlank.

Host game leads to `0x8000e200`, a copy of the New Game `Choose Map`
screen `0x800b4510` with the same rows, title and value word
`0x8009f828`. See [two-player-maps.md](two-player-maps.md).

- `0x8000e1fc`, the copy's enter function, dispatches the original
  enter `FUN_8005ec24`, then copies the ten row labels and the
  selectable count from `0x800b4510`.
- `0x8000e34c`, the copy's row confirm, stores the row's value as the
  map and chooses Host game. The host ends the session at the next
  VBlank.

The session then starts again from the EXE entry through the direct
two-player entry (`FUN_8005ecb0`) with lockstep on. Host game listens
on `[online] listen` with the chosen map. Join game connects to
`[online] join` and sends map `any`, so it plays the host's map. The
handshake hash covers every file under `DATA`, `MISSION.INI` and the
EXE beside it, through `AM3D_MODS` when set. See
[two-player-maps.md](two-player-maps.md#gameplay-inputs).

Known quirk: after a failed load, `FUN_8005fc54` sets the parent of
`0x800b4090` to the original screen, so going back from there shows
the original 2 Players screen without Online.

### Evidence

- `test_online_menu` checks the objects on planted words and the three
  host functions through the dispatcher. Disc-free.
- Replaying `build/frontend/fe-tool.pads` (1,200 frames) with the entry
  gives the same event, screen and unit words on every frame as the
  replay without it. Only `pc` at the VBlank differs, on frames 621 to
  1087, while the longer menu is drawn.
- `python3 tools/mul1_native.py online build/mul1-keyboard2` ran a
  localhost pair through the menus. Each peer replayed that tape to
  frame 700, picked Online, then Host game or Join game. Both restarted
  into the match and fed their column of the owner's keyboard tape.
  Both logs matched each other and the direct replay on all 6,265
  frames. Both applied the recorded pads.
- Window captures of the 2 Players copy and the Online screen show the
  rows in the game's font. They stay under `build/`.

### Limits

- The joining player does not see which map the host picked until the
  match loads.
- The address comes from the settings file. There is no text entry.
- While the host waits, or Join connects, a wait screen in our own
  lettering is shown. Before December 7, 2026 no window was open
  during the wait, so on macOS Online looked like a crash. Join now
  retries until a host answers. Esc or Triangle on the wait screen
  restarts into the original menus. Hidden runs still give up after
  30 seconds. `test_lockstep` checks the timed accept and connect. A
  hidden host and join pair after this change gave matching logs. The
  wait screen itself is not checked by a test.
- The evidence above was taken before the CPU cycle model change of
  [cpu-cycle-model.md](cpu-cycle-model.md). It is not run again.
- `listen` and `join` take an IPv4 address.
