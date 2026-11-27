# Verification of 0x80030dac

The check is `python3 tools/diff_leaf.py --case 80030dac`. It executes the
four published instruction words and `tools/diff_leaf_driver.cpp`, which
calls `call_80030dac`. When `build/disc/SLUS_004.91` is present, the tool
also checks those words against the file.

Inputs are `a1 = 0x3b640`, `a2 = 0x1f29f`, and `a3 = 0`, on a zeroed
object. The three stored words match. `jr ra` does not write `v0`.

Scope: this leaf only. The check does not boot the game, name `a0`, or
show a moving actor. It is not a compiler byte match of the C++. The
native game does not link the driver or the interpreter.

The public test is `tests/test_diff_leaf.py`. A host test alone is not
this check. The MIPS side is the published words, and the file check when
the executable is on the machine.
