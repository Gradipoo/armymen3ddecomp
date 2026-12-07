---
name: verify-retail
description: Compare Army Men 3D retail behavior with native code using PCSX-Redux fixtures and differential tests. Use before claiming a function or chain matches the game.
---

# Verify retail

1. Start from a savestate under `build/`. Do not commit savestates, the executable, or extracted assets.
2. Inject one named button sequence. Record frame count, pad word, and the memory fields the claim uses.
3. Restore the same state for the next sequence.
4. Compare native results with `tools/diff_leaf.py` or an existing test when the claim is a leaf.
5. A chain claim also needs the observable retail outcome, not only one arithmetic match.
6. Run `python tools/pr_guard.py`. Do not weaken it.
7. Ledger `verified` still needs a note, source, and verification record that cite the address.

## Bounded traces

Use this when PCSX-Redux capture would otherwise run open-ended.

1. State one question the trace must answer. Do not widen it mid-run.
2. Start from one savestate under `build/`. Reuse it for every attempt in this trace.
3. Register a narrow watch: only the pad word, frame counter, and memory fields the claim needs.
4. Set a max VSync count and stop when it is hit.
5. Flush the report after every sample so a crash does not lose partial output.
6. If one capture fails, stop. Change the method before the next attempt. Do not repeat the same failing setup.

## Coherent state

For a large original function, capture one entry image: main RAM, scratchpad when the API allows it, general-purpose registers, PC, HI/LO, and GTE data and control registers. Keep the image under `build/`. Do not commit it. Do not keep slicing the same object into small windows when that image can be dumped. A narrow watch remains the right tool for one known field.

PCSX names the frame pointer `s8`. The loader must accept that name as `fp`. Check the other architectural names the same way. A missing alias is a capture gap, not an unknown register. Scratchpad `0x1f800000`–`0x1f8003ff` is its own validity map. A store may mark bytes written during the run. A load of a byte that was neither captured nor written stops. Do not fill those bytes with zeros.

## First divergence

When translated execution reaches a break or another exception, ask whether the same retail entry reaches that instruction before studying the handler. Use the same savestate and the same entry. One bounded retail run records many function entries and returns. The translator records the same boundaries. Align them by address, call occurrence, and depth. Compare arguments, return values, registers, the stack pointer, HI, LO, GTE state, and the memory fields that claim needs. Report the first mismatch, then investigate that mismatch. Do not launch a separate emulator session for each successive call. Agreement between retail arguments and the disassembly is not parity with translated execution. Do not explain a difference away. Do not follow a BIOS vector until retail shows that the exception is taken. A comparison must reject a deliberately wrong register.

## Build isolation

Each translator run and each worker test writes to its own output directory. Do not share one `build/recomp-pilot` binary across concurrent runs. Reuse an artifact only when its sources are unchanged. Do not raise a timeout to hide a longer compile.
