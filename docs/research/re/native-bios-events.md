# Native BIOS events

`SpuStart` at `0x8009227c` calls `OpenEvent` at `0x8007fbdc` with
class `0xf0000009`, spec `0x20`, mode `0x2000`, and no callback.
The return address is `0x800922c4`. It saves the handle and calls
`EnableEvent` at `0x8007fbec` with that handle and return address
`0x800922d4`. The disc uses 16 event slots in `SYSTEM.CNF`.

The native event table allocates disabled events. `DeliverEvent`
matches class and spec for active events, then either marks them
ready or dispatches their callback. `TestEvent` consumes a ready
event. The group also supports close, enable, disable, and undeliver.
Firmware CD events, `WaitEvent`, and asynchronous device producers
remain open. Host tests drive both modes, check a nonmatching spec,
and verify a closed slot can be reused.
[BIOS event functions](https://psx-spx.consoledev.net/psx-spx.pdf#page=780).

With the event group in place, the macOS cold-entry probe passed
`SpuStart`. It stopped at the reverb work area start `0x1f801da2`
at `0x80092c1c`, after 1,401,994 steps.
