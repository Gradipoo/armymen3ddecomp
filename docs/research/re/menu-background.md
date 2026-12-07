# Menu background file for the launcher

The release launcher (`src/launcher/`) draws its menu over a picture from
the player's own disc, so it looks like the game. It reads two files
after the disc is extracted. Neither is in the repo or the release.

## DATA/AM3D.BG

USA SLUS-00491, 245,780 bytes, absolute LBA 21012 (NOTES.md, G5
entries). The frontend reads it during boot, before the title music
starts (NOTES.md, G5j).

Header, 20 bytes, little-endian words, read from the owner's extract:

| Offset | Bytes | Value |
| --- | --- | --- |
| 0x00 | `33 54 45 58` | ASCII `3TEX` |
| 0x04 | `01 00 00 00` | 1 |
| 0x08 | `00 02 00 00` | 512, the width |
| 0x0c | `f0 00 00 00` | 240, the height |
| 0x10 | `02 00 00 00` | 2, bytes per pixel |

Then 512 x 240 pixels from offset 0x14, row by row, as 15-bit PlayStation
colors (5 bits each of red, green and blue, low bits first). 20 + 512 x
240 x 2 = 245,780, the whole file.

`decode_menu_background` in `src/launcher/launcher_core.cpp` checks words
1 through 4 and the size. It does not check the `3TEX` tag. The other
`.BG` files on the disc (`AM3DPAL.BG`, `LEGALPAL.BG`, `NOPIRATE.BG`) are
245,760 bytes and start with zeros, so they have no such header and the
launcher does not read them.

Not checked: the code that reads this file, and whether the original
menu draws it at this size and place. The launcher stretches it to its
640 x 480 view.

## DATA/FRONT.TIM

The 4-bit soldier picture described in [front-tim.md](front-tim.md). The
launcher decodes it with `paint_front_tim` and draws palette entry 0 as
transparent.

## Lettering

The game's menu font has not been found. The launcher uses its own 5 x 7
capitals in `src/launcher/font.cpp`. It is not the game's font.
