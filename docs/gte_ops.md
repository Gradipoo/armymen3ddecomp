# GTE operations

Counts are a raw bit mask over aligned text words. Capstone is
not used. A GTE command is a word whose bits 31-26 are `0x12`
and whose bit 25 is set. The low 25 bits follow the psx-spx
command layout: opcode in bits 0-5, `lm` in bit 10, `cv` in
bits 13-14, `v` in bits 15-16, `mx` in bits 17-18, and `sf` in
bit 19. `mfc2`, `cfc2`, `mtc2`, and `ctc2` count the `rd` field.
`lwc2` and `swc2` count the `rt` field.

The text holds 91 command words. Every one is listed
below. REACHABLE-DIRECT means a `jal` or `j` chain from
`entry_point` (`0x8007f9f8`) reaches the function, including a
jump into its body. REACHABLE-INDIRECT means a reached function
forms, stores, or loads the address, or `jalr`s a constant target,
and later `jal` or `j` edges are followed from there.
51 words are REACHABLE-DIRECT. Classes: 51 REACHABLE-DIRECT, 3 REACHABLE-INDIRECT, 30 UNREACHED, 7 DATA.

`func_8007F04C` is REACHABLE-INDIRECT. `entry_point` calls
`0x800251f8`, which forms `0x80022c1c`. That calls `0x8006eeb8`,
which forms `0x80064420`, which calls `0x8006f12c`, which jumps to
`0x8007f178` inside `func_8007F04C`. The three direct callers
`0x8003412c`, `0x80043260`, and `0x80044864` are themselves unreached.
The three command words there have cop2 moves beside them.

`func_80066DAC` has no `jal`, `j`, pointer word, or lui/addiu of
its address. One word, the GPF at `0x80066de8`, sits in an
instruction stream (`mtc2` before it, `mfc2` after it) and is
UNREACHED. The other seven are DATA: `mx`, `v`, or `cv` is set on
a non-MVMVA opcode, or the opcode is not in the psx-spx list
(`0x18` at `0x8006d87c`), and no cop2 move is within 8 words.
Two of them repeat: `0x4b4ebe10` has the same neighbors
`0x00132c2c` and `0x39633718` at `0x800696a0` and `0x80069d9c`.

The body at `0x80066c2c` loads VXY0 and VZ0, executes RTPS
(`0x4a180001`), reads SZ3, and stores SXY2. It is outside the
direct-call closure. The command test still counts that body.
`tools/sdk_names.txt` has `RotTrans` at `0x8008c71c` and no
`RotTransPers` symbol.

## Untagged command words

These are the command words whose function is not tagged GAME
or libgte. `near move` means a cop2 move within three
instructions. `stack prologue` means the next word is
`addiu sp, sp, imm`. `func_8007F04C` is outside the closure.

| address | function | in closure | evidence |
|---|---|---|---|
| `0x8007f23c` | `func_8007F04C` | no | near move |
| `0x8007f28c` | `func_8007F04C` | no | near move |
| `0x8007f3a8` | `func_8007F04C` | no | near move |

## All command words

| address | command | function | class |
|---|---|---|---|
| `0x80066ba4` | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80066B7C` | REACHABLE-DIRECT |
| `0x80066c00` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80066B7C` | REACHABLE-DIRECT |
| `0x80066c3c` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80066C2C` | UNREACHED |
| `0x80066c64` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80066C54` | UNREACHED |
| `0x80066ca4` | NCT opcode=0x20 sf=1 lm=1 mx=0 v=0 cv=0 | `func_80066C7C` | UNREACHED |
| `0x80066ce4` | NCT opcode=0x20 sf=1 lm=1 mx=0 v=0 cv=0 | `func_80066C7C` | UNREACHED |
| `0x80066d30` | NCT opcode=0x20 sf=1 lm=1 mx=0 v=0 cv=0 | `func_80066D08` | UNREACHED |
| `0x80066d7c` | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | `func_80066D08` | UNREACHED |
| `0x80066de8` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `func_80066DAC` | UNREACHED |
| `0x800696a0` | DPCS opcode=0x10 sf=1 lm=1 mx=3 v=1 cv=1 | `func_80066DAC` | DATA |
| `0x80069a8c` | CDP opcode=0x14 sf=1 lm=1 mx=3 v=1 cv=1 | `func_80066DAC` | DATA |
| `0x80069d9c` | DPCS opcode=0x10 sf=1 lm=1 mx=3 v=1 cv=1 | `func_80066DAC` | DATA |
| `0x8006a1a8` | CDP opcode=0x14 sf=1 lm=1 mx=3 v=1 cv=1 | `func_80066DAC` | DATA |
| `0x8006d410` | DPCS opcode=0x10 sf=0 lm=1 mx=2 v=1 cv=1 | `func_80066DAC` | DATA |
| `0x8006d87c` | 0x18 opcode=0x18 sf=1 lm=0 mx=1 v=3 cv=2 | `func_80066DAC` | DATA |
| `0x8006d898` | DPCS opcode=0x10 sf=1 lm=0 mx=1 v=3 cv=2 | `func_80066DAC` | DATA |
| `0x8006eaf0` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `func_8006EAAC` | UNREACHED |
| `0x8006eb28` | GPL opcode=0x3e sf=1 lm=0 mx=0 v=0 cv=0 | `func_8006EAAC` | UNREACHED |
| `0x8006ec84` | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8006EBBC` | REACHABLE-DIRECT |
| `0x8006ed18` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8006EBBC` | REACHABLE-DIRECT |
| `0x8006ed2c` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8006EBBC` | REACHABLE-DIRECT |
| `0x8006f7bc` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_8006F19C` | REACHABLE-DIRECT |
| `0x8006f860` | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | `func_8006F19C` | REACHABLE-DIRECT |
| `0x8006f8f8` | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | `func_8006F19C` | REACHABLE-DIRECT |
| `0x8006f990` | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | `func_8006F19C` | REACHABLE-DIRECT |
| `0x8006fa20` | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | `func_8006F19C` | REACHABLE-DIRECT |
| `0x8007154c` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_80071500` | REACHABLE-DIRECT |
| `0x800715b8` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_80071500` | REACHABLE-DIRECT |
| `0x80071624` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_80071624` | REACHABLE-DIRECT |
| `0x8007216c` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x800721c4` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x800722b8` | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x80072340` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x8007242c` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=1 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x80072514` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=2 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x8007270c` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x8007272c` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x80072790` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x80072884` | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x8007290c` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x800729f8` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=1 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x80072ae0` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=2 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x80072ccc` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x80072cec` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `func_80072000` | REACHABLE-DIRECT |
| `0x8007f23c` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8007F04C` | REACHABLE-INDIRECT |
| `0x8007f28c` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8007F04C` | REACHABLE-INDIRECT |
| `0x8007f3a8` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8007F04C` | REACHABLE-INDIRECT |
| `0x8007f47c` | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8007F3C8` | REACHABLE-DIRECT |
| `0x8007f4cc` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | `func_8007F3C8` | REACHABLE-DIRECT |
| `0x8008b6dc` | SQR opcode=0x28 sf=0 lm=1 mx=0 v=0 cv=0 | `func_8008B6CC` | REACHABLE-DIRECT |
| `0x8008b768` | GPF opcode=0x3d sf=0 lm=0 mx=0 v=0 cv=0 | `func_8008B6CC` | REACHABLE-DIRECT |
| `0x8008b7cc` | OP opcode=0x0c sf=1 lm=0 mx=0 v=0 cv=0 | `MatrixNormal` | UNREACHED |
| `0x8008b7ec` | OP opcode=0x0c sf=1 lm=0 mx=0 v=0 cv=0 | `MatrixNormal` | UNREACHED |
| `0x8008b8c8` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix0` | REACHABLE-DIRECT |
| `0x8008b8f8` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix0` | REACHABLE-DIRECT |
| `0x8008b92c` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix0` | REACHABLE-DIRECT |
| `0x8008ba48` | MVMVA opcode=0x12 sf=0 lm=0 mx=0 v=3 cv=3 | `ApplyMatrixLV` | REACHABLE-DIRECT |
| `0x8008ba68` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=3 cv=3 | `ApplyMatrixLV` | REACHABLE-DIRECT |
| `0x8008bdc8` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `CompMatrixLV` | REACHABLE-DIRECT |
| `0x8008bdf8` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `CompMatrixLV` | REACHABLE-DIRECT |
| `0x8008be2c` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `CompMatrixLV` | REACHABLE-DIRECT |
| `0x8008bf10` | MVMVA opcode=0x12 sf=0 lm=0 mx=0 v=3 cv=3 | `CompMatrixLV` | REACHABLE-DIRECT |
| `0x8008bf30` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=3 cv=3 | `CompMatrixLV` | REACHABLE-DIRECT |
| `0x8008c018` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix` | REACHABLE-DIRECT |
| `0x8008c048` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix` | REACHABLE-DIRECT |
| `0x8008c07c` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix` | REACHABLE-DIRECT |
| `0x8008c128` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix2` | REACHABLE-DIRECT |
| `0x8008c158` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix2` | REACHABLE-DIRECT |
| `0x8008c18c` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `MulMatrix2` | REACHABLE-DIRECT |
| `0x8008c220` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `ApplyMatrix` | REACHABLE-DIRECT |
| `0x8008c270` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | `ApplyMatrixSV` | REACHABLE-DIRECT |
| `0x8008c51c` | MVMVA opcode=0x12 sf=1 lm=1 mx=2 v=3 cv=1 | `LightColor` | UNREACHED |
| `0x8008c54c` | DCPL opcode=0x29 sf=1 lm=0 mx=0 v=0 cv=0 | `DpqColorLight` | UNREACHED |
| `0x8008c574` | DPCT opcode=0x2a sf=1 lm=0 mx=0 v=0 cv=0 | `DpqColor3` | UNREACHED |
| `0x8008c5ac` | INTPL opcode=0x11 sf=1 lm=0 mx=0 v=0 cv=0 | `Intpl` | UNREACHED |
| `0x8008c5cc` | SQR opcode=0x28 sf=1 lm=1 mx=0 v=0 cv=0 | `Square12` | UNREACHED |
| `0x8008c5f4` | SQR opcode=0x28 sf=0 lm=1 mx=0 v=0 cv=0 | `Square0` | UNREACHED |
| `0x8008c61c` | AVSZ3 opcode=0x2d sf=1 lm=0 mx=0 v=0 cv=0 | `AverageSZ3` | UNREACHED |
| `0x8008c640` | AVSZ4 opcode=0x2e sf=1 lm=0 mx=0 v=0 cv=0 | `AverageSZ4` | UNREACHED |
| `0x8008c684` | OP opcode=0x0c sf=1 lm=0 mx=0 v=0 cv=0 | `OuterProduct12` | REACHABLE-DIRECT |
| `0x8008c6dc` | OP opcode=0x0c sf=0 lm=0 mx=0 v=0 cv=0 | `OuterProduct0` | UNREACHED |
| `0x8008c728` | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | `RotTrans` | UNREACHED |
| `0x8008c760` | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | `NormalClipS` | UNREACHED |
| `0x8008d544` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrix_gte` | UNREACHED |
| `0x8008d580` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrix_gte` | UNREACHED |
| `0x8008d5c0` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrix_gte` | UNREACHED |
| `0x8008d5e8` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrix_gte` | UNREACHED |
| `0x8008d754` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrixYXZ_gte` | UNREACHED |
| `0x8008d788` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrixYXZ_gte` | UNREACHED |
| `0x8008d7c4` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrixYXZ_gte` | UNREACHED |
| `0x8008d7e8` | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | `RotMatrixYXZ_gte` | UNREACHED |

## game

| op | register or command | count |
|---|---|---:|
| cfc2 | 24 | 9 |
| cfc2 | 25 | 9 |
| cfc2 | 26 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | 5 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=1 cv=0 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=2 cv=0 | 2 |
| command | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | 8 |
| command | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | 4 |
| command | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | 5 |
| command | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | 4 |
| ctc2 | 0 | 3 |
| ctc2 | 1 | 3 |
| ctc2 | 2 | 3 |
| ctc2 | 29 | 1 |
| ctc2 | 3 | 3 |
| ctc2 | 30 | 1 |
| ctc2 | 4 | 3 |
| ctc2 | 5 | 3 |
| ctc2 | 6 | 3 |
| ctc2 | 7 | 3 |
| lwc2 | 0 | 3 |
| lwc2 | 1 | 3 |
| lwc2 | 12 | 5 |
| lwc2 | 13 | 3 |
| lwc2 | 14 | 3 |
| lwc2 | 2 | 1 |
| lwc2 | 3 | 1 |
| lwc2 | 4 | 1 |
| lwc2 | 5 | 1 |
| mfc2 | 0 | 1 |
| mfc2 | 1 | 1 |
| mfc2 | 12 | 2 |
| mfc2 | 13 | 2 |
| mfc2 | 14 | 2 |
| mfc2 | 16 | 5 |
| mfc2 | 17 | 12 |
| mfc2 | 18 | 12 |
| mfc2 | 19 | 16 |
| mfc2 | 2 | 1 |
| mfc2 | 24 | 9 |
| mfc2 | 25 | 9 |
| mfc2 | 26 | 9 |
| mfc2 | 27 | 1 |
| mfc2 | 3 | 1 |
| mfc2 | 4 | 1 |
| mfc2 | 5 | 1 |
| mfc2 | 8 | 1 |
| mfc2 | 9 | 4 |
| mtc2 | 0 | 11 |
| mtc2 | 1 | 9 |
| mtc2 | 12 | 5 |
| mtc2 | 13 | 4 |
| mtc2 | 14 | 4 |
| mtc2 | 16 | 4 |
| mtc2 | 17 | 5 |
| mtc2 | 18 | 4 |
| mtc2 | 19 | 4 |
| mtc2 | 2 | 4 |
| mtc2 | 20 | 4 |
| mtc2 | 21 | 4 |
| mtc2 | 22 | 2 |
| mtc2 | 3 | 4 |
| mtc2 | 4 | 4 |
| mtc2 | 5 | 4 |
| mtc2 | 6 | 6 |
| swc2 | 12 | 68 |
| swc2 | 13 | 60 |
| swc2 | 14 | 66 |
| swc2 | 20 | 16 |
| swc2 | 21 | 16 |
| swc2 | 22 | 8 |
| swc2 | 6 | 32 |

## libgte

| op | register or command | count |
|---|---|---:|
| cfc2 | 0 | 1 |
| cfc2 | 2 | 1 |
| cfc2 | 4 | 1 |
| command | GPF opcode=0x3d sf=0 lm=0 mx=0 v=0 cv=0 | 1 |
| command | MVMVA opcode=0x12 sf=0 lm=0 mx=0 v=3 cv=3 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | 14 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=3 cv=3 | 2 |
| command | OP opcode=0x0c sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | SQR opcode=0x28 sf=0 lm=1 mx=0 v=0 cv=0 | 1 |
| ctc2 | 0 | 10 |
| ctc2 | 1 | 8 |
| ctc2 | 10 | 1 |
| ctc2 | 11 | 1 |
| ctc2 | 12 | 1 |
| ctc2 | 13 | 1 |
| ctc2 | 14 | 1 |
| ctc2 | 15 | 1 |
| ctc2 | 16 | 1 |
| ctc2 | 17 | 1 |
| ctc2 | 18 | 1 |
| ctc2 | 19 | 1 |
| ctc2 | 2 | 10 |
| ctc2 | 20 | 1 |
| ctc2 | 24 | 2 |
| ctc2 | 25 | 2 |
| ctc2 | 26 | 2 |
| ctc2 | 27 | 1 |
| ctc2 | 28 | 1 |
| ctc2 | 29 | 1 |
| ctc2 | 3 | 8 |
| ctc2 | 30 | 1 |
| ctc2 | 4 | 10 |
| ctc2 | 5 | 1 |
| ctc2 | 6 | 1 |
| ctc2 | 7 | 1 |
| ctc2 | 8 | 1 |
| ctc2 | 9 | 1 |
| lwc2 | 0 | 2 |
| lwc2 | 1 | 2 |
| lwc2 | 10 | 1 |
| lwc2 | 11 | 1 |
| lwc2 | 9 | 1 |
| mfc2 | 10 | 13 |
| mfc2 | 11 | 9 |
| mfc2 | 25 | 6 |
| mfc2 | 26 | 6 |
| mfc2 | 27 | 6 |
| mfc2 | 31 | 1 |
| mfc2 | 9 | 13 |
| mtc2 | 0 | 12 |
| mtc2 | 1 | 12 |
| mtc2 | 10 | 6 |
| mtc2 | 11 | 6 |
| mtc2 | 30 | 2 |
| mtc2 | 8 | 1 |
| mtc2 | 9 | 6 |
| swc2 | 11 | 4 |
| swc2 | 25 | 2 |
| swc2 | 26 | 2 |
| swc2 | 27 | 2 |

## other

| op | register or command | count |
|---|---|---:|
| none | 0 | 0 |
