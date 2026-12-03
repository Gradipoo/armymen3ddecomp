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

The inline-table scan finds the masked eight-byte indices at
`0x8006f75c` and `0x8006f798`. Each site can reach both 64-slot
tables. The table bases come from LUI and ADDIU pairs in the
function. Each slot is an original jump with a delay instruction.
See [the retail note](call-8006f798.md). The direct-target check
walks the recovered slots as extra entries in that function.

A disc-free two-slot fixture ran both cases. Both the computed
jump and the slot jump kept their delay writes. Other indirect
jump shapes still use the existing runtime dispatch and logging.
Next, compare the larger Alpine path through this dispatch.
The build has not run a full retail frame or entered from a fresh
executable.
