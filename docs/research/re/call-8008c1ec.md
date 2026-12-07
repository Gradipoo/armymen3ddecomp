# Function at 0x8008c1ec

`python3 tools/sdk_match.py` names this address `ApplyMatrix`. The
inventory size is 80 bytes. Twenty-five `jal` sites target it, including
`0x800310c0` and `0x80031100`.

The five words at `a0` are written into the rotation matrix with
`ctc2`. The two words at `a1` are written into vector 0 with `lwc2`.
The command is the same `MVMVA` as [call-8008c23c.md](call-8008c23c.md):
fraction shift, rotation matrix, vector 0, no translation. `swc2`
stores MAC1, MAC2, and MAC3 at `a2`, `a2+4`, and `a2+8`. `v0` is `a2`.

`ApplyMatrixSV` stores the same products narrowed to signed halves.
This body stores the 32-bit shifted sums. The Alpine capture was of
`ApplyMatrixSV`, not of this address. The host check uses that captured
matrix and vector and expects `1247`, `-7056`, and `-252`. That is the
shared multiply. It is not a separate execution of this address. No
ledger row is added.
