# Native interrupt controller

The startup call to `ResetCallback` reaches the I_STAT acknowledge
at `0x800858a4`. The USA program uses the interrupt controller for
I_STAT, I_MASK, DMA interrupt flags, and the COP0 Cause IRQ bit.
The existing DMA2 and DMA6 transfers signal completion after their
memory work succeeds. I_MASK gates the CPU signal. Writing zero to
an I_STAT bit acknowledges that pending interrupt.

The DMA interrupt register at `0x1f8010f4` is separate from the DMA
priority register at `0x1f8010f0`. A completed channel with its
interrupt enabled latches its flag. The master enable gates the DMA
interrupt signal. The controller requests IRQ3 when that signal
rises. Writing a one to a channel flag clears it. The separate
I_STAT acknowledge clears IRQ3. The completion flags follow
[hardware measurements](https://psx.wiki/tests/dma2/). The controller
and CPU signal follow the [interrupt specification](https://psx-spx.consoledev.net/ps1/system/interrupts/).

The disc-free checks exercise a disabled channel, completion with its
master enable clear, an interrupt while the CPU mask is clear, and
acknowledging and re-raising IRQ3. The cold-entry probe passes the
I_STAT acknowledge and stops at the BIOS B(19h) call in
`HookEntryInt` at `0x80085dd4`. The Alpine capture still matches all
249 watched entries and emits 19,927 GP0 words.

Exception entry and return, callback delivery, and host-driven VSync
remain open. Continue with the exception hook and callback setup
before scheduling the first host frame.
