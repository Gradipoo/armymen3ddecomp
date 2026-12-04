# Native GTE startup

`InitGeom` at `0x8008b4b4` calls `_patch_gte` at `0x8008d9dc`.
The call at `0x8008b4bc` has no arguments and returns to `0x8008b4c4`.
The patch uses `B(56h)` at `0x8008d9f8` to read the C table and
checks six instructions in the `C(06h)` exception handler. The
replacement at `0x8008daa0` adds the missing read of COP0 Cause.
The SDK then flushes the instruction cache and leaves the critical
section. [BIOS exception handler](https://psx-spx.consoledev.net/psx-spx.pdf#page=779).

The native kernel exposes Cause from its own interrupt controller.
The startup replacement preserves the saved return word at
`0x800e3638` and exits the critical section. Original `InitGeom`
sets the COP2 enable bit and writes the GTE controls. The host test
checks these interrupt state effects and uses a sentinel in the
exception vector to catch a guest code write.

The macOS cold-entry probe passed `InitGeom`. It stopped at the SPU
write to `0x1f801d80` at `0x80092340` after 1,388,619 steps. The
native exception delivery routine still needs implementation.
