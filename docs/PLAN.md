# Plan

Agents read this roadmap. Edit it when the user asks for a roadmap change.
A normal gap change leaves it alone. Live function status belongs in the
progress ledger. Boot handoffs belong in AGENTS.md and the research notes.

## Goal

A public decomp of Army Men 3D, PlayStation USA release, serial SLUS-00491,
on Linux, macOS, and Windows. The goal is a portable program that reads a
disc the user owns and reproduces the supported retail behavior. The same
build must later support mods and online multiplayer without a second
simulation.

The repo ships our code and research facts. The user supplies the disc.
Game files, extracted assets, the executable, the Ghidra project, generated
assembly, and raw decompiled C stay local. This project is not affiliated
with 3DO. Follow [LEGAL.md](../LEGAL.md) and [AGENTS.md](../AGENTS.md).

## Strategy

Adopted December 3, 2026. It replaces the November 27, 2026 Stage A
pilot as the execution plan. The original game is still the authority.
Original behavior stays the default.

Translate the whole executable to host C. Run that generated code in one
native runtime. Use a bounded run from the executable entry to find
which PsyQ or kernel service startup reaches next. Add the native
service, rerun from fresh state, and verify its effect. Use the captured
Alpine replay to check for regressions on that same runtime. Write our
GPU rasterizer from public hardware docs. Replace generated bodies with
readable C over time. Generated code stays under `build/`. A behavioral
test measures agreement on the tested path. The ledger separately
records readable reconstruction.

There is one authoritative simulation: guest RAM, guest registers, and
the native services that the game already called. Do not keep a second
gameplay system. Do not keep the diagnostic Alpine mover once original
initialization reaches free control. Static translation is acceleration
until readable C replaces it.

The gameplay target does not use a MIPS interpreter, a JIT, a PlayStation
BIOS image, BIOS ROM, or an external emulator. Native C for the BIOS
kernel calls the game actually makes is allowed. That is host code. It
is not a BIOS file and it is not ROM from `0xbfc00000`. An incompatible
runtime is not adopted silently.

psxrecomp at `72b67fa9` needs a BIOS and a MIPS interpreter.
psx-recomp at `56ba6bf` still interprets unknown addresses. Neither is
adopted. The local translator in `tools/recomp_translate.py` stays.
Reference projects are listed in [REUSE.md](REUSE.md). Do not repeat
that comparison.

The greensarge command walk stays stopped at `0x8006d698`. Do not
resume it, and do not unblock hardware one register at a time. When
translated execution stops, replace the library or kernel service that
owns that register. Do not add another one-word I/O stand-in.

Original multiplayer is recovered from this revision before any new
mode. The two-player keys are in
[multiplayer-entry.md](research/re/multiplayer-entry.md). Online
Capture the Flag and campaign co-op wait until a deterministic local
two-player fixture exists.

Modding follows recovered formats. The first boundary is the existing
resource resolver with optional loose-file overrides. The override table
in the translator is the later function-level mod API. A scripting SDK
and multiplayer mod negotiation wait until that resolver and a local
two-player match exist.

Hosts remain macOS ARM64, Linux x86-64, and Windows x86-64. Guest
pointers stay 32-bit values. Do not cast them to host pointers.

## Implementation phases

These phases are the work order. Phases 3 and 4 share a feedback loop.
Build the Phase 4 entry probe now so its first confirmed stop selects
the next Phase 3 service or Phase 4 kernel call. Rerun that same probe
before widening scope. Product stages A through F below are the
user-visible gates. Readable decompilation runs beside this work when
it has a retail fixture or removes a dependency from the active route.

| Phase | Outcome | Done when |
| --- | --- | --- |
| 1 | Runtime as a library | CPU state, guest memory, GTE, dispatch, and the override table live in CMake-built C++. The translator emits only game function bodies. The synthetic and retail pilot runs use that library. CI compiles it on all three hosts. |
| 2 | Whole-program translation | All tagged functions in `config/function_tags.csv` compile into one dispatch. Jump tables and indirect calls go through that switch. An unknown target is a hard error that names its address. |
| 3 | Native PsyQ layer | The route to direct Alpine uses native host services for the device operations it reaches. Replace a coherent library subset at a time. libgte may stay translated. Add audio services when the route needs them to advance. |
| 4 | Boot from the entry | A fresh launch starts at `0x8007f9f8` and reaches original initialization for `--mission ALP1` without a RAM capture. Native kernel calls cover the BIOS functions the route reaches. The host frame loop drives VSync and timer callbacks. |
| 5 | First retail frame | Our software rasterizer presents the GPU commands needed for a retail Alpine frame through SDL2. Compare it through `compare_vram.py`. Broaden sound, movies and presentation after the first-frame gate. |
| 6 | Playable Alpine, then the campaign | Original init, environment, soldier, camera, movement, collision, weapons, AI, objectives, failure, and victory run from owner files. Replay the same route on all three hosts and compare gameplay checkpoints. Then add missions that exercise a new shared service. |
| 7 | Mods and online play | Recover one original two-player map and run a complete local match. Verify one loose-file gameplay data override and hash the resolved gameplay data. Use that same simulation for one private online match with lockstep input. Peers compare the gameplay-data hash before starting. |
| 8 | Readable decompilation | Replace generated bodies with readable C. Check a replacement by running the old and new body from the same RAM in the same runtime. Start with actor update, camera, split screen, and mission scripts. Byte matching stays optional research. |

## Product stages

Stages are priorities, not rigid barriers.

| Stage | Outcome | Reached by |
| --- | --- | --- |
| A | Build and exercise native dispatch and a headless input replay on macOS ARM64, Linux x86-64, and Windows x86-64. Verify a complete translated frame against retail locally. | Phases 1 through 5 |
| B | Playable Alpine from owner files on all three hosts. | Phase 6 |
| C | Recover one original two-player map and its rules. Run one complete local match and compare its state during two-player input replay. | First half of phase 7 |
| D | Prove one loose-file gameplay data override via the shared resolver. Run one private online match with that map. Verify that peers resolve matching gameplay data before starting the match. | Second half of phase 7 |
| E | Expand the original campaign, menus, audiovisual systems, and save/load on all three hosts. Broaden multiplayer maps, campaign co-op, the deployment editor, and custom scenarios from the proven interfaces. | Phase 6 leftovers, then phase 7 widening |
| F | Extra modes, scripting, and optional presentation. Presentation changes do not alter the simulation. | After stage E |

## Current position

Reassessed December 5, 2026, from `agent/decomp`. Phase 7 Stages C and
D are reached. Phase 8 starters are complete: actor `0x80011da0`,
camera `0x80018c28`, submit `0x800216e0`, intern `0x80038b00`, clip
copy `0x80018aec`, and script parse `0x80039c44` have readable bodies
and same-RAM checks. Packet builder `FUN_8006f19c` and the camera look
callees stay generated. Phase 6 is not complete. Use
[HANDOFF.md](HANDOFF.md) for the next edit.

| Area | Local evidence | Remaining gate |
| --- | --- | --- |
| Native host | Cold entry formats `alp1.pad`. `--translated` applies host pad snapshots per VBlank and produces repeatable checkpoint logs during original play. | Stage E leftover: full Alpine on all three hosts. |
| Alpine movement | Original actor and camera respond to held Up and settle on release from a cold boot. First 15 Up frames match retail X/Z and scale `0x32`. | Stage E leftover: later hold cadence, fence contact, overlay-20. |
| Soldier and camera | Original model slots identified. A captured-image run reaches soldier submit. The native camera is still diagnostic. | Match packet submission and camera on a real frame started from original init. |
| Static translation | The local build links all 2,117 catalog entries and 126 other entries. The Alpine capture matches all 249 watched entries and the first three retail DMA payloads. The fourth list diverges at word 378. | Use the replay to check runtime changes. |
| Native services | Cold entry enters `0x8004c124` and `0x80023c18`. `DrawSync` returns. Original GP0 paints Alpine through SDL2. Phase 5 passes on macOS. DMA2 still copies in one store. GPUSTAT bit 26 stays clear for 96 cycles per submitted word so `DrawSync` can wait at `0x80088b30`. The first 15 Up frames match retail X/Z and scale `0x32`. | Stage E leftover: fence contact and the later 2-vs-3 VBlank drop. |
| Two-player map | Owner `MISSION.INI` `2Player_ID=mul` map 1 Tanks a lot!. `AM3D_TWO_PLAYER=1` formats `mul1.vab`. 60-frame two-pad idle tape repeats. Pad 1 Up and pad 2 Up diverge. 20-frame lockstep pair matches. `AM3D_MODS` overlay of `MUL1.TXT` raised intern count 8 to 9. See [mul1-two-player-map.md](research/re/mul1-two-player-map.md). | Stage E leftover: MUL1 scoring. The script has no `greenwins`. |
| Readable replacements | Actor `0x80011da0` includes reverse and clip end. Camera idle, mode-4 heading, and pad look via `rsin`/`rcos`. Submit scene skip and OFY. Intern, clip copy, and script parse `0x80039c44`. Same-RAM: `batch_diff.py --tier 8` (6 pass). | Packet builder `FUN_8006f19c`. Camera matrix `ApplyMatrixLV`. |
| Cross-platform checks | Phase 1 passed on macOS ARM64, Linux x86-64 and Windows x86-64 at `a3c26beb`. The Phase 6 209-frame and 706-frame owner-disc tapes after GPU drain match on macOS ARM64 and Linux x86-64. | Stage E leftover: Windows native session. |

The diagnostic Alpine session is a retained fixture. It is not the
gameplay target. Do not extend its hand-written mover.

## Critical path

1. **Phase 1.** Extract the runtime from the Python string in
   `tools/recomp_pilot.py` into a CMake library. Keep the existing
   synthetic and retail drivers working. Pass when CI builds that
   library on all three hosts and `python3 tools/recomp_pilot.py
   --synthetic` uses it.
2. **Phase 2.** Translate every tagged function in one build step.
   Detect jump tables. Unknown targets fail with an address. Pass when
   the dispatch compiles and no static call target is left untranslated.
3. **Phases 3 and 4.** Build a disc-free entry test and a local cold
   boot probe. Start at `0x8007f9f8` with the owner EXE. Use the first
   confirmed stop to choose each native PsyQ or kernel change. Drive
   callbacks through the host frame loop when startup reaches them.
   Pass when the fresh launch reaches original initialization for
   `--mission ALP1` without a RAM capture.
4. **Phase 5.** Rasterize the lists needed for the first Alpine frame.
   Present through SDL2 and compare against retail. Broaden audio,
   movies and menus as their paths become relevant.
5. **Phase 6.** Play Alpine from original init through victory on all
   three hosts. Then widen the campaign.
6. **Phase 7.** Compare a fixed input tape and gameplay checkpoints in
   a complete local two-player match. Verify one loose-file override
   on that fixture. Use the same simulation for one private online
   match with matching hashes of the resolved gameplay data.
7. **Phase 8.** Readable replacements, checked against the generated
   body they replace.

Retail captures remain differential fixtures. They do not replace
original initialization after phase 4.

## Progress measures

Report these instead of a function-count percentage:

- Tagged functions that compile in the dispatch.
- Library functions replaced by native bodies.
- Furthest boot point from `0x8007f9f8`.
- Frames presented.
- Retail frame comparisons that passed.

The ledger in [PROGRESS.md](PROGRESS.md) still tracks readable
reconstruction. Functional chains still track observable behavior in
the native session.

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
   from owner data in the native diagnostic session. After phase 4 they
   come from translated original update. Keep the diagnostic subset as
   a check until then.
2. Original assets to the visible player. Parallel with chain 1. No
   substitute mesh. Phase 5 presents the original submit.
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
reconstruct the whole SDK as readable C before gameplay. Native PsyQ
bodies in phase 3 are runtime services, not that reconstruction.

When one chain is blocked, continue the current implementation phase or
another independent chain. After each coherent change: verify, commit,
update the function ledger when a readable body landed, update the
chain dashboard, integrate what is ready, and continue.

## Milestones

| Milestone | Status | Completion criteria |
| --- | --- | --- |
| Scaffold and local checks | Complete locally | Disc checks, Python tests, guard, CMake build, and host behavior tests pass. CI covers the three host systems. |
| First inventory and progress tracking | Complete as a baseline | Address/size/name export exists. A separate evidence ledger distinguishes research, implementation, and verification. Missing evidence does not advance status. |
| Local comparison loop | Complete for a synthetic case | Explicit local tools compile our fixture. Its expected bytes match. Commands, flags, and hashes are recorded locally. |
| Retail compiler calibration | Deferred from the critical path | Reviewed functions provide reproducible evidence for a useful compiler configuration. Mismatches and limits are documented. |
| Static translation pilot | Complete as a research runtime | The CMake library hosts the synthetic checks and the captured-image replay. The whole-program build links to the same library. |
| PS1 platform layer | Partial foundation | The SDL2 host supplies display and input. Phase 1 through 5 connect graphics, disc, timing, and kernel services. |
| First running scene | In progress, acceptance open | A clean build reads the owner's disc, reaches the main loop, and displays one identified scene with documented retail comparisons. |
| First playable slice | Diagnostic scaffolding only | One defined play sequence supports movement and its required game behavior, with reproducible checks. |

A configured CI matrix is not evidence of a successful remote run. Record
results when they are available. The optional research toolchain currently
has a tested macOS ARM64 setup. Other host toolchains need their own checks.

## Prototype priorities

The Alpine mission above is the critical path. The rows below are retained
diagnostic fixtures. Do not start the next row while the current
implementation phase is the blocker. Compiler identification is
useful research, but it is not a prerequisite for a portable prototype.
Use [PROTOTYPE.md](PROTOTYPE.md) for the source review, ordered work, and
acceptance checks behind those rows.

The persistent native session and diagnostic terrain already exist.
Keep these rows as regression fixtures while original init and the
translated frame advance.

| Order | Runnable outcome | Acceptance check |
| --- | --- | --- |
| 1 | Separate controller status from button data at the host boundary. | Poll the existing SDL digital button mask; keep connection/status values separate. Press, hold and release produce the expected current and edge masks. Synthetic PadGetState values such as 2, 3 and 6 do not represent gameplay buttons. Preserve the existing fixtures as diagnostics. |
| 2 | Run one persistent native update and presentation loop. | The window stays open until quit, polls input each frame and renders changed state. A held button has a visible effect, release stops it, and a new press is distinguishable from holding. Input drives state instead of preassigned selection results. A bounded automated run uses the same per-frame step. Any interim menu or movement behavior remains an explicit stand-in. |
| 3 | Add a direct ALP1 development entry using the existing spawn loader. | Enter the mission state in the running process without replaying the intro or completing retail menu reconstruction. Load owner ALP1 data from the existing extract, with a synthetic fallback and clear missing-file errors. This is an explicit development entry, not a claim that retail NEW GAME loads ALP1. |
| 4 | Replace one world-display stand-in with a small cited ALP1 geometry subset. | Parse only the records needed to draw a bounded patch of the owner's terrain. A synthetic fixture checks bounds and coordinates. The native window shows that patch with a stable camera and the spawn marker in the same coordinate space. File existence alone does not pass. Choose a rendering component only for interfaces this step actually needs. |
| 5 | Make the declared movement sequence visible in that world. | Live input moves a placeholder player, release stops movement, and the camera keeps the player visible. Replace movement and ground/collision stand-ins one at a time using cited game logic. A fixed input sequence reproduces positions and contact outcomes at named checkpoints. Host-designed movement alone does not establish retail agreement. |
| 6 | Complete one playable mission slice, then connect normal entry. | From a fresh native start, enter the chosen mission, traverse the declared route and perform one defined mission interaction with repeatable results. Compare the required behavior against retail. Then connect the menu's actual mission selection and load path. Keep art, enemy, sound and movie work limited to what this slice needs. |

The next implementation change follows the phase table above.
Each phase may need several changes. One runtime subsystem, with its
tests, is one change. One reconstructed function is still one change.
The development loop and diagnostic stand-ins are interim engineering
milestones. They do not lower the first running scene or playable
slice criteria.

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

Keep generated game source in `build/`.

## Compiler calibration

Keep the current synthetic test as a basic toolchain check. It does not
identify the retail toolchain. Continue with our own C for researched game
functions. Byte matching is optional research. It does not block portable
host code.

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
| [psxrecomp](https://github.com/RetroPortingToolKit/psxrecomp) | Inspected and not adopted. Interpreter and BIOS requirements remain. |
| [ghidra_psx_ldr](https://github.com/lab313ru/ghidra_psx_ldr) | PS1 and GTE analysis support. |
| [PCSX-Redux](https://github.com/pcsx-redux/pcsx-redux) | Local retail debugging and behavior observations. |

These are evaluation leads, not adopted dependencies. Select only what
removes demonstrated work. Record the selected revision, files, license,
attribution, dependencies, and supported interfaces before importing code.
Keep our GPL-3.0-or-later terms and upstream notices explicit. Do not import
another game's reconstructed logic as Army Men behavior. Keep SDK signature
leads separate from confirmed names and implementations.

The GPU rasterizer is our code, written from public hardware docs. Do not
import another project's renderer for that job.

Do not fetch a proprietary SDK. Marshal fixed 32-bit retail words into
host types. Keep host pointers separate from retail packet links. Preserve
the default disc-free build and the existing SDL2 test.

## First running scene

Start from the executable entry, or from `--mission ALP1` once original
init supplies that state. Reuse the named-call rule for SDK bodies. Grow
shared types and prototypes from cited evidence. Look for duplicates
before implementing another function.

Connect the required startup state, display packet submission, disc reads,
timing, and controller interfaces. Choose one identified scene as the
milestone. Its assets must come from the owner's disc. Do not assume its
file formats or overlay layout from another game.

The milestone is complete when a fresh local build can load that scene,
reach the main loop, and produce a documented display result. Include a
repeatable input sequence and comparisons with the retail game. Keep local
captures and traces out of the public tree when they contain game data.

## First playable slice

After the first scene works, choose one bounded play sequence. The
translated game already contains the movement, camera, collision, and
rules. Native services and readable replacements fill the gaps that
sequence hits. Define the sequence before broadening it. Record retail
comparisons for observable behavior and tests for reconstructed
calculations.

Stage C proves a local two-player match. Stage D uses that match for
private online play and an initial data override. Campaign co-op and
broader mod support follow in Stage E. See
[deviations.md](research/re/deviations.md) and
[multiplayer-entry.md](research/re/multiplayer-entry.md).

## How a change is closed

1. Run `python tools/gaps.py` and `python tools/progress.py`.
2. Pick the next unblocked piece of the current implementation phase.
   A runtime subsystem (one library, one kernel group, the rasterizer
   core, the CMake runtime split) is one change. A reconstructed game
   function is one change. A `// gap:` in our code is one change.
3. Read the local executable. Generated C stays under `build/ghidra/`
   or `build/recomp/`.
4. Write our code. A runtime subsystem needs tests and a short note
   that names the library or kernel calls and the hardware it removes.
   A reconstructed function still needs a research note that cites the
   address. Leave the raw Ghidra C under `build/ghidra/`.
5. Add suitable checks. Update the ledger with the evidence for its
   actual status. A citation is not an implementation. A partial block
   note does not establish a whole function.
6. Run the relevant checks and `python tools/pr_guard.py`.

Preserve existing block notes. For a named SDK or BIOS call, record the
name, arguments, and return address without entering that body. For an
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
