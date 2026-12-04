# Function at 0x80075eec

`jalr` at `0x80079348` loads `v1` from `0x40(sp)` and jumps with
`a0` in `fp` and `a1` from `0(s1)`. The arriving `v1` is
`0x80075eec`. That body is 48 bytes. It sat between `FUN_80075e10`
and `FUN_80075f1c`.

It compares `a0` with `a1`. Equal returns 0. `a2` 0 uses unsigned
less-than, otherwise signed. The other side returns 1 or -1. The
owner-disc probe hits this `jalr` while `0x8009f82c` holds `alp1.obj`.

Adding the body to the function inventory lets the generated program
run that `jalr`.
