# Native retail startup selection

The three calls to `0x8007fb1c` from the executable entry test for
development hardware. All three fail on the retail references documented
in [entry-compare-result.md](entry-compare-result.md). The entry ORs their
results and stores zero at `0x8007f9a8` before calling the game root.

The whole-program USA profile recognizes just those callers and argument
pairs. It returns the retail result and advances the two argument
pointers as the original mismatch does. The callers consume the result
in `v0` and rebuild the arguments. Other calls use translated dispatch.
The runtime supplies a hardware profile without reading BIOS ROM.

The runtime test checks the three calls and the translated fallback for
a different argument. The cold-entry probe reaches the game root and
prints the original `ResetGraph` line. It then stops in `ResetCallback`
at `0x800858a4`, an interrupt-status acknowledge at `0x1f801070`.
