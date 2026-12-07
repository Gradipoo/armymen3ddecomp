# rcos at 0x8008ad7c

USA SLUS-00491. `tools/sdk_names.txt` names this address `rcos`. The
inventory size is 160 bytes. The body has no `jal`. It does not call
`rsin` at `0x8008acac` or `sin_1` at `0x8008ace8`.

`FUN_80018c28` calls it from `0x80018d5c` and again from `0x80018ddc`.
The first of those follows the `rsin` call at `0x80018d38`. See
[call-8008acac.md](call-8008acac.md).

`rcos` keeps cosine even. A negative angle is replaced by its 32-bit
negation. The low 12 bits then select the sample, and the result is
not negated a second time. Negation wraps, so the most negative input
uses angle 0 and returns 4096.

The signed halfwords at `0x800b7718` are the same quarter wave as the
first `0x401` entries of `kSin4096` in `components/exe/sin_4096.inc`.
One turn is 4096. The radius is 4096. The other two load bases in this
function, `0x800b6f18` and `0x800b5f18`, are that same array shifted by
`0x400` and `0xc00` entries. Every index stays in 0 through `0x400`:

- below `0x401`, entry `0x400` minus the angle
- below `0x801`, the negation of entry angle minus `0x400`
- below `0xc01`, the negation of entry `0xc00` minus the angle
- otherwise, entry angle minus `0xc00`

`call_8008ad7c` checks those folds. A host test is not a byte match.
`ApplyMatrixLV` at `0x8008b98c` is the next named SDK call in the same
caller, at `0x80018f2c`.
