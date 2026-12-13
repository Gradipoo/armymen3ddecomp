# Online full view

USA SLUS-00491. Host feature for online play. Not a retail behavior and
not a byte match. Code: `components/recomp/full_view.cpp` and
`full_view_dispatch` in `components/recomp/runtime.cpp`. Disc-free test:
`tests/test_full_view.cpp`.

## Why

The two-player match (mode 4 at `0x8009f820`) draws each player's view
into a 120-line half of one 512x240 buffer. Online, each peer showed its
half stretched to the window. The halves are not squashed. Each is a
512x120 strip of the view, so the stretched strip looked tall and thin
and showed little of the scene.

A peer cannot simply draw its own view another way. The CPU cycle model
([cpu-cycle-model.md](cpu-cycle-model.md)) makes the game's loop timing
depend on the work it does, and lockstep needs the same work on both
peers. Full view gives both peers the same work: both draw both views
at full height. Only the host rasterizer differs. It draws the local
player's ordering table and turns the other one's drawing commands into
NOP words, which keep their count and so their GPU time.

## How mode 4 draws a picture

`FUN_80023c18` is the frame. At `0x80024770` it loads the mode word.
Mode 4 runs two view blocks. The single view at `0x800248e0` is the
campaign's.

| Block | SetGeomOffset (`0x8007e130`) | `FUN_80076020` | Camera | Ordering table |
| --- | --- | --- | --- | --- |
| top, `0x80024780` | `0x100`, `0x3c` | `0, 0x200, 0, 0x78` | word at `0x800a8408` | `+0x98c` of `0x8009f820` |
| bottom, `0x8002483c` | `0x100`, `0x3c` | `0, 0x200, 0x78, 0xf0` | word at `0x800a840c` | `+0x994` |
| single, `0x800248e0` | `0x100`, `0x78` | `0, 0x200, 0, 0xf0` | word at `0x800a8408` | `+0x98c` |

`FUN_80076020` takes a rectangle as left, right, top, bottom. Its fill
of the view background uses it. The capture at frame 3000 of the
owner's win tape showed fills of `0,0,512,120` and `0,120,512,120`.

Each block then calls `FUN_80057848` and `FUN_80035e8c` with the view's
camera and table. `FUN_80035e8c` calls the soldier submit `FUN_800216e0`
([call-800216e0-split-ofy.md](call-800216e0-split-ofy.md)).

The tables go out at the end of the frame. In mode 4 the frame
registers the DrawSync callback `FUN_80022e78` at `0x80024f58`, sets the
draw environment with SetDefDrawEnv (`0x8008aafc`, returns to
`0x80024fbc`) at the buffer top with height `0x78`, then calls
`FUN_8007c11c` with the top table (returns to `0x80024fe0`).
`FUN_8007c11c` waits with DrawSync, sets the callback and calls
DrawOTag. When that list ends, `FUN_80022e78` sets the environment 120
lines lower with height `0x78` (returns to `0x80022ec0`) and sends the
bottom table, copied to `+0x99c` at `0x80024f70` (returns to
`0x80022ed8`). Its callback `FUN_80022e0c` sends a full-screen table
from `0x800d1524` with height `0xf0` (returns to `0x80022e68`).

## The HUD

The HUD sprites come from the soldier submit. A store trace on sprite
code `0x64` named `FUN_800216e0` called from `FUN_80035e8c`. In mode 4
each Y it uses is the campaign's minus 120: `0xd6` and `0x5e` at
`0x800219c0`, `0xc6` and `0x4e` at `0x80021af8`, `0xc1` and `0x49` at
`0x80021e68`, `+0xb9` and `+0x41` at `0x80022004`, and minus `0x78` at
`0x80022264`. These are inline constants, so full view runs the whole
submit with the mode word set to 3 and puts 4 back after it. Mode 3
also runs the block at `0x80021c28`, which draws one model per count at
actor `+0x1c8`, and the check at `0x800223a0`. Both peers run it the
same way.

## What full view changes

While the mode word is 4, by callee and return address:

| Call | Change |
| --- | --- |
| SetGeomOffset from `0x80024780` and `0x8002483c` | OFY `0x90` |
| `FUN_80076020` from `0x800247a4` | bottom `0xf0` |
| `FUN_80076020` from `0x80024850` | top `0` |
| SetDefDrawEnv from `0x80024fb4` | height `0xf0` |
| SetDefDrawEnv from `0x80022eb8` | top at the buffer, height `0xf0` |
| `FUN_800216e0` | runs with mode 3 |
| `FUN_800278ec` | runs with mode 3 up to its call of `FUN_800274fc` (returns to `0x80027aa8`) |
| `FUN_8007c11c` from `0x80024fd8` and `0x80022ed0` | tags the top and bottom table |
| SetGeomOffset from `0x8001ca1c` | OFY `0x78` (placement help panel) |
| `FUN_8007c4ec` from `0x8001c890` | Y plus 120 (placement prompt) |

The campaign's OFY is `0x78`. With it the split-screen camera showed
the sky fill on lines 233 to 239 of the picture: polygons reached past
the bottom, but the ground nearest the camera was missing. OFY `0x90`
filled those lines.

A host shows the full buffer. The other view's list still goes to the
GPU. `hide_drawing` turns its fills, polygons, lines and rectangles into
NOPs and keeps transfers and drawing state. The list ends with a 2x1
VRAM copy of `0,0` to itself. It stays.

## Checks

- Frame 3000 of `build/mul1-human-win1.pads` with full view, once as
  slot 0 and once as slot 1: each shows its player's view on the whole
  screen with the HUD soldier and weapon at the bottom left and the map
  at the top right. Both checkpoint logs are identical.
- `python3 tools/mul1_native.py lockstep build/mul1-human-win1
  --full-view`: the listener showed slot 0 and the connector slot 1,
  both peers logged the same checkpoints on all 8,362 frames, and both
  applied the recorded pads. The flag return was not reached.
- Full view changes the game's timing. A tape recorded with the split
  screen does not reach its recorded milestones with full view, and the
  handshake sends a version of its own (now 7) so a full-view peer only
  plays another one.

## Object screen test

`FUN_800278ec` draws one object: characters, trees, rocks and the other
models. Nothing calls it with `jal`; each object's table reaches it. It
projects the object's centre and a radius with the view's offset, then
at `0x80027a04` loads the mode word. In mode 4 it keeps the object only
when the sphere's Y range meets 0 to `0x79` (`slti` at `0x80027a54`).
In any other mode the bound is `0xf1` (`0x80027a8c`). X is 0 to `0x201`
in both.

A full view is 240 lines with OFY `0x90`, so the mode 4 test dropped
every object whose sphere lay below line 120: nearby soldiers, trees
and rocks vanished, and flickered as they crossed the middle of the
screen. The ground is not drawn through it and stayed.

Full view now sets the mode word to 3 when `FUN_800278ec` is called in
mode 4 and puts 4 back at its first call after the test, `FUN_800274fc`
from `0x80027aa8`, so the object's own drawing sees the split screen
as before. A culled object returns without that call, and the mode is
put back when it returns. No other `slti` or `sltiu` against `0x79`
sits near a mode word load. Both peers run it the same way. The work
changes, so the full-view handshake version is now 7.

## Blending

A full view blends between pictures like the campaign. See
[frame-blend.md](frame-blend.md#online-full-view).

## Placement help

`FUN_8001be8c` runs only while the event word `0x8009f860` is 6, unit
placement. `jal` at `0x80023e60` calls it for player 0 and `jal` at
`0x80023e6c` for player 1, each with that player's table. The block at
`0x8001c9f0` runs when bit 0 of the halfword at `0x800dd74c + 124 *
player` is set. That bit is Select. The block sets OFY `0x3c` at
`0x8001ca1c` and the bottom rectangle at `0x8001ca30`, then draws the
help panel: Triangle previous unit, X next unit, Circle place attack,
Square place defend. The screen says PRESS SELECT BUTTON FOR HELP.

A capture with Select held on both pads at VBlank 1,590 of
`build/mulmaps/help.pads` (MUL1 from the menus) shows the panel in each
split half. With full view as slot 0 and as slot 1 the placement view
fills the screen, and the unit list, map and help panel sit in the top
120 lines for both players.

### Layout in full view

A trace of every call `FUN_8001be8c` made at VBlank 1,590, with its
arguments, showed where each part goes. `FUN_8007c4ec` draws text with
X in a0, Y in a1 and the string in the stack word at `sp+24`:

| Call | Y | Text |
| --- | --- | --- |
| `0x8001c860` | 16 | `PLACE THESE UNITS` (`0x800bee84`) |
| `0x8001c890` | 100 | `PRESS SELECT BUTTON FOR HELP` (`0x800bee98`) |
| `0x8001c8e0` and `0x8001c91c` | 30, 40, 50 | unit names and counts |

The help panel's text goes through the GTE after SetGeomOffset
`0x100, 0x3c` at `0x8001ca1c`. Its box is four corners at
`0x8001cb64` to `0x8001cb94` (`FUN_8007100c`, `FUN_8007103c`,
`FUN_8007106c`, `FUN_8007109c`) with X 145 to 360 and Y 35 to 97. Each
corner function loads a GTE screen register. The map at the top right
is drawn by `FUN_8007b150` from `0x8001c5e4`.

Full view now changes two of these calls. SetGeomOffset at `0x8001ca1c`
gets OFY `0x78`, so the help panel sits in the middle of the screen.
The prompt at `0x8001c890` moves down 120 lines to Y 220. The title,
unit list and map stay at the top. A first try also moved the four box
corners down 60. The box then landed 120 lines lower, below its text,
so the corners take the GTE offset too. Only the offset changes.

The same capture with full view as slot 0 and as slot 1 shows the title
and unit list at the top left, the map at the top right, the help panel
with its box in the middle and the prompt at the bottom for both
players. Only arguments change, so the game does the same work. A
lockstep pair of `build/mul1-frontend` with full view logged the same
checkpoints as before the change on every frame.

## Open

- The placement title, unit list and map keep their split-half places
  at the top. They are not spread over the whole screen.
- Local split screen on one computer keeps the original halves.
