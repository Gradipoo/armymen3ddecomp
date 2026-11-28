# Retail word at `0x800a8468` on first `FUN_800216e0`

Fixture: `build/research/behavior/alpine-control/after-cross.sstate` (objective text already dismissed). PCSX-Redux interpreter, OpenBIOS, USA cue. Script: `tools/pcsx/capture_render_entry.lua` with `PCSX_PC=0x800216e0` only (no `PCSX_LW_PC`). One run, VSync cap 240. Report: `build/research/behavior/submit-global-capture.jsonl`.

## Run status (2026-11-27)

PCSX reached frame 2 and hit `0x800216e0`, then quit with exit code 2. The breakpoint handler raised a Lua error before `0x800a8468` was read: `capture_submit_global` called `dump_words` before that local was defined. The report records `event":"error"` on frame 2. No `global_800a8468` line was written. Pointer window was not captured.

The script called `dump_words` before that local existed. The function is now assigned before the call. That is a different setup from the failed run, so one rerun is allowed. The failed report stays in `submit-global-capture.jsonl`.

## Expected fields on success

| Field | Meaning |
| --- | --- |
| `global_800a8468` | Live word at `0x800a8468` at first entry to `0x800216e0` |
| `global_ptr_readable` | True when that word is a main RAM or scratchpad pointer (not 0 or `0xc0`) |
| `global_ptr_words` | Sixteen words at the pointer when readable |

When the global is 0, `lw` at `0x80021718` uses offset `0xc0` only. Do not treat address `0xc0` as an object base.

## Rerun with the fixed script

PCSX ran once more and exited 0. It hit `0x800216e0` on frame 2. The report is `build/research/behavior/submit-global-capture-2.jsonl`.

The live word at `0x800a8468` is `0x80137e2c`. The first 16 words there are `0x00000000`, `0x00001000`, `0x00000000`, `0x0f90fc68`, `0xf0700000`, `0x0000fc68`, `0x0003b640`, `0x0001ebaf`, `0x00000cf2`, `0x00000000`, `0x00000000`, `0x00000000`, `0x00000000`, `0x0000ff01`, `0xffffffff`, `0xffffffff`.

A later run with `PCSX_PTR_WORDS=80` wrote `build/research/behavior/submit-global-capture-80.jsonl`. The word at offset `0xc0` is `0x00000000`. That is the address `lw` at `0x80021718` computed. It is not a separate object.

The first eight words at `a0` (`0x80139078`) are `0x8013a48c`, `0x00580270`, `0x00080028`, `0x001d0000`, `0xb1860000`, `0x0040026c`, `0x00080018`, `0x00190005`. `H` is `0x200`. `OFX` is `0x01000000`. `OFY` is `0x00780000`. This is a fixture, not original initialization.