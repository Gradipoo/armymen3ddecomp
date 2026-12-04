# Alpine slice dependencies

The recognizable Alpine frame is not implemented. The direct development
entry is a host diagnostic. It does not call the retail mission loader.

## What already runs

`am3d_native_session --mission ALP1` calls `enter_alp1_session`. That
loads one `DATA/ALP1.PAD` record, optionally latches the ASCII needle
`IF startup THEN` in `DATA/ALP1.TXT`, and draws one MAP triangle near
the Downed Chopper spawn. Movement, camera, and the marker are host
stand-ins. Records: [native-alp1-entry.md](native-alp1-entry.md),
[alp1-terrain-patch.md](alp1-terrain-patch.md),
[alp1-mission-startup-trigger.md](alp1-mission-startup-trigger.md).

The retail scenario reader cited for `DATA/ALP1.SCN` starts at
`0x8004c124`. Cold entry from `0x8007f9f8` now enters it. The path
buffer then holds `alp1.vab`. See
[native-alp1-boot-select.md](native-alp1-boot-select.md).

## Retail files, not yet loaded by the hybrid

| File | Role on the slice | Native status |
| --- | --- | --- |
| `DATA/ALP1.PAD` | Spawn and heading | One record parsed. Not the retail loader. |
| `DATA/ALP1.TXT` | Mission script text | One startup needle. Not the script VM. |
| `DATA/ALP1.MAP` | Terrain | 256 by 256 cells. A 32 by 32 window near the center is projected as triangles. Not the world. |
| `DATA/ALP1.SCN` | Object records | Header evidence only. |
| `DATA/ALP1.MDL` | Models | Not loaded. |
| `DATA/ALP1.TMS` | Textures | 64 TIMs decoded. Not uploaded as VRAM pages. |
| `DATA/ALP1.GLB` | Level globals | Not loaded. |
| `DATA/ALP1.MIS` | Mission parameters | Not loaded. |
| `DATA/ALP1.OBJ` | Object table | Not loaded. |
| `DATA/ALP1.AI` | Enemy logic data | Not loaded. |
| `DATA/ALP1.VAB` | Mission audio bank | Not loaded. |

The executable has no `ALP1` path string. The names come from the
directory. Do not invent a menu index that selects them until a trace
shows the call.

The startup caller at `0x800251f8` calls the scenario reader at
`0x80025e64`. Earlier in that caller, `sprintf` at `0x80025a44`
uses the `%s%d.xxx` format from `0x800bfecc`. The destination is
the buffer at `0x8009f82c`. The normal selection branch reads the
terrain and mission fields at `0x8009f824` and `0x8009f828`, then
adds one to the mission number for the filename. Separate paths for
other game modes share the same formatter. The original INI parser
at `0x80022f1c` formats `Campaign%d_ID`, reads that key at
`0x80023058`, and stores its result at `0x80023088` into the table
starting at `0x8009f8e4`. The local `MISSION.INI` identifies Alpine
as campaign 2 with ID `alp`. The normal formatter therefore expects
zero-based terrain index 1 and mission index 0 for `alp1`. These are
static findings. Verify the original selection path and formatter
at runtime before relying on them for the direct entry, then observe
the loader request the matching owner files.

## Order for a recognizable frame

1. Cite the retail function that opens `ALP1.MAP` and `ALP1.TMS`.
2. Load those owner bytes through the existing resolver. Keep the
   public test on synthetic bytes.
3. Draw the terrain with the textures the file actually references.
   The current triangle is not that frame.
4. Only then attach the PAD spawn to a vehicle model from `ALP1.MDL`.

Player control, physics, combat, and objectives stay behind that frame.
The parked prototype rows are fixtures. This note does not merge them
or replace the retail loader with a second mission.

## Functions that matter before address order

Shared by a mission frame, still guest code unless noted:

| Need | Address | State |
| --- | --- | --- |
| Scenario record walk | `0x8004c124` | Entered from cold boot. `DrawSync` returns. Original GP0 presents an Alpine view through SDL2. `FUN_8006f19c` is still walking at the step cap. |
| Movie and front-end opener | `0x8006411c` | Hybrid reached it. Intro returned through the mask check. Not native. |
| Menu music queue | `0x800759f4` | Hybrid loops track 2. Not native. |
| Counter wait between large reads | `0x8005e1e0` | Hybrid spends the post-AM3DPAL budget here. Not native. |
| PAD spawn parse | host `load_alp1_pad_spawn_from_disc_root` | Native diagnostic. Not retail. |

Four functions are implemented in the ledger and none are verified.
That count is not the Alpine path. The next native replacement should
be a function this table needs, after its retail inputs are cited.
