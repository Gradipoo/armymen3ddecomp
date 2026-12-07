# Static recompilation pilot

Command: `python3 tools/recomp_pilot.py`

For a disc-free compiler check, run `python3 tools/recomp_pilot.py --synthetic`.
The pilot accepts a host C++ compiler through `CXX`. The default is
`c++` on macOS and Linux. On Windows, use an x64 Visual Studio developer
shell to build with MSVC. The pilot selects `cl` when it is on PATH
and otherwise tries `clang++` with its installed Windows toolchain.
The synthetic run exercises generated code, the host leaf, and GTE checks.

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

The translator emits `am3d_cop` for every coprocessor word. The pilot runtime executes the cop2 moves, NCLIP, RTPS, MVMVA, NCS, and GPF. Any other cop word is a diagnostic failure. `0x80030dac` and `0x80018c28` contain no COP1, COP2, LWC, or SWC words. The text image elsewhere has opcode `0x12` 798 times, `0x32` 118 times, and `0x3a` 363 times, plus smaller COP1 counts. Those words are not this pilot.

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

`am3d_cop` executes `mfc2`, `mtc2`, `cfc2`, `ctc2`, `lwc2`, `swc2`, NCLIP (cop2 opcode `0x06`, including word `0x4b400006`), RTPS (cop2 opcode `0x01`, including word `0x4a180001`), MVMVA (cop2 opcode `0x12`), NCS (cop2 opcode `0x1e`, including word `0x4ac8041e`), GPF (cop2 opcode `0x3d`, including word `0x4b98003d`), GPL (cop2 opcode `0x3e`, including word `0x4ba8003e`), OP (cop2 opcode `0x0c`, including word `0x4b78000c`), and SQR (cop2 opcode `0x28`, including word `0x4aa00428`). `ctc2` and `cfc2` move any cop2 control register. A 16-bit control register is sign-extended on write. RTPS uses the rotation matrix, translation, vector 0, and the screen registers. MVMVA multiplies the matrix selected by `mx` (rotation, light, color, or the garbage matrix) by the vector selected by `v` (V0, V1, V2, or IR) and adds the translation selected by `cv` (TR, BK, or none). `sf` shifts that sum right by 12 when set. `lm` clamps IR1, IR2, and IR3 to 0..0x7fff when set, and to -0x8000..0x7fff when clear. MAC1, MAC2, and MAC3 keep the low 32 bits of the shifted sum. `cv=2` stores only the last two products of each row. The 43-bit flag bits still use the full sum, including the far color and the first product. `mx=3` uses the matrix `-R*0x10, R*0x10, IR0, RT13, RT13, RT13, RT22, RT22, RT22`. R is the low byte of RGBC. Any other cop word stops the driver and names the word and the pc. The leaf driver checks a data-register round trip, an NCLIP result of 100, an `lwc2`/`swc2` result of -100, a control-register round trip (including sign extension of H), an RTPS result of `SXY2` `0x00200011` with `SZ3` 1, and an MVMVA result of MAC1 9, MAC2 3, and MAC3 4 for word `0x4a080012`. Word `0x4a41e012` (`sf=0`, `v=3`, `cv=3`) on the same matrix and IR vector `(2, 3, 4)` leaves MAC1 `0x8000`, MAC2 `0x3000`, and MAC3 `0x4000`. Word `0x4a006412` (`lm=1`) leaves MAC1 `-1` and IR1 0. NCS multiplies vector 0 by the light matrix, saturates IR with `lm`, then multiplies that IR by the color matrix and adds background color. The color FIFO receives `MAC/16` and the `CODE` byte. The formula and the fixed inputs are in [gte-ncs.md](gte-ncs.md). Word `0x4ac8041e` on light `L11=0x2000`, `VX0=0x10`, color `LR1=0x800`, and `RBK=8` leaves MAC1 `0x18`, IR1 `0x18`, and RGB2 `0x3a000001`. The same word with a light product of `-1`, color `LR1=0x1000`, and `RBK=0x20` leaves MAC1 `0x20` because `lm=1` clamps the light IR to 0 before the color step. A final MAC of `-1` leaves IR1 0 when `lm=1` and IR1 `-1` when `lm=0` (word `0x4ac8001e`). Background `0x1000` with `sf=1` leaves MAC1 `0x1000` and RGB red `0xff`. GPF multiplies IR1, IR2, and IR3 by IR0. `sf` shifts each product right by 12 when set. `lm` clamps IR1, IR2, and IR3 the same way NCS does. MAC keeps the low 32 bits of the shifted product. The color FIFO receives `MAC/16` and the `CODE` byte. The formula and the fixed inputs are in [gte-gpf.md](gte-gpf.md). Word `0x4b98003d` (`sf=1`, `lm=0`) on IR0 `0x1000`, IR1 `0x20`, IR2 `0x10`, IR3 `0x08`, and CODE `0x3a` leaves MAC1 `0x20`, MAC2 `0x10`, MAC3 `0x08`, IR1 `0x20`, and RGB2 `0x3a000102`. The same inputs with `sf=0` (word `0x4b90003d`) leave MAC1 `0x20000` and IR1 `0x7fff`. IR0 `1` and IR1 `-1` with `lm=1` (word `0x4b90043d`) leave MAC1 `-1` and IR1 0. The same pair with `lm=0` leaves IR1 `-1`. IR0 `0x1000` and IR1 `0x1000` with `sf=1` leave MAC1 `0x1000`, IR1 `0x1000`, and RGB red `0xff`. GPL shifts the previous MAC left by `sf*12`, adds `IR * IR0`, then shifts right by `sf*12`. GPF is that command with the previous MAC treated as 0. `lm` saturates IR the same way. The formula and the fixed inputs are in [gte-gpl.md](gte-gpl.md). Word `0x4ba8003e` (`sf=1`, `lm=0`) on previous MAC1 `0x10`, MAC2 `0x08`, MAC3 `0x04`, IR0 `0x1000`, IR1 `0x20`, IR2 `0x10`, IR3 `0x08`, and CODE `0x3a` leaves MAC1 `0x30`, MAC2 `0x18`, MAC3 `0x0c`, IR1 `0x30`, and RGB2 `0x3a000103`. The same IR with MAC cleared would leave MAC1 `0x20`. Previous MAC1 `0x10`, IR0 `1`, and IR1 `2` with `sf=0` (word `0x4ba0003e`) leave MAC1 `0x12`. Previous MAC1 `0x7fff`, IR0 `0x1000`, and IR1 `1` with `sf=1` leave MAC1 `0x8000` and IR1 `0x7fff`. Previous MAC1 `-1`, IR0 `1`, and IR1 `-1` with `lm=1` (word `0x4ba0043e`) leave MAC1 `-2` and IR1 0. The same pair with `lm=0` leaves IR1 `-2`. OP crosses IR1, IR2, and IR3 with the rotation diagonal RT11, RT22, and RT33. `sf` shifts each difference right by 12 when set. `lm` saturates IR1, IR2, and IR3. MAC keeps the low 32 bits. The color FIFO stays unchanged. The formula and the fixed inputs are in [gte-op.md](gte-op.md). Word `0x4b70000c` (`sf=0`, `lm=0`) on IR `(2, 3, 4)` and diagonal `(5, 6, 7)` leaves MAC1 `3`, MAC2 `-6`, and MAC3 `3`. Word `0x4b78000c` (`sf=1`, `lm=0`) on IR `(0x1000, 0x2000, 0x3000)` and diagonal `(0x4000, 0x5000, 0x6000)` leaves MAC1 `0x3000`, MAC2 `0xffffa000`, and MAC3 `0x3000`. IR1 `0x7fff` and RT33 `0x1001` with that word leave MAC2 `0x8006` and IR2 `0x7fff`. The integer vectors with `lm=1` (word `0x4b70040c`) leave MAC2 `-6` and IR2 0. SQR squares IR1, IR2, and IR3. `sf` shifts each square right by 12 when set. `lm` saturates IR1, IR2, and IR3. MAC keeps the low 32 bits. The color FIFO stays unchanged. The formula and the fixed inputs are in [gte-sqr.md](gte-sqr.md). Word `0x4aa00428` (`sf=0`, `lm=1`) on IR `(2, 3, 4)` leaves MAC1 `4`, MAC2 `9`, MAC3 `16`, and IR1 `4`. Word `0x4aa80428` (`sf=1`, `lm=1`) on IR `(0x1000, 0x800, 0x400)` leaves MAC1 `0x1000`, MAC2 `0x400`, and MAC3 `0x100`. IR1 `0x100` with `sf=0` leaves MAC1 `0x10000` and IR1 `0x7fff`. IR1 `-2` with `lm=1` leaves MAC1 `4` and IR1 `4`.

The same after-driver prints generated `F_8008acac` and `call_8008acac` for six angles. They match, including `0x100` to `0x61f`.

`FUN_80018c28` runs with the halfword at `0x800dd7c8` set to `0x1000` and the word at object `+0x38` set to `0x1000`, so the first `jal` is reached. Before the table and the seed file, the driver enters 1 discovered function and leaves 1 unresolved target (the `jal` at `0x80018d38` to `0x8008acac`). After the table and the seeds, it enters 9 and leaves 0. The caller returns at `0x8001a2c4`. There is no remaining stop word. The file is `build/recomp-pilot/unresolved.txt`. Each line is the caller address, the target, and the kind (`jal`, `jalr`, or `cop`). The next build translates a `jal` or `jalr` target when that target lies in the executable and is not already a host row. It does not interpret the line. The final run appends nothing.

Entered addresses: `0x80018c28`, `0x8008acac`, `0x8008ad7c`, `0x8007ab9c`, `0x8008ccdc`, `0x8007b118`, `0x8001a364`, `0x8008b98c`, `0x800272a4`.

`pc` at the return is `0x8001a2c4`. `ra` is `0x80000000`. `a0` is 0. `a1` is `0xffffff9f`. `a2` is `0x000000ec`. `v0` is `0xffffff9f`. `v1` is `0x000000ec`. `sp` is `0x801fff00`. Counts before the table: entered 1, unresolved 1. Counts after the table and the seeds: entered 9, unresolved 0. The lines written while seeding are:

```
0x80018d38 0x8008acac jal
0x80018eec 0x8007ab9c jal
0x8007abd4 0x8008ccdc jal
0x80018f00 0x8007b118 jal
0x80018f0c 0x8001a364 jal
0x80018f2c 0x8008b98c jal
0x80018f58 0x800272a4 jal
```

## FUN_8007f3c8

The same guest memory runs translated `0x8007f3c8` with `0x8007e198` and `0x8007e1a8`. `a0` is `0x80100000`, `a1` is `0x80100100`, `a2` is `0x80100200`, `a3` is 1, and `sp` is `0x801fff00`. Those buffers are zero. The words at `a1` and `a1+4` are 0. The first `RTPS`, at `0x8007f47c`, reads `VXY0` 0 and `VZ0` 0 and leaves `SXY2` 0. The stored word at `a2` is 0. The function returns. It does not reach the `MVMVA` at `0x8007f4cc`. That run does not append an unresolved line.

Host is Darwin arm64. Compiler is `c++ -std=c++17`. Linux and Windows were not run. No BIOS, interpreter, or JIT. The rejections of psxrecomp `72b67fa9` and psx-recomp `56ba6bf` above still stand.

## Greensarge model words

The same driver runs `0x8007f3c8` twice on the mapped executable. `a1` is the model plus `0x18`. `a2` is `0x1f800000`. `a3` is the word at the model plus 8, read from the image: `0x32` at `0x8006946c` and `0x24` at `0x8006d530`.

At `0x8002196c` and `0x80021da4`, `a0` is `addiu a0, sp, 0x20`. The register is `sp`. The first `RTPS` reads that record. `ctc2` copies the eight words at `a0` into the rotation matrix and the translation before `RTPS` at `0x8007f47c`. `a0` is `sp+0x20` (`0x801fff20` in this run), not 0. The executable image does not hold that stack record, so the eight words are 0.

The rotation matrix, the translation, and the screen offset (`OFX` and `OFY`) were 0 on both models. The first vertex words are `0xfffeffd5` / `0x00000002` and `0xffff0018` / `0x0000fffe`. Passes 0, 2, and 3 left `SXY2` 0. The words stored at `0x1f800000`, `0x1f800010`, and `0x1f800018` are those same zeros. Both calls return (`rtps` 50 and 36). There is no cop stop.

Those screen words are not the greensarge values. The pilot passes the three words to `nclip_mac0` and `follow_blez`. That result is not the retail branch at `0x8006f7f0`.

Scratchpad stores use a 1KB buffer at `0x1f800000` only while this screen driver runs. The camera caller leaves that buffer off.

Keep the native runtime plus this local translator.

## Greensarge MulMatrix

`jal` `0x8007acfc` is `MulMatrix`. `a0` is set by `addu a0, s1, zero` at `0x8007acf8`. `s1` is the caller's matrix, saved by `addu s1, a0, zero` at `0x8007acb8`. `a1` is set by `addu a1, s0, zero` at `0x8007ad00`. `s0` is set by `addiu s0, sp, 0x18` at `0x8007acc8`, so `a1` is `FUN_8007acb0`'s `sp+0x18`. That is the matrix `RotMatrix` (`0x8008c7bc`) writes. `MulMatrix` does not read `a2`.

`RotMatrix` reads the halfwords at `sp+0x10`. `FUN_8007acb0` builds them from its `a1`, `a2`, and `a3`, each masked to 16 bits and shifted right by 4. The sine and cosine words are the table at `0x800b85b8`.

The first greensarge call is `jal` `0x80021854`. `addiu` at `0x80021844` sets `a1` to `0x5000`. `addu` at `0x80021848` sets `a2` to 0. `lhu` at `0x80021850` sets `a3` from `0x8009f364`, whose halfword in this executable is 0. The angles are `0x500`, 0, 0. The left matrix is the `FUN_8007abf8` halfwords `0x1000`, 0, 0, 0, `0xa00`, 0, 0, 0, `0x1000`.

The second greensarge call is `jal` `0x80021cac`. `addiu` at `0x80021c40` sets `s1` to `0x8009f310`. `lhu` at `0x80021ca0`, `0x80021ca4`, and `0x80021ca8` read `0x8009f318`, `0x8009f31c`, and `0x8009f320`. Those three halfwords are 0. `FUN_8007abf8` writes the same left matrix again before this call. `FUN_8007af74` then calls `ScaleMatrix` with `0xaaa`, `0xaaa`, `0xaaa`.

Translated `FUN_8007acb0`, `RotMatrix`, `MulMatrix`, `FUN_8007af74`, and `ScaleMatrix` ran in `build/recomp-pilot/matrix`. No BIOS, interpreter, or JIT.

| Call | Five words |
| --- | --- |
| First, after `MulMatrix` | `0x00001000`, `0x00000000`, `0xf6c3fc2c`, `0x0ec80000`, `0xfffff9e1` |
| Second, after `ScaleMatrix` | `0x00000aaa`, `0x00000000`, `0x000006aa`, `0x00000000`, `0x00000aaa` |

## Seeded matrix, same `FUN_8007f3c8`

The same driver runs `0x8007f3c8` again. The eight words sit at `a0` (`sp+0x20`, `0x801fff20`) before the call. The vertices stay the executable bytes. `a1` is the model plus `0x18`. `a2` is `0x1f800000`. `a3` is the word at the model plus 8.

| Call | Model | Count | Five rotation words | Translation |
| --- | --- | --- | --- | --- |
| First | `0x8006946c` | `0x32` | `0x00001000`, `0x00000000`, `0xf6c3fc2c`, `0x0ec80000`, `0xfffff9e1` | `0`, `0`, `0x200` |
| Second | `0x8006d530` | `0x24` | `0x00000aaa`, `0x00000000`, `0x000006aa`, `0x00000000`, `0x00000aaa` | `0`, `0`, `0x200` |

`ctc2` copies those eight words into the rotation matrix and the translation. At the first `RTPS` the control registers are `c0=0x00001000`, `c4=0xfffff9e1`, `c7=0x00000200` on the first model and `c0=0x00000aaa`, `c4=0x00000aaa`, `c7=0x00000200` on the second. `rot0=0` and `tr0=0`. This is not a zero matrix.

The body reads `H`, `OFX`, and `OFY` with `cfc2`. It does not `ctc2` them. The registers RTPS uses are the values still in the cop2 control file at that instruction: `H` `0`, `OFX` `0`, `OFY` `0` on both models.

`SXY2` after passes 0, 2, and 3 is `0`, `0`, `0` for `0x8006946c` and `0`, `0`, `0` for `0x8006d530`. Both calls return (`rtps` 50 and 36). There is no cop stop.

`H` is 0, so those screen words are still not the greensarge values. `tools/render_nclip.py` was not run. `MAC0` is not stated. This is the seeded matrix, not a retail frame.

## Seeded H

`docs/research/re/nclip-h-value.md` records the only `SetGeomScreen` argument. The delay of `jal` `0x800253f4` writes the constant `0x200`. This run writes that constant to cop2 control register 26 before `FUN_8007f3c8`. Registers 24 and 25 are the `OFX` and `OFY` values in `docs/research/re/nclip-screen-regs.md`. The function reads those three registers with `cfc2` and does not `ctc2` them. The eight matrix words are the seeded matrix above. Vertices stay the executable bytes. `a1` is the model plus `0x18`. `a2` is `0x1f800000`.

| Call | Model | Count | OFX | OFY | H | SXY2 pass 0 | SXY2 pass 2 | SXY2 pass 3 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| First | `0x8006946c` | `0x32` | `0x00800000` | `0x00d20000` | `0x200` | `0x00d00054` | `0x00d3006c` | `0x00d4006e` |
| Second | `0x8006d530` | `0x24` | `0x00c80000` | `0x00db0000` | `0x200` | `0x00d900d7` | `0x00d900c5` | `0x00db00c5` |

At the first `RTPS`, `H` is `0x200` and the offsets are the values in that row. `rot0=0` and `tr0=0`. The first vertex words stay `0xfffeffd5` / `0x00000002` and `0xffff0018` / `0x0000fffe`. The scratch words at `0x1f800000`, `0x1f800010`, and `0x1f800018` match those `SXY2` results. Both calls return (`rtps` 50 and 36). There is no cop stop.

`nclip_mac0` takes pass 3, pass 2, and pass 0 as `SXY0`, `SXY1`, and `SXY2`. This is the seeded setup, not a retail frame.

| Model | MAC0 | `blez` at `0x8006f7f0` |
| --- | --- | --- |
| `0x8006946c` | -18 | taken |
| `0x8006d530` | 36 | not taken |

## FUN_800216e0

Translated `FUN_800216e0` ran once on the retail capture. This fixture is not original initialization. No rotation matrix was written by the driver. Cop2 stays the zero file because the run does not reach a cop instruction.

`a0` is `0x80139078`. `sp` starts at the executable initial stack `0x801ffff0`. `ra` is `0x80000000`. The other registers start at 0. `lw` at `0x80021728` is `lw v0, 0(a0)`, so the driver stores `0x8013a48c` at `0x80139078`. The 64 captured words are stored at `0x8013a48c`. Executable addresses are the mapped image of `build/disc/SLUS_004.91`. No other guest bytes are marked readable.

The image word at `0x800a8468` is 0, so `v0` is 0 after `lw` at `0x800216e4`. `lw` at `0x80021718` then addresses `0xc0`. Those four bytes are not in the executable and not in the capture. The run stops there and does not read them. It does not reach `bne` at `0x80021720` or the load at `0x80021728`. It does not return.

Entered 1: `0x800216e0`. At the stop, `pc` is `0x80021718`, `sp` is `0x801fff48`, and `a0` is still `0x80139078`. The override table is linked (6 rows) and no override runs. The appended line in `build/recomp-pilot/unresolved.txt` is `0x80021718 0x000000c0 lw`.

## FUN_800216e0 with the global window

The same call ran again with the words from `docs/research/re/submit-global-capture.md`. This fixture is not original initialization. No rotation matrix was written by the driver.

Planted RAM is the executable image, the 64 words at `0x8013a48c`, eight words at `0x80139078` (`0x8013a48c`, `0x00580270`, `0x00080028`, `0x001d0000`, `0xb1860000`, `0x0040026c`, `0x00080018`, `0x00190005`), the word `0x80137e2c` at `0x800a8468`, and the sixteen captured words at `0x80137e2c`. `a0` is `0x80139078`. `sp` starts at `0x801ffff0`. `ra` is `0x80000000`. The other registers start at 0. Cop2 stays the zero file.

`lw` at `0x800216e4` reads `0x800a8468`, so `v0` is `0x80137e2c`. `lw` at `0x80021718` then addresses `0x80137eec`. Those four bytes are outside the planted window. The run stops there and does not read them. It does not reach `bne` at `0x80021720` or the load at `0x80021728`. It does not return.

Entered 1: `0x800216e0`. At the stop, `pc` is `0x80021718`, `sp` is `0x801fff48`, and `a0` is still `0x80139078`. The override table is linked (6 rows) and no override runs. The line in `build/recomp-pilot/unresolved.txt` is `0x80021718 0x80137eec lw`.

## FUN_800216e0 with the 80-word window

The same call ran again with the eighty `global_ptr_words` from `build/research/behavior/submit-global-capture-80.jsonl`. The note still supplies `a0`, the word at `0x800a8468`, and the first sixteen words. This fixture is not original initialization. No rotation matrix was written by the driver.

Planted RAM is the executable image, the 64 words at `0x8013a48c`, eight words at `0x80139078` (`0x8013a48c`, `0x00580270`, `0x00080028`, `0x001d0000`, `0xb1860000`, `0x0040026c`, `0x00080018`, `0x00190005`), the word `0x80137e2c` at `0x800a8468`, and the eighty captured words at `0x80137e2c`. `a0` is `0x80139078`. `sp` starts at `0x801ffff0`. `ra` is `0x80000000`. The other registers start at 0. Cop2 stays the zero file.

`lw` at `0x800216e4` reads `0x800a8468`, so `v0` is `0x80137e2c`. `lw` at `0x80021718` reads offset `0xc0`. That word is `0x00000000`, inside the eighty-word window. `bne` at `0x80021720` is not taken. `lw` at `0x80021728` reads `0(a0)` and gets `0x8013a48c`. `lw` at `0x80021730` reads offset `0x1c` of that pointer and gets `0x80139f54`. `beq` at `0x80021738` is not taken. `lw` at `0x80021740` then addresses `0x80139f54 + 0x1b8`, which is `0x8013a10c`. Those four bytes are not in the executable and not in the planted windows. The run stops there and does not read them. It does not reach `beq` at `0x80021748`. It does not return.

Entered 1: `0x800216e0`. At the stop, `pc` is `0x80021740`, `sp` is `0x801fff48`, `a0` is still `0x80139078`, and `v0` is `0x80139f54`. The override table is linked (6 rows) and no override runs. The line in `build/recomp-pilot/unresolved.txt` is `0x80021740 0x8013a10c lw`.

## FUN_800216e0 with the actor window

The same call ran again with the 128 `extra_words` from `build/research/behavior/submit-actor-capture.jsonl` at `0x80139f54`. The earlier fixture stays: the executable image, eight words at `0x80139078`, 64 words at `0x8013a48c`, the word `0x80137e2c` at `0x800a8468`, and the eighty words at `0x80137e2c`. This fixture is not original initialization. No rotation matrix was written by the driver.

`lw` at `0x80021740` reads actor `+0x1b8` (`0x8013a10c`). That word is `0x00000000`, inside the 128-word window. It is not a separate object. `beq` at `0x80021748` is taken because the loaded word is 0. `lw` at `0x8002177c` then addresses `sp+0x70`, which is `0x801fffb8`. The store at `0x8002173c` wrote the actor pointer there. A store does not mark those bytes readable. They are not in the executable and not in the planted windows. The run stops there and does not read them. It does not return.

Entered 1: `0x800216e0`. At the stop, `pc` is `0x8002177c`, `sp` is `0x801fff48`, `a0` is still `0x80139078`, and `v0` is `0x80139f54`. The override table is linked (6 rows) and no override runs. The line in `build/recomp-pilot/unresolved.txt` is `0x8002177c 0x801fffb8 lw`.

The store at `0x8002173c` had written that stack slot. A store did not mark the bytes readable, so the reload was treated as uncovered. Stores now mark the written bytes. The same fixture then enters `SetColorMatrix` at `0x8008c46c`.

`SetColorMatrix` is 48 bytes. It loads five words at `a0+0` through `a0+16` and `ctc2`s them to cop2 control registers 16 through 20. `a0` is `sp+0x40` (`0x801fff88`). The caller fills that record with halfword stores. The word at `a0+16` includes two bytes the halfword stores never write. The load stops on the first of those bytes, `0x801fff9a`. That is a missing stack byte, not a bad `SetColorMatrix` boundary. Entered 2: `0x800216e0`, `0x8008c46c`. The function still does not return. A full retail RAM image is the next fixture. Do not invent that byte.

## FUN_800216e0 on the full RAM image

Translated `FUN_800216e0` ran once on `build/research/behavior/submit-full/ram.bin`. The file is 2097152 bytes, the main RAM mirror from `0x80000000`. Every byte of that image is marked covered. No small window is planted on top of it. This fixture is not original initialization. The executable image is not copied over the capture.

`regs.json` supplies the named general-purpose registers and cop2 data registers 0 through 31 and control registers 0 through 31. `pc` is `0x800216e0`. `a0` is `0x80139078`. `sp` starts at `0x80010b4c`. `ra` is `0x80035f68`. PCSX names the frame pointer `s8`, not `fp`. That value is `0x800a0000` and is loaded as `fp`. The file has no `hi` and no `lo`. Those two are not set to 0. Scratchpad `0x1f800000` is not in the image. A scratchpad access stops and is not read as zero. An address outside the 2MB mirror stops the same way. `0x801fff9a` does not recur.

`addiu` at `0x800216e8` subtracts `0xa8` from `sp`, so `sp` is `0x80010aa4`. `sw` at `0x800216ec` stores `ra` at `0x80010b48`. That word is `0x80035f68`. It is the saved return address, not a GPU primitive. With `fp` loaded, the spill at `0x800216f0` runs. The function reaches `SetColorMatrix`, `RotMatrix`, `MulMatrix`, `SetGeomOffset`, and `FUN_8007f3c8`. `swc2` at `0x8007f48c` stores into scratchpad `0x1f800000` and stops. No GPU primitive is stored.

Entered 17: `0x800216e0`, `0x8008c46c`, `0x8007abf8`, `0x8007acb0`, `0x8008c7bc`, `0x8008bfcc`, `0x8007b128`, `0x8007e130`, `0x8008c4dc`, `0x8007afa0`, `0x8008b87c`, `0x8008b98c`, `0x8008c43c`, `0x8006444c`, `0x8007f3c8`, `0x8007e198`, `0x8007e1a8`. The function does not return. At the stop, `pc` is `0x8007f48c` and `sp` is `0x80010aa4`. The line in `build/recomp-pilot/unresolved.txt` is `0x8007f48c 0x1f800000 scratch`.

## Scratchpad

`0x1f800000` through `0x1f8003ff` is scratchpad, including the KSEG0 and KSEG1 aliases. The physical mask is `addr & 0x1fffffff`. Byte, halfword, and word loads and stores use it, and so do `lwc2` and `swc2`. A misaligned access or an access that runs past `0x1f800400` fails. It does not wrap. That check is separate from the 2 MiB cover map.

A store into a valid scratchpad address succeeds even when those bytes were never read. It marks the written bytes known. A load of a byte that was neither captured nor written stops on the first unknown byte and does not write a zero there. Captured bytes, bytes written during the run, and unknown bytes stay distinct. The screen driver still clears its scratch buffer. That clear is not retail scratch and does not mark the bytes known.

The retail dump is the 1024 bytes from `PCSX.getScratchPtr`. Those bytes are marked captured. The full-image run does not zero-fill scratch and call that the retail state.

## FUN_800216e0 after the scratchpad dump

The same call ran again with that dump. `swc2` at `0x8007f48c` stores into `0x1f800000` and continues. The image seed cap is 160 so the command stubs from `0x8006f2a8` are translated until the stop is not a call.

Entered 43. 22 calls return. `FUN_800216e0` does not return. The stop is `NCS` at `0x8006f860` (`0x4ac8041e`, opcode `0x1e`). `sp` is `0x80010a6c`. There are 287 stores. The first is the saved return address at `0x80010b48`. The last is scratch `0x1f8003ff`. No GPU primitive is stored. The line in `build/recomp-pilot/unresolved.txt` is `0x8006f860 0x4ac8041e cop`.

`step image pass entered=43 returned=0 stop=cop why=unsupported-cop target=0x4ac8041e pc=0x8006f860 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010a6c stores=287 store=0x80010b48 last=0x1f8003ff scratch=1 back=22 bug=0 fixture=ram`

## FUN_800216e0 after NCS

`am3d_cop` now executes that NCS word. The same full image ran again. RAM and scratch were not recaptured. HI and LO were not chased.

Entered 54. 735 calls return. `FUN_800216e0` does not return. The stop is outside the 2MB image at `0x80022388`. The instruction is `lw` (`0x8d030200`), `0x200(t0)`. `lw` at `0x80022380` loaded `t0` from `sp+0x70`. The address is `0x01010d00`. `sp` is `0x80010aa4`. There are 2384 stores. The first is the saved return address at `0x80010b48`. The last is `0x800e18bc`. No store writes the GPU data port `0x1f801810` or the control port `0x1f801814`. No GPU primitive packet is stored. The line in `build/recomp-pilot/unresolved.txt` is `0x80022388 0x01010d00 outside`.

`step image pass entered=54 returned=0 stop=outside why=outside target=0x01010d00 pc=0x80022388 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010aa4 stores=2384 store=0x80010b48 last=0x800e18bc scratch=1 back=735 bug=0 fixture=ram`

The retail image word at `0x8013a4a8` is actor `0x80139f54`. `sw` at `0x8002173c` stores that word at `sp+0x70`. `lw` at `0x80022380` reloads it, then `lw` at `0x80022388` reads offset `0x200`. Actor `0x80139f54 + 0x200` is inside the image and the word there is 0. The reloaded pointer is `0x01010b00`. Do not map `0x01010d00`.

Stores whose bytes cover `0x80010b14`, from the actor word until it changes:

| pc | width | value | word after | source |
| --- | --- | --- | --- | --- |
| `0x8002173c` | 4 | `0x80139f54` | `0x80139f54` | `v0` |
| `0x8008ac80` | 1 | `0x00000001` | `0x01139f54` | `v0` |

`sw` at `0x8002173c` is `sw v0, 112(sp)`. `sp` is `0x80010aa4`. `v0` is the actor. `sb` at `0x8008ac80` is `sb v0, 3(a0)` in `SetDrawTPage` (`0x8008ac7c`). `v0` is 1. `a0` is `0x80010b14`. `ra` is `0x800220a8`. The byte is the packet length. `sp` is still `0x80010aa4`. The address is aligned. This is an original store. No shared store rule was changed.

One later store writes the pointer the reload sees. `sw` at `0x800220bc` is `sw v1, 20(s0)`. Width 4. Value `0x01010b00`. `s0` is `0x80010b00`, so the address is the same slot. `v1` is the packet tag: the length byte from the `sb`, then `and` with `s6` at `0x800220b0`, `and` of the ordering-table word with `s4` at `0x800220b4`, and `or` at `0x800220b8`. The low 24 bits are `s0`.

`s0` is the return of `jal` `0x8007c2a8` at `0x80021fac`, copied by `addu s0, v0, zero` at `0x80021fb4`. The pilot calls `call_8007c2a8`, which returns `a0`. The original `lw` at `0x8007c2ac` reads `0x800e18bc`. The image word there is `0x800f1414`. The next gap is that return. Do not patch the slot back to `0x80139f54`.

## FUN_800216e0 after the load return

A host body that only returns its parameter does not replace an original `lui`, `lw` into `v0`, `jr ra`, `nop`. The lead size is 16 bytes. The translator runs that load against the fixture. `0x8007c2a8` is that shape. `call_8007c2a8` still returns its argument. The image word `0x800f1414` is not planted. The same rule covers the other functions of this shape, including `0x8007e198`, `0x8007e1a8`, `0x800644d4`, `0x800644f0`, and `0x80064518`.

The same full image ran again. RAM and scratch were not recaptured. `0x80010b14` was not patched.

`F_8007c2a8` is in the translated switch. It is not an override. `lui` at `0x8007c2a8` sets `v0` to `0x800e0000`. `lw` at `0x8007c2ac` reads `0x800e18bc`. At the later `jal` of `SetDrawTPage` (`0x8008ac7c`), `s0` is `0x800f1414`. `sw` at `0x8002173c` is the only store that covers `0x80010b14`. It writes actor `0x80139f54`. That word is still `0x80139f54` when `lw` at `0x80022380` runs.

Entered 54. 736 calls return. `FUN_800216e0` returns. `jr` at `0x80022540` uses the delay slot at `0x80022544`, which adds `0xa8` to `sp`. `sp` is `0x80010b4c` again. `ra` is `0x80035f68`, the return into `FUN_80035e8c`. There are 2384 stores. The first is the saved return address at `0x80010b48`. The last is `0x800e18bc`. No store writes the GPU data port `0x1f801810` or the control port `0x1f801814`. No GPU primitive packet is stored. The final run does not stop, so it appends no line. `0x80022388 0x01010d00 outside` is absent.

`step image pass entered=54 returned=1 stop=none why=none target=0x00000000 pc=0x80022544 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b4c stores=2384 store=0x80010b48 last=0x800e18bc scratch=1 back=736 bug=0 gpu_data=0 gpu_ctrl=0 reload_seen=1 reload=0x80139f54 fixture=ram`

The next gap is the caller. This run does not enter `0x80035f68`.

## FUN_800216e0 continued at the caller

After `FUN_800216e0` returns, the same CPU and the same RAM continue at `ra`. The caller is not started again at `0x80035e8c`. RAM and scratch were not recaptured. `0x80024984` was not written into a stack slot.

`jr` at `0x80022540` still uses the delay slot at `0x80022544`. `sp` is `0x80010b4c` and `ra` is `0x80035f68`. The translated tail of `FUN_80035e8c` then runs:

`lw` at `0x80035f68` loads `ra` from `76(sp)`. `lw` at `0x80035f6c` loads `s2` from `72(sp)`. `lw` at `0x80035f70` loads `s1` from `68(sp)`. `lw` at `0x80035f74` loads `s0` from `64(sp)`. `jr` at `0x80035f78` uses the delay slot at `0x80035f7c`, which adds 80 to `sp`. `sp` is `0x80010b9c`. The live word at `76(sp)` is `0x80024984`. That is the image word. The run did not change it.

Execution enters `0x80024984`, inside `FUN_80023c18`. `jal` at `0x80024a50` enters `0x8007c17c`. `jal` at `0x8007c184` enters `DrawSync` (`0x800865c8`). `jalr` at `0x80086618` enters `0x800889c0`. `jal` at `0x800889d0` enters `0x80088afc`. `jal` at `0x80088b04` enters `VSync` (`0x8008549c`).

Entered 61. 737 calls return. `VSync` does not return. `lui` at `0x8008549c` and `lw` at `0x800854a0` load `v0` from `0x800b63f0`. The image word there is `0x1f801814`, the GPU control port. `lw` at `0x800854bc` reads `0(v0)` and stops outside the 2MB mirror. `sp` is `0x80010b14`. There are 2393 stores. The first is the saved return address at `0x80010b48`. The last is `0x80010b2c`. No store writes the GPU data port `0x1f801810` or the control port `0x1f801814`. No GPU primitive packet is stored. The line in `build/recomp-pilot/unresolved.txt` is `0x800854bc 0x1f801814 outside`.

`step image pass entered=61 returned=1 stop=outside why=outside target=0x1f801814 pc=0x800854bc planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b14 stores=2393 store=0x80010b48 last=0x80010b2c scratch=1 back=737 bug=0 gpu_data=0 gpu_ctrl=0 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 fixture=ram`

The entered addresses add `0x80035f68`, `0x80024984`, `0x8007c17c`, `0x800865c8`, `0x800889c0`, `0x80088afc`, and `0x8008549c` after the previous 54. `0x80035e8c` is not one of them.

The next gap is that GPU control port load. Do not map `0x1f801814` as a one-word exception. The data port `0x1f801810` was not read or stored.

## VSync ports

The hardware page `0x1f801000` through `0x1f801fff` is I/O. [vsync-ports.md](vsync-ports.md) records the two registers this wait reads. RAM and scratch were not recaptured.

`lw` at `0x800854bc` reads GPU status. The word is `0x80000000`, GPUSTAT bit 31 set (odd field). Bit 22 stays clear. `bne` at `0x800854d8` does not test that word. The call at `0x80088b04` passes `a0` -1, so the field compare at `0x8008557c` is not reached.

`lw` at `0x800854c0` and `lw` at `0x800854d0` both read timer 1. The host stand-in returns 0 for both, so `bne` at `0x800854d8` falls through to `0x800854e0`. The stand-in then holds 1. `timer_reads=2`.

`jr` at `0x8008560c` returns. `v0` is the image word at `0x800b7528` (`0x00000db3`). `addiu` at `0x80088b0c` adds `0xf0`. `sw` at `0x80088b14` writes that sum at `0x800b7704`. `sw` at `0x80088b1c` writes 0 at `0x800b7708`. `0x80088afc` returns. `beq` at `0x80088a0c` is taken because the image words at `0x800b76f0` and `0x800b76f4` are both `0x20`. `lw` at `0x80088a30` loads `0x1f8010a8` from `0x800b76dc`. `lw` at `0x80088a38` reads that address and stops. The load is not returned as 0.

Entered 61. 739 calls return. `VSync` returned. `FUN_800216e0` had already returned. `sp` is `0x80010b54`. There are 2396 stores. The first is still the saved return address at `0x80010b48`. The last is `0x800b7708`. No store writes the GPU data port `0x1f801810` or the control port `0x1f801814`. The line in `build/recomp-pilot/unresolved.txt` is `0x80088a38 0x1f8010a8 lw`. `0x800854bc 0x1f801814 outside` is absent.

`step image pass entered=61 returned=1 stop=lw why=unimplemented target=0x1f8010a8 pc=0x80088a38 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b54 stores=2396 store=0x80010b48 last=0x800b7708 scratch=1 back=739 bug=0 gpu_data=0 gpu_ctrl=0 timer_reads=2 timer=0x00000001 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 fixture=ram`

The entered addresses are the same 61. The two new returns are `0x8008549c` and `0x80088afc`. `0x800889c0` does not return.

The next gap is that GPU DMA channel control load, `0x1f8010a8`. The following `and` keeps bit 24. Do not map the address as a one-word exception. The data port `0x1f801810` was not stored.

## DMA2 channel control

[vsync-ports.md](vsync-ports.md) records DMA2 CHCR at `0x1f8010a8`. RAM and scratch were not recaptured.

`lw` at `0x80088a38` reads that register. The word is 0. Bit 24, the published start/busy flag, is clear because no store started a transfer. `bne` at `0x80088a44` is not taken. The busy loop exited.

`lw` at `0x80088a58` reads GPU status again. `and` at `0x80088a60` keeps `0x04000000`, bit 26. That published bit is ready to receive a command word. The stand-in is only bit 31, so the bit is clear. `beq` at `0x80088a64` is taken and returns to `0x80088a1c`. The status word is not changed. There is no command FIFO.

`jal` at `0x80088a1c` enters `0x80088b30`. That function calls `VSync`. The call returns 0, the two tests run again, and `VSync` is called until the timer stand-in stops. `timer_reads=8` and `timer=0x00000004`. The stop is `lw` at `0x800854c0` of `0x1f801110`, `why=timer-cap`.

Entered 62. 745 calls return. `VSync` had already returned once, then the ready check called it again. `FUN_800216e0` had already returned. `sp` is `0x80010b0c`. There are 2418 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b24`. No store writes the GPU data port `0x1f801810` or the control port `0x1f801814`. CHCR stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x800854c0 0x1f801110 lw`. `0x80088a38 0x1f8010a8 lw` is absent.

`step image pass entered=62 returned=1 stop=lw why=timer-cap target=0x1f801110 pc=0x800854c0 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b0c stores=2418 store=0x80010b48 last=0x80010b24 scratch=1 back=745 bug=0 gpu_data=0 gpu_ctrl=0 timer_reads=8 timer=0x00000004 chcr=0x00000000 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 fixture=ram`

The entered addresses add `0x80088b30` after the previous 61. `0x800889c0` does not return.

The next gap is GPU status bit 26. It stays clear, so the ready check does not fall through. Do not invent a command FIFO. The data port `0x1f801810` was not stored.

## GPU command ready

[vsync-ports.md](vsync-ports.md) records GPU status bit 26. RAM and scratch were not recaptured. The status word is a host stand-in, `0x84000000`, not a retail capture. Bit 31 stays set. Bit 26 is set because no command has been stored. A store to `0x1f801814` still does not change the word and is not decoded as a command.

`lw` at `0x80088a58` reads that word. `and` at `0x80088a60` keeps `0x04000000`. The result is not 0, so `beq` at `0x80088a64` falls through. The delay slot writes 0 to `v0`. `j` at `0x80088a6c` reaches the epilogue at `0x80088aec`. `FUN_800889c0` returns. `DrawSync` returns. `FUN_8007c17c` returns. `0x80088b30` is not entered. `timer_reads=2`.

The image word at `0x8007f9a8` is 0, so `beqz` at `0x80024a64` goes to `0x80024ccc`. `jal` at `0x80024f08` enters `FUN_8007d40c` with `a0` 3. The record is `0x800e1940 + 3 * 0x14`, which is `0x800e197c`. That word is 0, so `bnez` at `0x8007d448` is not taken. `jal` at `0x8007d450` and `jal` at `0x8007d45c` call `FUN_8007d234`. The pilot uses the host body `call_8007d234`, which returns 0. `beq` at `0x8007d464` branches back to `0x8007d45c` while the two returns match. They stay 0. The step cap stops at `0x8007d460`.

The original load in `FUN_8007d234`, for `a0` 3, reads `0x800e1980`. The image word is `0x00000cb2`. This loop does not store that address. Both samples would still match. `sw` at `0x8007ccb4` in `FUN_8007cc18` adds 1 there when `0x800e197c` is 0. That function did not run. There is no interrupt between the two samples.

Entered 63. 243476 calls return. `FUN_800216e0` had already returned. `VSync` had already returned once. `sp` is `0x80010b7c`. There are 2399 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b8c`. No store writes the GPU data port `0x1f801810` or the control port `0x1f801814`. CHCR stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x8007d460 0x8007d460 step-limit`. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=63 returned=1 stop=step-limit why=fail target=0x8007d460 pc=0x8007d460 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b7c stores=2399 store=0x80010b48 last=0x80010b8c scratch=1 back=243476 bug=0 gpu_data=0 gpu_ctrl=0 timer_reads=2 timer=0x00000001 chcr=0x00000000 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 fixture=ram`

The entered addresses drop `0x80088b30` and add `0x8007d40c` and `0x8007d234` after the previous 62. `0x800889c0` returns.

The next gap is counter 3 at `0x800e1980`. Both samples match, so the wait at `0x8007d464` does not fall through. Do not treat the host return of 0 as that word. The data port `0x1f801810` was not stored.

## Counter 3 and the VSync callback

RAM and scratch were not recaptured. `FUN_8007d234` is translated. The host body that returns 0 stays out of the override table. For `a0` 3, `sltiu` at `0x8007d248` is true and `sltiu` at `0x8007d274` is false, so `beq` at `0x8007d278` is taken. The delay slot copies the word at `0x800e1980` into `v0`. The image word is `0x00000cb2`. `GetRCnt` is not called on this path.

`VSyncCallback` at `0x8008575c` does not store the pointer. `lw` at `0x80085764` loads `0x800b74e8`. That word is `0x800b74c8`. `lw` at `0x80085770` loads offset `0x14`, which is `0x80085f20`, and `jalr` calls it with `a0` 4. The callee's base is `0x800b7508`. Index 4 is the slot `0x800b7518`. The retail word there is `0x8007cc18`.

The loop head at `0x8007d45c` is the second sample. The first sample is already in `s0`. One call of the original `FUN_8007cc18` runs there, before the delay slot sets `a0`. The gate at `0x800e197c` is 0, so `sw` at `0x8007ccb4` adds 1 to `0x800e1980`. `jalr` at `0x8007cd4c` then calls the word at `0x800e19ac`, which is `0x80022c1c`, with `a0` `0x00000cb3` and `a1` `0x11`. `jal` at `0x80022c38` enters `FUN_8006ed3c`. `mfc0` at `0x8006ed44` reads COP0 register 14 and stops. The callback does not return.

`beq` at `0x8007d464` does not run again. The wait does not fall through. A later identical sample would stop after 4 repeats. This run does not reach that cap, and it does not reach the million-step cap.

Entered 66. 743 calls return. `FUN_800216e0` had already returned. `VSync` had already returned once. `sp` is `0x80010b1c`. There are 2414 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b4c`. No store writes the GPU data port `0x1f801810` or the control port `0x1f801814`. CHCR stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x8006ed44 0x00000000 mfc0`. `0x8007d460 0x8007d460 step-limit` is absent.

`step image pass entered=66 returned=1 stop=mfc0 why=fail target=0x00000000 pc=0x8006ed44 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b1c stores=2414 store=0x80010b48 last=0x80010b4c scratch=1 back=743 bug=0 gpu_data=0 gpu_ctrl=0 timer_reads=2 timer=0x00000001 chcr=0x00000000 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8007cc18`, `0x80022c1c`, and `0x8006ed3c` after the previous 63. `0x8007d234` stays translated.

The next gap is that `mfc0` of COP0 register 14. The data port `0x1f801810` was not stored.

## EPC is zero

`mfc0` of COP0 register 14 returns 0. Register 14 is EPC. This run took no exception. Any other COP0 register still stops. RAM and scratch were not recaptured. The callback still runs once.

`mfc0` at `0x8006ed44` reads that 0 into `t0`. `sw` at `0x8006ed4c` stores it at `0x8006f120`. The `cfc2` reads of cop2 control registers 0 through 30 and the `swc2` stores after them run. `FUN_8006ed3c` returns to `0x80022c40`.

The image word at `0x800a01a0` is 0, so `beq` at `0x80022c50` goes to `0x80022d7c`. The calls from `0x80022c58` through `0x80022d70` do not run. `0x80076164` is not entered there. The image word at `0x8007f9a8` is 0, so `beq` at `0x80022d84` goes to `0x80022d90`. `break` at `0x80022d8c` does not run. `jal` at `0x80022d90` enters `0x8007a750`. `jal` at `0x80022d98` enters `0x8006eeb8`. The epilogue returns. The callback returns.

The callback had added 1 to `0x800e1980` before `FUN_8006ed3c`. The second sample differs from the first, so `beq` at `0x8007d464` falls through. `FUN_8007d40c` returns. `jal` at `0x80024f10` enters `0x80076164`. That path reaches `SetIntrMask` at `0x80085848`. `lw` at `0x8008584c` loads `0x1f801074` from `0x800b74f0`. `lhu` at `0x80085854` reads that halfword and stops. The address is the interrupt mask. No defined value is returned for it.

Entered 87. 772 calls return. `FUN_800216e0` had already returned. `VSync` had already returned once. `sp` is `0x80010b2c`. There are 2587 stores. The first is still the saved return address at `0x80010b48`. The last is `0x800b7708`. No store writes the GPU data port `0x1f801810`. Four stores write the control port `0x1f801814`. CHCR stays 0. `timer_reads=4` and `timer=0x00000002`. The line in `build/recomp-pilot/unresolved.txt` is `0x80085854 0x1f801074 lhu`. `0x8006ed44 0x00000000 mfc0` is absent. `0x8007d460 0x8007d460 step-limit` is absent.

`step image pass entered=87 returned=1 stop=lhu why=unimplemented target=0x1f801074 pc=0x80085854 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b2c stores=2587 store=0x80010b48 last=0x800b7708 scratch=1 back=772 bug=0 gpu_data=0 gpu_ctrl=4 timer_reads=4 timer=0x00000002 chcr=0x00000000 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8007a750`, `0x80077878`, `0x8007ea1c`, `0x8007f0b8`, `0x8006eeb8`, `0x80076164`, `0x8008abbc`, `0x80086df8`, `0x8008824c`, `0x80086230`, `0x8007f598`, `0x8008aafc`, `0x80086c2c`, `0x8008760c`, `0x8008789c`, `0x80087934`, `0x800879cc`, `0x8008787c`, `0x800879e8`, `0x80088360`, and `0x80085848` after the previous 66. `0x8006ed3c` returns.

The next gap is that `lhu` of `0x1f801074`. The data port `0x1f801810` was not stored.

## Interrupt mask

RAM and scratch were not recaptured. A halfword load of `0x1f801074` returns the low 16 bits. The first read is 0. That 0 is an uncaptured stand-in. It is not a retail mask. A halfword store replaces those bits. A later halfword read returns the stored halfword. A word or a byte access of this address still stops. A halfword of any other I/O address still stops. The check is the address and the width. It is not `pc` `0x80085854`. The mask counts are separate from the GPU ports.

`SetIntrMask` loads the pointer at `0x800b74f0`. That word is `0x1f801074`. `lhu` at `0x80085854` reads the old halfword into `v0`. `jr ra` follows. The delay slot `sh` at `0x8008585c` stores `a0` at the same address.

`jal` at `0x800883cc` calls `SetIntrMask`. The delay slot is `addu a0, zero, zero`, so `a0` is 0. `ra` is `0x800883d4`. The halfword read is 0. The halfword store writes 0. `mask_reads=1` and `mask_stores=1`. The written 0 is that argument. It is not a captured retail mask. `SetIntrMask` returns. `sw` at `0x800883e0` stores that return value at `0x800b76f8`.

`jalr` at `0x80088464` enters `0x800882c4` with `a0` `0x800e160c`. `sw` at `0x800882d4` stores `0x04000002` at `0x1f801814`, through the pointer at `0x800b76d0`. That is the fifth GPU control store. `sw` at `0x800882e4` stores `a0` at `0x1f8010a0`, through the pointer at `0x800b76d4`. The image word there is `0x1f8010a0`. The store stops and does not complete.

Entered 88. 773 calls return. `FUN_800216e0` had already returned. `VSync` had already returned once. `sp` is `0x80010b2c`. There are 2591 stores. The first is still the saved return address at `0x80010b48`. The last is `0x1f801814`. No store writes the GPU data port `0x1f801810`. Five stores write the control port `0x1f801814`. CHCR stays 0. `timer_reads=4` and `timer=0x00000002`. The line in `build/recomp-pilot/unresolved.txt` is `0x800882e4 0x1f8010a0 sw`. `0x80085854 0x1f801074 lhu` is absent. `0x8006ed44 0x00000000 mfc0` is absent.

`step image pass entered=88 returned=1 stop=sw why=unimplemented target=0x1f8010a0 pc=0x800882e4 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b2c stores=2591 store=0x80010b48 last=0x1f801814 scratch=1 back=773 bug=0 gpu_data=0 gpu_ctrl=5 timer_reads=4 timer=0x00000002 chcr=0x00000000 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=1 mask_stores=1 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x800882c4` after the previous 87. `0x80085848` returns.

The next gap is that `sw` of `0x1f8010a0`. The data port `0x1f801810` was not stored.

## DMA2 address and block control

[vsync-ports.md](vsync-ports.md) records DMA2 MADR at `0x1f8010a0` and BCR at `0x1f8010a4`. RAM and scratch were not recaptured. A word store remembers the word. A later word read returns it. The store does not read or copy the bytes at the stored address. A byte or halfword access still stops. CHCR still keeps bit 24 when a store sets it, and it still does not transfer the block.

`sw` at `0x800882e4` stores `a0` at `0x1f8010a0`. `a0` is `0x800e160c`. `sw` at `0x800882f4` stores 0 at `0x1f8010a4`. The delay of `jr` at `0x80088304` stores `0x01000401` at `0x1f8010a8`. No bytes were copied from `0x800e160c`. Bit 24 stays set. Two busy reads complete. The busy cap is not hit.

`0x800882c4` returns. The next `SetIntrMask` stores 0, because the previous return was saved at `0x800b76f8`. `jal` at `0x80024fcc` enters `0x8007c19c`, which stores `a0` at `gp+12` and returns. `jal` at `0x80024fd8` enters `0x8007c11c` and calls `DrawSync`. Bit 24 sends `bne` at `0x80088a44` to `0x80088a1c`. That calls `0x80088b30`, which calls `VSync` with `a0` -1. The completed calls return 0, so the busy test repeats until the timer stand-in stops. `timer_reads=8` and `timer=0x00000004`. `DrawSync` does not return. `DrawOTag` is not entered.

Entered 91. 784 calls return. `FUN_800216e0` had already returned. `VSync` had already returned once. `sp` is `0x80010b04`. There are 2643 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b1c`. No store writes the GPU data port `0x1f801810`. Five stores write the control port `0x1f801814`. CHCR is `0x01000401`. MADR is `0x800e160c`. BCR is 0. `busy_reads=2`. `mask_reads=2` and `mask_stores=2`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x800854c0 0x1f801110 lw`. `0x800882e4 0x1f8010a0 sw` is absent.

`step image pass entered=91 returned=1 stop=lw why=timer-cap target=0x1f801110 pc=0x800854c0 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b04 stores=2643 store=0x80010b48 last=0x80010b1c scratch=1 back=784 bug=0 gpu_data=0 gpu_ctrl=5 timer_reads=8 timer=0x00000004 chcr=0x01000401 madr=0x800e160c bcr=0x00000000 busy_reads=2 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=2 mask_stores=2 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8007c19c`, `0x8007c11c`, and `0x80088b30` after the previous 88. `0x800882c4` returns.

The next gap is that timer read. CHCR bit 24 stays set, so the ready check does not fall through. The wait calls `VSync`, and the timer cap stops it before the DMA busy cap. The data port `0x1f801810` was not stored.

## Linked-list DMA start

[vsync-ports.md](vsync-ports.md) records the linked-list start. RAM and scratch were not recaptured. A CHCR store that sets bit 24 in linked-list mode, when MADR points at a word inside the 2MB image, reads that one header word and clears bit 24. The read does not follow the next pointer and does not write `0x1f801810`. The clear is a host completion. It is not a retail transfer and it is not a decoded primitive. A later read returns the word with bit 24 clear. Sync mode 1 leaves bit 24 set and still hits the busy cap. A linked-list store with MADR outside the image, or with a non-word MADR, also leaves bit 24 set.

The store in `0x800882c4` writes MADR `0x800e160c` and CHCR `0x01000401`. The header word is `0x06ffffff`. Bit 24 is cleared, so CHCR is `0x00000401`. `DrawSync` returns. `0x80088b30` is not entered. `DrawSyncCallback` (`0x800864d0`) and `DrawOTag` (`0x80086bbc`) are entered. A later linked-list start records header `0x000e7e28` at MADR `0x800ccd14` and clears bit 24 again. `gpu_data` stays 0. `gpu_ctrl` is 6.

`jalr` at `0x80086b10` enters `0x80087a80`. `lw` at `0x80087a9c` reads `0x1f8010f0`, the image word at `0x800b76ec`, and stops. The load does not complete as 0.

Entered 100. 802 calls return. `FUN_800216e0` had already returned. `DrawSync` returned. `sp` is `0x80010b44`. There are 2699 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b58`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. CHCR is `0x00000401`. MADR is `0x800ccd14`. BCR is 0. The recorded header is `0x000e7e28`. `busy_reads` stays 0. `timer_reads=8` and `timer=0x00000004`. The timer cap is not the stop. `mask_reads=6` and `mask_stores=6`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x80087a9c 0x1f8010f0 lw`. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=100 returned=1 stop=lw why=unimplemented target=0x1f8010f0 pc=0x80087a9c planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b44 stores=2699 store=0x80010b48 last=0x80010b58 scratch=1 back=802 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=8 timer=0x00000004 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses keep `0x8007c19c` and `0x8007c11c`. `0x80088b30` stays out. The new addresses are `0x800864d0`, `0x80086bbc`, `0x8008572c`, `0x80086148`, `0x80088610`, `0x8007c00c`, `0x80022dc0`, `0x8007c03c`, `0x80086ab4`, and `0x80087a80`.

The next gap is that `lw` of `0x1f8010f0`. The data port `0x1f801810` was not stored.

## DMA control register

[vsync-ports.md](vsync-ports.md) records `0x1f8010f0`. The [DMA channels](https://psx-spx.consoledev.net/dmachannels/) page names that register DPCR. Bit 27 is the published DMA6 (OTC) master enable. RAM and scratch were not recaptured. The first word read is 0. That 0 is an uncaptured stand-in. `sw` at `0x80087aa8` stores `0x08000000`. A later word read returns the stored word. The store does not set an IRQ flag and does not call a handler. Byte and halfword accesses still stop. The check is the address and the width. It is not `pc` `0x80087a9c`.

The next store is `sw` at `0x80087ab8` of 0 to `0x1f8010e8`, the image word at `0x800b76e8`. That store stops. The header at `0x800e160c` stays `0x06ffffff`. Those six command words stay unsent. `gpu_data` stays 0. `gpu_ctrl` stays 6.

Entered 100. 802 calls return. `FUN_800216e0` had already returned. `DrawSync` returned. `sp` is `0x80010b44`. There are 2700 stores. The first is still the saved return address at `0x80010b48`. The last is `0x1f8010f0`. CHCR is `0x00000401`. MADR is `0x800ccd14`. BCR is 0. The recorded header is `0x000e7e28`. The DMA control word is `0x08000000`. `busy_reads` stays 0. `timer_reads=8` and `timer=0x00000004`. The timer cap is not the stop. `mask_reads=6` and `mask_stores=6`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x80087ab8 0x1f8010e8 sw`. `0x80087a9c 0x1f8010f0 lw` is absent.

`step image pass entered=100 returned=1 stop=sw why=unimplemented target=0x1f8010e8 pc=0x80087ab8 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b44 stores=2700 store=0x80010b48 last=0x1f8010f0 scratch=1 back=802 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=8 timer=0x00000004 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses stay as they were. `0x80087a80` stays entered. `0x80088b30` stays out.

The next gap is that `sw` of `0x1f8010e8`. The data port `0x1f801810` was not stored.

## DMA6 OTC start

[vsync-ports.md](vsync-ports.md) records DMA6 MADR `0x1f8010e0`, BCR `0x1f8010e4`, and CHCR `0x1f8010e8`. A word store of 0 leaves CHCR at 0. A CHCR store that sets bit 24 records that word and then clears the bit. The clear writes no ordering-table links and changes no main RAM. Byte and halfword accesses still stop. The check is the address and the width. It is not `pc` `0x80087ab8`.

RAM and scratch were not recaptured. MADR is `0x800ca914`. BCR is `0x00000900`. The start word is `0x11000002`. Bit 24 was cleared, so the readable CHCR is `0x10000002`. The completion wrote no RAM. The header at `0x800e160c` stays `0x06ffffff`. Those six command words stay unsent. `gpu_data` stays 0. `gpu_ctrl` stays 6.

`jal` at `0x80087af0` calls `0x80088afc`. That function calls `VSync` with `a0` -1. Eight timer reads have already completed. `lw` at `0x800854c0` stops. The call does not return. `lw` at `0x80087b04` does not run. `0x80088b30` is not entered.

Entered 100. 802 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `sp` is `0x80010b04`. There are 2708 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b1c`. DMA2 CHCR is `0x00000401`. DMA2 MADR is `0x800ccd14`. DMA2 BCR is 0. The recorded header is `0x000e7e28`. The DMA control word is `0x08000000`. `busy_reads` stays 0. `timer_reads=8` and `timer=0x00000004`. `mask_reads=6` and `mask_stores=6`. `mask` stays 0. The line in `build/recomp-pilot/unresolved.txt` is `0x800854c0 0x1f801110 lw`. `0x80087ab8 0x1f8010e8 sw` is absent.

`step image pass entered=100 returned=1 stop=lw why=timer-cap target=0x1f801110 pc=0x800854c0 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b04 stores=2708 store=0x80010b48 last=0x80010b1c scratch=1 back=802 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=8 timer=0x00000004 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses stay as they were. `0x80087a80` stays entered. `0x80088b30` stays out.

The next gap is that timer read. The OTC start is recorded and bit 24 is clear, and `VSync` inside `0x80088afc` stops before the call returns. The data port `0x1f801810` was not stored.

## VSync budget per returned wait

[vsync-ports.md](vsync-ports.md) records the timer budget. A `VSync` return after `bne` at `0x800854d8` falls through clears the read count. The next `VSync` starts at 0. A wait whose two samples never match still stops on the ninth load. The cap stays 8. If one direct caller of `VSync` returns four times while its own caller is still in the frame, the run stops with `vsync-loop`.

RAM and scratch were not recaptured. The fifth `VSync(-1)`, from `0x80088afc`, matches and returns. `0x80088afc` returns. `lw` at `0x80087b04` reads `0x10000002`. Bit 24 is clear, so `0x80087a80` returns without entering `0x80088b30`. `timer_reads=0` and `timer=0x00000005`.

`jal` at `0x80023e24` enters `0x8007c25c`. `jal` at `0x80023e2c` enters `0x800644a8`. `jal` at `0x80023e44` enters `0x80064d6c`. `bne` at `0x80023e54` is taken. `jal` at `0x80023ea8` enters `0x80057794`. `0x80012318` calls `0x8006eaac`. The cop2 command at `0x8006eaf0` is `0x4b98003d`. The low 6 bits are `0x3d` (GPF). `sf` is set. It stops. `mtc2` at `0x8006ead8` through `0x8006eae4` already ran.

Entered 113. 821 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010aec`. There are 2830 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010afc`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` stays 6. The line in `build/recomp-pilot/unresolved.txt` is `0x8006eaf0 0x4b98003d cop`. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=113 returned=1 stop=cop why=unsupported-cop target=0x4b98003d pc=0x8006eaf0 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010aec stores=2830 store=0x80010b48 last=0x80010afc scratch=1 back=821 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8007c25c`, `0x800644a8`, `0x80064d6c`, `0x80094fe0`, `0x80097c04`, `0x8006471c`, `0x800645a8`, `0x80057794`, `0x8003291c`, `0x80034050`, `0x8004232c`, `0x80012318`, and `0x8006eaac` after the previous 100. `0x80088b30` stays out.

The next gap is that GPF command. The data port `0x1f801810` was not stored.

## GPF

[gte-gpf.md](gte-gpf.md) records cop2 opcode `0x3d`. The runtime runs that opcode for every cop2 command word. `sf` shifts each `IR * IR0` product right by 12 when set. `lm` saturates IR1, IR2, and IR3. MAC keeps the low 32 bits. The color FIFO receives `MAC/16` and the `CODE` byte.

RAM and scratch were not recaptured. The command at `0x8006eaf0` is `0x4b98003d`. It completes. The next cop2 command is at `0x8006eb28`. The word is `0x4ba8003e`. The low 6 bits are `0x3e` (GPL). `sf` is set. It stops.

Entered 113. 821 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010aec`. There are 2830 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010afc`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` stays 6. The six command words at the earlier list header stay unsent. The line in `build/recomp-pilot/unresolved.txt` is `0x8006eb28 0x4ba8003e cop`. `0x8006eaf0 0x4b98003d cop` is absent. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=113 returned=1 stop=cop why=unsupported-cop target=0x4ba8003e pc=0x8006eb28 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010aec stores=2830 store=0x80010b48 last=0x80010afc scratch=1 back=821 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses stay as they were. `0x8006eaac` stays entered. `0x80088b30` stays out.

The next gap is that GPL command. The data port `0x1f801810` was not stored.

## GPL

[gte-gpl.md](gte-gpl.md) records cop2 opcode `0x3e`. The runtime runs that opcode for every cop2 command word. `sf` shifts the previous MAC left by 12 when set, adds each `IR * IR0` product, then shifts that sum right by 12. `lm` saturates IR1, IR2, and IR3. MAC keeps the low 32 bits. The color FIFO receives `MAC/16` and the `CODE` byte.

RAM and scratch were not recaptured. The command at `0x8006eb28` is `0x4ba8003e`. It completes. The next cop2 command is at `0x8008b7cc`. The word is `0x4b78000c`. The low 6 bits are `0x0c` (OP, the cross product). `sf` is set. It stops. `docs/gte_ops.md` lists that site in `MatrixNormal`.

Entered 134. 874 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010abc`. There are 3069 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80139f68`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` stays 6. The six command words at the earlier list header stay unsent. The line in `build/recomp-pilot/unresolved.txt` is `0x8008b7cc 0x4b78000c cop`. `0x8006eb28 0x4ba8003e cop` is absent. `0x8006eaf0 0x4b98003d cop` is absent. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=134 returned=1 stop=cop why=unsupported-cop target=0x4b78000c pc=0x8008b7cc planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010abc stores=3069 store=0x80010b48 last=0x80139f68 scratch=1 back=874 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x800163d8`, `0x8008c1ec`, `0x8008ae1c`, `0x8008aeec`, `0x8001f5c4`, `0x8007a3fc`, `0x80079124`, `0x80043d18`, `0x8008d85c`, `0x8008b53c`, `0x80043cdc`, `0x80043574`, `0x80011da0`, `0x80011cd4`, `0x8004a1b8`, `0x8008d44c`, `0x8008c23c`, `0x80044220`, `0x80030fc8`, `0x8007f920`, and `0x8008b78c` after the previous 113. `0x8006eaac` stays entered. `0x80088b30` stays out.

The next gap is that OP command. The data port `0x1f801810` was not stored.

## OP

[gte-op.md](gte-op.md) records cop2 opcode `0x0c`. The runtime runs that opcode for every cop2 command word. `sf` shifts the cross product of IR and the rotation diagonal right by 12 when set. `lm` saturates IR1, IR2, and IR3. MAC keeps the low 32 bits. The color FIFO stays unchanged.

RAM and scratch were not recaptured. The command at `0x8008b7cc` is `0x4b78000c`. It completes. The same word at `0x8008b7ec` completes. `jal` at `0x8008b818` enters `0x8008b6cc`. The cop2 command at `0x8008b6dc` is `0x4aa00428`. The low 6 bits are `0x28` (SQR). `sf` is clear. `lm` is set. It stops. `docs/gte_ops.md` lists that site in `func_8008B6CC`.

Entered 135. 874 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010abc`. There are 3069 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80139f68`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` stays 6. The six command words at the earlier list header stay unsent. The line in `build/recomp-pilot/unresolved.txt` is `0x8008b6dc 0x4aa00428 cop`. `0x8008b7cc 0x4b78000c cop` is absent. `0x8006eb28 0x4ba8003e cop` is absent. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=135 returned=1 stop=cop why=unsupported-cop target=0x4aa00428 pc=0x8008b6dc planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010abc stores=3069 store=0x80010b48 last=0x80139f68 scratch=1 back=874 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8008b6cc` after the previous 134. `0x8008b78c` stays entered. `0x80088b30` stays out.

The next gap is that SQR command. The data port `0x1f801810` was not stored.

## SQR

[gte-sqr.md](gte-sqr.md) records cop2 opcode `0x28`. The runtime runs that opcode for every cop2 command word. `sf` shifts each square of IR right by 12 when set. `lm` saturates IR1, IR2, and IR3. MAC keeps the low 32 bits. The color FIFO stays unchanged.

RAM and scratch were not recaptured. The command at `0x8008b6dc` is `0x4aa00428`. It completes. The cop2 command at `0x8008b768` is `0x4b90003d`. The low 6 bits are `0x3d` (GPF). `sf` is clear. `lm` is clear. It completes. `0x8008b6cc` returns. `jal` at `0x800424a8` enters `0x8004391c`. `jal` at `0x800424b0` enters `0x80044608`. `jal` at `0x800425ec` enters `0x80018aec`. `jal` at `0x80042728` enters `0x80030680`. `jal` at `0x80042730` enters `0x800421ac`. `lwl` at `0x80042204` adds 415 to `s0`. `s0` is `0x80139f54`. The address is `0x8013a0f3`. It stops. The next instruction is `lwr` at `0x80042208`. That load adds 412 to `s0`.

Entered 140. 885 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010ad4`. There are 3114 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010afc`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` stays 6. The six command words at the earlier list header stay unsent. The line in `build/recomp-pilot/unresolved.txt` is `0x80042204 0x8013a0f3 lwl`. `0x8008b6dc 0x4aa00428 cop` is absent. `0x8008b7cc 0x4b78000c cop` is absent. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=140 returned=1 stop=lwl why=fail target=0x8013a0f3 pc=0x80042204 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010ad4 stores=3114 store=0x80010b48 last=0x80010afc scratch=1 back=885 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8004391c`, `0x80044608`, `0x80018aec`, `0x80030680`, and `0x800421ac` after the previous 135. `0x8008b6cc` stays entered. `0x80088b30` stays out.

The next gap is that `lwl`. The data port `0x1f801810` was not stored.

## Unaligned word

Little-endian `lwl`, `lwr`, `swl`, and `swr` merge the bytes inside one aligned word. `lwl` takes the addressed byte and the bytes down to the word boundary into the high end of the register. `lwr` takes the addressed byte and the bytes up through that boundary into the low end. `swl` and `swr` write that same span and mark those bytes. A byte the load needs, when it is uncovered or unknown scratch, stops the load. The register is left unchanged. Scratch uses the same spans and the same scratch validity map.

RAM and scratch were not recaptured. `lwl` at `0x80042204` loads `0x8013a0f3`. `lwr` at `0x80042208` loads `0x8013a0f0`. The word at `0x8013a0f0` is `0x00000000`. `swl` at `0x80042210` writes address `0x80010b0f`. `swr` at `0x80042214` writes address `0x80010b0c`. That store pair completes. One `swl` and one `swr` run.

`jal` at `0x8004221c` enters `0x8002f008`. The chain continues. `call_80079b24` calls `call_80079270`. The pilot links that callee when the override is selected. The override table does not gain an entry for the callee. `lw` at `0x8004f3ec` is `lw v0, -1624(s1)`. `s1` is `0x7ffb0408`. The address is `0x7ffafdb0`. That address is outside the 2MB image. The load stops. It is not filled with zero.

Entered 195. 1273 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010a04`. There are 4715 stores. The first is still the saved return address at `0x80010b48`. The last is `0x800e18bc`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` stays 6. The six command words at the earlier list header stay unsent. The line in `build/recomp-pilot/unresolved.txt` is `0x8004f3ec 0x7ffafdb0 outside`. `0x80042204 0x8013a0f3 lwl` is absent. `0x8008b6dc 0x4aa00428 cop` is absent. `0x800854c0 0x1f801110 lw` is absent.

`step image pass entered=195 returned=1 stop=outside why=outside target=0x7ffafdb0 pc=0x8004f3ec planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010a04 stores=4715 store=0x80010b48 last=0x800e18bc scratch=1 back=1273 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x8002f008`, `0x80027010`, `0x8008c650`, `0x8008b66c`, `0x8004a06c`, `0x8003107c`, `0x800272a4`, `0x80031354`, `0x800304fc`, `0x8001312c`, `0x80018c28`, `0x80031fd8`, `0x8007fdcc`, `0x8001f42c`, `0x80032be4`, `0x800228d4`, `0x800799f8`, `0x8002b6e0`, `0x80037f10`, `0x8002b4a0`, `0x80079e1c`, `0x80078db4`, `0x80073df8`, `0x800793d4`, `0x80079510`, `0x80078d70`, `0x80078ddc`, `0x8007a250`, `0x8007a2b0`, `0x80030678`, `0x8002f5f8`, `0x8004626c`, `0x80065294`, `0x8005e380`, `0x80029050`, `0x80061950`, `0x80029864`, `0x800285d0`, `0x80060b7c`, `0x80061ec4`, `0x8008c4bc`, `0x80071f54`, `0x80076020`, `0x8007630c`, `0x80057848`, `0x80018b7c`, `0x8008c77c`, `0x8008bc3c`, `0x8008bd7c`, `0x8004ef40`, `0x8008acac`, `0x8008ad7c`, `0x8004f2d4`, `0x8008c29c`, and `0x80072000` after the previous 140. `0x800421ac` stays entered. `0x80088b30` stays out. `0x8007fdcc`, `0x8008acac`, and `0x8008ad7c` are host overrides, not dispatch cases.

The next gap is that outside `lw`. `s1` is `0x7ffb0408`, which is not an address in the 2MB image. The data port `0x1f801810` was not stored.

## Callee restore

`add` at `0x80072060` is `add s1, v0, s0`. `v0` is `0xffeaa404`. `s0` is `0x80106004`. The low 32 bits of the sum are `0x7ffb0408`. `v0` is the return of `call_8007c2c4`, which subtracts `a1` from `a0`. That host body writes `v0` only. It does not write `s1`.

`FUN_80072000` saves `s1` with `sw s1, 20(sp)` at `0x80072008`. The lead size is 4288. That ends at `0x800730c0`, the delay slot of `jal 0x8007c2b8`. `lw s1, 20(sp)` is at `0x800730d4`. `jr ra` is at `0x800730f8`. The generated function returned from C after the jal, so `s1` stayed `0x7ffb0408`. At the outside load, `ra` was `0x800730c4`.

A lead that still has a saved callee register, and whose following bytes before the next function are a straight line through `jr ra` that reloads that register, now includes that tail. A branch stops the scan. One function matches. `0x80072000` now ends at `0x80073100`. The load at `0x8004f3ec` is not taken. `0x8004f3ec 0x7ffafdb0 outside` is absent.

RAM and scratch were not recaptured. Entered 225. 4061 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010b7c`. There are 13951 stores. The first is still the saved return address at `0x80010b48`. The last is `0x80010b74`. No store writes the GPU data port `0x1f801810`. Six stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` stays 6. `timer` is `0x00000006`. The line in `build/recomp-pilot/unresolved.txt` is `0x8007d45c 0x8007d45c same-sample`. `0x8004f3ec 0x7ffafdb0 outside` is absent. `0x80042204 0x8013a0f3 lwl` is absent.

`step image pass entered=225 returned=1 stop=same-sample why=counter-wait target=0x8007d45c pc=0x8007d45c planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010b7c stores=13951 store=0x80010b48 last=0x80010b74 scratch=1 back=4061 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000006 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses add `0x80030608`, `0x800278ec`, `0x8007b150`, `0x8006eba4`, `0x8006ebb0`, `0x800274fc`, `0x80026934`, `0x8006eb60`, `0x80035e8c`, `0x80034464`, `0x80032bec`, `0x80071500`, `0x8007100c`, `0x8007103c`, `0x8007106c`, `0x800710cc`, `0x800710dc`, `0x800710ec`, `0x80071624`, `0x80071d18`, `0x8007109c`, `0x800710fc`, `0x8007199c`, `0x80071294`, `0x8007110c`, `0x80071134`, `0x8007115c`, `0x80071184`, `0x80071b1c`, and `0x80020364` after the previous 195. `0x800421ac` stays entered. `0x80088b30` stays out. `0x8007fdcc`, `0x8008acac`, and `0x8008ad7c` stay host overrides.

The loop head at `0x8007d45c` is the second sample. The host runs `0x8007cc18` once, on the first visit. A later visit does not run it again. The same-sample cap is 4. The wait stops there. The diagnostic callback word is `0x8007cc18`.

The next gap is that same-sample wait. The data port `0x1f801810` was not stored.

## One tick per wait

Each entry of `FUN_8007d40c` clears the once-only flag and the same-sample count. The loop head at `0x8007d45c` is still the second sample. One call of `0x8007cc18` runs there when the slot at `0x800b7518` still holds that word. Later visits of that same entry do not call it. If the two samples still match, the cap of 4 stops that entry. The counter word is not incremented by hand.

RAM and scratch were not recaptured. The second entry of the wait got that tick. The slot still holds `0x8007cc18`. The two samples differ, so `beq` at `0x8007d464` falls through. `0x8007d45c 0x8007d45c same-sample` is absent.

`div` at `0x8001f6a8` is `div a0, a2`. `a2` is 0. `a0` is 0. The divisor was cleared by `addu a2, zero, zero` at `0x8001f650`. The loop from `0x8001f670` can add 1 to `a2`. It is still 0. `sll a0, a0, 12` at `0x8001f6a4` has already run. `ra` is `0x800164f4`. `jal` at `0x800164ec` entered `0x8001f5c4`. The next instruction is `bne a2, zero` at `0x8001f6ac`. The delay slot is a nop. A zero `a2` would not take that branch, and `break` at `0x8001f6b4` would follow. This run stops at the `div` and does not reach that check.

Entered 225. 4145 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010aa4`. There are 14471 stores. The first is still the saved return address at `0x80010b48`. The last is `0x800c54c4`. No store writes the GPU data port `0x1f801810`. Twelve stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` is 12. The six list-header words stay unsent. `timer` is `0x0000000a`. The line in `build/recomp-pilot/unresolved.txt` is `0x8001f6a8 0x8001f6a8 div`. `0x8007d45c 0x8007d45c same-sample` is absent. `0x8004f3ec 0x7ffafdb0 outside` is absent.

`step image pass entered=225 returned=1 stop=div why=fail target=0x8001f6a8 pc=0x8001f6a8 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010aa4 stores=14471 store=0x80010b48 last=0x800c54c4 scratch=1 back=4145 bug=0 gpu_data=0 gpu_ctrl=12 timer_reads=0 timer=0x0000000a chcr=0x00000401 madr=0x800ca914 bcr=0x00000000 header=0x00105ff4 dicr=0x08000000 otc_madr=0x800ccd14 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=12 mask_stores=12 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses stay the previous 225. `0x8001f5c4` stays entered. `0x80088b30` stays out. `0x8007fdcc`, `0x8008acac`, and `0x8008ad7c` stay host overrides.

The next gap is that `div`. The divisor `a2` is 0. The data port `0x1f801810` was not stored.

## Division by zero

The [CPU specification](https://psx-spx.consoledev.net/cpuspecifications/) says the hardware does not generate an exception on a divide overflow. A zero divisor returns these values. `Rs` is the dividend. `Rt` is the divisor. HI is the remainder column. LO is the result column.

```
  Opcode  Rs              Rt       Hi/Remainder  Lo/Result
  divu    0..FFFFFFFFh    0   -->  Rs            FFFFFFFFh
  div     0..+7FFFFFFFh   0   -->  Rs            -1
  div     -80000000h..-1  0   -->  Rs            +1
  div     -80000000h      -1  -->  0             -80000000h
```

`-1` in LO is `0xffffffff`. `+1` is 1. `-80000000h` is `0x80000000`. A non-negative signed dividend divided by zero leaves LO all-ones and HI equal to the dividend. A negative signed dividend leaves LO equal to 1 and HI equal to the dividend. Unsigned division by zero leaves LO all-ones and HI equal to the dividend. `0x80000000` divided by `-1` still leaves LO `0x80000000` and HI 0.

`am3d_div` and `am3d_divu` write those words and return. They do not call `note_fail`. `am3d_break` still does.

`div` at `0x8001f6a8` is `div a0, a2`. `a0` is 0. `a2` is 0. HI is 0. LO is `0xffffffff`. `bne` at `0x8001f6ac` tests `a2`. The delay slot is a nop. `a2` is 0, so the branch to `0x8001f6b8` is not taken. `break` at `0x8001f6b4` runs. Its code field is `0x1c00`.

RAM and scratch were not recaptured. `0x8001f6b4` was reached.

Entered 225. 4145 calls return. `FUN_800216e0` had already returned. `DrawSync` had already returned. `0x80088afc` returned. `sp` is `0x80010aa4`. There are 14471 stores. The first is still the saved return address at `0x80010b48`. The last is `0x800c54c4`. No store writes the GPU data port `0x1f801810`. Twelve stores write the control port `0x1f801814`. `gpu_data` stays 0. `gpu_ctrl` is 12. The six list-header words stay unsent. `timer` is `0x0000000a`. The line in `build/recomp-pilot/unresolved.txt` is `0x8001f6b4 0x00001c00 break`. `0x8001f6a8 0x8001f6a8 div` is absent. `0x8007d45c 0x8007d45c same-sample` is absent. `0x8004f3ec 0x7ffafdb0 outside` is absent.

`step image pass entered=225 returned=1 stop=break why=fail target=0x00001c00 pc=0x8001f6b4 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x80010aa4 stores=14471 store=0x80010b48 last=0x800c54c4 scratch=1 back=4145 bug=0 gpu_data=0 gpu_ctrl=12 timer_reads=0 timer=0x0000000a chcr=0x00000401 madr=0x800ca914 bcr=0x00000000 header=0x00105ff4 dicr=0x08000000 otc_madr=0x800ccd14 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=12 mask_stores=12 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

The entered addresses stay the previous 225. `0x8001f5c4` stays entered. `0x80088b30` stays out. `0x8007fdcc`, `0x8008acac`, and `0x8008ad7c` stay host overrides.

## Break 0x1c00

This `break` uses the general exception vector. The retail vector at `0x80000080` is `lui k0, 0`, `addiu k0, k0, 0x2638`, `jr k0`, `nop`. That lands at `0x80002638`, the same physical word as `0x2638`. Four nops follow. `addiu k0, zero, 0x100` and `lw k0, 8(k0)` at `0x8000264c` load the word at `0x80000108`. That word is `0x8eb0`. `lw` at `0x80002654` loads the word at `0x8eb0`, which is `0x8ec0`. `addi` at `0x8000265c` adds 8. The register save base is `0x8ec8`.

`jal` `0x80002628` reads Cause into `v0` and EPC into `v1`. A `break` is exception code 9, so Cause masked with `0x3c` is `0x24`. `bne` at `0x8000267c` is taken. The cop2 adjustment that adds 4 to EPC does not run. The saved EPC is `0x8001f6b4`. `jalr` `0x3408` returns at once: the word at `0x4b20` is 0.

The first callback is `0x1de4`, from the node at `0x4514`. It reads the saved Cause. The value `0x20` is a syscall, exception code 8. That path adds 4 to the saved EPC and calls `0x2858`, which returns through the saved EPC. Code 9 is not that path. `bne` at `0x80001e14` goes to `0x1ec8`.

`jal` `0x249c` scans the event table at `0x8ce8` (length `0x1c0`, 16 records) for class `0xf0000010` and spec `0x1000`. No record matches. The scan returns. `jr` at `0x80001ee4` goes to `0xbfc002f8`. That address is BIOS ROM. It is not in the 2MB image. The RAM handler does not come back, and it does not store EPC+4.

Later callbacks, including `0x80095538`, are not reached. `am3d_break` still stops. The continuation was not rerun. The stop line above stays.

`0xbfc002f8` is BIOS ROM. The gameplay target does not include that ROM, and this handler does not return to the break. The path stops on `break` `0x1c00`. The data port `0x1f801810` was not stored.
