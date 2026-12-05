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
Texture UVs and Gouraud colors round to nearest when interpolating.
Semi-transparent non-raw pixels blend in 8-bit, then dither to 5-bit.
Together those raise a 1e9-step native stream to 89.04% of the owner
dump. `compare_vram.py` first differs at `(510, 243)`: retail `8000`,
native `41ee`. About 3.50% of that native display is still sky where
retail drew other pixels. Those primitives are not in the last native
ordering table. A 2e9-step run left `FUN_8006f19c` and dropped the
match to 85.44%. Do not reconstruct commands by hand.

A PCSX-Redux `startDump` of `after-cross.sstate` records the real
Alpine lists. `tools/pcsx/gpd_to_gp0.py` writes GP0, GP1, and start
VRAM. Replaying the first dumped frame through `am3d_rasterize_gp0`
matches 97.68% of `alpine-a.bin`. Sky is 100%. Most of the rest is
1 or 2 LSB on the HUD. Do not commit the dump.

Do not retry these methods. Pixel-center UVs dropped the native match
to 62.75%. Rounded 5-bit modulation dropped it to 82.38%. Transposing
the signed dither matrix dropped it to 72.19%. PCSX-Redux threshold
dither dropped the native match to 50.95% and the dumped-frame match
to 54.04%. Disabling dither dropped them to 65.99% and 70.25%.
Pixel-center coverage dropped them to 86.82% and 94.69%. Scanline DDA
coverage dropped the dumped-frame match to 96.45%. Splitting quads as
`0-2-3` dropped the native match to 59.73%. Replay a saved stream with
`am3d_rasterize_gp0`. Do not commit the GP0 dump.
