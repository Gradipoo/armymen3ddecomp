# Native GPU ordering-table clear

The USA `ClearOTagR` at `0x80086ab4` calls the driver-table entry
at offset `0x2c`. The retained Alpine path reaches `0x80087a80`.
See [the VSync trace](vsync-ports.md#this-continuation).

The driver takes the first guest address in `a0` and the word count
in `a1`. Its DMA address is `a0 + 4 * a1 - 4`. The completed path
returns the count in `v0` and links each word to the previous physical
address. The first word is `0x00ffffff`. The translated wrapper still
adds its own command node after the driver returns.

The whole-program USA profile clears the table in guest RAM through
the same writer as the DMA model. It removes this call's DMA6 register
setup and VSync wait. Invalid spans still use translated dispatch.

The disc-free runtime test compares the native writes with DMA6 and
checks the return value, an adjacent word and unchanged registers.
The Alpine capture entered the native driver three times. The 249
watched entries and six captured DMA payloads agree with the earlier
whole-program replay. It still emits 19,927 GP0 words. The step limit
moves from `0x8002b67c` to `0x8002b678`. The unresolved fourth-list
retail difference is unchanged.
