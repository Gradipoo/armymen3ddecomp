# Native VSync startup

The USA `startIntrVSync` at `0x80085e5c` sets Timer 1 mode `0x100`
at `0x80085e78`. This selects the HBlank clock and resets the count.
The routine clears the tick at `0x800b7528` and eight callback slots
starting at `0x800b7508`. It calls `InterruptCallback` at `0x800856fc`
with channel `0`, dispatcher `0x80085eb4`, and return address
`0x80085e9c`. It returns the callback setter at `0x80085f20`.
[Timer mode documentation](https://psx-spx.consoledev.net/ps1/timers/).

The cold-entry profile replaces the timer register write and clears
the runtime sample and guest callback state. It dispatches the original
`InterruptCallback`. The original DMA callback setup runs through the
native interrupt controller. BIOS `B(5Bh)` `ChangeClearPAD` records the
pad interrupt acknowledgement flag. `C(0Ah)` `ChangeClearRCnt` saves the
flag for the selected timer or VBlank and returns its previous value.
Clock progression, exception delivery, and automatic acknowledgement
remain open.
[Pad functions](https://psx-spx.consoledev.net/ps1/kernelbios/joypad-functions/),
[timer functions](https://psx-spx.consoledev.net/ps1/kernelbios/timer-functions/).

On macOS, the cold-entry probe passed callback setup and stopped at
BIOS `A(72h)` `_96_remove` from `0x80085d9c` after 1,325,618 translated
steps. The host test checks the cleared state, the dispatcher arguments,
stack and return address preservation, and both acknowledgement calls.
