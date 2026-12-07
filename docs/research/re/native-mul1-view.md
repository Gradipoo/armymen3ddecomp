# Native MUL1 readable view

Phase 7 next task. The owner reports artifacts and tanks, trees, and
buildings appearing only on approach. Make that route readable enough
to record a human test at a chosen location in native MUL1.

The current single-slot path crops the original split display at
presentation. The localhost smoke showed 512x120 at `(0, 240)` for
slot 0 and `(0, 360)` for slot 1. That verifies the crop coordinates
for the smoke run. The SDL BMP is a readback of the presented image.
Use the raw display pixels to decide whether a landmark was drawn.
The Phase 5 Alpine replay is a regression check for the shared GPU
path. MUL1 needs a capture of its own.

## 1. Capture the reported failure

1. Replay a short two-pad tape from cold entry to a pose **after
   deployment**. Try the existing tank route in the
   [handoff](../../HANDOFF.md) if it reaches a useful pose through the
   current startup path. Pick a landmark that disappears or is
   corrupted and mark a stationary pose and the first pose on approach
   where it becomes recognizable. Record the tick, player slot, actor
   location and heading, and camera transform. Keep the input prefix
   and use the same owner data and configuration on each run.
2. At the chosen poses capture full raw 1024x512 BGR555 VRAM and the
   SDL readback from the same presented buffer. Log the original GP1
   display rectangle and the host source rectangle. Use the buffer
   selected for display after the ordering table has finished drawing
   it. A VBlank count alone can point at the wrong buffer. Crop the
   raw VRAM to the selected slot and inspect the raw and SDL versions
   side by side. Preserve both-slot output to catch crop or buffer
   selection errors.
3. Repeat the short tape to confirm the symptom. Keep the tape, captures,
   and traces under `build/`. If objects are absent or corrupted in raw
   VRAM, capture the same landmarks in retail MUL1 with a matched
   player, pose, camera, and display phase. Use a stationary pose
   first so the comparison does not depend on matching tick counts
   between runtimes.

## 2. Fix the first difference

| Observation | Next action |
| --- | --- |
| The expected landmark pixels are in raw VRAM and the SDL view loses or distorts them. | Check display origin, slot selection, aspect and texture sampling in [host_session.cpp](../../../components/recomp/host_session.cpp) and [sdl_platform.cpp](../../../components/platform/sdl_platform.cpp). Try explicit nearest sampling or a larger window if the comparison shows a sampling problem. Keep both-slot local play and the existing explicit slot selection. Preserve the intended display aspect. |
| Native and retail lose the same landmark at a matched pose. | Record the original visibility cutoff or occlusion. Preserve original fog and draw distance. Check whether the native route is usable with retail-equivalent visibility. |
| Retail shows the landmark and native raw VRAM loses or corrupts it. | Identify the draw primitive in the failing viewport. Capture the matching GP0/GP1 range in command order, with initial VRAM and draw state. Replay the same retail MUL1 stream through the native rasterizer and the reference GPU. Use the first differing packet or pixels to choose the next investigation. |

For the packet comparison, build on the
[Phase 5 replay procedure](native-gp0-raster.md) and
[`compare_vram.py`](../../../tools/compare_vram.py). Track skipped
commands by opcode and pending words at the sampled buffer flips.
Packets can span host batches. Check for unexplained skips, words
left unconsumed at the sampled flip, and differences in the landmark's
screen area.

If the **same** stream produces different pixels, check the relevant
raster or transfer operation and its draw environment. Mode 4 clip and
offset are candidates when packet bounds or state implicate them.
If the stream replays correctly but native live output omits or
misplaces the primitive, trace the first native difference back through
viewport state, ordering table, camera/GTE or visibility and submit.
Use [split OFY](call-800216e0-split-ofy.md) and the original path through
`FUN_800216e0` and generated `FUN_8006f19c` where the trace leads.
Change one responsible subsystem. Use a focused regression for the
confirmed cause and repeat the original failing MUL1 capture. The
[GPU research note](native-gp0-raster.md) records prior dead ends.

## 3. Record and replay in native

- Check the same before/after poses and approach using live native
  controls. The tank, tree and building used as route landmarks should
  be recognizable where retail displays them. Verify each player's
  camera and HUD and keep the local split view working. Compare gameplay
  checkpoints across the tested presentation choices.
- Have the owner use `AM3D_RECOMP_RECORD_PADS` to drive to the exact test
  spot and record the action. Preserve the complete cold-entry tape or
  retain the prefix and test inputs together. Save the checkpoint tick
  and pose so `AM3D_RECOMP_INPUT_PADS` can reach the same spot from cold
  entry. Require two replays to agree at the marked checkpoints.
- For the full Stage C match, also record deployment, flag pickup, flag
  return and the winner. Use retail for a targeted visibility or rules
  comparison if needed.

Reuse the existing tape and capture tools where they fit. Add a local
capture hook only if needed to obtain matched raw and presented frames.
Keep the replay command, tick and pose, buffer and slot rectangles,
artifact paths under `build/`, and the first difference that selects
a row in step 2. Include the closest working pose if the failure
cannot be reproduced. Run `python3 tools/pr_guard.py` and the affected
tests for any code change.

## Findings (2026-12-06)

Tape: `build/mul1-flag2ai.tape`. Pose A `--frames 1400` (post-mount).
Pose B `--frames 3173` (closest Flag2). Both: `skipped=0 leftover=0`,
GP1 and shown `0,240,512x240`, `local_slot=full`. Dumps under
`build/mul1-view/pose-a`, `pose-b`, and `pose-a2`.

Raw VRAM contains the tank, HUD, radar, mountains, and the infantry
in the lower half. The first difference was the SDL copy: 512x240
into 640x480 (1.25x by 2.0y) with default bilinear sampling. Integer
2x at 1024x480 used square framebuffer pixels. The translated session
opens 1280x720, nearest sampling, and pillarboxes the 4:3 GPU picture
in a 16:9 window. Local two-pad play still presents both 120-line
halves. Do not default-crop to slot 0.

Snow and nearby ground remain a high-frequency checkerboard in the
raw slot0 PPM (1-pixel contrast under the tank). That is the VRAM
row of the table above. Do not rewrite interpolation methods already
failed on Alpine. `MUL1.TMS` `TILESET.TIM` is 8-bit at VRAM `(896, 0)`
and matches the pose-A dump. `SNOWROCA.TIM` CLUT 0 is nonzero. Index 0
is not the zebra. A matched retail GP0 at a stationary pose is the
next check for that noise.

Pop-in: Bootcamp FogZ at `0x8009fe00` is 4096 and is not the gameplay
word. Mode 4 copies INI FogZ 24576 to `0x8009f844`. `FUN_8006f19c`
reads `0x80073100`. Direct two-player writes event 0 after
`FUN_8001b870`, so `FUN_8001be8c` does not copy the INI words (`bne`
at `0x80023e54` only calls it while event is 6). The cache stayed
`0x7fff`. The intercept now stores `0x8009f844` / `0x8009f848` at
`0x80073100` / `0x80073104` before event 0. Do not plant 24576. Do
not zero FogZ.

## Resolution (2026-12-06)

The checkerboard, missing terrain and short pop-in were not raster or
SDL faults. GTE SZ1 to SZ3 held whole words, so the packet builder at
`0x8006f19c` linked packets past the ordering table and overwrote the
terrain tile records at `0x800d6fd8`. See
[native-gte-registers.md](native-gte-registers.md).
