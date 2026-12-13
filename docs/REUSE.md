# Projects to reuse

Use established tools where they remove demonstrated work. This list is
research, not a claim that every candidate has been integrated. Pin and
check each tool before adoption. Our own Python wrappers remain standard
library only. Optional analysis tools can use an isolated local environment.
Keep generated C, assembly, target objects, and tool caches under `build/`.

## Analysis tools and next trials

Current local pins and installation provenance are in
[ANALYSIS.md](ANALYSIS.md) and [analysis-tools.json](analysis-tools.json).
spimdisasm, splat and m2c are installed in an isolated local environment.
Installation alone does not complete the adoption checks below.

| Priority | Project | What it adds here | Adoption check |
| --- | --- | --- | --- |
| 1 | [spimdisasm](https://github.com/Decompollaborate/spimdisasm) with [splat](https://github.com/ethteck/splat) | MIPS I and PS1 GTE disassembly, symbol pairing, section analysis, and local assembly suitable for other tools. | One reviewed 104-byte range rebuilt exactly with spimdisasm 1.42.4. This checks exporter fidelity. splat 0.50.1 has no established full-game segment map here. Keep code/data boundaries provisional. |
| 2 | [m2c](https://github.com/matt-kempster/m2c) | A second C draft with shared type context. It can help identify where a Ghidra draft lacks useful types. | Local preparation runs the pinned revision. [R01](workers/results/shared-context.md) resolved two synthetic fields with correct context. Wrong context exited without a warning. No speed gain was measured. Keep drafts local and write our code separately. Its little-endian GCC mode is an analysis choice, not a retail compiler finding. |
| 3 | [asm-differ](https://github.com/simonlindholm/asm-differ) or [objdiff](https://github.com/encounter/objdiff) | An instruction-level view of differences. | [R04](workers/results/mismatch-viewer.md) passed six synthetic object views with native objdiff 3.8.3. asm-differ's raw and ELF paths failed with this host's LLVM objdump arguments. Scheduling and review speed remain unmeasured. Preserve our full-range exact check. A 100% object score can still contain unresolved relocations. |
| 4 | [psy-q-decomp](https://github.com/sozud/psy-q-decomp) | SDK research and API/type information. | Its documented current target is Psy-Q 3.5. Confirm the relevant version and function before applying a conclusion. Do not fetch or redistribute SDK archives. |
| Later | [decomp-permuter](https://github.com/simonlindholm/decomp-permuter) | Search among equivalent source forms when a candidate is understood and the compiler setup is useful. | Do not use it to bypass the three-attempt stop or an unknown toolchain. Do not use its distributed mode with retail data. |

The reviewed repository license declarations are MIT for spimdisasm and
splat, GPL-3.0-only for m2c, Unlicense for asm-differ, MIT or Apache-2.0 for
objdiff, and MIT for psy-q-decomp. Review selected
files and dependencies before importing code. A repository declaration
does not authorize copying proprietary SDK archives or game assets.

Use these as local tools first. We do not need another game's gameplay,
AI, collision, or structures unless Army Men evidence supports the same
behavior or layout.

## Recompilation and later-stage references

These inform Stage A and the later multiplayer and modding stages in
[PLAN.md](PLAN.md). Pin a revision before a trial. Do not inherit an
interpreter, a JIT, or a BIOS requirement. Do not copy another game's
logic. Audit licenses per file. The Stage A pilot records the pins it
actually builds.

| Project | Read this | Use it for |
| --- | --- | --- |
| [psxrecomp](https://github.com/RetroPortingToolKit/psxrecomp) | Game configs, overlays, callbacks | Not adopted. Pin `72b67fa9` needs a BIOS and an interpreter. |
| [psx-recomp](https://github.com/nicoSWD/psx-recomp) | Compact C runtime | Not adopted. Pin `56ba6bf` interprets unknown addresses. |
| [OpenTM2](https://github.com/Tokatta007/OpenTM2) | `docs/RUNTIME.md`, `docs/HYBRID.md` | Address overrides, shared guest memory, input tapes, A/B checks. Rollback is not the default. |
| [openpete](https://github.com/tyscorp/openpete) | `docs/src/developer/` | Simulation separated from presentation, overlay identity, generated docs. |
| [Apocalypse PC native port](https://github.com/MustafaSamer93/Apocalypse-PC-Native-Port) | `TECHNICAL.md` | Runtime-discovered entries, scripted input, asset replacement. |
| [bfm-decomp](https://github.com/QuarkyUp/bfm-decomp), [TM2-Decomp](https://github.com/Tokatta007/TM2-Decomp), [SOTN](https://github.com/Xeeynamo/sotn-decomp) | Acceptance and function batches | Validate bounds, duplicates, SDK names, then compile. |
| [MegaMan X4 Recomp](https://github.com/mstan/MegaManX4Recomp) | Co-op actor split | Later campaign co-op: independent actors, shared objectives. |
| [PsyDoom](https://github.com/BodbDearg/PsyDoom) | Replays and map overrides | Input tapes, custom maps, data overrides. |
| [CTR-ModSDK](https://github.com/CTR-tools/CTR-ModSDK), [ctr-rs](https://github.com/elipp/ctr-rs) | Docs generated with the decomp | Modding beside recovered formats. Simulation stays reference-checked. |

## Why those two recompilers stay out

The pins and the trial are in
[static-recomp-pilot.md](research/re/static-recomp-pilot.md). Neither
tree was imported. Any local clone stays under `build/vendor/`.

psxrecomp `72b67fa9da8691b9007f660199bf833eb77a4d46` is PolyForm
Noncommercial 1.0.0 in that tree. Its README describes a recompiled
BIOS kernel, bundled OpenBIOS or a retail `SCPH1001` image, and a MIPS
interpreter for code that is not yet native. That runtime cannot be
the gameplay target. The reusable ideas are per-game configs, overlay
maps, and named callback lists. Do not copy the BIOS image, the
interpreter, or the kernel.

psx-recomp `56ba6bf5794e360ae83022a36e329960f0707213` is MIT in that
tree. Its README says there is no CPU emulator and no BIOS ROM. It is
still rejected: an unknown address is interpreted, and the generated C
calls that project's hardware runtime, including its GTE helpers. It
was not run on this executable. The reusable ideas are a compact C
translation shape and a separate GTE helper, which our `am3d_cop` can
follow. Do not copy the interpreter fallback or link that runtime.

`tools/recomp_translate.py` remains the translator. The next change is
a general instruction or shared runtime service, plus a count of
functions and paths that service newly executes. A one-address special
case is not that change. Unresolved targets are collected at build
time for the next translation. They are not interpreted.

Existing local tools come first: `tools/recomp_translate.py`, Ghidra,
m2c, splat, and `tools/sdk_names.txt`. `ghidra_psx_ldr`, decomp-kit, and
ps1toolkit are candidates only where the installed Ghidra lacks the same
check.

## Game projects worth studying

[SOTN](https://github.com/Xeeynamo/sotn-decomp) provides a useful function
selection and comparison workflow. Check duplicates before starting a
function and grow shared context from confirmed types.
Its [local preparation helper](https://github.com/Xeeynamo/sotn-decomp/blob/b2350ec342ea498d0b838fdd19b6ed2dddc2595a/tools/decompile.py)
combines context and m2c. Its source-injection and upload actions do not
fit this repo's local-draft workflow. Its
[duplicate finder](https://github.com/Xeeynamo/sotn-decomp/blob/b2350ec342ea498d0b838fdd19b6ed2dddc2595a/tools/dups/src/main.rs)
uses opcode-derived similarity leads. Those leads still need boundary
and behavior checks. No code was imported from these helpers.

[Spyro 1](https://github.com/TheMobyCollective/spyro-1) is a useful reference
for build layout, linker organization, and overlays. Army Men's layout
must still come from its own executable and disc.

[Breath of Fire III](https://github.com/loopyd/bof3-decompilation)
prepares one function with a local brief and names Psy-Q calls before
anyone writes C. `tools/boot_slice.py` takes that shape for the boot note.

[BattleTanx: Global Assault (PlayStation)](https://github.com/TheGh0stShip/BattleTanx-Global-Assault-PS1)
is a matching decomp of another 3DO PS1 game (SLUS-01044). Its speed is
a segment map plus a compiler that already matches. Our compiler is still
unconfirmed. Do not import its game code.

[3dokit](https://github.com/vs-sr-dev/3dokit) and the
[Road Rash 3DO decomp](https://github.com/trapexit/3do-decomp-road-rash)
target the 3DO's ARM60 and Portfolio OS.
[Army Men (1998) source](https://github.com/OnyeNacho/ArmyMen) is a
different game. [army-men-3do](https://github.com/tminard/army-men-3do)
notes 3DO disc files. None of that code belongs in this tree.

[REDRIVER2](https://github.com/OpenDriver2/REDRIVER2) shows a PS1 platform
boundary in a native port. Its README also describes the use of debug
symbols. Look for symbols in our owned disc and supported builds before
assuming that all names and types must be recovered manually. Shared
platform practice is the useful part; Driver's game logic is not Army Men.

## Current reuse

Old GCC and maspsx are pinned local tools. See [TOOLCHAIN.md](TOOLCHAIN.md).
The release zips bundle three outside tools, each pinned by version and
sha256 and fetched only in CI: zig (`tools/release/fetch_zig.py`, MIT),
SDL2 2.30.11 (zlib licence), and CPython 3.12.16 from
python-build-standalone release 20261211
(`tools/release/fetch_python.py`, PSF License, its linked libraries
under their own licences). The Python is trimmed of pip, Tk, IDLE, the
tests and the headers. It runs the launcher's tools only.
The optional host display/input implementation uses the SDL2 API. See
[PLATFORM.md](PLATFORM.md). No other game's reconstructed logic has been
imported for these steps.

PsyCross was evaluated at a pinned revision. Three local build attempts
failed, and its parser did not implement our needed fill primitive. It has
not been adopted as the runtime. Its evaluation and limits are recorded
in [PLATFORM.md](PLATFORM.md).

The concrete experiment queue and adoption decisions are in
[RESEARCH.md](RESEARCH.md) and [WORKERS.md](WORKERS.md). A Pending worker
task is not an executed trial. Tooling checks do not close a game gap.
