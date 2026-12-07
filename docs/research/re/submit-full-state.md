# Full RAM image at `FUN_800216e0` entry

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. Script: `tools/pcsx/capture_full_state.lua`. One hit at `0x800216e0`, frame 2. The image stays under `build/research/behavior/submit-full/`. Do not commit it.

`ram.bin` is 2097152 bytes. `PCSX.getMemoryAsFile():read` did not return that image, so the script stored words from `0x80000000` through `0x801ffffc`. The word at file offset `0xa8468` is `0x80137e2c`, the same live global as the earlier capture.

`regs.json` has the named general-purpose registers, `pc` `0x800216e0`, `a0` `0x80139078`, and `sp` `0x80010b4c`. PCSX calls the frame pointer `s8`. The capture stores that value as `fp`. It is `0x800a0000`. The file has 32 GTE data registers and 32 GTE control registers. The register struct has no `hi` or `lo` member. Scratchpad `0x1f800000` is not in this 2 MiB mirror. COP0 and the GPU were not read. There is no return snapshot.

The same script then read scratchpad once. `PCSX.getScratchPtr` followed by `ffi.string` of 1024 bytes wrote `scratch.bin`. `scratch-how.txt` records that call as ok. The process exited 139 after the files were written. `ram.bin` and `regs.json` are the same bytes as the earlier image. Do not commit `scratch.bin`. 667 of the 1024 bytes are non-zero. The translator marks them captured. A zero fill is not that state.

The FFI names register 1 `at`. GDB calls it `r1`. The FFI names register 30 `s8`. The loader accepts `at` or `r1`, and `fp` or `s8`. `GPR.n.hi` is `0x00000000` and `GPR.n.lo` is `0x01000000`. Those fields are not on the register struct and they are not in `regs.json`. They are not loaded, and they are not replaced with a guessed 0.

This image is a fixture. It is not original initialization.
