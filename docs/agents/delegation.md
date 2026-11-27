# Delegation

The coordinator updates this after a specialist runs. A row written before the tool returns is an assignment, not a result.

| When | Role | Task | Result | Next |
| --- | --- | --- | --- | --- |
| 2026-11-27 | coordinator | Walk `RIFLE.LCA` and step forward Up. No worker. The cursor formula was already checked. | `read_lca_clip`, `step_alpine_forward`, native Up. `rifle_lca` passed, including samples past the first three. | Heading at `0x80044418`. |
| 2026-11-27 | decompiler | `FUN_80048398`: arguments, resource lookup, and where the returned record is created. Read only. | Leaf. No calls. Rewrites a cursor already on the object. `RIFLE.LCA` in `ALP1.MDL` holds raw `1, 1, 2` and `(-28, 27, 0)`, which become the sampled walk frames. | Done. The cursor walk is `read_lca_clip`. |
| 2026-11-27 | assets | Follow the pointer chain from `FUN_80048398` to a file. Do not assume `ALP1.MDL`. Read only. | No file name. `FUN_80048398` has no calls. `FUN_800113cc` only calls the allocator and that parser. The prior call is `0x80026874` at `0x80011048`. | Trace `FUN_80026874` for the bytes it leaves on the object. |
| 2026-11-27 | gameplay | Name the native types needed to call the six walk functions once `FUN_80048398` can supply frames. Do not invent frame data. Do not edit `native_session.cpp`. | `components/exe/alpine_walk_state.hpp` holds index, time, frames, count, heading, and position. Frames stay empty. The mover was not changed. | Attach it only after `FUN_80048398` fills the frames. |
| 2026-11-27 | decompiler | Higher-level pass on `FUN_80011da0` and the writer of `0x80139318`. Read only. | `sw` at `0x800114bc` in `FUN_800113cc` stores the record from `FUN_80048398`. `FUN_800111cc` copies it at `0x800112a0` onto slot 2. | Done. Next assignment is `FUN_80048398`. |
| 2026-11-27 | assets | Whether any `3MDL` body part is referenced by the animation table at `0x801392e8`. Read only. | No link. The picker loads `0x80140f5c`. The MDL file does not contain that pointer or the walk halves. | Leave `3MDL` on the mesh path. |
| 2026-11-27 | gameplay | Where `step_native_session` still uses the diagnostic mover, and which reconstructed calls are ready to attach. Read only. | The diagnostic call is `step_alp1_live_buttons_bounded` at `components/platform/native_session.cpp:169`. The six reconstructed walk calls are ready once frame records are in hand. Nothing reconstructed writes `0x80139318`. | Do not replace the mover until that pointer is filled from a resource. |
