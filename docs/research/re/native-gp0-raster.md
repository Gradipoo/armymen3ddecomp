# Native GP0 raster

The original submit path stores GP0 words and GP1 control writes. The
rasterizer paints `FillVram` from public GPU command sizes. See
[GPU commands](https://psx-spx.consoledev.net/graphicsprocessingunitgpu/).

It draws fill rectangles (`0x02`), CPU-to-VRAM copies (`0xa0`), VRAM
copies (`0x80`), polygons, lines, and rectangles. Drawing-environment
words `0xe1` through `0xe6` clip, offset, page, window, and mask.
GP1 words 0 through 8 track the display rectangle.

The disc-free test checks a fill, a three-pixel upload, a VRAM copy, a
flat quad, a gouraud triangle, a polyline, a 1x1 rectangle, paletted
texels with mask bit 15, and a 512 by 240 display at origin `(0, 240)`.

With `AM3D_RECOMP_BOOT_STEPS=200000000`, a 755,204-word stream paints
with leftover 0 and skipped 0. SDL2 presents the tracked 512 by 240
view. A 1,000,000,000-step run shows the Alpine field, the player
soldier, and the HUD from original packets.

Owner dumps from PCSX-Redux `7637751d` plus
`build/research/behavior/alpine-control/after-cross.sstate` sit in
`tests/reference_local/alpine-a.bin` and `alpine-b.bin`. They are
1048576-byte little-endian 16-bit 1024 by 512 images. The two captures
match (`9e46a0e3c3e45cd25395159f3a9936e3946f7a253e77aa70ab04e5232d840d45`).
Do not commit them. Interpreter, OpenBIOS, `-safe`, no pad, empty
portable memory cards. Display 512 by 240 at `(0, 240)`.
Texture UVs round to nearest when interpolating. That raises the 512
by 240 match to 85.42%. `compare_vram.py` first differs at `(510, 243)`:
retail `8000`, native `41ee`. Sampling UVs at the pixel center dropped
the match to 62.75%. Rounding 5-bit modulation dropped it to 82.38%.
Both of those were reverted. Replay a saved stream with
`am3d_rasterize_gp0`. Do not commit the GP0 dump.
