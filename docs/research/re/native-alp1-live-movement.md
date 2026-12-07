# ALP1 live movement (host)

Order 5 wires the [native session](native-alp1-entry.md) to the same forward
step as [prototype-task-8.md](prototype-task-8.md). D-pad Up or Down moves
one world unit per update. Left or Right turns `heading`. Cross steps forward
along `heading`. Release clears motion on the next update because only held
bits apply.

## Cited step

| Input | World change | Source |
| --- | --- | --- |
| Cross held | step 16 along `heading` | PAD low word as degrees mod 360; see [alp1-pad-spawn.md](alp1-pad-spawn.md) |
| D-pad Up or Down held | `z` by `1` | Diagnostic stand-in (not retail physics) |
| D-pad Left or Right held | `heading` by `5` degrees | Host turn rate; not cited from retail |

Implementation: `components/exe/alp1_mission_live_movement.cpp`.

## Camera

ALP1 draw keeps the player marker at screen `(240, 112)`. Terrain cells
project with the same world minus camera world position so a moving player
stays centered. This is a follow-camera stand-in, not a cited mission camera.

## Checkpoint test

`tests/test_alp1_mission_live_movement.cpp` runs four idle polls, then four
Cross-held polls, and expects `(x, z)` to match the eight-frame task 8 script
without `s2` indirection.

## Terrain patch bounds

When [alp1-terrain-patch.md](alp1-terrain-patch.md) data is loaded, a move that
would leave the `16` by `16` world window is rejected for that frame. The
player position from the prior update is kept. This is a host fence aligned to
the cited patch, not MDL or MAP collision.

## Heading forward host rule

The spawn `heading` low word from `ALP1.PAD` is treated as degrees modulo
360. Heading `0` steps along `+Z`, increasing toward `+X`. Retail angle
units are not cited; this rule exists so Cross motion is not a fixed `+Z`
nudge.

At measured spawn heading `50`, one Cross step rounds to `(dx, dz) = (12, 10)`.

## Turn

Left and Right use SDL bits `7` and `5`. Each held update adds or subtracts
`kAlp1TurnDegreesPerStep` (5) from `heading`, normalized to `[0, 360)`.

## Limits
- Cross on the live pad is bit 14 from SDL mapping in
  [native-pad-boundary.md](native-pad-boundary.md).
- Not a retail movement compare.