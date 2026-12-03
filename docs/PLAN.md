# Plan

Agents read this roadmap. Edit it when the user asks for a roadmap change.
A normal gap change leaves it alone. Live function status belongs in the
progress ledger. Boot handoffs belong in AGENTS.md and the research notes.

## Goal

A public decomp of Army Men 3D, PlayStation USA release, serial SLUS-00491,
on Linux, macOS, and Windows. The goal is a portable program that reads a
disc the user owns and reproduces the supported retail behavior.

The repo ships our code and research facts. The user supplies the disc.
Game files, extracted assets, the executable, the Ghidra project, generated
assembly, and raw decompiled C stay local. This project is not affiliated
with 3DO. Follow [LEGAL.md](../LEGAL.md) and [AGENTS.md](../AGENTS.md).

## Strategy

Adopted November 27, 2026. The original game is the authority. Original
behavior stays the default.

The runtime is recompilation-first, with continuous readable decompilation.
Static translation may execute an original function that does not yet have
readable C. A verified native function replaces that generated body when
it exists. Readable reconstruction keeps running beside that. Generated
code stays under `build/`. It is not a reconstructed function, and a
behavioral test is not a byte match.

There is one authoritative simulation. Do not keep a second gameplay
system. Static translation is temporary acceleration. The finished game
does not depend on a MIPS interpreter, a JIT, a PlayStation BIOS, or an
external emulator. An incompatible runtime is not adopted silently. A
BIOS or interpreter requirement goes through the existing decision
process.

The Stage A gate kept the native runtime. `tools/recomp_pilot.py`
compiled the 16-byte leaf at `0x80030dac` and matched `call_80030dac`,
then stopped the caller at `0x80018c28` on `rsin` (`0x8008acac`).
psxrecomp at `72b67fa9` needs a BIOS and a MIPS interpreter.
psx-recomp at `56ba6bf` still interprets unknown addresses. Neither is
adopted. The local translator executes unresolved original functions
under `build/` until readable C replaces them. It is not a second
simulation, and it is not limited to leaves. The evidence is
[static-recomp-pilot.md](research/re/static-recomp-pilot.md). Reference
projects are listed in [REUSE.md](REUSE.md). Do not repeat that
comparison.

The December 3, 2026 reassessment keeps this architecture. The pilot
already compiles a larger caller, exercises scalar overrides, and runs
GTE commands. A separate driver loads a captured retail entry image
and runs the original soldier submit. The pilot's runtime and the
playable target still need to meet at the native host boundary.
Promotion requires a repeatable retail comparison, an observed call
through a verified native override in the translated path, and an
explicit stop for unknown targets. Linux and Windows remain unrun for
this pilot. See [the pilot results](research/re/static-recomp-pilot.md).

Original multiplayer is recovered from this revision before any new
mode. The two-player keys are in
[multiplayer-entry.md](research/re/multiplayer-entry.md). Online
Capture the Flag and campaign co-op wait until a deterministic local
two-player fixture exists. Production networking is not Stage A.

Modding follows recovered formats. The first boundary is one resource
loader with optional loose-file overrides. A mod SDK, scripting, and
multiplayer mod negotiation are later. Do not build them during Stage A.

The greensarge command walk stays stopped at `0x8006d698`. Do not
resume it, and do not unblock it one register at a time. The next
rendering execution is the original function group that submits the
soldier, after initialization or a retail fixture supplies its state.
`H` `0x200` is the only distance this executable stores. A retail
capture still has to confirm it. That capture does not become the
permanent initialization.

Stages are priorities, not rigid barriers. Readable decompilation
continues through all of them. The immediate gameplay milestone is still
one playable native Alpine mission.

| Stage | Outcome |
| --- | --- |
| A | Build and exercise native dispatch and a headless input replay on macOS ARM64, Linux x86-64, and Windows x86-64. Verify a complete translated frame against retail locally. |
| B | Playable Alpine from owner files on all three hosts. Use one native session with original init, environment, soldier, camera, movement, collision, weapons, AI, objectives, failure, and victory. Replay the same route across hosts and compare gameplay checkpoints. |
| C | Recover one original two-player map and its rules. Run one complete local match and compare its state during two-player input replay. |
| D | Run one private online match with that map. Prove one loose-file gameplay data override via the shared resolver. Verify that peers resolve matching gameplay data before starting the match. |
| E | Expand the original campaign, menus, audiovisual systems, and save/load on all three hosts. Broaden multiplayer maps, campaign co-op, the deployment editor, and custom scenarios from the proven interfaces. |
| F | Extra modes, scripting, and optional presentation. Presentation changes do not alter the simulation. |

Move beyond Alpine by reusing mission loading and the verified frame
loop. Add a mission when it exercises a new shared dependency or game
rule. Use those failures to choose the next translated functions,
native services, and readable replacements.

Hosts remain macOS ARM64, Linux x86-64, and Windows x86-64. Guest
pointers stay 32-bit values. Do not cast them to host pointers.

## Functional chains

A functional chain is a connected sequence of original functions, assets,
state, and native services that produces one observable retail behavior.
Function counts stay in the ledger. They are not the measure of success.
A chain is complete only when it is integrated in the native runtime and
the observable behavior matches retail. A verified leaf, a diagnostic
mover, or a diagnostic camera does not complete a chain.

Stages, in order:

0. Unidentified.
1. Original execution path identified.
2. Dependencies and data structures understood.
3. Original functions reconstructed.
4. Individual functions differentially verified.
5. Complete chain integrated natively.
6. End-to-end behavior verified against retail.
7. Exercised successfully during native gameplay.

Do not promote a chain from one verified leaf. A verified subset may
be integrated before every branch of the chain is reconstructed.
The subset must still be original behavior from original assets.
A hardcoded captured delta, a constant speed, or a diagnostic mover
does not count as that subset. Unsupported paths stay named.
Diagnostic code stays in a separate development path.

Read a whole function before adding another arithmetic fragment.
`python tools/analyze_function.py ADDRESS` lists that function's
callers, callees, and SDK names from the executable. The Ghidra
project is `tools/ghidra/project`. `python tools/ghidra/import.py
--decompile ADDRESS` writes pseudocode under `build/ghidra/` when
`analyzeHeadless` is installed. Generated C stays out of git.
Pseudocode is not reconstructed code until a note and a check say so.

The live dashboard is in
[PROGRESS.md](PROGRESS.md). This file chooses the order. [HANDOFF.md](HANDOFF.md)
holds the current blocker and the next edit. The coordinator and the
specialist roles are in [AGENTS.md](../AGENTS.md) and, for Cursor, under
`.cursor/`. Those files do not replace this roadmap.

The seven chains, in priority order:

1. Player input to movement. Forward walking and heading already run
   from owner data in the native diagnostic session. Advance to the
   original frame update and use the existing subset as a check.
2. Original assets to the visible player. Parallel with chain 1. No
   substitute mesh.
3. Player position to the gameplay camera. A development camera may be
   used for tests and stays diagnostic.
4. Movement to collision and ground contact.
5. Weapon input to combat.
6. Enemy initialization to AI.
7. Mission state to victory.

Shared dependencies are reconstructed once and reused. Animation loading
serves movement, the player mesh, enemies, and combat. `RotMatrix_gte`,
`ApplyMatrixSV`, `ApplyMatrix`, and `TransMatrix` serve movement,
rendering, camera, collision, and projectiles. Do not reconstruct
`RotMatrixZYX` only because it sits next to those functions. Do not
reconstruct the whole SDK before gameplay.

When one chain is blocked, continue its shared dependency or another
independent chain. After each coherent change: verify, commit, update
the function ledger, update the chain dashboard, integrate what is
ready, and continue.

## Current position

Reviewed December 3, 2026, from `agent/decomp` at `664b55ba`. Use
[HANDOFF.md](HANDOFF.md) for current results. The older prototype rows,
boot notes, and parked branches retain their existing evidence.

| Area | Local evidence | Remaining gate |
| --- | --- | --- |
| Native host | Disc reader, SDL2 window and input, and direct `--mission ALP1` session | Run the same original frame update and presentation on all three hosts. |
| Alpine movement | Owner-data forward clip and 12-bit heading in the diagnostic session | Match the original update over several frames, including release and ground contact. |
| Soldier and camera | Original model slots identified. The translated image reaches the soldier submit. The native camera is still diagnostic. | Match packet submission and camera on a real frame. |
| Static translation | Larger caller, host overrides, GTE commands, and a full entry-state replay on macOS ARM64 | Finish the submit comparison, connect the native host, and prove portable builds. |
| Cross-platform checks | CI config covers disc-free C++ on three hosts and SDL2 on Linux. | Exercise the translator and SDL2 host on each target and run the owner-disc route. |

## Critical path

1. **Close the translated soldier submit.** Rerun the bounded retail
   boundary comparison after the GTE move-delay fix. Compare the first
   divergent call or branch from one entry image. Fix the shared
   instruction semantic, SDK mapping, or host service that explains it.
   Pass when the submit returns to its caller with matching ordering-table
   writes or packet output. Use retained retail observations first.
2. **Connect one frame to the native SDL2 session.** Move the generated
   entry and verified host overrides behind the existing native entry.
   Use one actor state and the same input, timing, disc, and presentation
   interfaces for original execution and readable replacements. Pass when
   a bounded run displays the original soldier in the mission and the
   same input sequence agrees with retail at named checkpoints.
3. **Start that frame from original initialization.** Add the original
   init and update functions from their observed dependencies. Supply the
   mission from the owner disc through the existing resolver. Entry-state
   captures remain differential fixtures. Pass when a fresh launch reaches
   free control without loading a capture, then completes the fixed
   Alpine route through collision, combat, objectives, failure, and victory.
4. **Carry the same build and run path across hosts.** Start this work
   during the frame comparison. Compile and run the disc-free translator
   fixture through the host build toolchain and exercise SDL2 on macOS,
   Linux, and Windows. Then run the same owner-disc acceptance route on
   each host. Record which builds, fixtures, and playthroughs actually ran.
5. **Recover one original local two-player match.** Verify two controller
   inputs, two actors, and the retail map rules. Replay the match from the
   same starting state and compare gameplay checkpoints across supported hosts.
6. **Prove private online play and one data override.** Use the existing
   simulation for both participants. Verify agreement under latency and
   packet loss. Load one loose file through the shared resource resolver,
   keep the owner disc as the default source, and check matching gameplay
   data when joining an online match.
7. **Widen coverage through the original campaign.** Reuse working
   services. Add original functions in batches chosen from the reachable
   path and unresolved-target reports. Replace generated bodies with
   readable code by comparing the same call boundaries and frame outcomes.
   Keep menus, audio, movies, and save/load tied to the campaign routes
   that need them. Broaden multiplayer and mod support as recovered
   scenarios exercise those interfaces.

Each implementation change addresses one gap. Select work by the
observed path it unblocks. At the next stop, prefer a shared runtime
fix or existing SDK body, then original initialization, then one
differential fixture and the next batch of discovered targets. Keep
the earlier manual greensarge walk parked. Reuse SDL2 and the local
translator through this milestone; the earlier backend trials are in
[REUSE.md](REUSE.md). Compiler calibration and the parked boot lane
retain their separate evidence and stop rules.

## Milestones

| Milestone | Status | Completion criteria |
| --- | --- | --- |
| Scaffold and local checks | Complete locally | Disc checks, Python tests, guard, CMake build, and host behavior tests pass. CI covers the three host systems. |
| First inventory and progress tracking | Complete as a baseline | Address/size/name export exists. A separate evidence ledger distinguishes research, implementation, and verification. Missing evidence does not advance status. |
| Local comparison loop | Complete for a synthetic case | Explicit local tools compile our fixture. Its expected bytes match. Commands, flags, and hashes are recorded locally. |
| Retail compiler calibration | Deferred from prototype critical path | Reviewed functions provide reproducible evidence for a useful compiler configuration. Mismatches and limits are documented. |
| PS1 platform layer | Partial foundation | The SDL2 host supplies display and input. Connect the graphics, disc, and timing services needed by the first original frame. |
| First running scene | In progress, acceptance open | A clean build reads the owner's disc, reaches the main loop, and displays one identified scene with documented retail comparisons. |
| First playable slice | Diagnostic scaffolding only | One defined play sequence supports movement and its required game behavior, with reproducible checks. |

A configured CI matrix is not evidence of a successful remote run. Record
results when they are available. The optional research toolchain currently
has a tested macOS ARM64 setup. Other host toolchains need their own checks.

## Prototype priorities

The Alpine mission above is the critical path. The rows below are retained
diagnostic fixtures. Do not start the next row while the startup play loop
or the mission path is the blocker. Compiler identification is
useful research, but it is not a prerequisite for a portable prototype.
Use [PROTOTYPE.md](PROTOTYPE.md) for the source review, ordered work, and
acceptance checks behind this priority change.

The persistent native session and diagnostic terrain already exist.
Keep these rows as regression fixtures while the original frame and
playable sequence advance through the critical path.

| Order | Runnable outcome | Acceptance check |
| --- | --- | --- |
| 1 | Separate controller status from button data at the host boundary. | Poll the existing SDL digital button mask; keep connection/status values separate. Press, hold and release produce the expected current and edge masks. Synthetic PadGetState values such as 2, 3 and 6 do not represent gameplay buttons. Preserve the existing fixtures as diagnostics. |
| 2 | Run one persistent native update and presentation loop. | The window stays open until quit, polls input each frame and renders changed state. A held button has a visible effect, release stops it, and a new press is distinguishable from holding. Input drives state instead of preassigned selection results. A bounded automated run uses the same per-frame step. Any interim menu or movement behavior remains an explicit stand-in. |
| 3 | Add a direct ALP1 development entry using the existing spawn loader. | Enter the mission state in the running process without replaying the intro or completing retail menu reconstruction. Load owner ALP1 data from the existing extract, with a synthetic fallback and clear missing-file errors. This is an explicit development entry, not a claim that retail NEW GAME loads ALP1. |
| 4 | Replace one world-display stand-in with a small cited ALP1 geometry subset. | Parse only the records needed to draw a bounded patch of the owner's terrain. A synthetic fixture checks bounds and coordinates. The native window shows that patch with a stable camera and the spawn marker in the same coordinate space. File existence alone does not pass. Choose a rendering component only for interfaces this step actually needs. |
| 5 | Make the declared movement sequence visible in that world. | Live input moves a placeholder player, release stops movement, and the camera keeps the player visible. Replace movement and ground/collision stand-ins one at a time using cited game logic. A fixed input sequence reproduces positions and contact outcomes at named checkpoints. Host-designed movement alone does not establish retail agreement. |
| 6 | Complete one playable mission slice, then connect normal entry. | From a fresh native start, enter the chosen mission, traverse the declared route and perform one defined mission interaction with repeatable results. Compare the required behavior against retail. Then connect the menu's actual mission selection and load path. Keep art, enemy, sound and movie work limited to what this slice needs. |

The next implementation change follows the Alpine critical path above.
Each row may need several changes; keep each implementation change to one
gap or stand-in. The development loop and diagnostic stand-ins are interim
engineering milestones. They do not lower the first running scene or
playable slice criteria below.

### When to record retail again

Before opening PCSX, state the unknown, the next implementation it blocks,
and how each possible result changes that implementation. First use the
existing code, notes, owner files and retained captures. Prefer a cited
static slice or a synthetic test when it answers the question.

Batch the necessary measurements into one bounded session when practical.
Skip the cinematic through the observed controller path. Reuse the running
session only while its state is known; an attract demo is not menu evidence.
Stop once the question is answered. No routine full boots, per-branch capture
ladder, expanded inventory or new recording infrastructure without a direct
need from the selected native outcome. Research note limits still apply.

The next retail session should validate a concrete native behavior or
resolve a blocking data-layout or gameplay question. It should not be a
prerequisite for wiring already available host input and presentation.

The first screen is selected by observation. FRONT.TIM is a decoded asset,
not proof of a complete front end. MEMCARD.TIM is a useful observed loading
lead. Neither file name establishes the first screen's required behavior.

The static lane at 0x80061fe4 stays parked under AGENTS.md. The recorded
retail MEMCARD path is a separate lane with a nonzero backup count. Use
that evidence to choose runtime work. Do not manufacture state to make
the parked lane continue.

Stage A uses `tools/recomp_pilot.py` and the existing native host. All
generated game source stays in `build/`.

Keep each implementation change to one gap or one stand-in. Favor gaps
that connect an observed dependency of the selected screen. Keep the
existing note limits and named-call rules. Count working interfaces and
retail checks alongside function status, rather than treating citations
or source-file counts as runtime completion.

## Compiler calibration

Keep the current synthetic test as a basic toolchain check. It does not
identify the retail toolchain. Continue with our own C for researched game
functions, following the boot path and note limits in AGENTS.md.

For each experiment:

1. Confirm the function's boundaries and contiguous comparison range.
2. Check types, structure offsets, and named SDK calls before changing flags.
3. Record compiler and adapter versions, assembler, flags, symbol placement,
   input hashes, and results.
4. Compare full intended ranges. Do not trim bytes, mask differences, or
   copy the reference into a candidate to produce a match.
5. Test cases with branches, memory access, and calls before making a claim
   about the original toolchain. One small match is insufficient.

The existing tools are described in [TOOLCHAIN.md](TOOLCHAIN.md) and
[COMPARE.md](COMPARE.md). The current compiler settings are experimental.
Stop after three failed attempts at the same problem. Report what changed,
what was learned, and what remains uncertain.

Matching is a research check. Portable code can differ in machine code.
A behavior verification record must state its method, scope, and limits.
A host unit test alone does not establish agreement with the retail game.

## Shared PS1 infrastructure

The default build has no third-party runtime libraries. The optional
platform test uses SDL2. Our Python tools use the standard library.
Optional local research tools are separate: Ghidra,
old GCC, maspsx, and an assembler are not shipped as runtime dependencies.
They are not required by the disc-free CI tests. Keep local downloads,
compiler output, and comparison reports under ignored build directories.

Evaluate shared tools and platform code before writing replacements:

| Reference | Work to evaluate |
| --- | --- |
| [SOTN decomp](https://github.com/Xeeynamo/sotn-decomp) | Function selection, shared type context, duplicate detection, and comparison workflow. |
| [Spyro 1 decomp](https://github.com/TheMobyCollective/spyro-1) | PS1 build layout and overlay organization where our disc evidence supports it. |
| [splat](https://github.com/ethteck/splat) | Local code/data splitting and symbol maps. |
| [PsyCross](https://github.com/OpenDriver2/PsyCross) | A possible PS1 platform backend. Test the required interfaces and its dependencies first. |
| [PsyZ](https://github.com/Xeeynamo/psyz) | Locally tried graphics candidate. Preserve recorded host packet, SDL3, raw-command and mixed-license limits before any adoption. |
| [psxrecomp](https://github.com/RetroPortingToolKit/psxrecomp) | Primary static-recompilation candidate for Stage A. Pin a revision. Do not adopt an interpreter or BIOS requirement. |
| [ghidra_psx_ldr](https://github.com/lab313ru/ghidra_psx_ldr) | PS1 and GTE analysis support. |
| [PCSX-Redux](https://github.com/pcsx-redux/pcsx-redux) | Local retail debugging and behavior observations. |

These are evaluation leads, not adopted dependencies. Select only what
removes demonstrated work. Record the selected revision, files, license,
attribution, dependencies, and supported interfaces before importing code.
Keep our GPL-3.0-or-later terms and upstream notices explicit. Do not import
another game's reconstructed logic as Army Men behavior. Keep SDK signature
leads separate from confirmed names and implementations.

Choose the platform backend in a separate focused change. Document any
runtime dependencies and update the build instructions with that choice.
First prove a small display and input example on the supported host systems.
Check sound and movie needs against the actual disc before expanding scope.

## First running scene

Start from the direct Alpine entry and recover the original initialization
it requires. Reuse the named-call rule for SDK bodies. Grow shared types and prototypes from cited evidence.
Look for duplicates before implementing another function. Consider a local
one-command task preparation tool only when it removes repeated setup.

Use the direct mission development entry to integrate incrementally.
Connect the required startup state, display packet submission, disc reads,
timing, and controller interfaces. Choose one identified scene as the
milestone. Its assets must come from the owner's disc. Do not assume its
file formats or overlay layout from another game.

The milestone is complete when a fresh local build can load that scene,
reach the main loop, and produce a documented display result. Include a
repeatable input sequence and comparisons with the retail game. Keep local
captures and traces out of the public tree when they contain game data.

## First playable slice

After the first scene works, choose one bounded play sequence. Implement
its required movement, camera, collision, and game rules one gap at a time.
Define the sequence before broadening it. Record retail comparisons for
observable behavior and tests for the reconstructed calculations.

Stage C proves a local two-player match. Stage D uses that match for
private online play and an initial data override. Campaign co-op and
broader mod support follow in Stage E. See
[deviations.md](research/re/deviations.md) and
[multiplayer-entry.md](research/re/multiplayer-entry.md).

## How a gap is closed

1. Run `python tools/gaps.py` and `python tools/progress.py`.
2. Pick one code gap or an uncited function from the exported inventory.
   Follow AGENTS.md for the current boot path and note boundaries.
3. Read the local executable. Generated C stays under `build/ghidra/`.
4. Write our code and a research note that cites the address.
5. Add suitable checks. Update the ledger with the evidence for its actual
   status. A citation is not an implementation. A partial block note does
   not establish a whole function.
6. Run the relevant checks and `python tools/pr_guard.py`.

Preserve existing block notes. For a named SDK or BIOS call, record the
name, arguments, and return address without entering its body. For an
unnamed call, the next note follows the callee. The exact rules stay in
AGENTS.md. Ask before any GitHub issue, pull request, or push.

## Checks

The public checks need no disc, Ghidra, or original-era compiler:

```
python -m unittest discover -s tests
python tools/progress.py
python tools/pr_guard.py
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Use synthetic inputs in public tests. Do not weaken the guard. Local disc,
Ghidra, compiler, and retail behavior checks supplement these checks.
They do not run against uploaded game files or game data in CI.
