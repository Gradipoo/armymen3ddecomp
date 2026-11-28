# Tier 2 differential

Sources: `tests/test_call_batch_tier2.cpp`, `tools/batch_diff.py`,
`tools/recomp_pilot.py` translator. A translator match is not retail agreement.

EXE SHA-256: `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`.

## Counts

- functions compared: 9
- translator-differential pass: 9
- host-only (translator not promoted): 0
- retail-verified: 0

Negative control: mutated expectation on `0x8007fdcc` case `bgez-positive` fails when fudge is enabled.

## Per function

| Address | Compared fields | Translator | Host test | Evidence | Notes |
| --- | --- | --- | --- | --- | --- |
| `0x80076020` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | Boot note at docs/research/re/call-80076020.md cites one sltu side only. |
| `0x80076164` | v0, watched words, watched halfwords, watched bytes, buffer swap bytes (SDK calls stubbed) | pass | pass | translator-differential | SDK env calls use no-op stubs. Callback semantics are not retail-verified. |
| `0x8007630c` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | Matches tests/test_call_batch_tier2.cpp boundaries. |
| `0x8007c25c` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | Matches tests/test_call_batch_tier2.cpp boundaries. |
| `0x8007d2f0` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | ResetRCnt callee uses readable call_8007fd94, not a retail trace. |
| `0x8007fcf8` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | Host table words only. No retail timer trace. |
| `0x8007fd94` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | Host table words only. No retail timer trace. |
| `0x8007fdcc` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | Named in docs/research/re/alpine-camera-caller.md. No retail abs trace here. |
| `0x8008ac7c` | v0, watched words, watched halfwords, watched bytes | pass | pass | translator-differential | Matches tests/test_call_batch_tier2.cpp boundaries. |

## Case detail

### `0x80076020`
- order-a_lt_b: pass
- order-a_gte_b: pass

### `0x80076164`
- buffer-word-zero: pass
- buffer-word-nonzero: pass

### `0x8007630c`
- third-arg-nonzero: pass
- third-arg-zero: pass

### `0x8007c25c`
- counter-equals-limit: pass
- counter-below-limit: pass

### `0x8007d2f0`
- index0: pass
- index2: pass
- index4: pass

### `0x8007fcf8`
- slot-gte-3: pass
- slot-lt-3: pass

### `0x8007fd94`
- slot-gte-3: pass
- slot-lt-3: pass

### `0x8007fdcc`
- bgez-positive: pass
- bgez-negative: pass
- bgez-min: pass

### `0x8008ac7c`
- bit-args-zero: pass
- bit-args-set: pass
