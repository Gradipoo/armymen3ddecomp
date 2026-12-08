# Two-player maps 1 to 5

USA SLUS-00491. Owner `MISSION.INI` lists five live two-player maps:

| Index | Map | Name | Units to place |
| --- | --- | --- | --- |
| 0 | MUL1 | Tanks a lot! | 1 rifleman, 2 bazookamen |
| 1 | MUL2 | Cabin Fever | 4 riflemen, 1 grenadier, 1 bazookaman |
| 2 | MUL3 | Snake Canyon | 1 of each |
| 3 | MUL4 | Clean up this mess! | 1 of each |
| 4 | MUL5 | Santa Plastico | none |

A commented Map 4 block, Via del fuego, sits above the live Map 4. See
[mul1-two-player-map.md](mul1-two-player-map.md) for the INI keys and
the `%s%d.xxx` formatter that turns the index into the file name.

## Choose Map

Screen `0x800b4510`, value word `0x8009f828`, 11 items. Rows 0 to 9
confirm through `FUN_8005eed4` with values 0 to 9. Row 10 is the title
`Choose Map` (`0x800c3950`). Row labels are 0 in the EXE.

`FUN_8005ec24` is the enter function.

- `sw` at `0x8005ec34` stores mode 4 at `0x8009f820`.
- The loop from `0x8005ec4c` to `0x8005ec78` copies the word at
  `0x8009f820 + 0x448 + 4 * i` into the label of row i (`sw` at
  `0x8005ec58`) for i from 0 to 9. Those words are the INI map name
  pointers.
- The selectable count starts at 9 and becomes the first i whose name
  is 0 (`move` at `0x8005ec68`). `sb` at `0x8005ec84` stores it at
  `0x800b4526`, `+0x16` of the screen, by absolute address.
- When the count is 8 or more, `jal` at `0x8005ec98` calls unnamed
  `FUN_8005e5a0`. With five maps it is not called.

`FUN_8005eed4` is the row confirm. `jal` at `0x8005eedc` calls
`FUN_80028fb4`, which stores the row value at the value word. `sw` at
`0x8005eef0` then stores 1 at `0x800d8aa0`.

`FUN_8005ecb0`, the direct two-player entry, also walks the map names.
`lw` at `0x8005ed08` saves the word at `0x8009f828`. The loop stores
each index there for its card check (`sw` at `0x8005ed3c`). `sw` at
`0x8005ed7c` puts the saved word back. A map index stored before the
entry is still there after it.

## Local play

Tapes in `build/mulmaps/` replay `build/frontend/fe-tool.pads` to the
Choose Map screen, press Down 0 to 4 times, and confirm. Each one then
places units with Square and the D-pad on each pad, answers the memory
card prompt (Down, then X on pad 1) and plays both pads for 8,000
VBlanks in all.

| Map | Index at `0x8009f828` | Placement from | Memory card prompt | Playing |
| --- | --- | --- | --- | --- |
| MUL1 | 0 | VBlank 1231 | 2314 | 2564 |
| MUL2 | 1 | 1227 | 2411 | 2663 |
| MUL3 | 2 | 1239 | 2362 | 2613 |
| MUL4 | 3 | 1240 | 2263 | 2515 |
| MUL5 | 4 | none | none | about 1220 |

The VBlank columns are where `0x800a0200` changed: 6 at placement, 7
at the prompt, 0 in play. All five runs ended with `failures=0`.
Window captures at VBlank 8,000 show both players in each map. On MUL2
player 1 was in a vehicle on water. The captures stay under `build/`.

Both pads drive the memory card prompt. A first try kept pressing
Square and the D-pad on pad 2 after placement ended. Those presses
moved the prompt's cursor and chose Rescan, so the "Saving..." box
stayed on screen during play on MUL1 and MUL2. The game did this, not
the runtime. The tapes above stop each pad when its placement ends.

## Online

The Online entry now offers Choose Map to the host. Host game leads to
a copy of `0x800b4510` at `0x8000e200`. Its enter dispatches
`FUN_8005ec24` and copies the labels and the count. Its rows store the
map and end the menus. See
[two-player-menu-objects.md](two-player-menu-objects.md#online-entry).

The session starts again through the direct entry. The runtime stores
the map index at `0x8009f828` after `FUN_8005e640` and before
`FUN_8005ecb0`, the same word `FUN_8005eed4` writes. Guest stores do
not charge CPU time, so map 1 keeps its timing.

The handshake is version 3, or 4 with full view. The hash covers the
TXT and MAP files of all five maps. The host sends its map. Join sends
`any` (`0xffffffff`) and takes the host's map. Two `any` peers, or two
different maps, are refused. A map of 10 or more from the host is
refused.

### Evidence

- `test_lockstep` cases 42 and 43: Join takes map 3 from the host, and
  two `any` peers are refused. Disc-free.
- `test_online_menu` plants the original Choose Map, then checks the
  copy, its enter with a stand-in for `FUN_8005ec24`, and a confirm on
  row 3. Disc-free.
- `python3 tools/mul1_native.py online build/mul1-human-win1` (map 1):
  both peers matched on all 8,362 frames, applied the recorded pads,
  and equalled the direct replay from `check`.
- The same with `--map 3`: the host picked Snake Canyon in the copy.
  Both peers matched on all 8,362 frames and applied the recorded pads.
  At frame 3,000 the watched MUL1 sarge and tank words hold other data,
  so map 3 loaded, not map 1.

## Limits

- The joining player does not see the host's map until it loads.
- Only map 1 has owner tapes. The other maps were played only by the
  synthetic tapes above. Nobody has won a match on them here.
- The MUL1 tape replayed on map 3 is not a match anyone played. It
  only shows both peers stay in step.
