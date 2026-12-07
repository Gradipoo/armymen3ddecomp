# DuckStation reference dumps

The rasterizer does not start until the legal-screen dump is supplied.
These files are comparison only. Do not commit them. Put them in
`tests/reference_local/`, which is gitignored. Run DuckStation yourself.
The agent does not download or bundle it.

Setting names below are by meaning. Record the actual menu names and the
DuckStation version in the reference record in `NOTES.md`.

## Settings

Renderer: Software. Internal resolution 1x. PGXP off, including every
sub-option. Texture filtering Nearest. True color off. Scaled dithering
off. No forced dither. Widescreen hack off. Software renderer threading
off if that option exists.

Display: no crop, full display area. No scaling and no filtering.
Screenshots at internal resolution if that option is offered.

Emulation: a real NTSC-U BIOS. Fast boot off. CD read speedup off, seek
speedup off, preload off. CPU overclock 100%. Run-ahead off, rewind off,
fast-forward off. Interpreter if it is available.

Hardware: a digital pad in port 1. No memory cards. Cheats off, patches
off, enhancements off.

## Capture

The primary file is a full 1024 by 512 VRAM dump, 16-bit little-endian,
1048576 bytes. The secondary file is a 1x screenshot of the display area.

Identify the scene by what is on screen. The frame must be static, with
no fade. Do not identify it by frame number. The emulator's boot timing
is not the oracle's vblank 2649.

Capture each scene twice. If the two VRAM dumps differ, the reference is
invalid.

## Scenes

Scene 1 is the legal screen. It tests the upload path only. Save:

- `tests/reference_local/legal-a.bin` and `legal-b.bin` (the two VRAM dumps)
- `tests/reference_local/legal-display.png` (local only)
- `tests/reference_local/legal-display.txt` with the origin x, origin y,
  width, and height

Later rasterizer scenes must include textured polygons, semi-transparent
sprites, and dithered gradients. Pick them from the first menu screens
once this build reaches those screens, using the GP0 commands the trace
shows. Do not capture them yet.

This machine also dumps Alpine VRAM with PCSX-Redux and
`tools/pcsx/capture_vram.lua`. That path writes
`tests/reference_local/alpine-a.bin` and `alpine-b.bin`. Record the
emulator identity in `NOTES.md`. Do not commit the dumps.

## Compare

```
python3 tools/compare_vram.py \
  tests/reference_local/legal-a.bin \
  build/coverage-vram-legal.bin \
  --pair tests/reference_local/legal-b.bin \
  --x 0 --y 240 --w 320 --h 240
```

The command prints hashes and the first differing pixel. It does not
write an image. A difference in the upload-only oracle buffer is an
upload or timing difference, not a rasterizer bug.
