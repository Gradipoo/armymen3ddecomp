# Whole-program build

Set `AM3D_RECOMP_EXE` to the local PS-X executable. CMake compiles
the function catalog and discovered direct targets into a static
program library.

```sh
cmake -S . -B build/program -DAM3D_RECOMP_EXE=build/disc/SLUS_004.91
cmake --build build/program --target am3d_recomp_program --config Release
```

The default catalog is `config/function_tags.csv`. A synthetic
fixture can pass its own CSV through `AM3D_RECOMP_CATALOG`.
Generated sources stay in the CMake build directory under `build/`.
Use `program_lookup` from `components/recomp/program.hpp` as the
runtime's translated-function lookup.

On macOS ARM64, the owner executable compiled and linked with all
2,117 catalog addresses and 30 additional discovered entries.
The existing control-flow walk found zero unresolved direct targets.
A disc-free image ran a generated direct call through the same
library and returned the synthetic callee's value.

The whole-program build still needs explicit targets for the
computed jumps that the pointer scan misses. Verify the inline
tables reached at `0x8006f798` against
[the retail note](call-8006f798.md). Then compare the larger Alpine
path through this dispatch. The build has not run a full retail
frame or entered from a fresh executable.
