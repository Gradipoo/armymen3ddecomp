# Break at `0x8001f6b4` from Alpine submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument. Script: `tools/pcsx/capture_break_divergence.lua`. One run, VSync cap 240. Report: `build/research/behavior/break-divergence/report.jsonl`. The script does not follow the BIOS vector. The break was not executed.

Executable identity: PCSX-Redux logged CD-ROM ID `SLUS00491` and EXE name `SLUS_004.91;1`. Load address `0x80010000` is the usual USA image.

`0x8001f6b4` was not hit. The last recorded PC at the cap was `0x800707dc` on VSync 240.

First hit of `0x80072060` (`ADD s1, v0, s0`, funct `0x20`) was frame 1. At entry, `v0` is `0x0001e1bc`, `s0` is `0x800e7e38`, and `s1` is still `0x80080000`. Execution reached `0x80072064` with `s1` `0x80105ff4`. No overflow exception was taken at the `ADD`.

`FUN_8007cc18` callback count through the cap is 239. One execution breakpoint hit per VSync after the fixture load.

`0x0001e1bc + 0x800e7e38` is `0x80105ff4`. That `ADD` does not overflow. It is the first execution of `0x80072060`, on frame 1. The translated soldier path reaches the same address much later, with `v0` `0xffeaa404` and `s0` `0x80106004`. Those are not the same checkpoint. `v0` at `0x80072060` is the return of `jal` `0x8007c2c4` at `0x80072058`. `s0` is the return of the `jal` `0x8007c2a8` at `0x8007204c`. The break is a later consequence, not the first mismatch.

## First `0x800216e0` from the same submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_submit_entry_check.lua`. One run, VSync cap 30. Report: `build/research/behavior/submit-entry-check/report.jsonl`. Break on the first execution of `0x800216e0` only. The script does not follow the BIOS vector.

Translated entry, from the full RAM image at this savestate: `pc` `0x800216e0`, `a0` `0x80139078`, `sp` `0x80010b4c`, `ra` `0x80035f68`, word at `0x800e18bc` `0x800f1414`.

`0x800216e0` was hit on VSync 2. Retail at entry: `pc` `0x800216e0`, `a0` `0x80139078`, `sp` `0x80010b4c`, `ra` `0x80035f68`, word at `0x800e18bc` `0x800f1414`. All five fields match the translated entry. None differ. The first mismatch is after this entry. The next checkpoint is the first call, `SetColorMatrix` at `0x8008c46c`.

## First `SetColorMatrix` after submit from the same fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_setcolor_check.lua`. One run, VSync cap 30. Report: `build/research/behavior/setcolor-check/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x8008c46c`. The script does not follow the BIOS vector.

Submit was seen on VSync 2 at `0x800216e0` with `a0` `0x80139078`, `sp` `0x80010b4c`, `ra` `0x80035f68`, matching the translated submit entry in the section above.

`0x8008c46c` was hit on the same VSync 2. Retail at `SetColorMatrix` entry: `pc` `0x8008c46c`, `a0` `0x80010ae4`, `sp` `0x80010aa4`, `ra` `0x8002182c`. The five words at `a0` are `0x00000400`, `0x04000000`, `0x00000000`, `0x00000400`, and `0x800a0000` at offsets `+0`, `+4`, `+8`, `+12`, and `+16`. `a0` is `sp+0x40`.

The halfword stores before the call write `0x400` at `sp+0x40`, `sp+0x46`, and `sp+0x4c`, and write 0 at the other low halves through `sp+0x50`. The image word at `sp+0x50` (`0x80010af4`) is `0x800a7e68` before those stores. Clearing its low half leaves `0x800a0000`. That is the fifth word. These five words match that stack. The next call is `jal` `0x8007abf8` at `0x80021838`.

## First `0x8007abf8` after `SetColorMatrix` from the same fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_after_setcolor.lua`. One run, VSync cap 30. Report: `build/research/behavior/after-setcolor/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x8008c46c`, then the next execution of `0x8007abf8` with `ra` `0x80021840`. The script does not follow the BIOS vector.

Submit and `SetColorMatrix` were seen on VSync 2, matching the sections above.

The `0x8007abf8` call from `jal` at `0x80021838` was hit on the same VSync 2. Retail at entry: `pc` `0x8007abf8`, `a0` `0x80010ac4`, `a1` `0x00001000`, `a2` `0x00000a00`, `a3` `0x00001000`, `sp` `0x80010aa4`, `ra` `0x80021840`. `ra` matches the return site after `SetColorMatrix`. `a0` is `sp+0x20`. `addiu` at `0x80021830` writes `a1` `0x1000`. `addiu` at `0x80021834` writes `a2` `0xa00`. Those three match. The caller does not write `a3` between `0x800216e0` and this call. The fixture `a3` at submit entry is `0x01000000`. The only earlier call that can change it is `jal` `0x80013204` at `0x80021754`.

## Return from `jal` `0x80013204` at `0x80021754` on the same submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_early_return.lua`. One run, VSync cap 30. Report: `build/research/behavior/early-return/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x8002175c`. The script does not follow the BIOS vector.

Submit was seen on VSync 2. Retail at submit entry: `pc` `0x800216e0`, `a0` `0x80139078`, `a3` `0x01000000`, `sp` `0x80010b4c`, `ra` `0x80035f68`, matching the translated submit entry above.

`0x8002175c` was not hit before the VSync cap. The run stopped on VSync 30 with `return_hit` false. No `v0`, `sp`, or post-call `a3` were recorded at the return site.

`beq` at `0x80021748` is `beq t0, zero, 0x8002177c`. The taken side skips the `jal`. Both sides can still reach `SetColorMatrix`, so that later call does not show which side ran. No instruction from `0x800216e0` through `0x80021838` writes `a3`. `SetColorMatrix` does not write it either. If the branch were taken, `a3` would stay the entry value `0x01000000`. The call at `0x8007abf8` has `a3` `0x1000`. The next checkpoint is `t0` at `0x80021748`.

## `t0` at `beq` `0x80021748` on the same submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_branch_t0.lua`. One run, VSync cap 30. Report: `build/research/behavior/branch-t0/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x80021748`. The script does not follow the BIOS vector.

Submit was seen on VSync 2 at `0x800216e0` with `a0` `0x80139078`, `a3` `0x01000000`, `sp` `0x80010b4c`, `ra` `0x80035f68`, matching the submit sections above.

`0x80021748` was hit on the same VSync 2. Retail at the `beq`: `pc` `0x80021748`, `t0` `0x00000000`, `v0` `0x80139f54`, `a3` `0x01000000`, `sp` `0x80010aa4`, `ra` `0x80035f68`. `t0` equals zero, so the branch is taken and `jal` `0x80013204` at `0x80021754` is skipped. `a3` is still the submit entry value.

`addu` at `0x8002183c` is the delay slot of `jal` `0x8007abf8`. It copies `a1` into `a3`. `a1` is `0x1000`, so `a3` becomes `0x1000` at the call. That matches the recorded argument. The branch and the later `a3` agree. The next call is `jal` `0x8007acb0` at `0x80021854`.

## First `0x8007acb0` from `jal` at `0x80021854` on the same submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_rot_call.lua`. One run, VSync cap 30. Report: `build/research/behavior/rot-call/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x8007acb0` with `ra` `0x8002185c`. The script does not follow the BIOS vector.

Submit was seen on VSync 2 at `0x800216e0` with `a0` `0x80139078`, `sp` `0x80010b4c`, `ra` `0x80035f68`, matching the submit sections above.

The `0x8007acb0` call from `jal` at `0x80021854` was hit on the same VSync 2. Retail at entry: `pc` `0x8007acb0`, `a0` `0x80010ac4`, `a1` `0x00005000`, `a2` `0x00000000`, `a3` `0x0000c3d8`, `sp` `0x80010aa4`, `ra` `0x8002185c`. `a0` is `sp+0x20`. `addiu` at `0x80021844` writes `a1` `0x5000`. `addu` at `0x80021848` writes `a2` 0. `lhu` at `0x80021850` loads `a3` from `0x8009f364`. The image halfword there is `0xc3d8`. All four arguments match. The next call is `jal` `0x8007b128` at `0x80021868`.

## First `0x8007b128` from `jal` at `0x80021868` on the same submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_trans_call.lua`. One run, VSync cap 30. Report: `build/research/behavior/trans-call/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x8007b128` with `ra` `0x80021870`. The script does not follow the BIOS vector.

Submit was seen on VSync 2 at `0x800216e0` with `a0` `0x80139078`, `sp` `0x80010b4c`, `ra` `0x80035f68`, matching the submit sections above.

The `0x8007b128` call from `jal` at `0x80021868` was hit on the same VSync 2. Retail at entry: `pc` `0x8007b128`, `a0` `0x80010ac4`, `a1` `0x00000000`, `a2` `0x00000000`, `a3` `0x00000200`, `sp` `0x80010aa4`, `ra` `0x80021870`. `a0` is `sp+0x20`. `addu` at `0x80021860` writes `a1` 0. `addu` at `0x80021864` copies that into `a2`. The delay slot `addiu` at `0x8002186c` writes `a3` `0x200`. All four arguments match. The next call is `jal` `0x8007e130` at `0x8002188c`.

## First `0x8007e130` from `jal` at `0x8002188c` on the same submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_geom_call.lua`. One run, VSync cap 30. Report: `build/research/behavior/geom-call/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x8007e130` with `ra` `0x80021894`. The script does not follow the BIOS vector.

Submit was seen on VSync 2 at `0x800216e0` with `a0` `0x80139078`, `sp` `0x80010b4c`, `ra` `0x80035f68`, matching the submit sections above.

The `0x8007e130` call from `jal` at `0x8002188c` was hit on the same VSync 2. Retail at entry: `pc` `0x8007e130`, `a0` `0x00000080`, `a1` `0x000000d2`, `a2` `0x00000000`, `a3` `0x00000200`, `sp` `0x80010aa4`, `ra` `0x80021894`. `addiu` at `0x80021858` writes `s2` `0xd2`. `lw` at `0x80021874` loads `0x8009f820`. The image word there is 3. `bne` at `0x8002187c` compares it with 4, so the branch is taken and `addiu` at `0x80021884` does not replace `s2` with `0x5a`. `addiu` at `0x80021888` writes `a0` `0x80`. The delay slot copies `s2` into `a1`. `a2` and `a3` stay 0 and `0x200`. All four arguments match. The next call is `jal` `0x8007afa0` at `0x800218c4`.

## First `0x8007afa0` from `jal` at `0x800218c4` on the same submit fixture

Fixture: `build/research/behavior/alpine-control/after-cross.sstate`. USA cue `Army Men 3D (USA)/Army Men 3D (USA).cue`. PCSX-Redux interpreter, OpenBIOS, no memory card argument on the command line. Script: `tools/pcsx/capture_scale_call.lua`. One run, VSync cap 30. Report: `build/research/behavior/scale-call/report.jsonl`. Break on the first execution of `0x800216e0`, then the next execution of `0x8007afa0` with `ra` `0x800218cc`. The script does not follow the BIOS vector.

Submit was seen on VSync 2 at `0x800216e0` with `a0` `0x80139078`, `sp` `0x80010b4c`, `ra` `0x80035f68`, matching the submit sections above.

The `0x8007afa0` call from `jal` at `0x800218c4` was hit on the same VSync 2. Retail at entry: `pc` `0x8007afa0`, `a0` `0x80010ae4`, `a1` `0x80010ac4`, `a2` `0x80010ae4`, `a3` `0x00000200`, `sp` `0x80010aa4`, `ra` `0x800218cc`. `ra` matches the return site after `0x8007e130`. `a0` and `a2` are `sp+0x40`, the same stack matrix block as `SetColorMatrix`. `a1` is `sp+0x20`. `addiu` at `0x800218a8` writes `a2` `0x200`. The delay slot `addu` at `0x800218c0` copies `a0` into `a2`. `a3` stays `0x200` from the prior `addiu` at `0x8002186c`. These values agree with the instructions and the image. They are not a translated-execution comparison. The next check is one batched boundary trace, not another single call.