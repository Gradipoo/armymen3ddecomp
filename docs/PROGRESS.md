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

## Functional chains

The ledger above tracks functions. This section tracks original behavior
in the native runtime. Stages are 0 unidentified, 1 path identified,
2 dependencies understood, 3 functions reconstructed, 4 functions
differentially verified, 5 integrated natively, 6 end-to-end retail
match, 7 exercised in native gameplay. A diagnostic stand-in does not
reach stages 5 through 7. Do not invent a percentage.

Chain: player input to movement.
Current stage: 2. The forward frame loop inside `FUN_80011da0` matches
three Up calls. The whole function and the native step do not.
Native integration: diagnostic mover only.
Retail verification: Up, neutral, and release move actor `0x80139f54`.
The forward loop, `RotMatrix_gte`, `ApplyMatrixSV`, the quotient, the
half multiply, and the position add match captured values. Reverse
playback and the end-of-clip calls do not.
Observable behavior: not in the native window.
Remaining dependencies: the cursor walk inside `FUN_80048398` that
finds the `RIFLE.LCA` clip. The two rewrites of that clip match the
sampled walk frames. Heading update at `0x80044418`. Ground probe
`0x80027010`.
Supported native paths: none. Forward walking is reconstructed in
pieces and is not integrated.
Unsupported original paths: reverse playback, clip-end callbacks,
idle, stopping, and turning.
Next implementation task: decode one `3MDL` chunk until its expanded
bytes contain the duration halves 66, 66, 99. Then connect the forward
loop to the verified rotate and position add.

Chain: original assets to player rendering.
Current stage: 1. The type-5 name is `greensarge`. The model pointer is
actor `+0x74`.
Native integration: none. No substitute mesh.
Retail verification: a screenshot shows a green soldier from behind.
Remaining dependencies: the same `3MDL` body parts in `DATA/ALP1.MDL`
(`HEAD.PAI`, `TORSO.PAI`, `LLEG.PAI`, `RLEG.PAI`). Their header is
read. The geometry after the header is not.
Next implementation task: expand one body-part section and compare it
with the retail mesh.

Chain: player position to gameplay camera.
Current stage: 1. A rotated offset was observed and is not player
translation.
Native integration: diagnostic camera only.
Retail verification: none for the camera functions.
Remaining dependencies: the camera update and its player reference.
Next implementation task: watch the camera target while Up translates
the actor.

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
| Completely reconstructed | `0x80030dac` actor place. `0x800272a4` ground height, as a structured port of the listing. `0x80026d04` height-bit scale. The scale function is not called by the view. |
| Instruction fragments | Scenario coordinate shifts, the cell address at `0x80027060`, and the `greensarge1` model-name choice inside `0x80034210`. |
| Unit-tested | The functions and fragments above, on synthetic values and owner file fields. |
| Differentially verified | Leaf executions of `0x80030dac` and `0x80030ba4` match our functions. A leaf match is not gameplay and is not a live frame. |
| Integrated into native execution | Scenario position, model name, actor place, and ground height, inside `--mission ALP1`. The button step is diagnostic. |
| Exercised during gameplay | None. The button step is diagnostic. |
| Native subsystems | Disc, SDL2, resolver, TIM decode, MAP grid, scenario reader. |
| Guest dependencies | PAI reader, simulation loop, camera, collision, combat. |
| Visual milestones | Diagnostic terrain at the scenario cell. Not a retail view. |
| Playable milestones | None. |
| Cross-platform | Disc-free CI. No Linux or Windows runtime of the mission. |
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
