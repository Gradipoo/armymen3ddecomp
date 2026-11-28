# Value of H at SetGeomScreen

Traced fact from the USA PS-X EXE. SHA-256 `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`. Re-check on a disc you own. The executable stays in `build/`.

`python tools/analyze_function.py 0x8007e150` reports one caller. Every `jal` in the text image targets that same site. The encoding `0x0c01f854` occurs once in the file.

`FUN_8007e150` does not write `a0`. [nclip-h-callers.md](nclip-h-callers.md) records that the `jal` at `0x8007e15c` passes the arriving `a0` to `SetGeomScreen`, and that `SetGeomScreen` writes that register to cop2 control register 26 (`H`).

## `jal` at `0x800253f4`

The site is in `FUN_800251f8` (`0x800251f8`, 4996 bytes). The delay at `0x800253f8` is `addiu a0, zero, 0x200`. It writes the constant `0x200` into `a0`. It does not read the arriving `a0`.

This function sets `a0` for this site. The value is not a halfword loaded from the executable. The delay runs with the `jal`, so `a0` on entry to `FUN_8007e150` is `0x200`.

## H

`H` at this `SetGeomScreen` call is the constant `0x200`.

## Next dependency

None for this site. The constant is in the delay of the only `jal` to `0x8007e150`.
