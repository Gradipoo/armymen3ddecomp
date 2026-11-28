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