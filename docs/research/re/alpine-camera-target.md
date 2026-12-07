# Alpine camera target while the actor moves

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`,
PCSX-Redux dev `7637751d`, OpenBIOS, USA cue. Up is pad index 4 from
VSync 5 through 200 (`tools/pcsx/watch_store.lua`). Actor `0x80139f54`
translates the same way as `build/research/behavior/alpine-control/free-up.txt`.

Camera words are on object `0x8013a4c0`. The chain already watches the
derived pair at `0x8013a524` and `0x8013a528` (`+0x64` and `+0x68`).
That pair is the rotated offset. It is not a second copy of the actor
position.

## Store while Up moves the actor

Write watches on the derived pair during movement hit:

| Word | Store PC | `ra` |
| --- | --- | --- |
| `0x8013a524` | `0x80019814` | `0x80019778`, later `0x800197a0` |
| `0x8013a528` | `0x80019830` | same |

Both instructions sit in `FUN_80018c28` (`0x80018c28`, 5792 bytes). The
`0x80019084` store named in the objective-text window did not run in
this state across 200 VSyncs.

Earlier hits copy static pairs at `0x800197e0` and `0x800197ec`
(`ra` `0x800197c4`) before the incremental path at hit 7.

## Related writes

While the actor moves, the anchor at `0x8013a4dc` and `0x8013a4e0` is
written at `0x800191d8` and `0x800191e4` (`ra` `0x80019114`). The base
at `0x8013a4fc` and `0x8013a500` is stepped at `0x800198e8` and
`0x800198ec` (`ra` `0x80019870`). Those track the player more directly.
This note keeps the derived pair as the gameplay target candidate.

## Evidence

Raw JSONL stays under `build/research/behavior/`:

- `alpine-camera-derived-watch.jsonl`
- `alpine-camera-813a524.jsonl`
- `alpine-exec-80019084.jsonl` (no hit on `0x80019084`)

A host test is not agreement with the retail game. No ledger row is added.

## Next dependency

Name the caller through `0x80019778` and the player field this block
reads. Confirm which derived word the renderer consumes.