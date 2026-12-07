# Reader of the word at actor +0x74

Traced fact from the USA PS-X EXE. The string `greensarge` is the bytes at `0x800c0170`. This note does not rewrite [call-80010d38.md](call-80010d38.md), [call-80010d6c.md](call-80010d6c.md), [call-80010d74.md](call-80010d74.md), or [call-80010d7c.md](call-80010d7c.md).

`sw` at `0x80010d8c` stores `v0` at `0x74(s1)`. `jal` at `0x80010d94` targets `0x800800dc`. `python3 tools/sdk_match.py build/disc/SLUS_004.91` names that address `strcpy`. The delay slot at `0x80010d98` is `addu a1, s0, zero`. `a0` is the pointer just stored at offset `0x74`. `a1` is `s0`. This note does not enter `strcpy`. That call copies characters into the buffer. It does not decode a mesh.

The reader is the function entered at `0x80033218`. `jal` at `0x8001bcbc` and `jal` at `0x8004c464` target that address. `python3 tools/boot_slice.py build/disc/SLUS_004.91 --start 0x80033218` stops at `beq` `0x80033264`. The word at offset `0xc` of `a0` is unknown, so the taken side is not stated. The fall-through is not traced from that entry.

`entry_disasm` from `0x80033270`, the instruction after that delay slot, reaches the load with no branch in between. `lw` at `0x80033280` loads the word at `0x74(v0)` into `a1`. `v0` is the word loaded from `0x0(v1)` at `0x80033278`. `jal` at `0x80033284` targets `0x8008006c` and sets `ra` to `0x8003328c`. `python3 tools/sdk_match.py build/disc/SLUS_004.91` names `0x8008006c` `strcmp`. The delay slot at `0x80033288` is `addu a0, s2, zero`. `s2` is the word loaded at `0x80033220` from `0x44(sp)`. At that instruction `sp` is `0x30` below the arrival `sp`, so the address is `0x14` above the arrival `sp`. This note does not enter `strcmp`. `strcmp` is the function that reads the characters. `beq` at `0x8003328c` compares the return in `v0` with zero. `v0` is not stated, so that side is not stated.

A scan of `strcmp` call sites found this load as the only `lw`, `lb`, or `lbu` of displacement `0x74` in the six instructions before the `jal`. The same scan found 64 loads of displacement `0x74` whose base is not `sp`. Many of those later `jalr` the loaded word. This note does not treat those words as the model string.

`lw` at `0x80038970` also loads `0x74(s0)`, at the entry `0x80038960`. The slice from that entry stops at `beq` `0x80038978` because the loaded word is unknown. The later `jal` at `0x8003899c` to `0x80076508` is past that branch. This note does not trace it.

`JEEP.PAI` is not read here. No mesh is decoded.
