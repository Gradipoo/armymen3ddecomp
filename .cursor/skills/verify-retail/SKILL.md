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
