# Platform API

LIBRARY to GAME edges from the call-graph pass. A direct `jal` is
listed because `tools/lib_boundary_check.py` requires both addresses
in this file. A callback is a function pointer passed to a LIBRARY
function, which stores it.

## Direct calls

| caller | callee | why |
|---|---|---|
| `0x8007f9f8` | `0x800251f8` | `entry_point` calls the game root |
| `0x80088360` | `0x80088610` | library helper calls the DMA callback |
| `0x80088870` | `0x80088610` | library helper calls the DMA callback |

## Callbacks stored by LIBRARY

| setter | callback | setter name |
|---|---|---|
| `0x80081a40` | `0x8005bda4` | CdSyncCallback |
| `0x80081a54` | `0x8005bdd0` | CdReadyCallback |
| `0x80081a54` | `0x8005bdfc` | CdReadyCallback |
| `0x8008572c` | `0x80088610` | DMACallback |
| `0x8008ef18` | `0x8005abd0` | MemCardCallback |
| `0x8008ef18` | `0x8005afac` | MemCardCallback |
