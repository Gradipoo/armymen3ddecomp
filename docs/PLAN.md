# Plan

Agents read this roadmap. Edit it when the user asks for a roadmap change.
A normal gap change leaves it alone. Live function status belongs in the
progress ledger. Boot handoffs belong in AGENTS.md and the research notes.

## Goal

A public decomp of Army Men 3D, PlayStation USA release, serial SLUS-00491,
on Linux, macOS, and Windows. The goal is a portable program that reads a
disc the user owns and reproduces the supported retail behavior. The
same native runtime supports mods and online multiplayer. Each online
player has their own full-screen camera and HUD on their own computer.
All peers agree on one match state.

The repo ships our code and research facts. The user supplies the disc.
Game files, extracted assets, the executable, the Ghidra project, generated
assembly, and raw decompiled C stay local. This project is not affiliated
with 3DO. Follow [LEGAL.md](../LEGAL.md) and [AGENTS.md](../AGENTS.md).

## Strategy

The original game is the authority for retail behavior. Keep retail
behavior as the default and use the active match to prioritize shared
runtime work.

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

Use the existing two-player map, the recorded retail rules, and the
translated runtime for the first complete match. Keep two player slots
and the same input boundary in local, replay, and network sessions.
Each peer selects its own camera and HUD at presentation. Split-screen
remains useful for the local two-player check. See
[multiplayer-entry.md](research/re/multiplayer-entry.md).

Use the existing loose-file resolver for the first mod check. Peers use
the same effective gameplay files for the selected match. Extend the
existing hash to cover that set before the private match. Broaden mod
formats and authoring tools after the first matched override works.

Hosts remain macOS ARM64, Linux x86-64, and Windows x86-64. Guest
pointers stay 32-bit values. Do not cast them to host pointers.

## Implementation phases

Phases describe the implementation work. The critical path below sets
the current order. Follow the first confirmed stop to the shared
service or translated function that owns it, then rerun the same
scenario. Continue readable decompilation with a same-RAM check when
it helps the active route or deepens a verified replacement.

| Phase | Outcome | Done when |
| --- | --- | --- |
| 1 | Runtime as a library | CPU state, guest memory, GTE, dispatch, and the override table live in CMake-built C++. The translator emits only game function bodies. The synthetic and retail pilot runs use that library. CI compiles it on all three hosts. |
| 2 | Whole-program translation | All tagged functions in `config/function_tags.csv` compile into one dispatch. Jump tables and indirect calls go through that switch. An unknown target is a hard error that names its address. |
| 3 | Native PsyQ layer | The route to direct Alpine uses native host services for the device operations it reaches. Replace a coherent library subset at a time. libgte may stay translated. Add audio services when the route needs them to advance. |
| 4 | Boot from the entry | A fresh launch starts at `0x8007f9f8` and reaches original initialization for `--mission ALP1` without a RAM capture. Native kernel calls cover the BIOS functions the route reaches. The host frame loop drives VSync and timer callbacks. |
| 5 | First retail frame | Our software rasterizer presents the GPU commands needed for a retail Alpine frame through SDL2. Compare it through `compare_vram.py`. Broaden sound, movies and presentation after the first-frame gate. |
| 6 | Playable Alpine | Original initialization leads through the mission interaction and victory on all three hosts. Compare movement, collision, combat, AI, objectives, failure, and victory where the mission uses them. Keep this as the campaign milestone while Phase 7 proceeds. |
| 7 | Full-screen online play and a gameplay override | Finish one original two-player match locally. Play it to the same result over a private connection between two computers. Each player controls their own slot and sees their own full-screen camera and HUD. Verify matching gameplay checkpoints, reject mismatched gameplay files, and complete a match with one shared loose-file override. |
| 8 | Readable decompilation | Replace generated bodies with readable C. Check a replacement by running the old and new body from the same RAM in the same runtime. Start with actor update, camera, split screen, and mission scripts. Byte matching stays optional research. |

## Product stages

Stage C has a native human win that replays from cold entry. Linux
and Windows replays of that tape remain. Stage C2 comes next at the
owner's request. It adds modern host controls, output resolution
settings, and an online entry in the original frontend. Stage D then
uses that entry for the two-computer match.

| Stage | Outcome | Reached by |
| --- | --- | --- |
| A | Build and exercise native dispatch and a headless input replay on macOS ARM64, Linux x86-64, and Windows x86-64. Verify a complete translated frame against retail locally. | Phases 1 through 5 |
| B | Playable Alpine from owner files on all three hosts. The full mission remains open on the campaign track. | Phase 6 |
| C | Make native MUL1 readable, then record one human-played match in the native window. Replay both controller inputs from cold entry and verify the flag return and winner. | Phase 7, local match |
| C2 | Start MUL1 from the original frontend. Play with keyboard and mouse or a controller at a chosen output resolution. Host or join an online match from an entry added to the original two-player menu. | Phase 7, host controls and frontend entry |
| D | Play one live private match on two computers, each with its own controller, full-screen camera, and HUD. Compare peer checkpoints and verify one shared loose-file gameplay override. | Phase 7, online match |
| E | Turn the verified match into a repeatable owner-disc launch on macOS, Linux, and Windows. Expand the campaign, maps, co-op, save/load, and authoring tools once the relevant shared paths work. | Release validation and later widening |
| F | Extra modes, scripting, and optional presentation. Presentation changes do not alter the simulation. | After stage E |

## Current position

Reassessed December 5, 2026, from `agent/decomp` at `d52dd9d4`. On
December 6 the owner recorded a native MUL1 win and added Stage C2. MUL1
loads through translated cold entry. The Phase 7 localhost lockstep
pair presents one 120-line half per peer (listen slot 0, connect
slot 1). A shared `AM3D_MODS` overlay pair matches. The complete
local match and two-computer play remain open. Six Phase 8 starters
have same-RAM checks. Use [HANDOFF.md](HANDOFF.md) for the open
dependencies.

| Area | Local evidence | Remaining gate |
| --- | --- | --- |
| Native host and graphics | Translated cold entry runs the original update with a host pad snapshot per VBlank. SDL2 presents original GP0. Phase 5 passed on macOS. A 20-frame lockstep listen presents `0,240,512x120` slot 0. Connect presents `0,360,512x120` slot 1. Translated MUL1 presents 512x240 as 4:3 in a 1280x720 window with nearest sampling. | Two-computer views through scoring. Windows x86-64 still open. The MUL1 snow noise was the GTE SZ width and is fixed. |
| Alpine | First 15 Up frames match retail position and scale. The 209-frame and 706-frame owner-disc tapes match across macOS and Linux. | Phase 6 campaign work stays parked at the owner’s request. Use the tapes for shared runtime regressions. |
| Local two-player | `AM3D_TWO_PLAYER=1` selects MUL1. Dummy card NewCard lets Continue return 7. Event 0 play runs `FUN_8004232c`. SETUSERCONTROL landed (`FUN_8004ff70`, tanks `uc=0`). Infantry walked gap `87,198` and mounted GreenTank2 (`FUN_80042b04`). Closest tank cell `(35, 126)`. Two-pad recorder round-trips press, hold, and release. Checkpoint TSV logs both applied pads. First flag return stores 4 or 5 at `0x8009f860` and ends with `Player %d Wins!`. Translated window is 1280x720 nearest 4:3 in 16:9. Pose-a2 identifies the tank and infantry. | The owner's native win replays from cold entry and through a localhost lockstep pair (event 4 at frame 8064, screen 5 at 8068). Linux and Windows replays remain. `FUN_8001ccbc` has not run. |
| Network | Loopback listen/connect match 20 idle frames (`gp0` 396466). Listen Up and connect idle leave pad 1 inverted `0x10` at `0x800dd74c` and pad 2 `0` at `0x800dd7c8` on both peers. Handshake version 1 plus map and hash reject mismatches. | Match from distinct computers through scoring. |
| Mods | The resolver overlaid `MUL1.TXT` and the live intern count went from 8 to 9. Both lockstep peers with one shared overlay match 20 frames. A mismatched hash rejects the join. | Cover the selected match’s gameplay inputs and run the shared override through a complete match. |
| Readable replacements | Actor, camera, submit, intern, clip copy, and script parse have verified subsets. `batch_diff.py --tier 8` passed six cases. | Use generated callees on the active path while verified readable replacements expand. |
| Cross-platform checks | Phase 1 passed on macOS ARM64, Linux x86-64, and Windows x86-64. Current owner-disc tapes match on macOS and Linux. | The translated owner-disc match still needs Windows x86-64 verification. |

The local two-player, network, and mod evidence is in
[mul1-two-player-map.md](research/re/mul1-two-player-map.md).

The diagnostic Alpine session is a retained fixture. It is not the
gameplay target. Do not extend its hand-written mover.

## Critical path

1. **Make native MUL1 readable and record a human-played win.** Reproduce
   the reported tank, tree, or building pop-in after deployment. Compare
   the raw display pixels and native window at the same buffer and
   camera pose. Use a matched retail view or GPU capture when the pixels
   are missing or corrupted in VRAM. Follow the first mismatch through
   the [MUL1 view plan](research/re/native-mul1-view.md). Once the route
   is readable, have the owner play in the native window with the
   two-pad recorder. Keep the cold-entry tape, or its replayable input
   prefix and the tested checkpoint, so the same spot can be reached
   again. For the win, record deployment, flag pickup, flag return,
   and the winner. Keep tapes and raw checkpoints under `build/`.
   Require repeated native replays to agree at those ticks. Use retail
   to investigate a specific visibility or rule difference and the first
   divergent checkpoint to choose the next fix.
2. **Add modern host controls, output settings, and an online entry in
   the original frontend.** Each part stays outside the simulation.
   Every input still becomes one PS1 pad word per VBlank, so tapes,
   replays, and lockstep keep working.
   1. Keyboard and mouse. W and S drive, A and D turn, and mouse X
      turns through pulsed Left and Right. The tank stays a slow
      digital turner. Mouse buttons and keys map to PS1 buttons through
      a rebindable config file. A controller keeps working. Test the
      mapping disc-free and replay one keyboard-recorded tape.
   2. Output resolution. Window size, fullscreen, display choice, and
      integer or smooth scaling come from a settings file and command
      line options. The picture stays 4:3. No widescreen. Internal
      render upscaling is a later rasterizer step.
   3. Original frontend. Boot from the entry through the original
      title and menus instead of the direct two-player skip at
      `0x8005d374`. Name each stop and replace the owning service.
      Movie playback needs MDEC or a documented skip.
   4. Online entry. Add one menu object beside the "2 Players" item at
      `0x800b465c`, drawn by the original menu code with the game's
      own font and labels. Its host handler asks host or join, takes
      the address, runs the existing handshake, and starts the match
      through original `FUN_8005ecb0`. Record the menu objects and
      offsets in a note before adding the entry.
3. **Prove one view per player and run over a private link.** Start on
   the existing localhost path. Show player 1’s camera and HUD in one
   window and player 2’s in the other, each using the full window. A
   visible turn or movement from each controller must follow the
   correct player. Compare gameplay checkpoints with both view choices.
   Record the two inputs actually applied by each native peer after
   local and remote slot assignment and before crediting that VBlank.
   Use the existing lockstep transport on an explicitly selected private
   address. Start with a LAN, then use a private Internet connection
   with the compatibility and data check below. Have two people play a
   complete match to check controller ownership, each camera and HUD,
   and responsiveness. Check that a disconnect ends the session cleanly.
   Replay the recorded match and compare both peers at initialization,
   scoring, and match end. Save the first differing tick if a comparison
   fails.
4. **Verify the data boundary and finish the host matrix.** Extend the
   existing handshake with a simulation compatibility version, the map,
   and the hash of the resolved gameplay inputs. Test a mismatch at
   join and a complete match with both peers using one shared override.
   Use local retail files on each machine. Run the same tapes and
   checkpoints on macOS ARM64, Linux x86-64 in Docker, and Windows
   x86-64. Start Windows with the short tape and extend the same path
   through match end. Provide one reproducible configure, launch, and
   join procedure that starts from owner files on each host.
5. **Return to breadth after the first match.** Keep Alpine victory as
   the first campaign milestone. Resume with a known-good retail route
   when the owner reopens that work. Then add missions that exercise new
   shared services. Add more maps, campaign co-op, public matchmaking,
   rollback, and a scripting SDK when a verified use case calls for
   them. Continue readable replacements in small same-RAM comparisons
   and rerun the match when the changed body is on that path.

Use the short tape to test presentation, networking, and Windows
bring-up while the full-match reference is prepared. Keep native
timing deterministic across hosts.
Investigate retail timing or collision differences when they change a
scoring event, match result, or a required campaign interaction.

Retail captures remain differential fixtures. They do not replace
original initialization after phase 4.

## Progress measures

Report these instead of a function-count percentage:

- Tagged functions that compile in the dispatch.
- Library functions replaced by native bodies.
- Furthest boot point from `0x8007f9f8`.
- Frames presented.
- Retail frame comparisons that passed.
- Complete matches with matched checkpoints across hosts or peers.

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

The seven Alpine chains, in dependency order. Use the shared portions
that the active MUL1 match exercises:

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
| First running scene | Verified on macOS | Cold entry reaches the original Alpine update and SDL2 presents commands verified at a retail checkpoint. |
| First complete local match | In progress | One original MUL1 match scores and ends under verified rules. A two-pad replay reproduces the result. |
| First full-screen online match | Loopback input exchange verified | Two computers finish the same private match. Each renders its own full-screen player view. Gameplay and resolved-data checks agree. |

A configured CI matrix is not evidence of a successful remote run. Record
results when they are available. The optional research toolchain currently
has a tested macOS ARM64 setup. Other host toolchains need their own checks.

## Prototype priorities

The rows below are retained Alpine diagnostic fixtures. Follow the
Phase 7 match before extending those fixtures. Compiler identification
remains optional research for the native build.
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

Stage C proves a local two-player match. Stage D brings that match to
two computers, with one full-screen player view on each and an initial
data override. Campaign co-op and broader mod support follow in Stage E. See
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
