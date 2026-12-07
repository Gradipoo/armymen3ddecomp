# Verification of 0x8008c23c

The check is `ctest` name `call_8008c23c`. The inputs are the matrix and
the short vector read from one retail `ApplyMatrixSV` call while Up was
held in the Alpine savestate. The three result halves are the ones that
call stored. `call_8008c23c` reproduces them.

Scope: this 92-byte body and that one captured call. The fraction shift
is arithmetic. The check does not execute the GTE in the emulator again,
and it does not cover `RotMatrixZYX`. It does not show that the derived
point is the player position.
