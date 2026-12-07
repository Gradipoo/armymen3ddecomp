# Function batch 3

The second batch already held every straight-line leaf within four hops. This run keeps the same seeds and the same straight-line rule, and follows calls out to five hops. `tools/function_batch.py` records that hop limit and a cap of 32. Addresses listed in `docs/research/re/function-batch.md` and `docs/research/re/function-batch-2.md` stay excluded, along with `0x8008c29c`, `0x8008acac`, `0x8008ad7c`, `0x8008b98c`, `0x8008b87c`, and the greensarge handlers from `0x8007075c` through `0x80070a14`.

`python3 tools/function_batch.py --exe build/disc/SLUS_004.91` on the EXE whose SHA-256 is `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`:

- considered 1869
- accepted 1 readable-candidate before this source existed
- skipped 1868

The selector did not reach the cap of 32. The straight-line rule was not loosened.

A later run, after `components/exe/call_8007fd30.cpp`, skips this address as `implemented`.

`python3 tools/analyze_function.py` reports the address in the inventory, ending at `jr ra`. The body was not dropped. This body is not a byte match. `call_batch_leaves3` is a host check. It is not a retail differential.

## Compiled

| Address | SDK name | Role |
| --- | --- | --- |
| `0x8007fd30` | `StartRCnt` | ORs one mask into the word at `(word at 0x800b5e38)+4`. Returns 1 when `(channel & 0xffff) < 3`, and 0 otherwise. The store runs in both cases. |

Classification counts: readable candidate 0 (the one address was compiled), compiled 1, differentially verified 0, rejected 0.

`StartRCnt` was already a row in `tools/sdk_names.txt`. This batch did not add a symbol. Host tests pass the retail loads in as arguments. That is not a retail differential.

## Next dependency

`StartRCnt` needs the retail table at `0x800b5e38` and the mask words at `0x800b5e40` before a trace can check it. Five hops exhausted the straight-line leaves on these seeds. A further hop is the next selector step. Do not enter `MulMatrix0` at `0x8008b87c` or `ApplyMatrixLV` at `0x8008b98c` from this batch.
