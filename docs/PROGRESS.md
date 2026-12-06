# Function progress

Run `python tools/progress.py`. Use `--json` for a machine-readable report.
This command reads metadata only. It does not read the disc or write files.

The function inventory is `docs/research/re/game-functions.tsv`.
The existing Ghidra import tool exports it with address, size, and name only.
When Ghidra is available, run:

```
python tools/ghidra/import.py build/disc/SLUS_004.91
python tools/progress.py
```

Missing inventory means progress is unknown. Do not estimate a total from
SDK names or research notes. Inventory sizes cover function bodies, not the
whole executable. Discovered function boundaries still need review.

## First inventory

The first export was made on November 13, 2026 with Ghidra 12.2 and the
existing import and export tools. It contains 1,869 candidate functions.
Their body sizes total 488,432 bytes. These are automatic analysis results
from the main executable, using the generic little-endian MIPS processor.
They are not an exhaustive count of game functions. Data, missed boundaries,
and code loaded later need separate review. SDK names were not applied.

The evidence ledger starts empty. All exported functions therefore start as
unknown and inventoried. Existing notes still hold their research facts.
No function was promoted based only on an address citation.

The local import needed an existing Java 25 installation and a writable
Ghidra settings folder. The settings folder and import log stay under
`build/`. The Ghidra project stays under `tools/ghidra/project/`. Only the
address, size, and name export belongs in the public tree.

Record progress in `docs/function-progress.tsv`. Keep one row per function.
Addresses are hexadecimal. Categories are `unknown`, `game`, or `sdk`.
Each row has one current status:

| Status | Meaning | Required evidence |
| --- | --- | --- |
| inventoried | A function boundary was exported. | Inventory row |
| identified | Its purpose or identity was checked. | Review the name and category |
| researched | A research note describes the supported behavior. | Note path with the address |
| implemented | Our code implements the researched behavior. | Note and source paths |
| verified | The implementation passed a stated behavior or matching check. | Note, source, and verification record paths |

The ledger columns are `address`, `category`, `status`, `note`, `source`,
and `verification`. Evidence paths are relative to the repository root.

## Integrated blocks

These host implementations cover blocks inside larger original functions.
Their evidence stays here because the function inventory tracks entries.

| Block | Containing function | Evidence | Source | Host check |
| --- | --- | --- | --- | --- |
| `0x800197fc` | `0x80018c28` | [Camera quarter-step](research/re/alpine-camera-caller.md) | [Implementation](../components/exe/call_800197fc.cpp) | [Test](../tests/test_call_800197fc.cpp) |
| `0x8002190c` | `0x800216e0` | [Model slot selection](research/re/alpine-model-slot.md) | [Implementation](../components/exe/call_8002190c.cpp) | [Test](../tests/test_model_slot.cpp) |
| `0x8007075c` | `0x8006f19c` | [Command handler](research/re/call-8007075c.md) | [Implementation](../components/exe/call_8007075c.cpp) | [Test](../tests/test_soldier_prim.cpp) |
| `0x80070c3c` | `0x8006f19c` | [Command handler](research/re/call-8006f798.md) | [Implementation](../components/exe/call_80070c3c.cpp) | [Test](../tests/test_soldier_packet.cpp) |
| `0x80021874` | `0x800216e0` | [Mode-4 OFY](research/re/call-800216e0-split-ofy.md) | [Implementation](../components/exe/call_800216e0.cpp) | [Test](../tests/test_call_800216e0.cpp) |
| `0x8004264c` | `0x8004232c` | [Flag return](research/re/call-8004232c.md) | [Implementation](../components/exe/call_8004232c.cpp) | [Test](../tests/test_call_8004232c.cpp) |

## Functional chains

The ledger above tracks functions. This section tracks original behavior
in the native runtime. Stages are 0 unidentified, 1 path identified,
2 dependencies understood, 3 functions reconstructed, 4 functions
differentially verified, 5 integrated natively, 6 end-to-end retail
match, 7 exercised in native gameplay. A diagnostic stand-in does not
reach stages 5 through 7. Do not invent a percentage.

Chain: player input to movement.
Current stage: 5 for forward Up and for the 12-bit heading update.
`read_lca_clip` walks `RIFLE.LCA`. `step_alpine_forward` adds the
decoded clip through `RotMatrix_gte`. Left (pad bit `0x80`) and Right
(pad bit `0x20`) feed `call_80044220` with inputs `-128` and `127`.
Other buttons are still the diagnostic mover, so the chain is not at 6.
Native integration: when `DATA/ALP1.MDL` is loaded, every third host
frame. That step consumes three `FUN_8007cc18` addends through
`vsync_sample`. With the mode word not equal to `0x32`, those three
addends are `0x11`, `0x11`, and `0x10`, so the scale stays `0x32`.
A two-VSync gap is `vsync_sample` of 2 and is not yet the host gate.
Retail verification: durations 66, 66, 99 and samples
`(-43, 40, 0)`, `(-7, 164, 0)`, `(6, 195, 0)`, then `(0, 149, 0)`,
`(0, 170, 0)`, `(1, 206, 0)` come from the file. See
`tests/test_rifle_lca.cpp`. The first two Left stores are 9 then
`0x1c` at scale `0x32` with input `-128`. The same ramp reaches 221
then 266 when the scale word at `0x8009f874` becomes `0x22`, then
`0x21`, then `0x21`. See `tests/test_call_80044220.cpp` and
[research/re/heading-ramp.md](research/re/heading-ramp.md). The native
step still runs every third host frame. Each of those steps consumes
three addends, which stay `0x32` while the gap stays three VSyncs.
Observable behavior: Up moves the native actor by the rotated clip.
Left and Right change the 12-bit heading and do not add the diagnostic
5-degree step. The walk cursor `1, 7, 2` copies index 2 when the index
becomes 8. See [research/re/call-80011da0-anim4.md](research/re/call-80011da0-anim4.md).
Remaining dependencies: the counter delta written at `0x80023d54`.
Ground probe `0x80027010`.
Supported native paths: forward Up from `RIFLE.LCA` ordinal 1, including
the index copy to 2. Left and Right on the undivided heading path at
scale `0x32`, including a walk step at a nonzero 12-bit heading.
Unsupported original paths: reverse playback, idle, stopping, and Down.
The signed byte at pad record `+0xa` is passed as 0. The host step
still runs every third frame and consumes three addends.
Next implementation task: compare a no-input, held-direction, and
release tape on the host-paced translated session. `0x800e1974` stayed
0. See [research/re/sim-step-dispatch.md](research/re/sim-step-dispatch.md)
and [research/re/native-host-vsync.md](research/re/native-host-vsync.md).

Chain: original assets to player rendering.
Current stage: 2. The submitted stream is selected. The body is not drawn.
Native integration: `call_8002190c` selects slot 0, `0x8006946c`, and
`call_80021d48` selects the side record `0x8006d530`. No substitute mesh.
The window does not draw either stream.
Retail verification: a screenshot shows a green soldier from behind.
A 6-byte record is three signed halfwords. `TORSO.PAI` begins
35, 64, -56. `FUN_800587ac` copies that width from `0x8009f0b4`, not
from the payload. See [research/re/call-800587ac.md](research/re/call-800587ac.md).
Remaining dependencies: slot 0 at `0x8009f170` selects `0x8006946c`.
The side record selects `0x8006d530`. Actor `+0x74` is the name, not
the stream. See [research/re/alpine-model-slot.md](research/re/alpine-model-slot.md).
Next implementation task: compare the render culling inputs at
`0x80027a6c` and connect the accepted packet stream to the native
renderer. See [HANDOFF.md](HANDOFF.md#continuation).

Chain: player position to gameplay camera.
Current stage: 3 for the derived-pair step only. The picture is not
that step.
Native integration: `call_800197fc` is implemented and tested. The
Alpine window still uses the diagnostic camera.
Retail verification: none for the camera functions.
Remaining dependencies: the camera update and its player reference.
Next implementation task: the instruction that reads the derived
pair for the picture. `call_800197fc` adds one quarter of the
distance to the goal. See
[research/re/alpine-camera-caller.md](research/re/alpine-camera-caller.md).

Chain: movement to collision and ground contact.
Current stage: 1. `0x80027010` probes a candidate position during the
walk step. `0x800272a4` samples ground height and is not ledger-verified.
Native integration: none in the movement step.
Retail verification: none for a blocked step.
Remaining dependencies: the probe result that can zero velocity.
Next implementation task: capture one blocked step and name the flag.

Chain: weapon input to combat.
Current stage: 0. Square and R1, after the objective text, did not move
the actor and did not set pad word `0x800dd74c`. That does not identify
the fire button.
Native integration: none.
Retail verification: no firing fixture.
Remaining dependencies: the pad word the game reads for fire.
Next implementation task: map every face and shoulder button to the
game's pad word after free control.

Chain: enemy initialization to AI.
Current stage: 0.
Native integration: none.
Retail verification: none.
Remaining dependencies: enemy scenario records and their update.
Next implementation task: list type-5 neighbors of the player actor
after free control.

Chain: mission state to victory.
Current stage: 1. Cross dismisses the objective text and reaches free
control.
Native integration: none.
Retail verification: the text is visible, then gone, in local captures.
Remaining dependencies: objective state, items, failure, and victory.
Next implementation task: name the flag Cross changes.

Cross-platform: disc-free CI builds macOS, Linux, and Windows. No host
has a native gameplay verification of these chains.

## Alpine slice categories

These categories are not interchangeable. A portable decoder, a diagnostic
view, or a coordinate helper is not a reconstructed original function.
`python tools/progress.py` still reports the inventory ledger. It does not
count the rows below. As of the handoff at `bedd463e`:

| Category | State |
| --- | --- |
| Inventoried | 1,869 functions in the first export. |
| Identified | Cited in the handoff and the research notes. Not all are ledger rows. |
| Completely reconstructed | `0x80030dac` actor place. `0x800272a4` ground height, as a structured port of the listing. `0x80026d04` height-bit scale. The scale function is not called by the view. `0x80038b00` intern. `0x80018aec` clip-table copy. `0x80011da0` actor update. `0x80039c44` script parse. |
| Instruction fragments | Scenario coordinate shifts, the cell address at `0x80027060`, and the `greensarge1` model-name choice inside `0x80034210`. |
| Unit-tested | The functions and fragments above, on synthetic values and owner file fields. |
| Differentially verified | Leaf executions of `0x80030dac` and `0x80030ba4` match our functions. Tier 8 same-RAM: `0x80018aec`, `0x80038b00`, `0x80011da0`, `0x80039c44`, `0x80018c28` idle, `0x800216e0` scene skip. A leaf match is not gameplay and is not a live frame. |
| Integrated into native execution | Scenario position, model name, actor place, and ground height, inside `--mission ALP1`. The button step is diagnostic. |
| Exercised during gameplay | Cold-start translated Alpine follows a held Up tape with the original actor, camera and GPU submit. First 15 Up frames match retail X/Z and scale `0x32`. A long hold reaches the fence at `0x3b856, 0x1fdc0` vs retail `0x3b872, 0x1fdc7`. Original script intern count is 55. [Comparison](research/re/native-host-vsync.md). |
| Native subsystems | Disc, SDL2, resolver, TIM decode, MAP grid, scenario reader. |
| Guest dependencies | Phase 7 smoke tests: `mul1.vab`, 60-frame two-pad replay, 20-frame localhost lockstep with slot 0/1 crops, shared-overlay pair, `AM3D_MODS` intern 9. Dummy card NewCard. Event 0 play. Infantry mounted GreenTank2. Closest tank `(35, 126)`. Two-pad recorder round-trips press, hold, and release. Checkpoint TSV logs both pads. Flag return writes `0x8009f860` then `Player %d Wins!`. Translated MUL1 window is 1280x720 nearest 4:3 in 16:9. Pose-a2 identifies the tank. GTE SZ width fix removed the MUL1 zebra and missing terrain ([note](research/re/native-gte-registers.md)). Native human MUL1 win: 8,362-frame tape, flag return frame 8064, Player 1 screen frame 8068, two cold replays and a localhost lockstep pair match ([note](research/re/mul1-two-player-map.md#native-human-win)). Open: Linux and Windows replay of that tape, two-computer play, and the parked Alpine campaign checks. |
| Visual milestones | Original terrain, soldier and HUD render through the translated SDL2 session. |
| Playable milestones | None. |
| Cross-platform | Disc-free CI. After GPU drain, 209-frame and 706-frame owner-disc traces match on macOS ARM64 and Ubuntu x86-64. Translated gameplay on Windows x86-64 remains open. The Tiny11 ARM64 experiment is parked. |
Leave unused fields empty. Evidence must stay in public repository files.
The verification record states the check, result, scope, and remaining gaps.
It may link to a test. A test file alone does not record a passing result.

The tool checks the ledger's structure and evidence paths. People still check
the claims. File existence does not prove correct behavior. A partial block
note does not establish that a whole function is researched. Follow AGENTS.md
for note boundaries. Keep existing block notes.

Functions without a ledger row remain unknown and inventoried. SDK signature
hits do not advance status automatically. Preserve unresolved names as leads.
The existing gap tool still lists citation gaps. This report tracks a separate
question: how far each function has progressed toward checked code.

Keep the ledger outside `docs/research/`. Otherwise its address rows would
count as research citations in the gap tool. Do not add placeholder notes
just to raise a count. Keep raw code, assembly, and local traces under `build/`.

Update one function at a time with its code and evidence. Run:

```
python tools/progress.py
python -m unittest discover -s tests
python tools/pr_guard.py
```
