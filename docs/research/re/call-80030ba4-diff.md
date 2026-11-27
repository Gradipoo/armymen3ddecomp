# Differential check at 0x80030ba4

This is a behavior compare of the retail instructions against `call_80030ba4`. It is not a compiler byte match of our C++. The retail side is the 40 bytes read from `build/disc/SLUS_004.91` at file offset `0x213a4` (load address `0x80010000`). Those 40 bytes occur once in that file. A host test alone is not retail agreement.

`tools/entry_disasm.py` prints through `jr ra` and stops before the delay slot. The tenth word is the delay slot, read from the same range.

## Words

| Address | Word | Decode |
| --- | --- | --- |
| `0x80030ba4` | `0x8c820018` | `lw v0, 0x18(a0)` |
| `0x80030ba8` | `0x8c830020` | `lw v1, 0x20(a0)` |
| `0x80030bac` | `0x00451021` | `addu v0, v0, a1` |
| `0x80030bb0` | `0xac820018` | `sw v0, 0x18(a0)` |
| `0x80030bb4` | `0x8c82001c` | `lw v0, 0x1c(a0)` |
| `0x80030bb8` | `0x00671821` | `addu v1, v1, a3` |
| `0x80030bbc` | `0xac830020` | `sw v1, 0x20(a0)` |
| `0x80030bc0` | `0x00461021` | `addu v0, v0, a2` |
| `0x80030bc4` | `0x03e00008` | `jr ra` |
| `0x80030bc8` | `0xac82001c` | `sw v0, 0x1c(a0)` |

## Inputs

`a0` points at a 0x24-byte buffer. The words at `+0x18`, `+0x1c`, and `+0x20` start at 1, 2, and 3. `a1` is `0x10`. `a2` is `0x20`. `a3` is `0x30`. The local interpreter is `build/diff-80030ba4/run.py`. It runs the ten words, including the store in the delay slot, then returns `v0`.

## Result

The buffer holds `0x11` at offset `0x18`, `0x22` at offset `0x1c`, and `0x33` at offset `0x20`. `v0` is `0x22`, the new word at `+0x1c`. `call_80030ba4` adds `a1` into the first word, `a3` into the third, and `a2` into the second, and returns that second word. Those three stored words and the returned word match.

`ctest` name `call_80030ba4` passed. That host check uses the same 1, 2, and 3 and the same addends. It does not execute the EXE words.

## Gap

No traced entry reaches `0x80030ba4`. `a0` on a real call is still unstated. The arriving `ra` is still unstated. This check does not promote the function to verified.
