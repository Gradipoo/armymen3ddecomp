# GTE operations

Counts are a raw bit mask over aligned text words. Capstone is
not used. A GTE command is a word whose bits 31-26 are `0x12`
and whose bit 25 is set. The low 25 bits follow the psx-spx
command layout: opcode in bits 0-5, `lm` in bit 10, `cv` in
bits 13-14, `v` in bits 15-16, `mx` in bits 17-18, and `sf` in
bit 19. `mfc2`, `cfc2`, `mtc2`, and `ctc2` count the `rd` field.
`lwc2` and `swc2` count the `rt` field.

The text holds 91 command words. A function is reachable
when a direct `jal` or `j` chain from `entry_point`
(`0x8007f9f8`) reaches it. `jalr` is not followed.
51 command words sit in that closure. 40 are outside it, including 8 in `func_80066DAC`. 7 of those outside words set `mx`, `v`, or `cv` on an opcode other than MVMVA.
The tables below count only reachable functions. game is every
reachable GAME tag. libgte is every reachable function tagged
libgte. other is every remaining reachable span.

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
| `0x8006ec84` | `func_8006EBBC` | yes | near move |
| `0x8006ed18` | `func_8006EBBC` | yes | near move |
| `0x8006ed2c` | `func_8006EBBC` | yes | near move |
| `0x80071624` | `func_80071624` | yes | stack prologue |
| `0x8007216c` | `func_80072000` | yes | near move |
| `0x800721c4` | `func_80072000` | yes | near move |
| `0x800722b8` | `func_80072000` | yes | near move |
| `0x80072340` | `func_80072000` | yes | near move |
| `0x8007242c` | `func_80072000` | yes | near move |
| `0x80072514` | `func_80072000` | yes | near move |
| `0x8007270c` | `func_80072000` | yes | near move |
| `0x8007272c` | `func_80072000` | yes | near move |
| `0x80072790` | `func_80072000` | yes | near move |
| `0x80072884` | `func_80072000` | yes | near move |
| `0x8007290c` | `func_80072000` | yes | near move |
| `0x800729f8` | `func_80072000` | yes | near move |
| `0x80072ae0` | `func_80072000` | yes | near move |
| `0x80072ccc` | `func_80072000` | yes | near move |
| `0x80072cec` | `func_80072000` | yes | near move |
| `0x8007f23c` | `func_8007F04C` | no | near move |
| `0x8007f28c` | `func_8007F04C` | no | near move |
| `0x8007f3a8` | `func_8007F04C` | no | near move |
| `0x8007f47c` | `func_8007F3C8` | yes | near move |
| `0x8007f4cc` | `func_8007F3C8` | yes | near move |

## game

| op | register or command | count |
|---|---|---:|
| command | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | 3 |
| command | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | 4 |
| command | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| lwc2 | 0 | 3 |
| lwc2 | 1 | 3 |
| lwc2 | 12 | 4 |
| lwc2 | 13 | 3 |
| lwc2 | 14 | 3 |
| lwc2 | 2 | 1 |
| lwc2 | 3 | 1 |
| lwc2 | 4 | 1 |
| lwc2 | 5 | 1 |
| mfc2 | 0 | 1 |
| mfc2 | 1 | 1 |
| mfc2 | 16 | 5 |
| mfc2 | 17 | 10 |
| mfc2 | 18 | 10 |
| mfc2 | 19 | 11 |
| mfc2 | 2 | 1 |
| mfc2 | 24 | 4 |
| mfc2 | 3 | 1 |
| mfc2 | 4 | 1 |
| mfc2 | 5 | 1 |
| mfc2 | 9 | 4 |
| mtc2 | 0 | 4 |
| mtc2 | 1 | 4 |
| mtc2 | 12 | 1 |
| mtc2 | 13 | 1 |
| mtc2 | 14 | 1 |
| mtc2 | 16 | 4 |
| mtc2 | 17 | 5 |
| mtc2 | 18 | 4 |
| mtc2 | 19 | 4 |
| mtc2 | 2 | 1 |
| mtc2 | 20 | 2 |
| mtc2 | 21 | 2 |
| mtc2 | 22 | 1 |
| mtc2 | 3 | 1 |
| mtc2 | 4 | 1 |
| mtc2 | 5 | 1 |
| mtc2 | 6 | 4 |
| swc2 | 12 | 37 |
| swc2 | 13 | 33 |
| swc2 | 14 | 34 |
| swc2 | 20 | 8 |
| swc2 | 21 | 8 |
| swc2 | 22 | 4 |
| swc2 | 6 | 16 |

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
| cfc2 | 24 | 9 |
| cfc2 | 25 | 9 |
| cfc2 | 26 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | 5 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=1 cv=0 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=2 cv=0 | 2 |
| command | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | 5 |
| command | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | 4 |
| command | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | 3 |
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
| lwc2 | 12 | 1 |
| mfc2 | 12 | 2 |
| mfc2 | 13 | 2 |
| mfc2 | 14 | 2 |
| mfc2 | 17 | 2 |
| mfc2 | 18 | 2 |
| mfc2 | 19 | 5 |
| mfc2 | 24 | 5 |
| mfc2 | 25 | 9 |
| mfc2 | 26 | 9 |
| mfc2 | 27 | 1 |
| mfc2 | 8 | 1 |
| mtc2 | 0 | 7 |
| mtc2 | 1 | 5 |
| mtc2 | 12 | 4 |
| mtc2 | 13 | 3 |
| mtc2 | 14 | 3 |
| mtc2 | 2 | 3 |
| mtc2 | 20 | 2 |
| mtc2 | 21 | 2 |
| mtc2 | 22 | 1 |
| mtc2 | 3 | 3 |
| mtc2 | 4 | 3 |
| mtc2 | 5 | 3 |
| mtc2 | 6 | 2 |
| swc2 | 12 | 31 |
| swc2 | 13 | 27 |
| swc2 | 14 | 32 |
| swc2 | 20 | 8 |
| swc2 | 21 | 8 |
| swc2 | 22 | 4 |
| swc2 | 6 | 16 |
