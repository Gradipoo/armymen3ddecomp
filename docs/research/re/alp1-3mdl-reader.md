# Retail `3MDL` body-part expander

Source: `build/files/SLUS_004.91`. Layout: [alp1-3mdl-section.md](alp1-3mdl-section.md).

## Named function

**`FUN_80058908`** (`0x80058908`, 444 bytes). It treats `a0` as a payload base with the six-word header still at offset 0. It does not compare the `3MDL` magic in this body. The only `MODL` immediate compare in the image is at `0x8004a750` inside `FUN_8004a640` for `ALP1.OBJ`, per [alp1-mdl-pai.md](alp1-mdl-pai.md).

Caller: `jal` at `0x80044718` in **`FUN_80044608`**, reached from **`FUN_8004232c`**.

## What it reads past the 24-byte header

With `s1` = payload base (`a0`):

| Step | Instruction | Meaning |
|------|-------------|---------|
| Header field | `lw v0, 0x14(s1)` | `section_offset` (word 6) |
| Section indirection | `lw v0, 0x18(v0)` / `0x1c(v0)` / `0x20(v0)` | Dwords through the section anchor |
| Gap size | `addiu` at `0x80058970` | Adds `0x154`. That immediate also appears elsewhere in the text, so it does not by itself name `TORSO.PAI`. |
| Gap walk | `jal FUN_800587ac` | Callee advances source pointers by **6** (`addiu a2, a2, 6` at `0x8005880c`) and reads **`lhu`** samples |

`FUN_800587ac` repeats the same `0x14` / `0x18` / `0x1c` / `0x20` loads and the `0x1a4` tail offset before matrix work (`RotMatrixX` / `RotMatrixZ` via SDK names on `0x8008cf6c` and `0x8008d2ac`).

`lui` / `ori` at `0x8005893c` through `0x80058948` build `0x2aaaaaab`.
That constant is next to the `0x154` add. It is not the file halfword
`0x00aa`.

## Limits

- No host port. `read_mdl_payload_header` in `components/exe/mdl_directory.cpp` still stops at the six words.
- This note does not map each gap triplet to GPU data or name the `cd cd` section rows.
- `FUN_8004bea0` builds `%s_%03d.pai` names only; it is not this expander.

## Next dependency

Disassemble whether **`FUN_800587ac`** or a sibling also consumes the halfword block at `section_offset` (`0x16c`, `0x0000` / `0x00aa`) after the gap, and which register still holds the payload base when that path runs.