# GTE operations

Counts are a raw bit mask over each aligned word in the text
image, from the load address through `0x800987c4`. Capstone is
not used. A GTE command is a word whose bits 31-26 are `0x12`
and whose bit 25 is set. The low 25 bits follow the psx-spx
command layout: opcode in bits 0-5, `lm` in bit 10, `cv` in
bits 13-14, `v` in bits 15-16, `mx` in bits 17-18, and `sf` in
bit 19. `mfc2`, `cfc2`, `mtc2`, and `ctc2` count the `rd` field.
`lwc2` and `swc2` count the `rt` field.

game is every GAME tag. libgte is every function tagged libgte.
other is every remaining span, including untagged code.

The body at `0x80066c2c` (through `0x80066c54`) loads VXY0 and
VZ0, executes RTPS (`0x4a180001`), reads SZ3, and stores SXY2.
`tools/sdk_names.txt` has `RotTrans` at `0x8008c71c` and no
`RotTransPers` symbol. Callers of this body are `0x800183e4`
and `0x8003be98`. The command test counts this body.

7 command words have `mx`, `v`, or `cv` set on an opcode
other than MVMVA. They sit in `func_80066DAC`. GUESS: those words are
data in the span, not executed commands. The mask still counts them.

## game

| op | register or command | count |
|---|---|---:|
| cfc2 | 23 | 3 |
| command | 0x18 opcode=0x18 sf=1 lm=0 mx=1 v=3 cv=2 | 1 |
| command | CDP opcode=0x14 sf=1 lm=1 mx=3 v=1 cv=1 | 2 |
| command | DPCS opcode=0x10 sf=0 lm=1 mx=2 v=1 cv=1 | 1 |
| command | DPCS opcode=0x10 sf=1 lm=0 mx=1 v=3 cv=2 | 1 |
| command | DPCS opcode=0x10 sf=1 lm=1 mx=3 v=1 cv=1 | 2 |
| command | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | 2 |
| command | GPL opcode=0x3e sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | 3 |
| command | NCS opcode=0x1e sf=1 lm=1 mx=0 v=0 cv=0 | 5 |
| command | NCT opcode=0x20 sf=1 lm=1 mx=0 v=0 cv=0 | 3 |
| command | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | 3 |
| command | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| lwc2 | 0 | 8 |
| lwc2 | 1 | 8 |
| lwc2 | 12 | 4 |
| lwc2 | 13 | 3 |
| lwc2 | 14 | 7 |
| lwc2 | 15 | 3 |
| lwc2 | 16 | 2 |
| lwc2 | 18 | 4 |
| lwc2 | 19 | 4 |
| lwc2 | 2 | 3 |
| lwc2 | 3 | 3 |
| lwc2 | 4 | 4 |
| lwc2 | 5 | 3 |
| lwc2 | 7 | 3 |
| lwc2 | 9 | 1 |
| mfc2 | 0 | 1 |
| mfc2 | 1 | 1 |
| mfc2 | 10 | 2 |
| mfc2 | 11 | 2 |
| mfc2 | 16 | 5 |
| mfc2 | 17 | 10 |
| mfc2 | 18 | 10 |
| mfc2 | 19 | 13 |
| mfc2 | 2 | 1 |
| mfc2 | 20 | 1 |
| mfc2 | 21 | 1 |
| mfc2 | 22 | 1 |
| mfc2 | 24 | 4 |
| mfc2 | 3 | 1 |
| mfc2 | 4 | 1 |
| mfc2 | 5 | 1 |
| mfc2 | 9 | 7 |
| mtc2 | 0 | 5 |
| mtc2 | 1 | 5 |
| mtc2 | 10 | 3 |
| mtc2 | 11 | 3 |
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
| mtc2 | 8 | 3 |
| mtc2 | 9 | 3 |
| swc2 | 11 | 2 |
| swc2 | 12 | 37 |
| swc2 | 13 | 33 |
| swc2 | 14 | 36 |
| swc2 | 20 | 10 |
| swc2 | 21 | 9 |
| swc2 | 22 | 5 |
| swc2 | 24 | 7 |
| swc2 | 25 | 3 |
| swc2 | 29 | 5 |
| swc2 | 30 | 2 |
| swc2 | 31 | 3 |
| swc2 | 6 | 22 |
| swc2 | 8 | 3 |
| swc2 | 9 | 3 |

## libgte

| op | register or command | count |
|---|---|---:|
| cfc2 | 0 | 4 |
| cfc2 | 1 | 1 |
| cfc2 | 2 | 4 |
| cfc2 | 3 | 1 |
| cfc2 | 31 | 1 |
| cfc2 | 4 | 4 |
| cfc2 | 5 | 1 |
| cfc2 | 6 | 1 |
| cfc2 | 7 | 1 |
| command | AVSZ3 opcode=0x2d sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | AVSZ4 opcode=0x2e sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | DCPL opcode=0x29 sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | DPCT opcode=0x2a sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | GPF opcode=0x3d sf=0 lm=0 mx=0 v=0 cv=0 | 1 |
| command | GPF opcode=0x3d sf=1 lm=0 mx=0 v=0 cv=0 | 8 |
| command | INTPL opcode=0x11 sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | MVMVA opcode=0x12 sf=0 lm=0 mx=0 v=3 cv=3 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | 1 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=3 | 14 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=3 cv=3 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=1 mx=2 v=3 cv=1 | 1 |
| command | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | 1 |
| command | OP opcode=0x0c sf=0 lm=0 mx=0 v=0 cv=0 | 1 |
| command | OP opcode=0x0c sf=1 lm=0 mx=0 v=0 cv=0 | 3 |
| command | SQR opcode=0x28 sf=0 lm=1 mx=0 v=0 cv=0 | 2 |
| command | SQR opcode=0x28 sf=1 lm=1 mx=0 v=0 cv=0 | 1 |
| ctc2 | 0 | 16 |
| ctc2 | 1 | 9 |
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
| ctc2 | 2 | 16 |
| ctc2 | 20 | 1 |
| ctc2 | 24 | 2 |
| ctc2 | 25 | 2 |
| ctc2 | 26 | 2 |
| ctc2 | 27 | 1 |
| ctc2 | 28 | 1 |
| ctc2 | 29 | 1 |
| ctc2 | 3 | 9 |
| ctc2 | 30 | 1 |
| ctc2 | 4 | 16 |
| ctc2 | 5 | 2 |
| ctc2 | 6 | 2 |
| ctc2 | 7 | 2 |
| ctc2 | 8 | 1 |
| ctc2 | 9 | 1 |
| lwc2 | 0 | 3 |
| lwc2 | 1 | 3 |
| lwc2 | 10 | 7 |
| lwc2 | 11 | 7 |
| lwc2 | 20 | 1 |
| lwc2 | 21 | 1 |
| lwc2 | 22 | 1 |
| lwc2 | 6 | 2 |
| lwc2 | 9 | 7 |
| mfc2 | 0 | 1 |
| mfc2 | 1 | 1 |
| mfc2 | 10 | 21 |
| mfc2 | 11 | 17 |
| mfc2 | 2 | 1 |
| mfc2 | 24 | 1 |
| mfc2 | 25 | 8 |
| mfc2 | 26 | 8 |
| mfc2 | 27 | 8 |
| mfc2 | 31 | 4 |
| mfc2 | 7 | 2 |
| mfc2 | 9 | 21 |
| mtc2 | 0 | 13 |
| mtc2 | 1 | 13 |
| mtc2 | 10 | 15 |
| mtc2 | 11 | 15 |
| mtc2 | 12 | 1 |
| mtc2 | 13 | 1 |
| mtc2 | 14 | 1 |
| mtc2 | 16 | 1 |
| mtc2 | 17 | 2 |
| mtc2 | 18 | 2 |
| mtc2 | 19 | 2 |
| mtc2 | 2 | 1 |
| mtc2 | 30 | 4 |
| mtc2 | 8 | 12 |
| mtc2 | 9 | 15 |
| swc2 | 10 | 1 |
| swc2 | 11 | 5 |
| swc2 | 20 | 1 |
| swc2 | 21 | 1 |
| swc2 | 22 | 3 |
| swc2 | 25 | 6 |
| swc2 | 26 | 6 |
| swc2 | 27 | 6 |
| swc2 | 9 | 1 |

## other

| op | register or command | count |
|---|---|---:|
| cfc2 | 0 | 2 |
| cfc2 | 1 | 2 |
| cfc2 | 10 | 1 |
| cfc2 | 11 | 1 |
| cfc2 | 12 | 1 |
| cfc2 | 13 | 1 |
| cfc2 | 14 | 1 |
| cfc2 | 15 | 1 |
| cfc2 | 16 | 1 |
| cfc2 | 17 | 1 |
| cfc2 | 18 | 1 |
| cfc2 | 19 | 1 |
| cfc2 | 2 | 2 |
| cfc2 | 20 | 1 |
| cfc2 | 21 | 1 |
| cfc2 | 22 | 1 |
| cfc2 | 23 | 1 |
| cfc2 | 24 | 12 |
| cfc2 | 25 | 12 |
| cfc2 | 26 | 5 |
| cfc2 | 27 | 1 |
| cfc2 | 28 | 1 |
| cfc2 | 29 | 1 |
| cfc2 | 3 | 2 |
| cfc2 | 30 | 1 |
| cfc2 | 4 | 2 |
| cfc2 | 5 | 2 |
| cfc2 | 6 | 2 |
| cfc2 | 7 | 2 |
| cfc2 | 8 | 1 |
| cfc2 | 9 | 1 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=0 cv=0 | 6 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=1 cv=0 | 2 |
| command | MVMVA opcode=0x12 sf=1 lm=0 mx=0 v=2 cv=0 | 2 |
| command | NCLIP opcode=0x06 sf=0 lm=0 mx=0 v=0 cv=0 | 5 |
| command | RTPS opcode=0x01 sf=1 lm=0 mx=0 v=0 cv=0 | 6 |
| command | RTPT opcode=0x30 sf=1 lm=0 mx=0 v=0 cv=0 | 3 |
| ctc2 | 0 | 6 |
| ctc2 | 1 | 6 |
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
| ctc2 | 2 | 6 |
| ctc2 | 20 | 1 |
| ctc2 | 21 | 1 |
| ctc2 | 22 | 1 |
| ctc2 | 23 | 1 |
| ctc2 | 24 | 1 |
| ctc2 | 25 | 1 |
| ctc2 | 26 | 1 |
| ctc2 | 27 | 1 |
| ctc2 | 28 | 1 |
| ctc2 | 29 | 2 |
| ctc2 | 3 | 6 |
| ctc2 | 30 | 2 |
| ctc2 | 4 | 6 |
| ctc2 | 5 | 6 |
| ctc2 | 6 | 6 |
| ctc2 | 7 | 6 |
| ctc2 | 8 | 1 |
| ctc2 | 9 | 1 |
| lwc2 | 0 | 1 |
| lwc2 | 1 | 1 |
| lwc2 | 10 | 1 |
| lwc2 | 11 | 1 |
| lwc2 | 12 | 2 |
| lwc2 | 13 | 1 |
| lwc2 | 14 | 1 |
| lwc2 | 16 | 1 |
| lwc2 | 17 | 1 |
| lwc2 | 18 | 1 |
| lwc2 | 19 | 1 |
| lwc2 | 2 | 1 |
| lwc2 | 20 | 1 |
| lwc2 | 21 | 1 |
| lwc2 | 22 | 1 |
| lwc2 | 25 | 1 |
| lwc2 | 26 | 1 |
| lwc2 | 27 | 1 |
| lwc2 | 3 | 1 |
| lwc2 | 4 | 1 |
| lwc2 | 5 | 1 |
| lwc2 | 6 | 1 |
| lwc2 | 8 | 1 |
| lwc2 | 9 | 1 |
| mfc2 | 12 | 2 |
| mfc2 | 13 | 2 |
| mfc2 | 14 | 2 |
| mfc2 | 17 | 2 |
| mfc2 | 18 | 2 |
| mfc2 | 19 | 6 |
| mfc2 | 24 | 5 |
| mfc2 | 25 | 10 |
| mfc2 | 26 | 10 |
| mfc2 | 27 | 2 |
| mfc2 | 8 | 2 |
| mtc2 | 0 | 9 |
| mtc2 | 1 | 7 |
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
| swc2 | 0 | 1 |
| swc2 | 1 | 1 |
| swc2 | 10 | 1 |
| swc2 | 11 | 1 |
| swc2 | 12 | 32 |
| swc2 | 13 | 28 |
| swc2 | 14 | 34 |
| swc2 | 16 | 1 |
| swc2 | 17 | 1 |
| swc2 | 18 | 1 |
| swc2 | 19 | 1 |
| swc2 | 2 | 1 |
| swc2 | 20 | 9 |
| swc2 | 21 | 9 |
| swc2 | 22 | 5 |
| swc2 | 25 | 1 |
| swc2 | 26 | 1 |
| swc2 | 27 | 1 |
| swc2 | 3 | 1 |
| swc2 | 4 | 1 |
| swc2 | 5 | 1 |
| swc2 | 6 | 17 |
| swc2 | 8 | 1 |
| swc2 | 9 | 1 |

## non-MVMVA commands with mx, v, or cv set

| address | word | span |
|---|---|---|
| `0x800696a0` | `0x4b4ebe10` | func_80066DAC |
| `0x80069a8c` | `0x4b4ebe14` | func_80066DAC |
| `0x80069d9c` | `0x4b4ebe10` | func_80066DAC |
| `0x8006a1a8` | `0x4b4ebe14` | func_80066DAC |
| `0x8006d410` | `0x4bc4ad10` | func_80066DAC |
| `0x8006d87c` | `0x4b5bd218` | func_80066DAC |
| `0x8006d898` | `0x4b5bd210` | func_80066DAC |

## opcode 0x12, bit 25 clear, rs not a move

These words are not commands and are not counted above.

| address | word |
|---|---|
| `0x8006d024` | `0x48690314` |
| `0x8006d078` | `0x48690314` |
| `0x8006d7d8` | `0x49a2d41c` |
| `0x8006d7fc` | `0x49a2d418` |
| `0x8006d8c0` | `0x49a2d414` |
| `0x8006dab8` | `0x49a2d410` |
