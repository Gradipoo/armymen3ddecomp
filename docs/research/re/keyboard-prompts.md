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
- Frames 4000 and 9000 of `build/mul1-frontend.pads` and frame 2500 of
  `build/mulmaps/boot.pads` (in play): the VRAM with `--prompts keyboard`
  is identical to the VRAM without. No other polygon was taken for a
  glyph there.

## Open

- Words that name a button are not changed: `PRESS SELECT BUTTON FOR
  HELP`, and `R1`, `R2`, `L2` and `directional buttons` in the bootcamp
  briefings. They are line font text, so a swap needs to know which
  lines spell which word.
- In a local two-player session one person may use a controller and the
  other the keyboard. The caps follow whichever was pressed last, for
  both halves.
