# ALP1 live movement (host)

Order 5 wires the [native session](native-alp1-entry.md) to the same forward
step as [prototype-task-8.md](prototype-task-8.md). D-pad holds move one world
unit per update. Cross held advances `z` by `16`. Release clears motion on the
next update because only held bits apply.

## Cited step

| Input | World change | Source |
| --- | --- | --- |
| Cross held | `z += 16` | `MissionPadScript::kPadCrossS2` synthetic script in task 8 |
| D-pad axis held | `x` or `z` by `1` | Diagnostic stand-in (not retail physics) |

Implementation: `components/exe/alp1_mission_live_movement.cpp`.

## Camera

ALP1 draw keeps the player marker at screen `(240, 112)`. Terrain cells
project with the same world minus camera world position so a moving player
stays centered. This is a follow-camera stand-in, not a cited mission camera.

## Checkpoint test

`tests/test_alp1_mission_live_movement.cpp` runs four idle polls, then four
Cross-held polls, and expects `z` to increase by `64` from spawn. That matches
the eight-frame task 8 script without `s2` indirection.

## Terrain patch bounds

When [alp1-terrain-patch.md](alp1-terrain-patch.md) data is loaded, a move that
would leave the `16` by `16` world window is rejected for that frame. The
player position from the prior update is kept. This is a host fence aligned to
the cited patch, not MDL or MAP collision.

## Limits

- No heading-based forward vector.
- Cross on the live pad is bit 14 from SDL mapping in
  [native-pad-boundary.md](native-pad-boundary.md).
- Not a retail movement compare.