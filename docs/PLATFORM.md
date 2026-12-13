# Host platform foundation

The optional SDL2 host implementation displays the known fill packet,
polls a controller, and paces synthetic frames. It is a platform test,
not a running Army Men scene. The roadmap's full platform milestone is
still open. No game files or assets are needed for this test.

## Build and run

The default build remains free of third-party runtime libraries. To build
the host test, supply SDL2 development files for your machine and enable:

```
cmake -S . -B build/host-sdl -DAM3D_WITH_SDL2=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/host-sdl --config Release
ctest --test-dir build/host-sdl -C Release --output-on-failure
```

SDL2's CMake package may need a local `CMAKE_PREFIX_PATH`. SDL2 2.0.14 or
later is required for the virtual controller test. No dependency is fetched
at configure time. Our code is GPL-3.0-or-later. SDL and sdl2-compat use the
zlib license. Their notice is kept in `third-party/SDL-LICENSE.txt`.

A single-configuration build with no `CMAKE_BUILD_TYPE` defaults to
Release. Without optimization the translated session runs about four
times slower.

On a single-configuration host build:

```
./build/host-sdl/am3d_platform_smoke --frames 120 --capture
```

On Windows with a multi-configuration generator, use the executable in
the selected configuration folder. The test opens a window and exits
after the requested number of frames. When `build/disc/DATA/FRONT.TIM`
is present, the window draws that 44 by 128 picture. The file stays
under `build/`. The layout is recorded in
[front-tim.md](research/re/front-tim.md). When the file is absent, the
window presents synthetic color bars.
A controller's D-pad moves the marker, its cross/A button changes the
marker color, and Start ends the test. Closing the window also ends it.
Keyboard and mouse bindings apply to the translated session. See
[Keyboard, mouse and output settings](#keyboard-mouse-and-output-settings).

PROTOTYPE rows 5 through 9 share a single CTest checklist, optional playable
SDL capture with the dummy video driver, and owner-disc skip rules. See
[prototype-verification-runbook.md](research/re/prototype-verification-runbook.md).

## Alpine movement replay

The disc-free `native_alp1_replay` check runs in the default CTest suite.
It feeds the same synthetic controller tape to the native Alpine movement
step with and without drawing. It checks position, 12-bit heading, turn
accumulator, animation cursor and time, and the VSync counter after each
input. The fixture covers forward motion, turning, release, clip wrap,
and pad disconnect with the current three-VSync sampling. Retail timing
and the complete mission state require separate checkpoints.

## Persistent native session

After building the optional SDL2 targets, run:

```
./build/host-sdl/am3d_native_session
```

The window stays open until closed or a controller Start press. D-pad holds
move the diagnostic marker. Cross/A toggles its color once per press.
FRONT.TIM is shown when present under the existing owner extract path.
No controller is required to display the window or close it.

For a bounded run, use `--frames 120`; add `--hidden` to omit pacing and
`--capture` to save the final image under `build/platform/native_session.bmp`.
`native_session` tests the shared update and draw functions without SDL;
`native_session_smoke` runs the executable using SDL's dummy driver.
See [the loop record](research/re/native-session-loop.md). This remains a
diagnostic session with screen-space movement, not a running retail mission.

Direct mission development entry reuses the owner PAD spawn loader:

```
./build/host-sdl/am3d_native_session --mission ALP1 --disc-root build/disc
```

When CMake has `AM3D_RECOMP_EXE`, the original path is:

```
./build/host-sdl/am3d_native_session --translated --hidden --frames 120
```

Set `AM3D_RECOMP_TRACK_*` as the cold probe does. After original mission
initialization, each host frame applies the pad snapshot and credits one
VBlank. `AM3D_RECOMP_INPUT_TAPE` can supply one hexadecimal pad word per
frame. `AM3D_RECOMP_INPUT_TAPE2` is pad 2 when `AM3D_TWO_PLAYER=1`.
`AM3D_RECOMP_INPUT_PADS` is both pads in player-slot order, one pair per
VBlank. Do not combine it with the single-pad tapes.
`AM3D_RECOMP_RECORD_PADS` writes the applied pair before each credit.
`AM3D_FRONTEND=1` starts from the original frontend instead of
skipping it, so the memory card screen, the main menu and the map list
come from the original code. With `AM3D_TWO_PLAYER=1` pad 2 is plugged
in, which the `2 PLAYERS` entry needs. See
[frontend-entry.md](research/re/frontend-entry.md).
`tools/mul1_native.py record --frontend` records a match from there.
`AM3D_RECOMP_CONTROL_STATE` and `AM3D_RECOMP_CONTROL_PADS` name two
pipes for an external controller. Before each frame the session writes
the frame number and the `AM3D_RECOMP_WATCH_WORDS` values in hex, then
reads one `pad1 pad2` line. End of input stops the session. The
original update still owns all game state. A controlled run recorded
with `AM3D_RECOMP_RECORD_PADS` replays to the same frames. A MUL1
mount at frame 834 matched on cold replay.
`AM3D_MODS` names a mods folder laid out like the disc. A file there replaces the disc file with the same path, at any size, and a file with a new upper case 8.3 name in a disc folder is added. Larger and new files are placed past the end of the disc, and the host serves changed directories that point at them. Each mod file prints one `mods:` line at mount. Online, both players need the same mods: the handshake hashes every file under `DATA`, `MISSION.INI`, the executable, and the files the mods add. See [mod-files.md](research/re/mod-files.md). A mod script's `EXPLODE` runs the game's explosives blast at the named object; the disc's body for it is empty ([mod-explode.md](research/re/mod-explode.md)).
`AM3D_RECOMP_WATCH_WORDS` and `AM3D_RECOMP_CHECKPOINT_LOG` select
guest words and the local TSV output. The TSV logs both applied pad
words (`buttons` and `buttons2`). `AM3D_LOCAL_SLOT` is 0 or 1 and
crops the presented display to one split half. A lockstep listen
defaults to slot 0. Connect defaults to slot 1. Local two-pad play
keeps the full split window. The translated session opens 1280 by 720
and presents with nearest-neighbor sampling. The GPU rectangle is a
4:3 picture, so a 16:9 window pillarboxes it. Do not use square
framebuffer pixels.
`--capture` and `AM3D_RECOMP_CAPTURE_DIR` write the SDL BMP, raw
1024x512 BGR555 VRAM, the GP1 and presented rectangles, and PPMs of
the full display plus each 120-line half. The translated summary prints the last
presented crop as `display=x,y,wxh slot=N`. A 20-frame MUL1 lockstep
pair printed slot 0 `0,240,512x120` and slot 1 `0,360,512x120`.
`AM3D_RECOMP_CELL_SCAN` is comma-separated `x,y` pairs. After the guest
stops it prints matching object bases whose `+0x18` / `+0x1c` cells
agree.
`AM3D_LOCKSTEP_LISTEN` is a port or
`host:port`. `AM3D_LOCKSTEP_MAP` is the map index from 0 in the
handshake (default 0). The direct two-player entry plays that map.
`any` takes the other peer's map. Join from the Online menu sends
`any`. A hash, version, or map mismatch rejects the join. `AM3D_RECOMP_SPAN_LOG` writes
cycle counts from `0x80023d54` to `0x80024f08`. See
[native-host-vsync.md](research/re/native-host-vsync.md).

Use `--mission ALP1 --synthetic` for a disc-free zero spawn. An explicit
owner root with missing or unreadable ALP1.PAD fails instead of falling back.
The console reports starting and final X, Z and heading. The viewport shows
one ground triangle from the ALP1 MAP near the Downed Chopper start. A flat
synthetic triangle appears in disc-free mode. The camera, collision and
movement are host stand-ins. This development entry opens ALP1 directly.
See [the ground triangle record](research/re/alp1-spawn-ground-triangle.md).

`--capture` saves a local BMP under `build/platform/`. Captures from a
future game renderer may contain assets and must stay local. `--hidden`
is available for local automation. The CTest integration test uses SDL's
dummy video driver and a virtual controller. A dummy-driver pass alone
does not prove a visible window works.

## Keyboard, mouse and output settings

The translated session reads keyboard and mouse input and folds it into
the same PS1 pad word a controller produces. The guest sees only that
word, one per VBlank, so recorded tapes, replays and lockstep stay
deterministic. A connected controller still works, and both can be held
at once.

In a local two-player session (`AM3D_TWO_PLAYER=1`, which
`tools/mul1_native.py record` sets) with a controller attached and no
input tape, the two are split. The controller drives pad 1 and the
keyboard and mouse drive pad 2. One person can then pass the
`2 PLAYERS` menu and place both players' units. Tapes record the two
applied words, so replays do not depend on this split.

With any key or mouse binding, pad 1 counts as plugged in from the first
frame, whether or not a controller is attached. Tapes record only the
two pad words, not whether a pad is plugged in. Replays treat pad 1 as
plugged in, so a run that unplugs it will not replay.

The default bindings keep the original controls. Movement is still tank
style: forward and back move along the current heading, and turning
rotates it.

| Input | Pad button |
| --- | --- |
| W, S, A, D or the arrow keys | up, down, left, right |
| Space or left mouse button | cross |
| F or right mouse button | circle |
| Q or middle mouse button | triangle |
| E | square (enter or leave a vehicle) |
| Z, C | L1 (sidestep), R1 |
| 1, 3 | L2, R2 |
| Return, Tab | start, select |

Which button fires has not been confirmed in this build. Every binding
can be changed, so no role is assumed.

Mouse steering turns by sending short left or right presses, at most one
per frame, as if the d-pad were tapped. The amount of turn per mouse
count is `steer`, 0.15 by default. Up to twelve presses can be banked
from a fast move, about a fifth of a second of turning.
Leftover motion fades when the mouse stops. A held turn key wins over
the mouse. Click the window to capture the mouse. That click does not
reach the game. Esc releases the capture. Losing focus releases every
held input. F11 or Alt+Enter toggles fullscreen.

After a key or mouse press the face button glyphs (triangle, cross,
circle, square) show as key caps with the bound key, for example Q, SPC,
F and E. A controller press brings the original glyphs back. Set
`prompts` in `[video]` to `keyboard` or `controller` to fix one, or pass
`--prompts`. Words that name a button get a key cap too: PRESS SELECT
BUTTON FOR HELP reads PRESS TAB BUTTON FOR HELP, and the bootcamp
briefings' R1, L2 and directional buttons read C, 1 and WASD. Only the
picture changes. See
[keyboard-prompts.md](research/re/keyboard-prompts.md).

The picture always keeps the 4:3 shape of the original output. There
is no widescreen mode. Scaling is `nearest` (sharp, any size),
`linear` (smooth) or `integer` (whole multiples only, with borders).
This changes only the window. The internal render resolution is still
the original one.

`fps` sets how many pictures the window draws per second, 60 by
default, from 30 to 360. The game itself still runs at its original
rate. With `interpolate = on`, the default, the extra pictures move the
3D positions of the newest scene from where they were in the previous
scene, so motion looks smooth at 60 to 280 Hz. Menus, the HUD and
anything that cannot be matched are drawn as the game drew them. Turn
it off with `interpolate = off` or `--interpolate off`. A host too slow
to blend in time shows the plain scene instead. See
[frame-blend.md](research/re/frame-blend.md).

Settings come from the first of these that applies:

1. `--config PATH`, which must exist.
2. The `AM3D_CONFIG` environment variable.
3. `settings.ini` in the per user folder SDL names for org `am3d` and
   app `native`. On macOS that is
   `~/Library/Application Support/am3d/native/settings.ini`. It is
   written with the defaults when missing.

A `--hidden` run without `--config` keeps the defaults, so tests and
tape replays do not depend on the owner's file. These command line
options override the file: `--width N`, `--height N`, `--display N`,
`--fullscreen off|desktop|exclusive`,
`--scaling nearest|linear|integer`, `--fps N` and
`--interpolate on|off`.

```
[video]
width = 1280
height = 720
fullscreen = off
display = 0
scaling = nearest
fps = 60
interpolate = on
prompts = auto

[keys]
W = up
Left Shift = l1

[mouse]
steer = 0.15
capture = on
left = cross

[online]
full_view = on
```

`[online]` serves the Online entry in the original 2 Players menu.
Host game starts `am3d_relay` beside the game, shows its join link and
copies it. Join game reads the link from the clipboard. Both go through
the relay, with a 4-frame input delay. See
[online-relay.md](research/online-relay.md). `listen` and `join` (an
IPv4 address and port each) are still read, but only for
`AM3D_ONLINE_DIRECT=1`, the direct link `tools/mul1_native.py online`
uses on one computer. While the host waits for a peer, or Join waits
for a link, the game shows a wait screen.
Esc or Triangle goes back to the menus. See
[two-player-menu-objects.md](research/re/two-player-menu-objects.md#online-entry).
With `full_view = on`, each player sees their own view on the whole
screen with the single-player HUD. `off` keeps the original split
screen and shows the player's half. Both players need the same setting.
The handshake refuses a mismatch. Full view blends like the campaign. See
[online-full-view.md](research/re/online-full-view.md).

Key names are SDL scancode names. Button names are `up`, `down`,
`left`, `right`, `cross`, `circle`, `square`, `triangle`, `l1`, `r1`,
`l2`, `r2`, `l3`, `r3`, `start` and `select`. A `[keys]` or `[mouse]`
section replaces all default bindings of that section. Unknown lines
are reported and skipped. `test_host_input` checks the parser and the
steering pulses. `test_sdl_platform` checks keys, a mouse click, mouse
steering and integer scaling under the dummy video driver. Neither
shows agreement with retail play.

## Release launcher

`am3d_launcher` (`src/launcher/`) is the alpha entry for players. See
[RELEASE.md](RELEASE.md) for the player steps. It reads the player's
`.cue` or `.iso` with `tools/release/prepare_disc.py`, builds the game
with `tools/release/build_game.py` and the bundled zig 0.14.1, then
starts the game with `AM3D_FRONTEND=1` and `AM3D_TWO_PLAYER=1`. The
menu draws `DATA/AM3D.BG` and `DATA/FRONT.TIM` from the player's disc
(see [menu-background.md](research/re/menu-background.md)).

CI (`.github/workflows/release.yml`) builds our static libraries and the
launcher with the same zig for each target, so the player's link of the
translated game matches them. Generated game code never enters CI.

Checked on macOS arm64, December 6, 2026:

- The launcher read the owner's cue, built the game and reached READY.
- That zig-built game replayed `build/mul1-keyboard2.pads` (6,265
  frames) with a checkpoint log identical to
  `build/mul1-keyboard2.replay1.tsv`, and `build/frontend/fe-tool.pads`
  (1,200 frames) identical to `fe-tool.replay1.tsv`.
- An ISO made from the owner's track 1 extracted the same files. The
  `fe-tool` replay from it ended on the same row, but the sampled `pc`
  differs from frame 13 and 21 rows of watched words differ between
  frames 1121 and 1163. The ISO has no CD audio tracks. The cause is not
  checked.
- Windows x64 and Linux x86-64 libraries and `test_launcher_core`
  compiled here with zig as a cross build. They have not run yet.

## Supported behavior and evidence

`SdlPlatform::poll()` now reports connection separately from its active-low
button word, plus active-high pressed and released edge masks. Each poll
advances the edge history. Live gameplay should consume this snapshot;
the old menu status-number mapping remains a diagnostic fixture. See
[the native pad boundary](research/re/native-pad-boundary.md).

Our fill sink accepts the known three-word GPU fill command after its
packet tag. It rejects unsupported commands. It applies 16-pixel horizontal
alignment, dimension masks, VRAM wrapping, and RGB555 conversion. The
hardware reference is [the PS1 GPU specification](https://psx-spx.consoledev.net/graphicsprocessingunitgpu/).
The presenter converts a selected VRAM view for a 4:3 host viewport.

The sink connects directly to our `fill_display` interface. Tests check
wrapping, rounding, zero dimensions, unsupported inputs, rendered pixels,
button press/release, controller removal, and quit events. The synthetic
controller test covers digital input and a trigger. It does not prove
compatibility with every physical controller.

The reconstructed display-buffer advance now applies the display and draw
environments through this host interface. Native indices represent the
buffer links. The SDL integration test fills two synthetic VRAM pages with
different colors, advances twice, and checks the selected page pixels and
next drawing origin. The visible smoke loop uses this same advancement
to alternate its drawing pages. Its 120-frame run and capture were checked
after this integration. The additional C++ state test covers list wrapping,
environment ordering, mode selection, and arithmetic truncation.

The presenter supports the non-interlaced, 15-bit mode used in the recorded
boot state. Interlaced and RGB24 presentation are rejected explicitly.
Mode 3 controls RGB24, not interlace; the corrected ABI interpretation is
recorded in [display-environment-layout.md](research/re/display-environment-layout.md).
Drawing-environment
fields are retained for future commands; polygon and texture rendering
remain unimplemented. This does not make the retail scene loop complete.

The reconstructed startup clear loop now advances and fills every counted
buffer before the smoke loop starts. It reads the live count after each
fill. Host checks include count changes and drawing-state changes during
the wait. State for the fill packet is acquired after `DrawSync`, rather
than copied by the caller before waiting. The SDL test confirms both
synthetic pages are black after the startup clear, then tests presentation
using independently colored pages.

On November 13, 2026, the local Mac build passed all three C++ tests. The
visible smoke test presented 120 frames. Its captured image was inspected.
The installed provider was sdl2-compat 2.32.74 on ARM64, not original SDL2.
That is a tested SDL2 API provider; native SDL2 on other systems still
needs its own results. The library is dynamically linked from the existing
host installation. No SDL source or binary is copied into this repo.

Host pacing uses a monotonic clock. It is not a PS1 cycle or VBlank model.
Disc loading still uses the existing launcher and extraction tools. The
host renderer has no CD streaming interface, geometry pipeline, texture
commands, audio, movies, or retail scene loop yet. No function's ledger
status was promoted to verified because this platform test passed.

## PsyCross evaluation

Source: [OpenDriver2/PsyCross](https://github.com/OpenDriver2/PsyCross) at
`e56e4cde1c2b8a15e0d4e38b26cdd9202e0d17e6`. Its archive SHA-256 is
`8e88759f848b32dc29ef345150ca5dbe9f4c56de3eef8cff29b3b58d68ff6dd1`.
The reviewed root license is MIT, copyright 2020 REDRIVER2 Project.
The trial source, local edits, and logs remain under `build/platform/`.
No upstream files have been imported into the public source tree.

| Attempt | Result |
| --- | --- |
| 1 | GPU packet assertions failed on ARM64. The native-pointer header size selected the 32-bit branch. |
| 2 | A pointer-width condition fixed that layout issue. Narrowing initializers and OpenAL header discovery still failed. |
| 3 | Explicit casts and the installed OpenAL-soft paths resolved those errors. Remaining errors included pointer-to-int conversion and signed lookup-table initializers. |

The trial stopped after three failures. Static assertions were retained.
The source's primitive parser was also reviewed. Its command-zero group
does not handle the fill opcode used by our reconstructed display function.
Simply forwarding the packet would not demonstrate a working fill.
Its README lists unfinished movie and CD/XA audio support as well.

SDL2 was selected for the host display and input boundary. The tested fill
sink is our code. This is a partial foundation toward the required PS1
interfaces, not a substitute for completing them. PsyCross remains a
research lead for separately evaluated components.

## Native FRONT.TIM upload service

`upload_front_tim` now submits the measured palette and packed pixel blocks
to a caller-provided sink after validating both blocks. It preserves all
16 bits and rejects wrapping rectangles. See the
[file and upload record](research/re/front-tim.md#native-upload-service).
The default and optional SDL2 builds retain their existing dependencies.
The smoke window still uses its decoded-image stand-in. A local GPU-parser
integration passed, but no backend or game loop is adopted by this API.

A later [native drawing trial](research/re/native-front-draw-trial.md)
passed whole-quad RGB checks for owner, synthetic, and missing-file inputs.
The principal observed the soldier texture in a native window. Placement
remains diagnostic, and the game update loop is not connected.

The [reconstructed submission integration](research/re/native-submit-integration.md)
routes two original test tables through the implemented game submission
wrapper into the local adapter and native window. It retains a fixed zero
branch word and diagnostic placement; menu selection and updates remain open.
