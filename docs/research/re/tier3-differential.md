# Tier 3 differential

Sources: `tests/test_call_batch_tier3.cpp`, `tools/batch_diff.py`,
`tools/recomp_pilot.py` translator. A translator match is not retail agreement.

EXE SHA-256: `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`.

## Counts

- functions compared: 5
- translator-differential pass: 5
- host-only (translator not promoted): 0
- retail-verified: 0

Negative control: mutated expectation on `0x8007fdcc` case `bgez-positive` fails when fudge is enabled.

## Per function

| Address | Compared fields | Translator | Host test | Evidence | Notes |
| --- | --- | --- | --- | --- | --- |
| `0x8001a364` | watched halfwords | pass | pass | translator-differential | Counter starts at 15 and stops at -1, so 16 halfwords copy and the next stays. |
| `0x800361d0` | watched words | pass | pass | translator-differential | Count <= 0 takes zero trips. Count 1 stores 2. Matches tests/test_call_batch_tier3.cpp. |
| `0x80036214` | watched words | pass | pass | translator-differential | Count <= 0 takes zero trips. Count 1 stores 1. Matches tests/test_call_batch_tier3.cpp. |
| `0x80071f54` | watched words | pass | pass | translator-differential | Countdown immediate 31 is compared after each block, so 32 blocks clear. Zero trips cannot run. |
| `0x8008012c` | v0 | pass | pass | translator-differential | Null and empty return 0. One nonzero byte returns 1. No retail strlen trace. |

## Case detail

### `0x8001a364`
- copy-16-halfwords: pass

### `0x800361d0`
- count-zero: pass
- count-one: pass

### `0x80036214`
- count-zero: pass
- count-one: pass

### `0x80071f54`
- clear-32-blocks: pass

### `0x8008012c`
- null: pass
- empty: pass
- one-byte: pass
