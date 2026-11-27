# Differential check at 0x80030dac

This is a behavior compare of the retail instructions against `call_80030dac`. It is not a compiler byte match of our C++. The retail side is the 16 bytes read from `build/disc/SLUS_004.91` at file offset `0x215ac` (load address `0x80010000`). Those 16 bytes occur once in that file. A host test alone is not retail agreement.

`tools/entry_disasm.py` prints through `jr ra` and stops before the delay slot. The fourth word is the delay slot, read from the same range.

## Words

| Address | Word | Decode |
| --- | --- | --- |
| `0x80030dac` | `0xac850018` | `sw a1, 0x18(a0)` |
| `0x80030db0` | `0xac86001c` | `sw a2, 0x1c(a0)` |
| `0x80030db4` | `0x03e00008` | `jr ra` |
| `0x80030db8` | `0xac870020` | `sw a3, 0x20(a0)` |

## Inputs

`a0` points at a zeroed 36-byte buffer. `a1` is `0x3b640`. `a2` is `0x1f29f`. `a3` is 0. The local interpreter is `build/diff-80030dac/run.py`. It runs the four words, including the store in the delay slot, then returns.

## Result

The buffer holds `0x3b640` at offset `0x18`, `0x1f29f` at offset `0x1c`, and 0 at offset `0x20`. Bytes before `0x18` stay 0. `call_80030dac` assigns those same three values to its three output words. The four retail instructions match that assignment.

`ctest` name `call_80030dac` passed. That host check uses 1, 2, and 3. It does not execute the EXE words.

## Gap

No full boot in the old boot note reaches `0x80030dac`. `a0` on a real call is still unstated. `jr ra` does not write `v0`. The arriving `ra` is still unstated. This check does not promote the function to verified.
