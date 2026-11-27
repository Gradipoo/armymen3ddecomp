# Delegation

The coordinator updates this after a specialist runs. A row written before the tool returns is an assignment, not a result.

| When | Role | Task | Result | Next |
| --- | --- | --- | --- | --- |
| 2026-11-27 | decompiler | Higher-level pass on `FUN_80011da0` and the writer of `0x80139318`. Read only. | `sw` at `0x800114bc` in `FUN_800113cc` stores the record from `FUN_80048398`. `FUN_800111cc` copies it at `0x800112a0` onto slot 2, which is `0x80139318`. | Reconstruct `FUN_80048398` and name the resource it returns. |
| 2026-11-27 | assets | Whether any `3MDL` body part is referenced by the animation table at `0x801392e8`. Read only. | No link. `0x80011ddc` loads `0x80140f5c` from entry `+0x28`. That record and `ALP1.MDL` do not share pointers or the walk halves. | Leave `3MDL` on the mesh path. The open item is the writer of `0x80139318`. |
| 2026-11-27 | gameplay | Where `step_native_session` still uses the diagnostic mover, and which reconstructed calls are ready to attach. Read only. | The diagnostic call is `step_alp1_live_buttons_bounded` at `components/platform/native_session.cpp:169`. The six reconstructed walk calls are ready once frame records are in hand. Nothing reconstructed writes `0x80139318`. | Do not replace the mover until that pointer is filled from a resource. |
