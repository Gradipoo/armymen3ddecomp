# Keyboard and mouse prompts

USA SLUS-00491. Host feature. Not a retail behavior and not a byte
match. Code: `components/platform/prompt_glyphs.cpp`, the hook in
`components/platform/gp0_raster.cpp`, device tracking in
`components/platform/sdl_platform.cpp`. Disc-free test:
`tests/test_prompt_glyphs.cpp`.

## How the game draws its glyphs

The face button glyphs are characters of the game's fonts. In the
executable the unit placement help is the string at `0x800beed8`:
`]  PREVIOUS UNIT`, `` `  NEXT UNIT``, `^  PLACE ATTACK`,
`_  PLACE DEFEND`. The bootcamp briefings in `DATA/ALP8.MI0` to
`ALP8.MI9` use the same four characters, for example
`To fire, press the ` button.`

| Character | Button | Colour (GP0 `0xBBGGRR`) |
| --- | --- | --- |
| `]` | triangle | `0x00fe00`, green |
| `` ` `` | cross | `0xfefe00`, cyan |
| `^` | circle | `0x0000fe`, red |
| `_` | square | `0xfe00fe`, magenta |

None of the game's text is textured. A log of the commands that wrote
two pixels of the placement screen at VBlank 1,590 of
`build/mulmaps/help.pads` showed:

- The `P` of `PLACE THESE UNITS` is written by flat polylines (GP0
  `0x48`). `FUN_8007c4ec` draws that font through DrawPrim
  (`0x80086b60`).
- The help panel's green triangle is written by an opaque flat quad
  (`0x28`) with colour `0x00fe00`. Each glyph is several such quads, each
  under 24 pixels on a side. The four colours above come from the same
  log, in the column of the help panel's glyphs.

No textured rectangle, VRAM copy or upload drew any of that text, so a
texture swap cannot replace a glyph.

The frontend draws the same glyphs from flat quads at a lower level. The
`SELECT` and `GO BACK` bar of the menus uses `0xbebe00` for the cross and
`0x00be00` for the triangle (frame 700 of `build/frontend/fe-tool.pads`,
frame 1500 of a NEW GAME tape). The bootcamp briefings use `0xfefe00`
(frame 1900 of `build/mulmaps/boot.pads`, `TO EXIT A DIRECTIONS SCREEN,
PRESS THE ` BUTTON.`). So the host matches the pattern, not one value:
each channel is 0 or one shared level of at least `0x80`, and the lit
channels name the glyph.

## What the host does

While the player uses the keyboard or mouse, the host rasterizer treats
an opaque flat polygon of one of the four colour patterns, no larger than 24 by
24 pixels, as part of a glyph. It does not draw it. Touching parts of
one glyph join into one box. At the end of the batch it draws a key cap
over each box: a dark cap with a border in the glyph colour and the key
in white, from a 3 by 5 pixel font in our code. The cap widens to fit a
three letter label.

The label is the first key bound to that button in `[keys]`, or its
mouse button when no key is bound. With the default bindings the caps
read Q, SPC, F and E.

`[video] prompts` chooses the mode. `auto`, the default, shows key caps
after a new press on the keyboard or mouse and the original glyphs after
a new press on a controller. It starts with the original glyphs.
`keyboard` and `controller` fix the mode. `--prompts` sets it on the
command line.

The game never sees any of this. The host rasterizer only draws the
host's picture, and the guest does not read VRAM back. Only GP0 words
the host already received change how they are drawn.

## Checks

- `test_prompt_glyphs`: colours, labels, a two part glyph drawn as one
  cap, a large quad and a semi-transparent quad of a glyph colour left
  alone, a cap widened for a three letter label, and the device rule.
- VBlank 1,590 of `build/mulmaps/help.pads` with `--prompts keyboard`,
  in full view and in the split screen: Q, SPC, F and E caps sit where
  the triangle, cross, circle and square were, in each half. The
  checkpoint log is identical to the run without key caps.
- Frame 700 of `build/frontend/fe-tool.pads` (the 2 PLAYERS menu): the
  bar reads SPC SELECT and Q GO BACK.
- Frame 1900 of `build/mulmaps/boot.pads` (BOOTCAMP from the main menu):
  the briefing reads PRESS THE SPC BUTTON.
- Frame 9000 of `build/mul1-frontend.pads` and frame 2500 of
  `build/mulmaps/boot.pads` (in play): the VRAM with `--prompts keyboard`
  is identical to the VRAM without. No other polygon was taken for a
  glyph or a word there.

## Words that name a button

Text also names buttons by word. The executable has `PRESS SELECT
BUTTON FOR HELP` at `0x800bee98`. The bootcamp briefings in
`ALP8.MI0` to `MI9` name R1, R2, L2, `the down button` and `the
directional buttons`. The game draws them with two fonts.

The small font is `FUN_8007c4ec`. Its arguments are x, y, colour and a
packet pointer, then on the stack a size, a background flag and the
string (`sp+24`). An x or y of -1 continues from `0x800e1930` and
`0x800e1934`. The font header is at `0x800c410c`: first character
`0x20`, last `0x7e`, advance 6, line 8, then a pointer to the stroke
data and a table of offsets. Each character is a count of strokes, and
each stroke a count of points with x and y in 4 bits each. One point is a
`0x68` dot, two a `0x40` line, more a `0x48` polyline. The routine scales
by the DISPENV's width over 320 and height over 240, read with
GetDispEnv (`0x800872f0`) from `0x800b7634`. So each character takes a
cell of `6 * width / 320` by `8 * height / 240` pixels, and a line
break starts the next row at x.

The large font draws one line with `FUN_80060c30`; its string is the
fifth argument (`sp+16`). For each letter it calls `FUN_8006f19c` from
`0x80060d38` (return `0x80060d40`) with the letter's model from the table
at `0x80066e34`, one word per character from the space. The model's
advance is its word at `+16` (`FUN_80064470`). A space adds 64. The
letters go through the GTE, so a letter's screen box is the range of
SXY2 over the projections made during its call.

A briefing keeps each letter apart. `FUN_80061ec4` draws the count at
`0x800b593c` of 72 byte records from `0x800d8ab8`. A record holds the
letter as a one character string at `+36` and its x and y in the large
font's units at `+40` and `+44`, and each is drawn by its own
`FUN_80060c30` call from `0x80061f44`. The records are not in text
order. With the test briefing below, record addresses ran `o t t u b 2 L
e h T .` and then `T h e R 1 b u t t o n`.

The host finds the words while keyboard prompts show:

- Small font: at the call it reads the string and works out each
  word's cell box.
- Large font line: at the call it reads the line. During each letter
  of a word it grows that word's box by every projected point.
- Briefing: at the call it reads the records, sorts them into lines by
  y and x, and puts a space where one letter ends at least 32 units
  before the next begins. Then it boxes each word's letters as above.

A word counts when the next word is BUTTON or BUTTONS: SELECT, START,
L1, L2, R1, R2, UP, DOWN, LEFT, RIGHT and DIRECTIONAL. THE BUTTONS names
none. The boxes made before a list goes to the GPU go with that list.
The host rasterizer then skips opaque grey or white text whose every
point is inside a box, and draws a key cap with a grey border over the
box where its first part was drawn. The cap hugs its label. DIRECTIONAL
is the four direction keys in one label, WASD with the default keys, or
DIR when one of them is longer than a letter.

These reads use `guest_word`, which charges no time, and change no guest
state.

Checks:

- VBlank 1,590 of `build/mulmaps/help.pads`, keyboard prompts, full
  view: PRESS TAB BUTTON FOR HELP. The checkpoint log is identical to
  the run without key caps.
- Frame 4000 of `build/mul1-frontend.pads`, split screen: both halves
  read PRESS TAB BUTTON FOR HELP. One box gives a cap in each half.
- A local mod (`build/mods-prompts/DATA/ALP8.MI9`, same size) changes
  the first briefing to `The R1 button will\zoom. The L2 button and\the
  directional buttons\roll. SELECT button.` At frame 1500 of
  `build/mulmaps/boot.pads` it reads THE C BUTTON WILL, THE 1 BUTTON,
  THE WASD BUTTONS and TAB BUTTON.
- `test_prompt_glyphs`: the word finder, small font boxes, a briefing
  line rebuilt from letters out of order, and text hidden inside a box
  with grey and coloured primitives left alone.

## Open

- The word BUTTON stays. Saying KEY would need the host to draw the
  game's letters, which it does not.
- The real bootcamp briefings that name R1, R2 and L2 come up when
  Sarge walks under a range sign. Only the modded first briefing was
  captured.
- A briefing letter still flying in has a moving x, so its line may
  rebuild with a wrong space for those frames.
- In a local two-player session one person may use a controller and the
  other the keyboard. The caps follow whichever was pressed last, for
  both halves.
