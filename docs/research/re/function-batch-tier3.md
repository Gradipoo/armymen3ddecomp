# Function batch tier 3

`python3 tools/function_batch.py --tier 3 --max-accepted 5`. Tier 3 keeps one back edge inside the body. `MAX_HOPS` stays 5 and `MAX_BYTES` stays 256. A `jal` is kept when `tools/sdk_names.txt` or an existing `components/exe/call_*.cpp` names the target. The EXE is `build/disc/SLUS_004.91`.

The selector considered the inventory, then accepted five. A later run with the cap raised past those five accepts `0x8007d40c` first. Readable C was written by hand from the listing. Generated decompiler output was not committed. A host test is not a retail differential and not a byte match.

## Counts

- considered: 1869
- attempted: 5
- compiled: 5
- verified against retail: 0
- skipped: 1864

The five `.cpp` files are 3207 bytes. That count is host source, not retail-verified bytes.

## Compiled

| Address | Caller path | Loop boundary the host test takes |
| --- | --- | --- |
| `0x8001a364` | camera update `0x80018c28` | counter starts at 15 and stops at -1, so 16 halfwords are copied and the next halfword is left alone |
| `0x800361d0` | frame dispatcher `0x80023c18` | count `<= 0` (zero trips) and count `1` (one store of 2) |
| `0x80036214` | frame dispatcher `0x80023c18` | count `<= 0` and count `1` (one store of 1) |
| `0x80071f54` | frame dispatcher `0x80023c18` | countdown immediate 31 is compared after each block, so 32 blocks are cleared and the next word is left alone. Zero trips cannot run |
| `0x8008012c` | several callers, five hops from the seeds | null and empty string (zero increments) and one nonzero byte |
| `0x8007d40c` | frame dispatcher `0x80023c18` | id `>= 4` skips the record load, a nonzero word at `0x800e197c` skips the samples, and a zero word takes two equal samples then one different sample |
| `0x80032bec` | frame dispatcher `0x80023c18` through `0x80035e8c` and `0x80034464` | selectors 0, 1, 2, and 3 write the three bytes, and every other word writes `ff 00 00`. The backward jump is the selector 1 tail, not a repeating trip |
| `0x80037d14` | `0x80037db8` and `0x80037f10` | an empty head takes no trip, a greater key inserts before the head, an equal or smaller key walks the link, and a three-record tail takes the back edge twice |
| `0x800380c0` | `0x800367e4`, `0x80036940`, `0x80038480`, `0x8003b190`, `0x8003b59c` | key `-2` takes no trip, an empty slot allocates one node, a matching head skips the node allocator, and a two-node miss takes the back edge once |

`0x8001a364` is the accepted function whose caller sits in the camera update. The soldier-submit seed did not add another loop inside the cap.

## Skipped

| Reason | Count |
| --- | --- |
| off-path | 1155 |
| implemented | 475 |
| too-long | 81 |
| excluded | 46 |
| no-loop | 41 |
| indirect-or-trap | 29 |
| over-cap | 15 |
| coprocessor | 12 |
| unnamed-call | 4 |
| multi-loop | 3 |
| unknown-branch | 1 |
| loop-or-outside | 1 |
| invalid-boundary | 1 |

The 15 over-cap rows are further one-back-edge functions. They were not drafted.

## Failure categories

No attempted function failed to compile. No branch was dropped as unreachable. Retail-verified stays 0.
