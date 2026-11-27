# Where FUN_80011da0 gets the animation

`python tools/analyze_function.py 0x80011da0` names two callers.
`0x80042490` is inside `FUN_8004232c`. `0x8004a258` is inside
`FUN_8004a22c`, which then calls the rotate step at `0x8004a1b8`.

The picker copies `a0` to `s0`. During Up, `s0` is `0x80139da8`.
The word at that object is `0x801393b4`. The word there is `0x801392e8`.
Byte `+0x1e` selects a slot. Slot 2 makes the entry `0x801392f0`.
`lw` at `0x80011ddc` reads offset `0x28` of that entry and gets
`0x80140f5c`. `FUN_800113cc` stores that record with `sw` at
`0x800114bc` after `jal` `0x80048398`. `FUN_800111cc` copies the block
with the loop at `0x80011294`. The store in that loop is `0x800112a0`.
For slot 2 the copied word lands at `0x80139318`. The only direct callee
is `FUN_80011cd4`. The end-of-clip paths are `jalr` at `0x80012278`
and `0x800122e8`.

`FUN_80048398` and `FUN_800113cc` do not open a file. The only
caller setup before `jal` `0x800113cc` at `0x8001106c` is `jal`
`0x80026874` at `0x80011048`. `0x80011420` loads the opcode bytes at
`0x800987c4`. That is not a path.
The `3MDL` header research stays with the body-part meshes. The
`MODL` check at `0x8004a750` reads `ALP1.OBJ`.

`analyzeHeadless` is installed at
`/opt/homebrew/Cellar/ghidra/12.2/libexec/support/analyzeHeadless`.
It is not on `PATH`. The Ghidra project `tools/ghidra/project` is
present. `m2c` is at `build/analysis/venv/bin/m2c`. This note is from
the executable, the inventory, and one retail sample. It is not
decompiler output.
