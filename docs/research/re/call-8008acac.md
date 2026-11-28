# rsin at 0x8008acac

USA SLUS-00491. `tools/sdk_names.txt` names this address `rsin`. The
inventory size is 60 bytes. The first caller in `FUN_80018c28` is the
`jal` at `0x80018d38`. See
[static-recomp-pilot.md](static-recomp-pilot.md).

`rsin` keeps the sign of the angle and calls `sin_1` at `0x8008ace8`.
A non-negative angle passes the low 12 bits. A negative angle passes
the low 12 bits of the negated value and negates the result. Negation
is a 32-bit wrap, so the most negative input returns 0.

`sin_1` reads the signed halfwords at `0x800b7718`. The first `0x401`
entries, index 0 through `0x400`, match `kSin4096` in
`components/exe/sin_4096.inc`. One turn is 4096. The radius is 4096.
Quadrants fold back into that quarter wave.

`call_8008acac` checks those folds. A host test is not a byte match.
`rcos` at `0x8008ad7c` is the next call in the same caller, at
`0x80018d5c`.
