# Native digital pad boundary

The next native loop consumes `SdlPlatform::poll()` snapshots. Connection
state is a host boolean, separate from the active-low 16-bit button word.
No direction or action is encoded as an SDK PadGetState return value.

`PadState` retains `buttons` and `quit` and adds `connected`, `pressed` and
`released`. `held()` complements the button word to 16 bits. Given old and
new held masks, pressed is `(old XOR new) AND new`; released is
`(old XOR new) AND raw`. The arithmetic agrees with the reviewed stores
at `0x80064f8c` through `0x80064fac` in
[the caller record](call-80064f24.md). This is a host input boundary, not
an implementation of that whole game function or of the SDK pad driver.

Each poll consumes its edges. Holding a control across polls produces one
press edge. Simultaneous controls remain separate bits. On disconnect the
host supplies all-released input, ignoring stale device bits, and emits
release edges for held controls once. Reconnecting with a held control
produces a fresh press. Quit stays set once observed. These connection
and quit rules are host policy, not measured retail behavior.

The SDL mapping is retained: Up is bit 4 and Cross/A is bit 14. The older
`menu_scan_pad_get_state` mapping remains a synthetic diagnostic adapter;
its small status-like values and provisional action mapping must not feed
the new live gameplay boundary. Existing fixture runners remain unchanged.

Disc-free checks cover press, hold, release, simultaneous controls,
disconnect, reconnect and persistent quit. The SDL virtual controller test
checks that the actual poll path supplies connection and edge fields,
including release on unplug. These checks do not establish physical-device
coverage, visible game behavior, SDK status values or retail equivalence.
The persistent native update loop is the next integration change.

On November 21, 2026, the default Release build passed `pad_state`. The
optional SDL2 Release build passed `pad_state` and `sdl_platform` using
the existing dummy-driver and virtual-controller setup. Platform, menu
scan and prototype playable smoke targets built successfully. No new
physical controller or visible game observation was performed.
