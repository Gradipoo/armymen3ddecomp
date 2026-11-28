# Static recompilation pilot

Command: `python3 tools/recomp_pilot.py`

Exit 0 on this machine. Host is Darwin arm64. Compiler is Apple clang 21.0.0 (`c++ -std=c++17`). The executable was `build/disc/SLUS_004.91`, SHA-256 `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`. Generated C and the two drivers stay under `build/recomp-pilot/`. Nothing from that directory is committed.

`python3 -m unittest tests.test_recomp_pilot` also exited 0. The synthetic case does not read the retail executable. The retail case skips when that file is absent.

## Steps

| Step | Result | What ran |
| --- | --- | --- |
| 1. Function discovery | pass | `tools/recomp_translate.py` `discover`. 1891 starts. `0x80030dac` is a start. The next start is `0x80030dbc`, so the body is 16 bytes. |
| 2. Translate the known leaf | pass | `F_80030dac` is the three stores. The store of `a3` is emitted before `return`, which is the delay slot of `jr ra`. |
| 3. Compile and execute | pass | `build/recomp-pilot/leaf_driver`, Darwin arm64. No MIPS interpreter, no JIT, no BIOS. |
| 4. Compare with the known stores | pass | Object guest address `0x80100000`, zeroed. `a1=0x3b640`, `a2=0x1f29f`, `a3=0` stores those three words. `a1=1`, `a2=2`, `a3=3` stores 1, 2, and 3. `v0` stays `0xa5a5a5a5`. Four steps, so the delay store ran. Bytes at `+0x14` and `+0x24` stay 0. |
| 5. Native body | pass | The same driver calls `call_80030dac` in `components/exe/call_80030dac.cpp`. Those three words match the generated stores. The native call does not enter `F_80030dac`. |
| 6. Larger caller | pass, with a stop | `FUN_80018c28` (`0x80018c28`, 5792 bytes) compiles and runs. See the blocker below. |

## Caller stop

With `a0` at the same object, `sp` at `0x801fff00`, and the other registers 0, the generated caller ran 38 steps and returned at `0x8001a2c4`. That address is the delay slot of the epilogue `jr`. No call ran on that input. Guest loads from the EXE image succeeded. `caller_cop=0`.

The first `jal` in the caller is at `0x80018d38`. Its target is `0x8008acac`. `tools/sdk_names.txt` names that target `rsin`. The translator treats it as a discovered start and emits `am3d_dispatch`. This pilot does not link that body. A direct probe of `0x8008acac` prints `diagnostic unresolved 0x8008acac` and leaves the function. It does not return success.

The translator's own unnamed list for this function has one site: `jalr` at `0x8001910c` (`indirect-unnamed`). The register target is not a constant, so it is not a discovered start.

## What the translator does

Delay slots are emitted before the branch or jump takes effect. The leaf run is the check: `a3` is stored.

Load delay is not modeled. A load assigns the register in that C statement, so the next statement sees the new value. In `0x80018c28` there are 325 loads. None of them is used by the instruction at the next address, and none sits in a branch delay slot. That count is only this function.

`jalr`, and `jr` through a register other than `ra`, go through a switch on the guest address, then `am3d_dispatch`. Direct `jal` also goes through `am3d_dispatch`. The pilot's dispatch prints the address and stops. The stock stub in `tools/recomp_translate.py` ignores a failed lookup. This pilot does not use that stub.

GTE ops are not executed. An unrecognized coprocessor word becomes `am3d_cop`, and the pilot treats that as a diagnostic failure. `0x80030dac` and `0x80018c28` contain no COP1, COP2, LWC, or SWC words. The text image elsewhere has opcode `0x12` 798 times, `0x32` 118 times, and `0x3a` 363 times, plus smaller COP1 counts. Those words are not this pilot.

Guest memory is a 2MB byte array. The index is `addr & 0x1fffffff`. Stores and loads are little-endian byte loops. A guest address is never cast to a host pointer. `0x80000000` and `0xa0000000` therefore share one index. The leaf object was `0x80100000`.

## Overlays

The PS-X EXE header words at `0x20`, `0x24`, `0x28`, and `0x2c` are 0. The file has one text segment: load `0x80010000`, size `0xb5800`, initial PC `0x8007f9f8`, initial SP `0x801ffff0`. The text bytes do not contain the string `overlay`. `build/disc/DATA` has 293 files. None of the names contain `OVL` or `OVER`. This pilot does not load an overlay. An overlay map is not established.

## Other recompilers

Neither candidate was imported. Both clones are under `build/vendor/` only.

`https://github.com/RetroPortingToolKit/psxrecomp` at `72b67fa9da8691b9007f660199bf833eb77a4d46`. License in that tree: PolyForm Noncommercial 1.0.0. Its README says the runtime is a recompiled BIOS kernel, bundled OpenBIOS or a retail `SCPH1001` image, and that code which is not yet native runs in a MIPS interpreter. That fails the rule against a BIOS and an interpreter in the gameplay target. Not adopted.

`https://github.com/nicoSWD/psx-recomp` was inspected because of that block, at `56ba6bf5794e360ae83022a36e329960f0707213`. License in that tree: MIT. The README says the runtime has no CPU emulator and no BIOS ROM. The translator still says an unknown address is interpreted, and the generated C calls that project's hardware runtime, including GTE helpers. It was not run on this EXE and not imported. The leaf already executed with `tools/recomp_translate.py`.

Linux and Windows were not run. The driver is C++17 and uses `stdio`, `stdlib`, `string`, and `setjmp`. The runner invokes `c++`.

## Blocker and next dependency

The first blocker is the call at `0x80018d38` to `rsin` (`0x8008acac`). A zeroed entry returns before it. A path that reaches it needs a host body for `rsin`, or an SDK stop that records the name and does not pretend the call returned. After that, the `jalr` at `0x8001910c` is still an unnamed target.

## Override table and cop2 moves

The pilot runtime looks up a native override in a table. Each row is a guest address and an existing scalar function in `components/exe`. Pointer arguments and a `// gap:` body stay out of the table. The catalog is every such function, not one address. On this path the linked rows are `rsin` (`0x8008acac`, `call_8008acac`) and `rcos` (`0x8008ad7c`, `call_8008ad7c`). The lookup walks that table. Guest addresses stay indexes into the byte array.

`am3d_cop` executes `mfc2`, `mtc2`, `cfc2`, `ctc2`, `lwc2`, `swc2`, NCLIP (cop2 opcode `0x06`, including word `0x4b400006`), and RTPS (cop2 opcode `0x01`, including word `0x4a180001`). `ctc2` and `cfc2` move any cop2 control register. A 16-bit control register is sign-extended on write. RTPS uses the rotation matrix, translation, vector 0, and the screen registers. Any other cop word stops the driver and names the word and the pc. The leaf driver checks a data-register round trip, an NCLIP result of 100, an `lwc2`/`swc2` result of -100, a control-register round trip (including sign extension of H), and an RTPS result of `SXY2` `0x00200011` with `SZ3` 1.

The same after-driver prints generated `F_8008acac` and `call_8008acac` for six angles. They match, including `0x100` to `0x61f`.

`FUN_80018c28` runs with the halfword at `0x800dd7c8` set to `0x1000` and the word at object `+0x38` set to `0x1000`, so the first `jal` is reached. Before the table and the seed file, the driver enters 1 discovered function and leaves 1 unresolved target (the `jal` at `0x80018d38` to `0x8008acac`). After the table and the seeds, it enters 8 and leaves 1. The file is `build/recomp-pilot/unresolved.txt`. Each line is the caller address, the target, and the kind (`jal`, `jalr`, or `cop`). The next build translates a `jal` or `jalr` target when that target lies in the executable and is not already a host row. It does not interpret the line.

Entered addresses: `0x80018c28`, `0x8008acac`, `0x8008ad7c`, `0x8007ab9c`, `0x8008ccdc`, `0x8007b118`, `0x8001a364`, `0x8008b98c`.

The remaining stop is the cop word `0x4a41e012` at `0x8008ba48`, inside the translated body of `0x8008b98c`. `pc` is `0x8008ba48`. `ra` is `0x80018f34`. `a0` is `0x801000a0`. `a1` is `0x801ffe30`. `a2` is `0x801ffe40`. `s1` is `0x80100000`. `sp` is `0x801ffe20`. Counts before the table: entered 1, unresolved 1. Counts after the table and the seeds: entered 8, unresolved 1.

## FUN_8007f3c8

The same guest memory runs translated `0x8007f3c8` with `0x8007e198` and `0x8007e1a8`. `a0` is `0x80100000`, `a1` is `0x80100100`, `a2` is `0x80100200`, `a3` is 1, and `sp` is `0x801fff00`. Those buffers are zero. The words at `a1` and `a1+4` are 0. The first `RTPS`, at `0x8007f47c`, reads `VXY0` 0 and `VZ0` 0 and leaves `SXY2` 0. The stored word at `a2` is 0. The function returns. That run does not append an unresolved line.

Host is Darwin arm64. Compiler is `c++ -std=c++17`. Linux and Windows were not run. No BIOS, interpreter, or JIT. The rejections of psxrecomp `72b67fa9` and psx-recomp `56ba6bf` above still stand.

Keep the native runtime plus this local translator.
