# Callers of SetGeomScreen

Traced fact from the USA PS-X EXE. SHA-256 `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`. Re-check on a disc you own. The executable stays in `build/`.

`SetGeomScreen` is `0x8008c4fc` in `tools/sdk_names.txt`. The inventory name is `FUN_8008c4fc`, 12 bytes. `python tools/analyze_function.py 0x8008c4fc` reports one caller. Every `jal` in the text image targets that same site.

`ctc2` at `0x8008c4fc` writes `a0` to cop2 control register 26. That register is `H`. `jr` at `0x8008c500` returns. The delay at `0x8008c504` is `nop`.

## `jal` at `0x8007e15c`

The site is in `FUN_8007e150` (`0x8007e150`, 44 bytes). The delay at `0x8007e160` is `addu s0, a0, zero`. It copies `a0` into `s0`. It does not write `a0`.

No instruction in `FUN_8007e150` writes `a0`. The register at the `jal` is the arriving `a0`. This note stops at that register. It does not state a constant `H`.

## H

No call site sets `a0` from a constant or from a halfword in the executable.

## Next dependency

The instruction outside `FUN_8007e150` that writes `a0` before this `jal`.
