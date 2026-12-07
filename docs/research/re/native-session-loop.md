# Persistent native session

`am3d_native_session` runs until quit instead of executing a fixed script
before presenting its result. Each iteration polls SDL, calls
`step_native_session`, calls `draw_native_session`, advances the display
buffers and presents. Visible sessions use the existing host frame pacer.
This is an interactive diagnostic, not a reconstructed Army Men game loop.
`am3d_native_session --translated` is the original path: it loads the EXE
entry, applies pad snapshots, and credits one VBlank per host frame.
See [native-host-vsync.md](native-host-vsync.md).

The state and step live in `components/platform/native_session.cpp`.
D-pad holds move a marker within the 512 by 240 diagnostic viewport.
Opposite directions cancel. Release stops movement. A Cross press toggles
color once; holding does not repeat it. Start press or a window-close event
ends the session without another update or draw. The input snapshot uses
the [native pad boundary](native-pad-boundary.md), not synthetic SDK status
values. No selection index or mission result is assigned in advance.

Drawing reuses the existing display fill, buffer advancement and optional
FRONT.TIM painter. The marker and image placement are existing diagnostic
stand-ins. Their movement is in screen pixels, not mission coordinates.
There is no new mission physics, camera, terrain parser or GPU backend.
The file layout remains cited in [front-tim.md](front-tim.md). The host
controls and pacing do not claim retail behavior. No function status changes.

The bounded mode uses the same input/update/draw loop with `--frames N`.
`--hidden` requires a frame limit and skips host pacing. `--capture` saves
the final presented frame under `build/platform/native_session.bmp`.
The default mode has no frame cap. The prior menu and playable fixture
runners remain available for their existing regression checks.

Disc-free regression checks exercise hold, release, repeated press,
opposing directions, viewport bounds and quit through the shared step.
They draw through the same painter and check marker movement and clearing
in VRAM. The SDL virtual-controller test passes real poll snapshots through
the step and presenter. A separate 120-frame hidden run checks the complete
executable path. These host tests do not show retail equivalence.

The next integration is a direct mission development entry and real world
coordinates. A movable diagnostic marker alone is not the playable milestone.

On November 21, 2026, default Release checks passed `native_session` and
`pad_state`. SDL2 Release checks passed those plus `sdl_platform` and the
120-frame `native_session_smoke`. A visible owner-file run showed FRONT.TIM
and the white marker. Closing the window produced `quit=1`, 1,680 completed
frames and exit zero. Physical controller movement was not manually checked.
The first UI attachment stalled; a local bundle containing our executable
allowed the retry. The bundle and final capture remain under `build/`.
