# Function at 0x8007ab9c

The inventory size is 92 bytes. `jal` at `0x80019030` reaches it from
`FUN_80018c28`. The delay slot masks `a1` with `0xffff`.

`a1`, `a2`, and `a3` are masked to 16 bits and shifted right by 4.
Those three halves are the arguments to `RotMatrixZYX` at `0x8008ccdc`.
`python3 tools/sdk_match.py` names that address. `a0` of that call is
the shifted angles. `a1` is the matrix pointer, which was this
function's `a0`. This note does not enter `RotMatrixZYX`.

After the call returns, the words at matrix offsets 20, 24, and 28 are
set to 0. Those are the translation words that follow the 20-byte
rotation. `jr ra` restores the saved registers.

In the Alpine object, the first angle is the half at `+0x30` plus
`0x4000`, from the instruction before this call. The other two angles
are the halves at `+0x34` and `+0x38`. During Up, `+0x30` and `+0x38`
changed and `+0x34` stayed 0. The short vector that `ApplyMatrixSV`
rotates stayed `(0, 0x1c00, 0)`.

## Our code

`call_8007ab9c` shifts the three angles and calls the supplied
function. It then clears the three translation words. The retail
callee is `RotMatrixZYX`. The host check uses the angles taken from
the object words `0xba54` and `0xb8e4` after the low halves are
selected, plus the `0x4000` already added to the first. No ledger row
is added. The matrix multiply is [call-8008c23c.md](call-8008c23c.md).
