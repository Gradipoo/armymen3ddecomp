# Exception hook registration

`ResetCallback` saves a guest jump buffer through `setjmp` and passes
its address to `HookEntryInt`. The SDK wrapper at `0x80085dcc` selects
BIOS B(19h) in the jump delay slot at `0x80085dd4`.

The native kernel retains the guest address of the 12-word context.
It checks alignment and the RAM span before installing it. The context
stays in guest RAM, where the original code can edit it after
registration. See the [exception hook ABI](https://psx-spx.consoledev.net/ps1/kernelbios/interrupt-exception-handling/).

The disc-free runtime test checks that registration preserves the guest
buffer and that an invalid span leaves the hook intact. The cold-entry
probe passes the register call and reaches `startIntrVSync`. Its first
unsupported access is the timer setup at `0x80085e78`. Delivery through
the registered guest context remains open.
