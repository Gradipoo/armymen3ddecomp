# Direct ALP1 development entry

`am3d_native_session --mission ALP1` enters an ALP1 development state
directly. It does not traverse the retail menu or claim that NEW GAME
selects ALP1. The [retail paths](prototype-retail-paths.md) remain separate.

`enter_alp1_session` reuses `load_alp1_pad_spawn_from_disc_root`, pad index
one. X, Z and heading use the parser and measured record fields cited in
[alp1-pad-spawn.md](alp1-pad-spawn.md). This change adds no file parser or
new retail type interpretation. The loader's existing bounds and low-word
interpretation remain its limits. It does not validate an entire mission.

An explicit `--disc-root PATH` must exist. Mission entry requires its
`DATA/ALP1.PAD` and a readable index-one record. Missing, short or unreadable
data fails before creating the window; it does not substitute a spawn.
Without an explicit root, the existing `build/disc` or `disc` extraction
directory is selected when present. `--synthetic` suppresses discovery and
starts at original synthetic coordinates zero, with heading zero. It
cannot be combined with `--disc-root`. The console reports the spawn source
and starting and final world coordinates.

The session keeps spawn and current world coordinates separate. D-pad Up or
Down changes Z by one per update; Left or Right turns heading. See
[native-alp1-live-movement.md](native-alp1-live-movement.md).
World arithmetic saturates at signed 32-bit limits. Live movement and
follow camera are cited in [native-alp1-live-movement.md](native-alp1-live-movement.md).
The marker stays at screen center in ALP1 mode while terrain scrolls.
World movement is not clipped to the diagnostic viewport. This movement,
projection and blank terrain remain stand-ins. No camera, collision, MDL,
MAP geometry and full mission scripts are not implemented. The
[startup trigger](alp1-mission-startup-trigger.md) is the first order 6 latch.
FRONT.TIM is omitted in mission mode because it is not a mission world.

The same persistent loop, live input snapshot, buffer swap and presenter
used by the [native session](native-session-loop.md) run this mode. Cross
still toggles diagnostic color; it does not fire a weapon. No game function
status is promoted. [alp1-terrain-patch.md](alp1-terrain-patch.md) loads a bounded MAP window
indexed by [alp1-glb-map-index.md](alp1-glb-map-index.md) and draws a host
diagnostic grid in spawn coordinates.

The disc-free entry test writes an original synthetic PAD record and checks
spawn initialization, low-word decoding, movement relative to spawn,
release-to-stop, viewport clipping, arithmetic bounds and reset. It also
checks missing and short owner-file failures. The SDL synthetic smoke runs
120 frames through the executable and reports the zero synthetic world.
These checks establish host integration, not retail mission execution.

On November 21, 2026, default Release checks passed `native_alp1_entry`,
`native_session` and `pad_state`. The SDL2 Release build passed those plus
`sdl_platform`, `native_session_smoke` and `native_alp1_smoke`. A hidden
owner-file run completed 120 frames from X 50, Z 1252, heading 50 with
`spawn_source=owner-pad`, exit zero. No input was injected in that owner
run. Selecting an existing root without ALP1.PAD reported the missing
file and exited one before creating a window. No new retail or visible
mission observation was made.
