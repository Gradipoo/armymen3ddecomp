# Native digital controller exchange

The original controller interrupt at `0x800955a0` reads SIO0
control at `0x800955b0`. The native port now handles the SIO0 data,
status, mode, control and baud registers. It returns the digital poll
packet `ff 41 5a lo hi`. The low and high bytes are the active-low
button state latched when the game selects the pad. Port 1 starts
connected with its buttons released. Port 2 starts disconnected.

The runtime clock schedules the ACK edges and the interrupt latch.
The last reply byte ends the exchange without an ACK. The fixture
checks the packet, the latch, the idle ACK level and the disconnected
port. Public register and protocol references are
[PSX-SPX](https://psx-spx.consoledev.net/serialinterfacessio/) and
[PSX.Wiki](https://psx.wiki/hardware/controller/protocol/).

The owner-disc probe passed the controller routine and reached the
file command poll at `0x800751f0` in the run preceding native CD
completion. The host SDL2 input snapshot still needs to be wired to
the gameplay session. This exchange has no retail input-transition
or on-screen acceptance result yet.
