# Native card startup

The caller at `0x8008dacc` calls `InitCARD(0)` at `0x8009023c`
with return address `0x8008dadc`. It calls `StartCARD` at
`0x800902a8` with return address `0x8008dae4`. `_bu_init` at
`0x8008db1c` selects `A(70h)` and returns to `0x8008daec`.
Inside `InitCARD`, the BIOS `B(4Ah)` call sets up card handling
before the original SDK patches the retail BIOS.
[Controller and card initialization](https://psx-spx.consoledev.net/dev/ps1/sio/controllersandmemorycards/controller-and-memory-card-overview/).

The native profile tracks card startup in that order and preserves
the SDK's pad acknowledgement and critical section effects. It
requires the observed pad mode zero. Card storage, directory entries,
read and write completion, and card IRQs remain open. The host tests
check order, both backup initialization aliases, and the interrupt state.

Retail's reference boot had two task-local cards inserted. The probe
reaches `CD_init` before reading card contents. On macOS it stops at
the port `0x1f801800` from `0x80083210` after 1,418,013 steps.
[Retail observation](first-screen-observation.md).

## Empty-slot response

At 9,886,136 translated instructions, `0x8008dc44` calls the original
`_card_info` wrapper at `0x800901bc` for port zero. The native kernel
accepts one request at a time for port zero or `0x10`. The startup
profile has empty slots. After two VBlank services it delivers
timeout spec `0x100` on hardware class `0xf0000011` and software
class `0xf4000001`. The registered guest callbacks handle the result.
The owner run clears the slot at `0x800e3678` and reaches the original
CD flush. Card images and persistent saves remain open. See
[the prior timeout trace](../../../NOTES.md#session-2026-11-23-g5-no-card-timeout)
and [the BIOS event specification](https://psx-spx.consoledev.net/kernelbios/#bios-event-summary).
