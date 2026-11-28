# Function batch 2

The first batch already held every straight-line leaf within two hops. This run keeps the same seeds and the same straight-line rule, and follows calls out to four hops. `tools/function_batch.py` records that hop limit. Addresses listed in `docs/research/re/function-batch.md` stay excluded, along with `0x8008c29c`, `0x8008acac`, `0x8008ad7c`, `0x8008b98c`, and the greensarge handlers from `0x8007075c` through `0x80070a14`.

`python3 tools/function_batch.py --exe build/disc/SLUS_004.91` on the EXE whose SHA-256 is `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`:

- considered 1869
- accepted 16 readable-candidate before these sources existed
- skipped 1853

A later run, after `components/exe/call_*.cpp` for these addresses, skips all 16 as `implemented`.

`python3 tools/analyze_function.py` reports each address in the inventory, ending at `jr ra`. No address was dropped. None of these bodies is a byte match. `call_batch_leaves2` is a host check. It is not a retail differential.

## Compiled

| Address | SDK name | Role |
| --- | --- | --- |
| `0x80028838` |  | Stores 0 at `0x800d268c` and `0x800d2690`. |
| `0x80028868` |  | Stores two halfwords at `0x800d25ec` and `0x800d25ee`. |
| `0x800288f8` |  | Stores two words at `0x800d26a0` and `0x800d26a4`. |
| `0x8006444c` |  | Returns the word at record+8. |
| `0x80064464` |  | Returns the word at record+20. |
| `0x8007a7c4` |  | Writes short `0x1000` on the matrix diagonal and a zero translation. |
| `0x8007afa0` |  | Calls `MulMatrix0` and `ApplyMatrixLV`, then adds the first translation. |
| `0x8007e124` |  | Returns the word at gp+`0x3c`. Header GP is 0, so the absolute address stays unnamed. |
| `0x8007fd60` | `StopRCnt` | Clears one bit in the word at `(word at 0x800b5e38)+4`. |
| `0x8008031c` | `printf` | Calls `prnt` with channel 1. The `prnt` body was not entered. |
| `0x80081e24` |  | Calls `CD_vol`, then returns 1. |
| `0x80081fcc` | `CdPosToInt` | Three BCD bytes to a sector index, minus 150. |
| `0x80082efc` | `CD_vol` | Writes CD volume command bytes through four pointers at `0x800b6274`. |
| `0x800879cc` |  | Packs two 11-bit fields with `0xe5000000`. |
| `0x80093aa4` | `SpuSetReverbVoice` | Calls `_SpuSetAnyVoice` with `0xcc` and `0xcd`. That body was not entered. |
| `0x80094104` | `SpuSetKeyOnWithAttr` | Calls `SpuSetVoiceAttr`, then `SpuSetKey` with 1 and the first attribute word. Those bodies were not entered. |

Classification counts: readable candidate 0 (all sixteen were compiled), compiled 16, differentially verified 0, rejected 0.

`StopRCnt`, `printf`, `CdPosToInt`, `CD_vol`, `SpuSetReverbVoice`, and `SpuSetKeyOnWithAttr` were already rows in `tools/sdk_names.txt`. This batch did not add a symbol. The other ten addresses stay unnamed. Host tests pass the retail loads and calls in as arguments. That is not a retail differential, and `0x8007e124` does not itself load `gp+0x3c`.

## Next dependency

`0x8007e124` still has no absolute address while the header GP stays 0. `StopRCnt`, `CD_vol`, and the two SPU wrappers need the retail tables at `0x800b5e38` and `0x800b6274` before a trace can check them. `MulMatrix0` at `0x8008b87c` is still unnamed in our sources. Do not enter `ApplyMatrixLV` at `0x8008b98c` from this batch.
