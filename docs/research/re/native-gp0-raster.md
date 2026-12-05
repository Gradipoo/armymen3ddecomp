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
soldier, and the HUD from original packets. The bounded cold probe
reaches its instruction cap at `0x80070850` after submitting Alpine
graphics. See `build/phase5-finish/native-cold.log`.

Owner dumps from PCSX-Redux `7637751d` plus
`build/research/behavior/alpine-control/after-cross.sstate` sit in
`tests/reference_local/alpine-a.bin` and `alpine-b.bin`. They are
1048576-byte little-endian 16-bit 1024 by 512 images. The two captures
match (`9e46a0e3c3e45cd25395159f3a9936e3946f7a253e77aa70ab04e5232d840d45`).
Do not commit them. Interpreter, OpenBIOS, `-safe`, no pad, empty
portable memory cards. Display 512 by 240 at `(0, 240)`.

The earlier cold run at 1e9 steps matches 89.04% of the presentation
in `alpine-a.bin`. At 2e9 steps it leaves `FUN_8006f19c` and matches
85.44%. Those are different points in the game update. Use the
same GPU command stream to check the rasterizer before comparing
whole game execution.

A PCSX-Redux `startDump` of `after-cross.sstate` records the original
Alpine lists. The old 97.68% result compared the first newly drawn
frame to `alpine-a.bin`, which is the initial VRAM from the dump.
At VSync 1 the dump has only set its initial drawing registers. At
VSync 2 the first list has painted VRAM at `y=240`. By VSync 5 the
display origin has switched to that buffer. The second list paints
the other buffer.

Use the same VSync for the retail capture and replay. Set `PCSX_STATE`
to `after-cross.sstate`, `PCSX_CAPTURE_VSYNC=5`, and `PCSX_OUT` to a
local output directory. Run PCSX-Redux with `-dofile` pointing to
`tools/pcsx/capture_gpd_frame.lua`. Repeat with the same emulator,
state, no input and empty cards in a separate output directory. The
commands below use `build/phase5-finish/checkpoint-a` and
`build/phase5-finish/checkpoint-b` for those directories.

```sh
out=build/phase5-finish
python3 tools/pcsx/gpd_to_gp0.py "$out/checkpoint-a/alpine-gpd.gpd" \
    "$out/first-presented" --through-vsync 5
SDL_VIDEODRIVER=dummy build/phase2-catalog/am3d_rasterize_gp0 "$out/first-presented.gp0" \
    "$out/first-presented.vram" "$out/first-presented.gp1" \
    "$out/first-presented-start.vram" "$out/first-presented.bmp"
python3 tools/compare_vram.py "$out/swanstation-a.vram" \
    "$out/first-presented.vram" --pair "$out/swanstation.vram" \
    --x 0 --y 240 --w 512 --h 240
```

The two live PCSX captures agree, as do their two dumps. Replay
consumes 17,979 GP0 words with nothing skipped or left over. The
SDL2 readback on macOS shows the field, soldier and HUD. The two
SwanStation software GPU renders and the native replay have the same
full VRAM SHA-256, `993dcf965a51a401718fc753c07cd819c63e5fcec21ec855b323cf47cd6e5bd9`.
`compare_vram.py` reports 0 of 122,880 display pixels differing.

The local reference program `build/phase5-finish/swan-oracle.py`
uses the installed SwanStation arm64 core (SHA-256
`eda3808ca52972fe6f10d2411c9328adf9f230806b8fcb0d07ad88ac3bb993b0`).
It loads the captured initial VRAM through GP0, writes the recorded
GP0 and GP1 words in order and reads all 1024 by 512 words back with
GP0 `0xc0`. Both runs completed after 17 host frames. The core and its
local BIOS are used for reference generation. The native boot reads
the owner's executable and disc. Keep the dumps and harness under
`build/`.

The `0x2e` mini-map quad at GP0 word 8,923 draws 4,368 modulated
pixels with the E1 dither bit set. The texels have bit 15 clear, so
they do not blend. The live PCSX renderer and its dump player omit
dither for the quad. SwanStation and the documented modulated
polygon rule agree with the native HUD. The final comparison against
live PCSX reports 3,827 differing display pixels, of which 2,470 are
from that quad. This comparison used emulator references on macOS.

SwanStation first differed on 1,274 visible pixels. Quantizing the
color and UV gradients to 12 fractional bits cuts this to 296.
The plane starts at the leftmost vertex with a half-unit bias.
Dither and quantize the foreground before the 5-bit blend. That
leaves four mismatches in GP0 triangle 6,020. The first and second
vertices tie for the leftmost X. Using the second vertex as the
interpolation origin clears those four. Ties favor the second vertex,
then the first. The public synthetic tests cover the tied vertex
and negative dither before subtractive blending.

Do not retry these methods. Pixel-center UVs dropped the native match
to 62.75%. Rounded 5-bit modulation dropped it to 82.38%. Transposing
the signed dither matrix dropped it to 72.19%. PCSX-Redux threshold
dither dropped the native match to 50.95% and the dumped-frame match
to 54.04%. Disabling dither dropped them to 65.99% and 70.25%.
Pixel-center coverage dropped them to 86.82% and 94.69%. Scanline DDA
coverage dropped the dumped-frame match to 96.45%. Splitting quads as
`0-2-3` dropped the native match to 59.73%. Replay a saved stream with
`am3d_rasterize_gp0`. Do not commit the GP0 dump.
