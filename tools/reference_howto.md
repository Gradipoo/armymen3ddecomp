# Reference dumps

The rasterizer is not started until you supply the first dump. These
files are comparison only. Do not commit them. Put them in
`tests/reference_local/`, which is gitignored.

Run the emulator yourself. Do not use a hardware renderer. Required
settings:

- software renderer
- native resolution, 1x
- no PGXP
- no widescreen
- no texture filtering
- no scaling
- no dither override and no true-color mode

Record the emulator name, version, and the date in `NOTES.md` when a
dump is accepted. The agent does not download or bundle the emulator.

## Legal screen

Use the same scripted input as the oracle run that stopped at vblank
2649 (`AM3D_CONTINUE=1`). At that displayed frame, save:

1. `tests/reference_local/legal-vram.bin`: the full VRAM image, 1024 by
   512, 16-bit little-endian, 1048576 bytes.
2. `tests/reference_local/legal-display.png`: the display-area screenshot
   at 1x. This file stays local.
3. `tests/reference_local/legal-display.txt`: three lines, the origin x,
   origin y, width, and height the emulator used. The oracle recorded
   origin `0,240` and size 320 by 240.

## Compare

```
python3 tools/compare_vram.py \
  tests/reference_local/legal-vram.bin \
  build/coverage-vram-legal.bin \
  --x 0 --y 240 --w 320 --h 240
```

The command prints hashes and the first differing pixel. It does not
write an image. The oracle file is an upload-only buffer. A difference
before any primitive is drawn is an upload or timing difference, not a
rasterizer bug.

Title and menu dumps use the same steps once those screens are reached.
The oracle has not reached a title screen.
