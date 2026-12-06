# Handoff

Read this, [PLAN.md](PLAN.md), and [AGENTS.md](../AGENTS.md). [PLAN.md](PLAN.md)
is the roadmap. The greensarge command walk stays stopped. Do not
reconstruct the next rendering command by hand. Do not add another
one-word I/O stand-in. `wip/primary-local-edits` stays parked.

## Continuation

The active milestone is **Phase 7 Stage C**, a complete local MUL1
match. Observe one retail match through scoring and match end, then
use that evidence to verify a cold-start two-pad replay. Stage D can
use the existing localhost fixture to verify one full-screen camera
and HUD per player. See the [critical path](PLAN.md#critical-path).

The Phase 8 starter set landed. Readable actor `FUN_80011da0`,
camera `FUN_80018c28`, submit `FUN_800216e0`, intern `FUN_80038b00`,
clip copy `FUN_80018aec`, and script parse `FUN_80039c44` are in
`components/exe`. Same-RAM check is `tools/batch_diff.py --tier 8`
(6 pass). Packet builder `FUN_8006f19c` and the camera matrix path
still use generated code.
Owner stopped Phase 6 Alpine
through-victory tapes on December 5, 2026. Phase 6 is not complete.
The Alpine victory and campaign lane stays parked along with the
Tiny11 experiment. Windows x86-64 validation for the active MUL1 path
is a separate host check. Phase 4 original ALP1 init is reached. A fresh
launch from `0x8007f9f8` formats `alp1.pad` through original
`sprintf`. See
[native ALP1 boot select](research/re/native-alp1-boot-select.md).
The CMake runtime, synthetic pilot,
CTest and SDL2 checks passed on macOS, Linux and Windows in the
[Phase 1 verification run](https://github.com/Gradipoo/armymen3ddecomp/actions/runs/47207096236).

The opt-in whole-program library includes 2,118 catalog entries and
126 entries from the inventory, startup descriptors and discovery.
It links on macOS and detects both inline Alpine jump tables. The
capture replay matches all 249 watched entries through the existing
step limit. The first three DMA submissions match retail. The fourth
differs at word 378, as in the focused replay. See
[recomp-program.md](research/re/recomp-program.md).

The first native libgpu body is the reverse-table driver called by
`ClearOTagR`. Its six DMA payloads match the preceding whole-program
replay. See [native-libgpu-ordering-table.md](research/re/native-libgpu-ordering-table.md).
Use the [cold-entry probe](research/re/recomp-program.md#cold-entry-probe)
to select startup work. The USA EXE finishes its fills and passes the
[retail startup checks](research/re/native-retail-startup.md). The
[native interrupt controller](research/re/native-interrupt-controller.md)
gets fresh startup past the I_STAT acknowledge under `ResetCallback`.
Fresh startup passes [exception hook registration](research/re/native-exception-hook.md)
and [VSync and DMA callback setup](research/re/native-vsync-startup.md).
It passes [CD handler removal and the critical section exit](research/re/native-critical-section.md)
and [the GPU command and version query inside `ResetGraph`](research/re/native-gpu-startup.md).
It runs [GTE initialization](research/re/native-gte-startup.md) and
[the SPU startup transfer](research/re/native-spu-startup.md). It
[opens and enables the SPU event](research/re/native-bios-events.md)
and [sets the reverb work area](research/re/native-spu-startup.md#reverb-configuration).
It completes [memory card initialization](research/re/native-card-startup.md)
and [mounts the original CD data track](research/re/native-cd-startup.md)
when launched with `AM3D_DISC`. It passes
[CD volume setup and the drive-ready check](research/re/native-cd-startup.md#drive-ready-check).
The original game has [requested and received 13 sectors](research/re/native-cd-startup.md#original-sector-requests)
starting at LBA 16. The [corrected `CdGetToc2` translation](research/re/cd-toc-translation.md)
passes track enumeration. [Native root counters](research/re/native-root-counters.md)
pass `ResetRCnt(1)` at `0x8007fdb8`. Native `0x80085614` waits no
longer print `VSync: timeout`. A catalog split at `0x8007e208` had
returned before its epilogue and left `sp` 24 bytes low, so
`F_8007a628` restored the RAM fill into `s2`. Fall-through dispatch
to the next start restores that frame. See
[catalog split fall-through](research/re/catalog-split-fallthrough.md).
Native `SysDeqIntRP` and `SysEnqIntRP` keep the four priority
chains and walk them on VBlank. I_STAT accepts word access like
I_MASK. See [native-int-rp.md](research/re/native-int-rp.md).
The original `CdControl` path now positions the native drive through
`CD_cw`. It runs all 17 original file command cases. The
[digital pad serial path](research/re/native-pad-serial.md) gets past
the first controller exchange in a startup run. Native `ReadN` keeps
one file-backed sector pending and copies it through the original
`CdGetSector`. After each copy, DMA channel 3 completion runs
`startIntrDMA` at `0x80085fc8`, so the original data callback at
`0x8007490c` can take the 2,048-byte payload. See
[native CD command dispatch](research/re/native-cd-command-dispatch.md).

With `AM3D_RECOMP_BOOT_STEPS=200000000`, cold entry passes the
[empty-slot card probe](research/re/native-card-startup.md#empty-slot-response),
CD flush and SeekL. Interrupt polling on translated backward branches
lets the CD data callback at [0x8007b370](research/re/call-8007b370.md)
clear the original tight wait. DMA2 then submits the original
61,440-word image upload to GP0. See [DMA2 block upload](research/re/native-gpu-block-dma.md).
Native MDEC control and DMA0 complete `DecDCTReset` at `0x80090d9c`.
See [native MDEC reset](research/re/native-mdec-reset.md). Native
`CD_cw` accepts movie `ReadS` (`0x1b`) on the same pending-sector
stream as `ReadN`. See
[native CD command dispatch](research/re/native-cd-command-dispatch.md).
Native `StCdInterrupt` copies each `ReadS` sector into the movie ring.
See [native StCdInterrupt](research/re/native-st-cd-interrupt.md).
Native DMA1 completes `DecDCTout` so `DecDCToutCallback` can leave the
wait at `0x8007bf04`. See
[native MDEC output](research/re/native-mdec-output.md).
Native `StUnSetRing` skips the CD index port so the movie closer can
return. See [native StUnSetRing](research/re/native-st-unset-ring.md).
The file opener callback at `0x8007728c` is in the catalog. See
[call-8007728c.md](research/re/call-8007728c.md). Native SPU DMA4
completes `_spu_t`. See [native SPU DMA](research/re/native-spu-dma.md).
Native `CdControl` accepts `Play` (`0x03`). The counter-3 wait at
`0x8007d40c` ticks while the host VBlank clock is running.
Direct ALP1 skips `0x8005d374` when INI parse misses, so
`FUN_800251f8` continues the suffix walk. The catalog includes the
`jalr` comparator at `0x80075eec`. See
[call-80075eec.md](research/re/call-80075eec.md)
and [native ALP1 boot select](research/re/native-alp1-boot-select.md).
With `AM3D_RECOMP_BOOT_STEPS=200000000`, the probe enters the scenario
loader at `0x8004c124` and the frame dispatcher at `0x80023c18`. The
path buffer holds `alp1.vab`. Linked-list DMA2 now walks a 5,000-node
table, so `DrawSync` at `0x80088a38` returns. See
[DMA2 block upload](research/re/native-gpu-block-dma.md).
A 1,000,000,000-step run stays in original `FUN_8006f19c` with
11,788,126 GP0 words and `a0` in guest RAM at `0x8015fe34`.

Phase 5 passed on macOS. Native GP0 paints
fills, uploads, copies, polygons, lines, and rectangles into `FillVram`.
A 200,000,000-step run parsed 755,204 words with leftover 0 and skipped
0. SDL2 presents the tracked 512 by 240 view at `(0, 240)`. A
1,000,000,000-step run shows the Alpine field, the player soldier, and
the HUD. See [native GP0 raster](research/re/native-gp0-raster.md).
At VSync 5, SDL2 presents the first newly drawn display from the
retail after-Cross GPU stream. `compare_vram.py` matches both independent
SwanStation reference runs across all 122,880 visible pixels and the
entire VRAM image. Live PCSX-Redux captures locate the checkpoint. Its
software renderer still differs on 3,827 visible pixels. The references,
negative trials and replay commands are in
[native GP0 raster](research/re/native-gp0-raster.md).

Phase 6: `am3d_native_session --translated` starts the original EXE and
takes one host credit per VBlank after the frame routine starts.
After GPUSTAT bit 26 occupies 96 cycles per submitted GP0 word, the
209-frame and 706-frame owner-disc tapes still match on macOS ARM64
and Ubuntu x86-64 in Docker (`gp0` 1292129 and 3709241). The first 15
held Up frames match retail X/Z and scale `0x32`. Later held frames
drop to scale `0x21` while retail stays `0x32`. 128 cycles per word
delayed the first step. Leave the charge at 96. Fence contact is now
`0x3b856, 0x1fdc0` native vs `0x3b872, 0x1fdc7` retail. Original
`FUN_80038b00` interned 55 script names (`0x800abeac` = `0x37`),
including `greenwins`. See
[native-host-vsync.md](research/re/native-host-vsync.md) and
[alp1-script-intern.md](research/re/alp1-script-intern.md).
Phase 6 still needs Alpine through victory and the same tapes on
Windows. Keep the diagnostic `--mission ALP1` path as a fixture. Use
the same session input boundary for local and remote controllers.

Phase 7 has a runnable smoke test. Original map 1 loads as `mul1.vab`.
A 60-frame two-pad idle tape repeats. Pad 1 Up and pad 2 Up diverge.
A 20-frame localhost lockstep pair matches after hashing
`DATA/MUL1.TXT` and `DATA/MUL1.MAP`. `AM3D_MODS` overlays ISO user
bytes. A same-size `MUL1.TXT` overlay raised intern count from 8 to
9. See [mul1-two-player-map.md](research/re/mul1-two-player-map.md).
Use `AM3D_TWO_PLAYER=1` for the existing map entry. MUL1 scoring and
match end still need retail evidence. Follow the two-player rule
path from the scoring event. Keep the ALP1 skip of `FUN_8005d374`
when `AM3D_TWO_PLAYER` is unset.

Grow the shared runtime when the active route needs a service. Keep
guest memory, DMA, IRQs, timers, CD transport, pad snapshots and GP0
independent of the OS host. Use the existing SDL2 adapter and disc-free
tests. Keep the device clock deterministic. Keep the input tape,
gameplay checkpoints and resource overrides at the game session
boundary so the same simulation can use them during multiplayer.
Do not resume the parked boot lane at `0x80061fe4` or extend the
diagnostic Alpine mover.

December 3, 2026 owner decisions:

- Native C for the BIOS kernel calls the game reaches is allowed. No
  BIOS image and no ROM from `0xbfc00000`.
- One runtime subsystem, with tests, is one change.
- The GPU rasterizer is our code, written from public hardware docs.

## Last verified translation result

The captured-image replay reaches the soldier packet link at
`0x8006f738`. It links `0x800f18cc` into `0x800ca938`. The first three
DMA payloads match retail. The fourth list diverges at payload word
378. Phase 5 records a separate retail image comparison for the later
native session. See the earlier packet trace in
[boundary-compare.md](research/re/boundary-compare.md#dma-payload-after-the-second-submit),
[static-recomp-pilot.md](research/re/static-recomp-pilot.md).

The GTE leading-bit result now drives original `MatrixNormal`. Depth is
`0x386b` on both sides. The allocator at `0x80073df8` executes its full
range. All 200 retained retail watched entries match. The runtime-split
replay matches all 249 entries from the pre-split translated run and
reaches the step limit at `0x8002b6a4`. An earlier image run stopped
on `break` `0x1c00`. That handler jumps to BIOS ROM at `0xbfc002f8`.
Do not implement that ROM. Replace the library or kernel path that
reaches the break, or boot from the entry with native kernel calls.

The first accepted DMA list starts with GP0 `0xe3`. The soldier packet
at `0x800f18cc` starts with GP0 `0x3c` and carries 12 words.

## Stop

Do not resume the manual fetch that stopped at `0x8006d698`. The
automated compare has since followed the same command pointer on both
sides past that word. Use static translation, native PsyQ bodies, and
readable replacements. Generated game C stays under `build/`. Do not
adopt a MIPS interpreter, a JIT, a PlayStation BIOS image, BIOS ROM, or
an external emulator.

## Chains

Stages are in [PROGRESS.md](PROGRESS.md).

| Chain | Stage | What is integrated |
| --- | --- | --- |
| Player input to movement | 5 for Up, heading, and clip continuation | Not 6. Down, Cross, idle, and stopping are diagnostic or unknown. |
| Assets to the player | 2 | Slot selection only. Nothing is drawn. |
| Camera | 3 for the quarter-step only | The window camera stays diagnostic. |
| Collision | 1 | No blocked step in the native mover. |
| Combat | 0 | Square and R1 did not identify fire. |
| Enemy AI | 0 | No update. |
| Mission victory | 1 | Cross dismisses the objective text in retail captures. Not native. |

The diagnostic session is a retained fixture. After phase 4, original
initialization owns these chains.

## Integrated original behavior

- `RIFLE.LCA` ordinal 1 loads through `read_rifle_walk_clip` and
  `read_lca_clip`. Cursor bytes `1, 7, 2` set animation `+4` to 1,
  `+0xe` to 7, and `+0xf` to 2. When the index becomes 8,
  `call_80011da0` copies it to 2. It does not reset to 0.
  [research/re/call-80011da0-anim4.md](research/re/call-80011da0-anim4.md).
- Up plays that clip through `RotMatrix_gte`, `ApplyMatrixSV`, and
  `call_8004a0d8`. Samples include `(-43, 40, 0)` and the later file
  halves in `tests/test_rifle_lca.cpp`.
- Left is pad bit `0x80` and stores input `-128`. Right is bit `0x20`
  and stores `127`. `call_80044220` writes one 12-bit heading to
  `+0x144` and `+0x146`.
- `FUN_8007cc18` adds `0x14` when `0x8007f9ac` is `0x32`. Otherwise it
  adds `0x11`, `0x11`, then `0x10`. The native gate still runs every
  third host frame. That is not frame-rate independence.
  [research/re/call-8007cc18.md](research/re/call-8007cc18.md).
- `call_8002190c` selects embedded model `0x8006946c` from slot 0 at
  `0x8009f170`. `call_80021d48` selects side record `0x8006d530`.
  Actor `+0x74` is the name `greensarge` at `0x80135918`.
  [research/re/alpine-model-slot.md](research/re/alpine-model-slot.md).
- `call_800197fc` moves the derived pair one arithmetic quarter of the
  way toward its goal.
  [research/re/alpine-camera-caller.md](research/re/alpine-camera-caller.md).

## Diagnostic behavior that remains

Down, Cross, and the 5-degree turn still live in
`step_alp1_live_buttons` for buttons the original path does not own.
When the walk clip is loaded, Up, Left, and Right are removed from
that mask. The window camera, terrain follow, and the absence of a
soldier mesh are diagnostic. The signed byte at pad record `+0xa` is
passed as 0.

## Negative findings

Do not repeat these.

- Do not follow the `break` `0x1c00` handler into BIOS ROM.
- Do not hand-follow the greensarge fetch past `0x8006d698`.
- Do not treat PAD 50, 1252 as the player spawn.
- Do not draw a substitute mesh and call it greensarge.
- Do not arm the VSync frame credit before CD-DA play.
- Do not hardcode a captured heading scale list.
- `FUN_8007cbbc` does not choose two VSyncs versus three.
  [research/re/sim-step-dispatch.md](research/re/sim-step-dispatch.md).
- Idle clip selection is unknown.
  [research/re/alpine-idle-select.md](research/re/alpine-idle-select.md).

## Tools

- Ghidra 12.2 needs Java 25. `tools/ghidra/import.py` uses
  `GHIDRA_INSTALL_DIR` and `JAVA_HOME` when set. Decompiled C stays
  under `build/ghidra/`.
- Static translation: `tools/recomp_translate.py` emits host C under
  `build/recomp/`. The pilot and batch runner link
  `am3d_recomp_runtime`.
- PCSX-Redux on this machine is
  `/Applications/PCSX-Redux.app/Contents/MacOS/PCSX-Redux`. Fixture:
  `build/research/behavior/alpine-control/after-cross.sstate`. Bounded
  traces stay under `build/`.
- Function tags: `config/function_tags.csv`. 837 GAME, 468 LIBRARY,
  812 UNKNOWN.

## Blockers

1. Stage C needs a retail MUL1 scoring event and match end, followed by
   a complete native two-pad replay. The localhost result covers 20 frames.
2. Stage D needs a full-window camera and HUD for the local slot on each
   peer, an opt-in private connection between two computers, and a
   complete match with matching gameplay checkpoints and resolved data.
   Run the short replay on Windows x86-64 while the match work proceeds.
3. The parked Alpine lane still needs `greenwins` and the campaign.
   Fence contact and later Up-hold
   cadence still differ. Do not change the timer addends. Do not raise
   GPU occupy above 96 cycles per word. Occupancy lives at
   `0x800a84a0` (count `0x800a849c` is 12). `on_rescuepad` is overlay
   byte 20 in `ALP1.AI`. n123 heading `0x7a5` reached `(219, 120)` then
   `(218, 118)`. Overlay-20 tapes and Tiny11 cmake are parked. Combat,
   AI, objectives and failure stay open.
4. Remaining generated callees on the Phase 8 starters: packet builder
   `FUN_8006f19c` and camera matrix (`ApplyMatrixLV`, `FUN_8007ab9c`).
   Pad look uses readable `rsin`/`rcos`. Same-RAM covers idle camera
   and submit scene skip.

## Objectives

Long-term: native decompilation of Army Men 3D, USA SLUS-00491, on
macOS, Linux, and Windows. No MIPS interpreter. No PS1 BIOS image.
Mods and online multiplayer on that same simulation.

Finish one MUL1 match under the original rules, then run it privately
between two computers with one full-screen view per player. Use the
same game state and input slots for both paths. Verify the owner-disc
match on all three target hosts.

## Repository

Branch `agent/decomp`. Do not merge, rewrite, or delete parked branches.
Ask before a GitHub issue, pull request, or push. Stop if `tools/STOP`
exists or git is read-only, and say which one.

The USA disc, the executable, and extracted files stay local under
`build/` or the owner's cue folder. Do not commit them.

## Checks

```
python3 tools/pr_guard.py
python3 tools/lib_boundary_check.py
python3 tools/splat_check.py
python3 -m unittest discover -s tests
cmake -S . -B build && cmake --build build
ctest --test-dir build -C Release --output-on-failure
```

SDL mission window, when a display or the dummy driver is available:

```
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software \
  ./build/am3d_native_session --mission ALP1 --disc-root build/disc \
  --hidden --frames 1 --capture
```

The capture stays in `build/platform/`. Do not commit it.

For the runtime, also run `python3 tools/recomp_pilot.py --synthetic`.

## Notes

Research index: [research/re/alpine-slice-deps.md](research/re/alpine-slice-deps.md),
[formats/alp1-scn-map-spawn.md](formats/alp1-scn-map-spawn.md),
[PROGRESS.md](PROGRESS.md),
[research/re/static-recomp-pilot.md](research/re/static-recomp-pilot.md),
[research/re/mul1-two-player-map.md](research/re/mul1-two-player-map.md),
[research/re/mul1-mode4-select.md](research/re/mul1-mode4-select.md).
Platform calls stay the four CD entries in
[platform_api.md](platform_api.md) until an evidenced new entry is approved.
Phase 3 adds native PsyQ bodies inside the runtime.
