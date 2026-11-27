# Decompilation roadmap (historical agent queue)

The active roadmap is [docs/PLAN.md](docs/PLAN.md). The active state is
[docs/HANDOFF.md](docs/HANDOFF.md). Do not start at the first unchecked row
below unless PLAN.md names that row. Checked and blocked rows stay as
records of the attempt named on the line.

Agents: read this file when the user asks to work the decomp roadmap, row N,
or "go ROADMAP". Milestone narrative stays in [docs/PLAN.md](docs/PLAN.md).
Prototype acceptance stays in [docs/PROTOTYPE.md](docs/PROTOTYPE.md). Gap
discipline stays in [AGENTS.md](AGENTS.md). Do not commit disc files, EXE,
Ghidra output, or decompiled C under `build/ghidra/`.

Start with the first ready item in the active checklist. Each phase has
an exit check. Split a row into one-gap changes when it needs more than one
function or stand-in. When work stops at an unknown, record the last proven
step and the specific evidence needed. Keep the acceptance item open and
continue with the next independent ready item. Checked entries under
historical records describe the attempt or fixture named on that line.

## Blocked worker assignments

Each `BLOCKED` row below is assigned **Grok Medium** (`grok-4.7-medium`) for
the next decomp-worker retry. One row per delegation. Work active checklist
rows before historical ALP1 rows unless a dependency forces otherwise.

| Row | Model |
| --- | --- |
| **A3** | grok-4.7-medium |
| **A4** | grok-4.7-medium |
| **A5** | grok-4.7-medium |
| **A8** | grok-4.7-medium |
| **B1** | grok-4.7-medium |
| **B3** | grok-4.7-medium |
| **B4** | grok-4.7-medium |
| **B5** | grok-4.7-medium |
| **B6** | grok-4.7-medium |
| **B7** | grok-4.7-medium |
| **B8** | grok-4.7-medium |
| **B9** | grok-4.7-medium |
| **C3** | grok-4.7-medium |
| **C4** | grok-4.7-medium |
| **D2** | grok-4.7-medium |
| **D3** | grok-4.7-medium |
| **D6** | grok-4.7-medium |
| **E1** | grok-4.7-medium |
| **E2** | grok-4.7-medium |
| **E3** | grok-4.7-medium |
| **E4** | grok-4.7-medium |
| **E5** | grok-4.7-medium |
| **E6** | grok-4.7-medium |
| **E7** | grok-4.7-medium |
| GLB span → MAP record | grok-4.7-medium |
| Killed-flag `gr1d`/`gr2d` IF eval | grok-4.7-medium |
| Entity change → mission condition | grok-4.7-medium |
| Fixed native route contact | grok-4.7-medium |
| Live word `0x800abeb4` | grok-4.7-medium |
| Note `0x800381b0` | grok-4.7-medium |
| PCSX Cross poll after-state | grok-4.7-medium |
| `call-80072108` fall-through | grok-4.7-medium |

B2, B10, and B11 are not `BLOCKED`; they stay on Grok low for follow-on gaps.

## Commands

Configure once (SDL tests):

```sh
cmake -S . -B build -DAM3D_WITH_SDL2=ON
```

Build and host checks:

```sh
cmake --build build
python3 tools/pr_guard.py
ctest --test-dir build --output-on-failure -R '<pattern>'
```

ALP1 order 6 owner disc (optional `build/disc`):

```sh
sh tools/alp1_order6_route_gate.sh
```

MIPS reference export check (spimdisasm round trip vs EXE; not our C++):

```sh
sh tools/track_b_retail_reference_gate.sh
```

Analysis venv (first time, owner):

```sh
python3.12 -m venv build/analysis/venv
build/analysis/venv/bin/python -m pip install -r docs/analysis-requirements.txt
```

Prepare one retail range (owner EXE):

```sh
build/analysis/venv/bin/python tools/prepare_function.py build/disc/SLUS_004.91 \
  --address 0xADDRESS --size SIZE --llvm-mc "$(command -v llvm-mc)"
```

Exact byte compare for the candidate artifact:

```sh
python3 tools/compare.py build/disc/SLUS_004.91 build/compile/candidate.o \
  --address 0xADDRESS --size SIZE
```

Compile candidate (after R05 toolchains and a preprocessed `.i`; see [TOOLCHAIN.md](docs/TOOLCHAIN.md)):

```sh
python3 tools/compile_candidate.py path/to/function.i --cc1 build/toolchains/gcc-2.7.2-psx/cc1 \
  --maspsx build/toolchains/maspsx-source/maspsx-.../maspsx.py \
  --llvm-mc "$(command -v llvm-mc)" --aspsx-version 2.56
```

---

## Checklist

### Active checklist

Work from the [Stage 1 plan](docs/stage_plan.md#stage-1-work-list) and
[function ledger](docs/stage1_functions.tsv). The
[execution journal](NOTES.md#session-2026-11-26-stage-1-baseline) records
current results, evidence and commits. Checklists A through G retain
their original acceptance criteria and historical results.

#### F. Run the retail image until ALP1 plays

See [ALP1 in the Stage 1 build](docs/stage_plan.md#alp1-in-the-stage-1-build)
and the [oracle handoff](NOTES.md#session-2026-11-23-d0-oracle-parked).

- [x] **F1.** Play path recorded in [docs/PLAN.md](docs/PLAN.md). Method pin OpenTM2 `06c3aed`. Disc-free SDL2 smoke stays. Their game C, netcode, and Vanilla Plus stay out.
- [x] **F2.** `build/f2-exe-inventory.txt`: 2122 ranges, 609 indirect, BIOS A 6 / B 35 / C 3, 565 unnamed. Report stays under `build/`. F3's start rule still covers 1412.
- [x] **F3.** Two local translators, both 0 skipped and gitignored. `tools/recomp_translate.py`: 1891 functions under `build/recomp/gen/`. `tools/host_translate.py`: 1412 under `build/host-c/`. F2 lists 2122. Not a retail byte match.
- [x] **F4.** 55 no-call functions, PCSX interpreter: pass 55, fail 0, timeout 0. `build/f4/compare-report.txt`. The negative control increments one captured register word and checks that it differs from the host copy. It does not re-run the compare. Functions that call other code are not in this set.
- [x] **F5.** Six clean GTE fixtures pass. Selected 167, fail 0, timeout 161 (no capture in the window), interrupted 0. Passes: `0x80012318`, `0x8006eaac`, `0x8007e130`, `0x8008b66c`, `0x8008c4bc`, `0x8008c4dc`. `build/f5-gte-compare.txt`. Interrupted captures are not in the pass count.
- [x] NON_MATCHING: **F6.** Headless run is clean and stops at frame 8001 with no screen. Last wait `0x80082e7c` is CD sync, stuck on `NoIntr` after `CdlNop` and `CdlReset`. Null GPU took 2 words. `build/f6-headless.log`. MEMCARD and FRONT were not reached.
- [x] **F7.** Host pad tape: two runs match on `0x800dd748` +4/+6/+8. Up flip diverges at poll `0x80064f8c` (`0xffef` vs `0xffff`). `pad_tape` passed. Translated image still absent.
- [x] BLOCKED: **F8.** No host image, headless machine, or pad tape, so the retail ALP1 path never ran. `build/f8-alp1-movement.txt`. No teleport and no killed-flag write.
- [x] BLOCKED: **F9.** Boot probe stopped at `syscall` `0x8007fc10` (`ra` `0x80085924`) with no GP0/GP1 stream. 0 frames. `build/f9-frame-compare.txt`. PsyZ not imported.
- [x] BLOCKED: **F10.** No translated image or shared tape path, so no live pad reached ALP1. F8 compare still does not pass. `build/f10-live-pad-run.txt`.

**Exit:** A repeatable native run plays ALP1 from the owner's disc. The
picture comes from the retail command stream. Maintained decomp C is not
required for this exit.

#### G. Finish the disc command that F6 waits on

Deliver an interrupt where the game waits: VSync, a register poll,
`ExitCriticalSection`, or DMA completion. Answer the disc from the cue.
Do not import OpenTM2's `cd.c`. Do not call a guest function from the host.
The null GPU stays the headless path. PsyZ stays stopped. A boot note does
not close a row in this checklist.

- [x] **G1.** `0x80082e7c` returns, sync 2 after `CdlNop` `0x01`. The log does not say `CD sync did not return`. `build/g1-headless.log`. `CdlDemute` and `CdlGetTN` still print `NoIntr`. `CdInit` failed. Next wait is VSync `0x8008549c`, frame 8001, screen none. `CdlReset` is not in this log.
- [x] NON_MATCHING: **G2.** Screen none at frame 3114. VSync `0x8008549c` was passed. New wait `0x80095cf8` did not return. `CdlReadN` stays `Sync=NoIntr` / `Ready=NoIntr`. `build/g2-headless.log`. MEMCARD and FRONT were not named.
- [x] **G3.** `name MEMCARD.TIM bytes 192` at directory LBA 554. PVD `01 CD001` at `0x800e54e0`, then seeks LBA 172 and 548. `build/g3-file-read.log`. Screen MEMCARD, frame 127.
- [x] **G4.** Poll `0x80064f8c` runs. `LEGAL.BG` returns `0x3c014` (first byte `0x33`) and `MISSION.INI` copies 17183 bytes (`ra ok 8005bdec`). The same button word twice matches `0x800dd748` +4/+6/+8 (`0000 0000 0000`). Up (`AM3D_PAD=ffef`) diverges at that poll: `+4 0010 +6 0010 +8 0000`. The retail store is the inverted low half, so idle is `0000` and Up is `0010`. `build/g3-file-read.log`.
- [ ] **G5.** Enter ALP1 by the retail path on this image and run one fixed movement tape for a named frame count. Acceptance: actor words at `0x80139f54+0x18`, `+0x1c`, and `+0x20` change, the run repeats, and a wrong expected coordinate fails. No teleport and no injected killed flag.
- [ ] **G6.** Save three named frames from that command stream. Acceptance: the frames exist under `build/`, and the first frame that differs from an owner retail capture is cited. The null GPU remains the headless path.
- [ ] **G7.** One live pad on the same update path as the G5 tape. Acceptance: a fresh run boots from the owner cue, reaches ALP1, moves, and redraws. The G5 tape compare still passes.

**Exit:** The same exit as checklist F. G6 and G7 depend on the G5 tape.

#### A. Prove one ALP1 world record

Reconstruction lane. Checklist F is the play path. Left/Right turn at B11
timing for the `+0x6` writer stays recorded in B14
(`alp1-b13-plus20-v1.md` closed the `+0x20` correction).
[MAP cell range](docs/research/re/alp1-map-cell-range.md) ·
[Coordinate evidence](docs/research/re/alp1-coordinate-transform.md)

- [x] **A1.** MAP payload consumer — `lw` `0x80027098` 4-byte cell via payload `0x800a0238`; `srl`/bit3 + unknown `bne` `0x800270a8`; `call-8002702c.md`
- [x] **A2.** MAP cell 4 bytes, row stride `0x400`; col0 `0x14`, next row `0x414` — `alp1-map-cell-range.md`; axis names unknown
- [x] BLOCKED: **A3.** `+0x18`/`+0x1c` `>>10` via `0x800bfe18`; actor `0x80139f54` join open; `alp1-query-axis-names.md`
- [x] BLOCKED: **A4.** Query cell not tied to PAD spawn; `call-8002f008` adds actor words only; `alp1-query-axis-names.md`
- [x] BLOCKED: **A5.** A3 transform missing; landmarks stay file cells; `alp1-fresh-session-landmarks.md`

**Exit:** The owner patch is read and placed through cited Army Men behavior.
The asymmetric fixture catches an axis or stride error.

- [x] **A6.** `call-80026d04.md` fall-through `0x80026d5c`; second loop `a1=1`; `0x80026d6c` not entered
- [x] **A7.** `call-8002702c.md` bit3 pair at `0x800270a8`; both branch targets cited; side not named
- [x] BLOCKED: **A8.** A3 resumed via `call-8002f008.md`; spawn link still blocked on unknown inputs
- [x] **A9.** B1 query pairs → col 237 row 126; file `0x1fbc8`–`0x1fbcb`; `alp1-coordinate-transform.md`; PAD blocked
- [x] **A10.** Col 237 row 125 window; test reads `0x9d0487e0` @ file `0x1fbc8`; default 16×16 unchanged
- [x] **A11.** Idle and Up `a2` `0x9d0487e0` at `0x800270a8`; both callers take `0x8002717c`; `call-8002702c.md`

- [x] BLOCKED: **A12.** PAD load stores pointer at `0x800dd734`; no actor `+0x18`/`+0x1c`; col 237 boundary cited not sampled; `alp1-pad-replay-space.md`

#### B. Prove one retail update, then one mission outcome

B1 can run while the MAP reader is under study. B3 uses the patch from A.
B4 can proceed once the relevant retail IF evaluation is observable.
Combine observations only when they share a known retail session state.

- [x] **B1.** Position, poll, Left `+0x6` `0xffc7`; ground name open; B14 owns writer/Right; `alp1-b1-measured.md`
- [x] **B2.** `v1` `0x834` = `0x826`+`0xE`; shifted four-return sum; `alp1-b13-plus20-v1.md`
- [x] **B3.** `beq` `0x8002f054`/`0x800422e0` sampled VBlank 28; second caller `sh` `+0x19c`/`+0x19e`; `alp1-b12-caller-beq.md`
- [x] BLOCKED: **B4.** No session reaches `0x8003b1ac`; `0x800abeb4` unnamed; `alp1-mission-win-killed-eval.md`
- [x] BLOCKED: **B5.** B4 never named the actor at `0x800abeb4`; writer unidentified
- [x] BLOCKED: **B6.** No observed actor-state change; B4 and B5 blocked
- [x] BLOCKED: **B7.** PCSX checkpoints open; host gate only
- [x] BLOCKED: **B8.** Downed Chopper menu; no retail `DATA/ALP1.*` read; `alp1-b8-menu-route.md`
- [x] BLOCKED: **B9.** `0x800271c8` through `OuterProduct12`/`VectorNormal`; `beq` callers unsampled
- [x] **B10.** `sw` `0x800313fc` writes `+0x20` from `0x826` to `0x834`; `jalr` `0x8004a148` target `0x8003107c` leaves `0x826`; `beq` `0x8004a18c` falls through; `v1` unread; `alp1-b10-plus20-834.md`
- [x] **B11.** Left poll `0xff7f` at `0x80064f8c`; candidate halfword `0x80139f5a` `0` to `0xffc7`; idle and Up stay `0`; `alp1-b1-heading-turn.md`

OpenTM2 compares state at named updates and tests whether the comparison
detects a deliberately wrong result. Apply that method to the shortest
recorded Downed Chopper replay. See [the comparison method](docs/PLAN.md#comparing-one-alp1-update).

- [x] **B12.** Halfword `0x0fe0` vs `0x0ea6`/`0x0c0b`; taken `0x8002f0ac` and `0x800422f4`; `alp1-b12-caller-beq.md`
- [x] **B13.** Up `v1` `0x834`; `0xE` from shifted sum `0x830` minus `0x822`; idle `0x83b`; `alp1-b13-plus20-v1.md`
- [x] **B14.** Right `+63` Left `-57` at `+0x6`; `sw` `0x8008c08c` / `lh` `0x8008b790`; `alp1-b14-plus6.md`
- [x] **B15.** `+0x18`/`+0x1c` match; first diff `+0x20` host `2107` vs retail `2100`; rejection test; `alp1-one-update-compare.md`

**Exit:** A repeatable sequence reaches a real mission condition, and the
same path works with live controller input.

#### C. Bring one maintained function through the matching loop

This track can run alongside A and B. Select a function that serves the
prototype or resolves a documented compiler question. Use the existing
tools and the [compiler trial stop rules](docs/workers/results/compiler-corpus.md).

- [x] **C1.** `0x80076274` 152-byte range — `boundary-80076274.md`
- [x] **C2.** `compile-context-80076274.md` for `display_fill` fixture form
- [x] BLOCKED: **C3.** PSX `cpp` exit 33; host headers; `compile-maintained-80076274.md`
- [x] BLOCKED: **C4.** No maintained object; fixture 152 B unchanged
- [x] **C5.** `behavior-80076274.md` + existing `test_display_fill.cpp`
- [x] **C6.** `mips-exact-byte-verify.md`; ledger row unchanged; fixture SHA cited; README check ok

- [x] **C7.** `fill_display.c` PSX path; 152 B exact @ `0x80076274`; `direct-build-80076274.md`

**Exit:** One maintained function has a reproducible full-range result.
Expand exact matching to a second function after the first maintained-source
match. Carry a useful behavioral result forward even if matching stops.

#### D. Expand from functions to a subsystem

Open after the first matched function and a named subsystem boundary.
Keep this scoped to calls or data used by that subsystem.

- [x] **D1.** `display-fill-subsystem-index.md`
- [x] BLOCKED: **D2.** No maintained-source match: PSX cpp cannot see host `<array>`, `<cstdint>`, `<functional>`; `compile-maintained-80076274.md`
- [x] BLOCKED: **D3.** Maintained display-fill unit has no PSX object; host headers absent; fixture match not used
- [x] **D4.** `display-unit-inventory.md`; totals unchanged (560 B in unit)
- [x] **D5.** Decision recorded. No fixed-address trial — `fixed-address-build-decision.md`; isolated compares sufficient
- [x] BLOCKED: **D6.** Deferred. D5 recorded no fixed-address trial; no later unresolved question

**Exit:** Clean builds reproduce the chosen unit's results and account for
the data references that matter. A broader source-only or relocatable build
needs its own scope and evidence. See the [build strategy](docs/PLAN.md#tm2-decomp-build-strategy).

#### E. Validate presentation on the first playable route

Use B1 to establish capture timing. Synthetic rendering checks can start
once the needed primitive is known. The end-to-end check uses the B7 route
and a fresh visible native run. See the [visual milestone](docs/PLAN.md#visual-milestone-for-the-first-playable-route).

- [x] BLOCKED: **E1.** No `frame-000028.ppm`; mission picture still TBD; `e1-frame-checkpoints.md`
- [x] BLOCKED: **E2.** No GPU packet log for `frame-004200.ppm`; no primitive; `e2-rendering-path.md`
- [x] BLOCKED: **E3.** Needs the primitive named by E2
- [x] BLOCKED: **E4.** Needs the rendering path from E2/E3
- [x] BLOCKED: **E5.** Needs a verified mission state change; B6/B7 still blocked
- [x] BLOCKED: **E6.** Needs timed retail frames from the B7 route
- [x] BLOCKED: **E7.** Needs a fresh visible run with live controller input; B7 still open

- [x] **E8.** Idle/Up match thru 30/31/34; first diff VBlank 35; `DrawOTag` `0x80086bbc`; `e8-paired-frames.md`

**Exit:** The native window presents a textured 3D view with a following
camera, an animated character and a live HUD for the agreed route. Three
repeatable checkpoints document how it compares with the original
presentation. Native demonstration assets and HUD artwork are original.

#### Progress checks for each completed change

- [x] Link the one-gap research note and the relevant source or observation — index rows in `docs/research/re/README.md` this pass
- [x] Record the actual check and result in the proper ledger when supported — no new verified rows this pass
- [x] Refresh README progress if counts changed, then run `python3 tools/progress.py --check-readme` and `python3 tools/pr_guard.py` — counts unchanged; both passed

### Previous ALP1 attempts and host fixtures

- [x] BLOCKED: Trace the Army Men loader from one GLB span into one bounded ALP1 MAP record — slot 5 is `3MDL` @ `0x8004bea0`; MAP header `0x80026b4c`; no span→record link; see `alp1-glb-span-map-record.md`
  Use the [loader evidence checks](docs/PLAN.md#evidence-for-the-alp1-loader) in the same note. Label each field's meaning and record what the first relevant call establishes about its arguments and return.
- [x] Draw that record at the derived placement — asymmetric fixture at cells (2,5) and (7,1); `alp1_terrain_patch_draw_placement`
- [x] Compare one native movement or ground-contact update with retail at the same input poll and start state — `alp1_one_update_compare`; host after-state fixture; PCSX after log still open
- [x] BLOCKED: Cite the killed-flag load at IF evaluation for `gr1d` or `gr2d` — eval load `0x80010d0c` object `+0x6c`; list walk still blocked at `0x8003b1ac`; see `alp1-mission-win-killed-eval.md`; writer not tied to gr1d/gr2d
- [x] BLOCKED: Connect the cited entity change to a player action and mission condition — open `beq` at `0x8003b1ac`; Cross stubs unchanged
- [x] BLOCKED: Pass the fixed native route with normal contact, no teleport and no injected killed flags — Cross killed stubs required; PCSX checkpoint log blank

- [x] BLOCKED: Resolve live word at `0x800abeb4` for IF list walk (`beq` `0x8003b1ac`) — deviation-parked; stores at `0x8003b608`/`0x8003b154` off walk slice; no PCSX read

- [x] ALP1 `.map` header field evidence at `0x80026b4c` — PLAN table in `alp1-glb-span-map-record.md`; scale from byte `0xc`; stride/placement open
- [x] PCSX row for one Cross poll after-state — template row in `alp1-order6-pcsx-checkpoint.md`; PCSX cells TBD
- [x] BLOCKED: One note from `0x800381b0` entry — args saved in `call-800381b0.md`; `bne` `0x800381f0` on unstated `0x800a9fcc`

- [x] One note from `0x80057be8` — `call-80057be8.md`; ALP1 scale 1003×halfwords; named `SetColorMatrix` on delay slot, not entered
- [x] One note for `0x80071fe4` on the `byte 0xd == 2` branch — stores `0x34a0`/`0x0005` at `0x80073100`–`04`; `call-80071fe4.md`
- [x] BLOCKED: Record owner PCSX after-state for one Cross poll — no position readout in `build/coordination/` sessions; PCSX stays TBD

- [x] Cite first `lw`/`lhu` consumer of `0x80073100`/`0x80073104` — `call-80072108.md` at `0x80072108`/`0x80072114`; merges into `s7`
- [x] After `0x80057be8` returns to `0x80026cd4` — `call-80026cd4.md`; `buffer+0x14` → `0x800a0238`

- [x] BLOCKED: Continue `call-80072108` fall-through from `0x80072150` — unknown `beq` `0x8007218c`; `s7` next use `srlv` at `0x800722c8` (not entered)
- [x] One note at `0x800730b8` (taken side) — 18 insns; `jal` `0x8007c2b8`, `0x80064500`; in `call-80072108.md`
- [x] Cite first load from map payload pointer at `0x800a0238` — `lw` at `0x80026d04`; walk in `call-80026d04.md`

Completed host work includes the GLB span lookup, sample draw, Up mask
and sample-based contact. Cross-driven latches and the order 6 route
remain diagnostic. The missing loader read, contact behavior and entity
writer each need their own evidence.

### Decompilation reporting

- [x] Extend the existing progress report to identify the source artifact and method behind a verification result. Check the four historical fixture matches, including the assembly fixture, and a behavior-only case. Keep function and byte counts reproducible from the same inventory. See the [acceptance checks](docs/PLAN.md#progress-tied-to-the-artifact-checked).

### Historical host diagnostics and artifact comparisons

Retain the completed records below with their original scope. The order 6
host route, Cross latches and splash variants are diagnostics. Byte matches
of hand `.i` fixtures are not byte matches of the native C++ artifacts or
retail gameplay verification. Do not extend these queues ahead of the
active native game work without a concrete dependency.


### Prototype row 6 (host)

- [x] Keyboard pad overlay + native session input
- [x] ALP1 mission script cites (startup, zone A, patrol, win)
- [x] Cross stub chain through slice complete
- [x] Win predicate stubs (4th/5th Cross)
- [x] Win TRIGGER / finished diagnostic + gold marker
- [x] Menu entry `--from-menu` / `--from-menu-new-game`
- [x] FRONT splash + splash Cross confirm
- [x] Owner disc route gate (`tools/alp1_order6_route_gate.sh`)
- [x] Headless route replay teleport goals (`alp1_order6_route_replay`)
- [x] Headless route replay live movement (`alp1_order6_route_replay_movement`)
- [x] Visible manual route keyboard + Cross chain (`docs/research/re/alp1-order6-retail-route.md`)
- [x] `--from-menu` OPTIONS path + visible splash Cross (`menu_options_down`)
- [x] Row 6 PCSX checkpoint template (`docs/research/re/alp1-order6-pcsx-checkpoint.md`, deferred)
- [x] Order 6 acceptance: movement replay in route gate

### MIPS verify (reconstructed source)

- [x] Document asm export and compare path (`docs/RESEARCH.md` MIPS byte verify)
- [x] Retail reference gate script (`tools/track_b_retail_reference_gate.sh`)
- [x] NON_MATCHING: `0x80076164` `display_buffers.cpp` (208) — no MIPS `candidate.o` from our C; ref gate passes
- [x] NON_MATCHING: `0x80076274` `display_fill.cpp` (152) — host port not compiled to MIPS; ref gate passes
- [x] NON_MATCHING: `0x800763e0` `display_clear.cpp` (104) — host port not compiled to MIPS; ref gate passes
- [x] NON_MATCHING: `0x8007c11c` `call_8007c11c.cpp` (96) — host port not compiled to MIPS; ref gate passes
- [x] R05 retail compiler corpus + owner toolchains — add.i + six corpus `.i` compile via `compile_candidate` (coordinator verified)
- [x] NON_MATCHING: `0x80076164` hand `.i` (`tests/fixtures/mips/80076164.i`) GCC 2.7.2 -O2 — `.text` 252 vs 208; symbolic `lw/sw` expand and epilogue `nop` (stack adjust not in `jr` delay); compare exit 2 (unresolved relocs)
- [x] `0x80076274`: hand MIPS `.i` for `display_fill.cpp` + compile + compare — exact match, 152 bytes, GCC 2.8.1 PSX `-O2 -G0` (`tests/fixtures/mips/80076274.i`); GCC 2.7.2 size mismatch
- [x] `0x800763e0`: hand MIPS `.i` for `display_clear.cpp` + compile + compare — exact match, 104 bytes, GCC 2.8.1 PSX `-O2 -G0` (`tests/fixtures/mips/800763e0.i`)
- [x] `0x8007c11c`: hand MIPS `.i` for `call_8007c11c.cpp` + compile + compare — exact match, 96 bytes, GCC 2.8.1 PSX `-O2 -G0` (`tests/fixtures/mips/8007c11c.i`)
- [x] Promote ledger `verified` for 0x80076274, 0x800763e0, 0x8007c11c (`mips-exact-byte-verify.md`)
- [x] `0x80076164`: hand `.i` + GCC 2.8.1 — exact match 208 bytes (coordinator verified; asm-in-.i, maspsx tab noreorder)
- [x] Ledger `verified` for 0x80076164 (`mips-exact-byte-verify.md`)

---

## Reference

| Topic | Where |
| --- | --- |
| Play path (checklist G) | [PLAN.md](docs/PLAN.md#play-path), OpenTM2 `06c3aed` [RUNTIME.md](https://github.com/Tokatta007/OpenTM2/blob/06c3aed73e07d36fb5ad7949292556d9fe1d4250/docs/RUNTIME.md). F6 log: `build/f6-headless.log` |
| Manual ALP1 route | [alp1-order6-retail-route.md](docs/research/re/alp1-order6-retail-route.md) |
| Menu OPTIONS splash | [alp1-menu-options-splash.md](docs/research/re/alp1-menu-options-splash.md) |
| MIPS export sizes and steps | [RESEARCH.md](docs/RESEARCH.md) (MIPS byte verify) |
| Compare semantics | [COMPARE.md](docs/COMPARE.md) |
| Function ledger | [function-progress.tsv](docs/function-progress.tsv) |
| Display layout note | [display-environment-layout.md](docs/research/re/display-environment-layout.md), [call-80076164-second.md](docs/research/re/call-80076164-second.md) |
| Compiler trial stop rules | [workers/results/compiler-corpus.md](docs/workers/results/compiler-corpus.md) |
| Local prepared ranges | `build/analysis/functions/<address>/` (not committed) |

Add new unchecked items under **Checklist** when you find unnamed calls,
overlays, or missing symbols. One function or one small file per line.
