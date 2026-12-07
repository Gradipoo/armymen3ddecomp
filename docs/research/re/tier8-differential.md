# Phase 8 differential

Sources: `tests/test_call_80018aec.cpp`, `tests/test_call_80038b00.cpp`,
`tests/test_call_80011da0.cpp`, `tests/test_call_80039c44.cpp`,
`tests/test_call_80018c28.cpp`, `tests/test_call_800216e0.cpp`,
`tools/batch_diff.py`, `tools/recomp_pilot.py` translator. A translator
match is not retail agreement.

EXE SHA-256: `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`.

## Counts

- functions compared: 6
- translator-differential pass: 6
- host-only (translator not promoted): 0
- retail-verified: 0

Negative control: mutated expectation on `0x8007fdcc` case `bgez-positive` fails when fudge is enabled.

## Per function

| Address | Compared fields | Translator | Host test | Evidence | Notes |
| --- | --- | --- | --- | --- | --- |
| `0x80018aec` | watched words, watched halfwords | pass | pass | translator-differential | Copies 24-byte table row a1 into the child record. Delay slot stores the last half. |
| `0x80038b00` | v0, watched words | pass | pass | translator-differential | Hash and alloc stay native overrides. Table walk miss and hit match. |
| `0x80011da0` | watched halfwords, watched bytes | pass | pass | translator-differential | Null anim clears xyz. Forward budget 0x32 matches the Up sample. |
| `0x80039c44` | v0, watched words | pass | pass | translator-differential | Hash shortcuts for all and null. Prefix intern stays a callee. |
| `0x80018c28` | watched words | pass | pass | translator-differential | Idle pad 0 stores 0 at camera +0x2c. |
| `0x800216e0` | watched words | pass | pass | translator-differential | Scene +0xc0 skip leaves the object word unchanged. |

## Case detail

### `0x80018aec`
- index-one: pass

### `0x80038b00`
- intern-miss: pass
- intern-hit: pass

### `0x80011da0`
- unresolved sites: 0x80012278:indirect-unnamed, 0x800122e8:indirect-unnamed
- anim-null: pass
- forward-up: pass

### `0x80039c44`
- token-all: pass
- token-null: pass

### `0x80018c28`
- unresolved sites: 0x8001910c:indirect-unnamed
- idle-pad: pass

### `0x800216e0`
- scene-skip: pass
