# Recompilation runtime as a library

Phase 1 in [the roadmap](../../PLAN.md) builds the pilot runtime as
`am3d_recomp_runtime`. The target owns guest memory, instruction helpers,
GTE state, dispatch, override invocation, and the existing pilot services.
Generated drivers register a translated-function lookup and native
overrides through `components/recomp/runtime.hpp`. The pilot keeps a
single guest per process. Its probes use `runtime_internal.hpp` for RAM
fixtures and diagnostics.

The pilot builds the target once per process with the selected C++
compiler and links each driver to the resulting CMake archive.
`batch_diff.py` uses the same archive for both differential tiers.
The GTE synthetic probe lives in `tests/recomp_gte_probe.hpp`.

The split carries the existing GPU DMA, timer and interrupt behavior
into the library. Native PsyQ and kernel services remain later phases.

## Checks

- CTest `recomp_runtime` links the library and checks guest memory,
  translated dispatch and precedence for native overrides.
- On macOS ARM64, the synthetic pilot passed with Apple Clang and GCC 16.
  The retained owner-image run matched all 249 earlier watched entries
  byte for byte. It reported the same 19,945 GP0 words and stopped at the
  same step limit on `0x8002b67c`.
- The full macOS rebuild passed all 837 CTest checks. The library
  boundary and splat checks passed.
- The default CMake and SDL2 matrices passed on macOS, Linux and Windows
  at `a3c26beb`. The Windows synthetic pilot used MSVC. See the
  [Phase 1 CI run](https://github.com/Gradipoo/armymen3ddecomp/actions/runs/47207096236).
