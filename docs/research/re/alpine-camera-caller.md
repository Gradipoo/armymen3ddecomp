# Caller through 0x80019778

The watch `ra` values are not a separate caller. Both are returns from
`abs` inside `FUN_80018c28`. `jal` at `0x80019770` targets `0x8007fdcc`
and sets `ra` to `0x80019778`. `jal` at `0x80019798` targets the same
`abs` and sets `ra` to `0x800197a0`. `tools/sdk_names.txt` names
`0x8007fdcc` `abs`. This note does not enter that body.

`jal` sites of `0x80018c28` are `0x8001bb68`, `0x8001c530`, `0x80034114`,
`0x80034394`, and `0x800577e0`. The watch did not record those addresses
in `ra`.

## The stored expression

`0x800197fc` through `0x8001984c` has no branch. Ghidra pcode for that
slice is `INT_SUB`, `INT_SRIGHT` by 2, then `INT_ADD`. The listing stays
in `build/ghidra/slice-80019814.txt`. The whole of `FUN_80018c28` was
not decompiled.

For each pair, the store is the current word plus an arithmetic shift:

```
s1+0x64 = s1+0x64 + ((sp+0x60 - s1+0x64) >> 2)
s1+0x68 = s1+0x68 + ((sp+0x64 - s1+0x68) >> 2)
```

`0x8001984c` does the same for `s1+0x6c` and `sp+0x68`. On the four
`0x80019814` hits whose `ra` is `0x80019778`, `a0` is still the x
difference and `v0` equals that difference shifted right by 2. The
first of those hits follows three copies of `0x3b640`, so the stored x
word is `0x3b635`.

## What the goals are

No branch from before `0x80019214` lands in this block. The only stores
to `sp+0x60` and `sp+0x64` in `FUN_80018c28` are `0x80019214` and
`0x80019220`. They are still in place at the quarter-step.

`s0` there is `0x800c82a0`. `jal` at `0x800191f8` targets `0x8008b98c`,
which `tools/sdk_names.txt` names `ApplyMatrixLV`. `a0` is that address.
`a1` points at `(0, signed half at s1+0x14, 0)`. `a2` points at
`sp+0x20`. This note does not enter `ApplyMatrixLV`. The delay slot
stores the half. After the call:

```
sp+0x60 = sp+0x20 + word at 0x800c82b4
sp+0x64 = sp+0x24 + word at 0x800c82b8
```

Those two words are also stored to `s1+0x1c` and `s1+0x20` at
`0x800191d8` and `0x800191e4`. The half at `s1+0x14` is an unnamed
field. `jal` at `0x8001921c` targets `0x800272a4`. Its return is stored
at `sp+0x68` only. It is not an input of the two stores in the question.

## Whether this is the camera target

The stores write the derived pair at object `+0x64` and `+0x68`. That
is the pair [alpine-camera-target.md](alpine-camera-target.md) kept as
the candidate. The value is a quarter step toward the rotated goal
above. It is not a copy of the scenario position. This slice does not
show a renderer load of either word.

The compare after each `abs` is `slt` against the word at `0x8009e940`.
If any of the three differences is not below that word, `s0` stays 0
and this quarter-step runs. If all three are below it, `0x800197e0`
copies the three goals. The recorded `ra` values are the two failing
compares, so the quarter-step ran. The side is known for those hits.
The word at `0x8009e940` is unnamed.

## Our code

`call_800197fc` is that quarter-step. The host check uses the first
watched x step, from `0x3b640` by delta `0xffffffd5` to `0x3b635`, and
two arithmetic cases. A host test is not agreement with the retail
game. This block is not the whole of `FUN_80018c28`. No ledger row is
added. `CMakeLists.txt` was left unchanged, so the test is not in the
CMake target list.

## Next dependency

Name the half at `s1+0x14` and the word at `0x8009e940`. Confirm which
instruction reads the derived pair for the picture.
