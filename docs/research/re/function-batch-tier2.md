# Function batch tier 2

Ten addresses from `python3 tools/function_batch.py --tier 2 --max-accepted 10`. Each has a forward branch and no loop. The EXE is `build/disc/SLUS_004.91`, SHA-256 `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`.

Readable C was written by hand from the listing. Generated decompiler output was not committed as readable source. A host test is not a retail differential and not a byte match.

## Counts

- considered: 10
- attempted: 10
- compiled: 9
- verified against retail: 0
- skipped: 1

## Compiled

| Address | SDK name | Branch sides the host test takes |
| --- | --- | --- |
| `0x80076020` | | `a0 < a1` and `a0 >= a1`; `a2 < a3` and `a2 >= a3`; clamp taken and not taken |
| `0x80076164` | `SetDefDispEnv`, `PutDispEnv`, `SetDefDrawEnv`, `PutDrawEnv` | next buffer word zero and nonzero |
| `0x8007630c` | | current buffer word zero and nonzero |
| `0x8007c25c` | | incremented counter equal to the limit, and not equal |
| `0x8007d2f0` | calls `ResetRCnt` | index `>= 4` and index `< 4`; index `>= 2` and index `< 2` |
| `0x8007fcf8` | `GetRCnt` | low 16 bits `< 3` and `>= 3` |
| `0x8007fd94` | `ResetRCnt` | low 16 bits `< 3` and `>= 3` |
| `0x8007fdcc` | | `bgez` taken and not taken, including the minimum signed word |
| `0x8008ac7c` | | third argument zero and nonzero; second argument zero and nonzero |

`0x8007d2f0` calls the readable `ResetRCnt` body. The SDK callees of `0x80076164` are host callbacks. Those callbacks are not the retail SDK bodies.

## Skipped

`0x80033984` (56 bytes). `lhu` loads a halfword, the body scales it by 360, then `bgez` adds `0xfff` on the negative side before an arithmetic shift by 12. The largest halfword times 360 is 23592600, which stays positive in a signed word. The negative side cannot run from an input this function can load. Category: unreachable branch. No source file was added.

## Failure categories

- unreachable branch: 1 (`0x80033984`)

No other failure category came up. The other nine compiled. Those nine `.cpp` files are 9405 bytes. That count is host source, not retail-verified bytes.
