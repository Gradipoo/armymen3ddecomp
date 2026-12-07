# ALP1 bounded terrain patch (host diagnostic)

This closes PLAN order 4 at a minimal, cited subset. It uses the
[GLB span table](alp1-glb-map-index.md) and reads a fixed window of
little-endian `s16` samples from the final MAP span. Samples are mapped to
host colors. They are not established retail height or collision data.

## Patch anchor (measured ALP1 owner MAP)

| Item | Value |
| --- | --- |
| Final span start | `0x186c` (GLB table index 5) |
| Patch offset inside span | `0x11200` |
| Absolute MAP offset | `0x12a6c` |
| Patch size | `16` by `16` samples (`512` bytes) |

The inner offset is the first offset within span 5 where a 200-sample `s16`
window had more than 20 distinct values (local measurement, 2026-11-21). That
rule is a host anchor, not a cited game loader.

## World placement

World origin for the patch is the same as [alp1-pad-spawn.md](alp1-pad-spawn.md)
pad index 1 (`x=50`, `z=1252` on owner PAD). Cell `(i,j)` maps to world

```
world_x = spawn.x - 8 + i
world_z = spawn.z - 8 + j
```

The [native session](native-alp1-entry.md) projection already places the
player marker from world minus spawn. Terrain cells use the same offset so
marker and patch share one coordinate space. Y from the file is not applied;
color encodes the `s16` sample only.

## Host API

| Piece | Path |
| --- | --- |
| Span table | `alp1_glb_map_index.hpp` |
| Patch load | `alp1_terrain_patch.hpp` |
| Draw hook | `draw_native_session` when `NativeSession::terrain` is set |

Synthetic bytes live in `alp1_terrain_patch_fixture.hpp` for disc-free ctests.

## Collision fence

The native session rejects a live movement step when it would leave the patch
world rectangle. See [native-alp1-live-movement.md](native-alp1-live-movement.md).

## Limits

- One patch size and one owner anchor.
- Fence is not retail triangle or height collision.
- No MDL, TMS, or GPU submission.
- No claim that the sampled region is ground height.