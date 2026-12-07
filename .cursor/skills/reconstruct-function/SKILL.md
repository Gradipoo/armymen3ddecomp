---
name: reconstruct-function
description: Reconstruct a complete original PS1 function using decompiler output, disassembly, SDK names, and retail traces. Use when implementing a function, not a single arithmetic fragment.
---

# Reconstruct a function

1. Run `python tools/analyze_function.py ADDRESS`.
2. If `analyzeHeadless` is available, decompile with `python tools/ghidra/import.py --decompile ADDRESS`. Output stays in `build/ghidra/`.
3. Read the whole function's callers, callees, and indirect calls before editing.
4. Confirm signedness and delay slots against the executable where the pseudocode is ambiguous.
5. Name SDK calls from `tools/sdk_names.txt`. Do not invent names.
6. Use a retail trace for a branch the static listing cannot decide.
7. Write portable C++ and a check. One function, or one verified path inside it, per change.
8. Do not promote the ledger to verified until the existing evidence fields are satisfied.

A statically translated body is not this procedure. Use these steps when replacing that body with readable C. Do not use them to unblock a translated path one input at a time. A passing host test is not a byte match. Agreement with the translator is not retail correctness.

Batches rise by verification feasibility. Tier 1 is a straight-line leaf. Tier 2 adds a forward conditional branch. Tier 3 adds a bounded loop. Tier 4 calls a known or verified function. Tier 5 is a related group. Tier 6 is a subsystem. A branch does not by itself disqualify a function. When a tier accepts nothing, try the next tier. Do not repeat the exhausted search and do not raise the hop limit to manufacture candidates. Escalate one hard function. Do not stop the batch for it. Generated C stays under `build/`. It is not verified readable source.
