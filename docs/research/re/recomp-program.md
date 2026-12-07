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
Pass `program_runtime_config()` from `components/recomp/program.hpp`
to `configure_runtime`. Its lookup stops on an unknown target
and prints the address.

On macOS ARM64, the owner executable compiled and linked with all
2,116 catalog addresses and 127 entries from the inventory, startup
descriptors and discovery. The additional inventory and descriptor
seeds apply to the hash-checked USA executable.
The control-flow walk checks direct transfers after returning
indirect calls and from independent delay-slot entries. It found zero
unresolved direct targets in the catalog and recovered table paths.
A disc-free image ran a generated direct call through the same
library and returned the synthetic callee's value.

## Cold-entry probe

```sh
cmake -S . -B build/program -DAM3D_RECOMP_EXE=build/disc/SLUS_004.91
cmake --build build/program --config Release --target am3d_run_recomp_boot_probe
```

The launcher verifies the image digest used for generation and sends
the verified bytes to the probe. The probe loads the EXE, sets the
initial registers from its header, and runs the translated entry with
instruction and dispatch-depth limits. A reported stop returns a
nonzero status. The disc-free round trip checks initial PC, GP and SP
and rejects a different image before launch.

Set `AM3D_DISC` to the owner's cue file for the run that reaches CD
initialization. The probe reads the existing data track in place.
Without it, the USA startup stops with `cd-data-track`.

The instruction limit defaults to 5,000,000. Set
`AM3D_RECOMP_BOOT_STEPS=200000000` to reproduce the later owner-disc
startup stops. `AM3D_RECOMP_BOOT_STEPS=1` checks the limit in the
disc-free test. Taken local backward branches and jumps poll the same
pending interrupts as function dispatch after their delay slot.
This lets original device polling loops run without a host sleep or
an address-specific fast-forward.

The USA EXE reaches `0x8007f9f8` from fresh memory and finishes its
fills. [Native retail startup selection](native-retail-startup.md)
passes the three development-unit checks without loading BIOS ROM.
The probe runs the interrupt setup and the `ResetGraph` GPU query
from fresh memory. See [the handoff](../../HANDOFF.md#continuation)
for the latest cold-entry stop.

The inline-table scan finds the masked eight-byte indices at
`0x8006f75c` and `0x8006f798`. Each site can reach both 64-slot
tables. The table bases come from LUI and ADDIU pairs in the
function. Each slot is an original jump with a delay instruction.
See [the retail note](call-8006f798.md). The direct-target check
walks the recovered slots as extra entries in that function.

A disc-free two-slot fixture ran both cases. Both the computed
jump and the slot jump kept their delay writes. Other indirect
jump shapes use the runtime dispatch. The runtime's disc-free
check reports `0x87654320` and exits with failure for an unknown
target.

## Capture replay

A local driver under `build/phase2-replay` uses the retained Alpine
RAM image, the pilot's missing-register checks, and the original
continuations at `0x80035f68` and `0x80024984`. The earlier 13
watched entries match the retained replay. The run emits 8,964
GP0 words and stops at the indirect call at `0x80088838` to
`0x8007c00c`. The latter is in the inventory. See
[call-8007c00c.md](call-8007c00c.md). It was absent from the
compiled catalog dispatch.

After adding the inventory and startup seeds, the same driver
passes this callback. All 249 watched entries match the retained
translated replay in address, arguments, stack pointer and return
address. After catalog fall-through dispatch the focused replay
reaches the step limit at `0x8002b6a4`. The

whole-program replay emits 19,927 GP0 words. The focused replay
emits 19,945. Both match the first three retail DMA lists. The
whole-program fourth list has 5,474 words. It matches 377 words of
retail. Word 378 is in the first payload slot of node `0x00109954`.
Retail has `0x34000000`. Both translated runs have `0x3c1f1f1f`.
The two translated lists first differ at word 3,172. Raw comparisons
stay under `build/phase2-replay/`. The replay starts from a capture.
