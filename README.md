# Army Men 3D decomp

A new program that reads an Army Men 3D disc you own. The behavior reference is the PlayStation USA release, serial SLUS-00491. This project is not affiliated with 3DO.

Retail code is the behavior reference. You read it in Ghidra on your own machine. This repo holds our code. You supply the disc. Raw decompiled C is never committed.

## Help me contribute. Follow AGENTS.md.

Say that to an agent, or read [AGENTS.md](AGENTS.md) and [CONTRIBUTING.md](CONTRIBUTING.md) yourself. Agents starting a fresh context should also read [docs/agents/QUICKSTART.md](docs/agents/QUICKSTART.md).

Three ways in, once the matching piece exists:

1. Play and report, once a launcher exists.
2. Trace a claim against the local executable.
3. Fix or port one gap.

A gap is a named hole in our code, marked `// gap:`. One gap per change.

## Alpha release

Players can use the launcher from the release page instead of building
by hand. It holds no game files. You choose your own `.cue` or `.iso`,
and it builds the game on your computer. See
[docs/RELEASE.md](docs/RELEASE.md).

## Play the native build

You need SDL2, CMake, Python 3, and your own disc. Extract it once, then
build the translated session from your executable. Nothing from the
disc enters the repo.

```sh
python3 tools/disc.py "/path/to/Army Men 3D (USA).cue"
cmake -S . -B build/program -DAM3D_WITH_SDL2=ON -DAM3D_RECOMP_EXE="$PWD/build/disc/SLUS_004.91"
cmake --build build/program -j8 --target am3d_native_session
```

On Windows, install Visual Studio 2022 Build Tools with the C++ desktop
workload and the components **C++ Clang Compiler for Windows** and
**MSBuild support for LLVM (clang-cl) toolset**. Also install CMake,
Python 3 and vcpkg, and run `vcpkg install sdl2:x64-windows`. Replace
`C:\vcpkg` with your vcpkg folder. The game build uses Clang because the
Microsoft compiler crashes on the generated game code.

```powershell
python tools\disc.py "D:\path\to\Army Men 3D (USA).cue"
cmake -S . -B build\program -G "Visual Studio 17 2022" -A x64 -T ClangCL -DAM3D_WITH_SDL2=ON "-DAM3D_RECOMP_EXE=$PWD\build\disc\SLUS_004.91" "-DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build\program --config Release --target am3d_native_session
```

The tools find the game under `build\program\Release`.

`python3 tools/session.py` runs the game from `AM3D_DISC` in one
command. Add `--frontend --two-player` for the original menus.

Start a two-player MUL1 match from the original menus. The same command
records both pads, so the match can be replayed and checked later.

```sh
AM3D_DISC="/path/to/Army Men 3D (USA).cue" python3 tools/mul1_native.py record --frontend build/mul1-frontend
```

```sh
AM3D_DISC="/path/to/Army Men 3D (USA).cue" python3 tools/mul1_native.py check build/mul1-frontend
```

What the native window adds on top of the original game:

| Convenience | What it does | Where to change it |
| --- | --- | --- |
| Keyboard and mouse | WASD or arrows, Space, F, Q, E and the rest map to PS1 buttons. The mouse steers with short d-pad taps, so movement keeps the original tank-style feel. Click to capture the mouse, Esc to release. | `[keys]` and `[mouse]` |
| Smooth motion | The window draws 60 to 360 pictures per second. Extra pictures blend each 3D scene from the previous one. The game still runs at its original rate, so replays and online play are unchanged. | `fps`, `interpolate`, `--fps`, `--interpolate` |
| Output size | Window size, display, fullscreen and scaling (`nearest`, `linear`, `integer`). The picture stays 4:3. F11 or Alt+Enter toggles fullscreen. | `[video]`, `--width`, `--height`, `--fullscreen`, `--scaling` |
| Settings file | Written with defaults on first run. On macOS it is `~/Library/Application Support/am3d/native/settings.ini`. `--config PATH` or `AM3D_CONFIG` picks another. | |
| Online entry | 2 Players, Online, then Host game or Join game. The game restarts into a lockstep MUL1 match with the other player. Localhost is checked. | `[online]` `listen` and `join` |
| Original frontend | `AM3D_FRONTEND=1` starts at the original memory card screen and main menu instead of jumping into the map. | `record --frontend` sets it |
| Fast default build | A build with no build type is optimized. An unoptimized session ran about four times slower. | `CMAKE_BUILD_TYPE` |
| Replays | Every run can record the two pad words per frame. `check` replays twice from a cold start and compares the flag return and winner. | `tools/mul1_native.py` |

Details and the evidence for each are in
[docs/PLATFORM.md](docs/PLATFORM.md#keyboard-mouse-and-output-settings)
and [docs/research/re/frame-blend.md](docs/research/re/frame-blend.md).
Screenshots are not committed, because they would be pictures of the
game's own art.

## Platforms

Linux, macOS, and Windows. Our Python tools use the standard library. The default CMake build has no third-party runtime libraries. An optional SDL2 platform test is described in [docs/PLATFORM.md](docs/PLATFORM.md).

### macOS hybrid legal screen

With SDL2, the owner disc and extract, and the compatible local F3 header
and F6 translation objects already prepared, run this from the repo root.

```sh
python3 tools/run_hybrid_oracle.py --show
```

The window holds the legal screen at 2× scale until you close it. This run
uses the PS1 BIOS services supplied by the host. It needs no BIOS file.
The local prerequisites and the separate upload hash check are recorded
in [NOTES.md](NOTES.md#reuse-the-working-host).

```
python tools/disc.py
python tools/exe_info.py
python tools/ghidra/import.py
python tools/gaps.py
python tools/boot_slice.py
python tools/progress.py
python tools/pr_guard.py
```

Pass the cue path to `python tools/disc.py`, or set `AM3D_DISC`. Extracts go to `build/disc/`. The Ghidra project goes to `tools/ghidra/project/`. One function's C goes under `build/ghidra/`.

Function facts go in `docs/research/re/game-functions.tsv`: address, size, and name only.

`python tools/boot_slice.py` needs the local PS-X EXE and `--start ADDRESS`. It writes one boot slice to `build/boot-slice.txt`. A named SDK call, BIOS A/B/C call, or address that already has a call note is recorded and not entered. A known conditional branch is followed. An unknown branch, an unnamed call, `jr`, or 64 instructions ends the slice. Pass `--max` to raise that cap in the local report. Pass `--ra` for the entry value of `ra`. A save and reload through `sp` keeps it. An unnamed target inside the executable is entered, and `jr` back to the return address resumes the caller. A named call is not entered. A stored word can satisfy a later load. `word_fill` and `bzero` hide their range.

`python tools/pr_guard.py` fails the tree if a cue, bin, iso, PS-X EXE, Ghidra project, or decompiled C is present.

Ghidra is optional. Set `GHIDRA_INSTALL_DIR` when you want to read the executable. The import tool looks there first, then for `analyzeHeadless`, or `analyzeHeadless.bat` on Windows. If Ghidra is missing, the tool prints a hint for your OS and exits.

Function status and evidence are tracked separately from citations. See [docs/PROGRESS.md](docs/PROGRESS.md).
Local candidate code can be checked against the executable. See [docs/COMPARE.md](docs/COMPARE.md).
Optional local compiler tools and the synthetic smoke test are described in [docs/TOOLCHAIN.md](docs/TOOLCHAIN.md).
One-range disassembly and local C drafts are described in [docs/ANALYSIS.md](docs/ANALYSIS.md).

Reuse candidates and their adoption checks are listed in [docs/REUSE.md](docs/REUSE.md).

## Roadmap

[docs/PLAN.md](docs/PLAN.md) is the roadmap. Agents read it. A normal gap change leaves it alone.
[docs/HANDOFF.md](docs/HANDOFF.md) has the current state and the next task.
This section is a summary as of December 6, 2026.

### Product stages

```mermaid
flowchart LR
    A["A. Native dispatch and a verified frame"]:::done
    B["B. Playable Alpine"]:::parked
    C["C. Local MUL1 match, recorded and replayed"]:::done
    C2["C2. Modern controls, output settings, original frontend, online entry"]:::active
    D["D. Online match on two computers"]:::todo
    E["E. Repeatable launch on three systems"]:::todo
    F["F. Extra modes and presentation"]:::todo
    A --> B
    A --> C --> C2 --> D --> E --> F
    classDef done fill:#2e7d32,color:#fff,stroke:#1b5e20
    classDef active fill:#f9a825,color:#000,stroke:#f57f17
    classDef parked fill:#9e9e9e,color:#000,stroke:#616161
    classDef todo fill:#fff,color:#000,stroke:#9e9e9e
```

Green is done on macOS. Yellow is in progress. Gray is parked at the
owner's request. White has not started. Windows x64 replays the owner's
keyboard match line for line the same as macOS. Linux replays of the
current tapes remain. Stage C has an owner-played MUL1 win that replays from
a cold start and through a localhost lockstep pair.

### Stage C2

| Step | Status |
| --- | --- |
| 1. Keyboard and mouse controls | Done. The owner's keyboard and mouse win replayed frame for frame. A later GPU timing fix needs a new recording. |
| 2. Output resolution, fullscreen and scaling | Done. 4:3 only. |
| 3. Start from the original frontend | Done. Menus reach MUL1 with no translated stop. Waiting on an owner recording. |
| Smooth motion at 60 to 360 Hz | Done. Presentation only. |
| 4. Online entry in the original two-player menu | Done for MUL1 on localhost. Two computers are Stage D. |

### Implementation phases

| Phase | Outcome | Status |
| --- | --- | --- |
| 1 | Runtime as a library | Passed on macOS, Linux and Windows |
| 2 | Whole-program translation | Runs Alpine and the MUL1 match |
| 3 | Native PsyQ layer | Covers the routes that run today |
| 4 | Boot from the executable entry | Passed on macOS |
| 5 | First retail frame | Passed on macOS |
| 6 | Playable Alpine | Parked |
| 7 | Full-screen online play and a gameplay override | In progress |
| 8 | Readable decompilation | Started, six same-RAM checks pass |

### Function evidence

From `python tools/progress.py`. Translated code runs the game today.
These counts are only the functions with readable code or research
behind them.

```mermaid
pie showData
    title Functions by evidence (1,873 inventoried)
    "Inventoried only" : 1849
    "Researched" : 3
    "Implemented" : 16
    "Verified" : 5
```

The local two-player test can load an optional loose-file override. The
next multiplayer milestone is a complete match with a full-screen view
for each player on a private connection. See
[docs/research/re/mul1-two-player-map.md](docs/research/re/mul1-two-player-map.md).

## License

Our code is GPL-3.0-or-later. See [LICENSE](LICENSE) and [LEGAL.md](LEGAL.md).
