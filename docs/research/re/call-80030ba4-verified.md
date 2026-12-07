# Verification of 0x80030ba4

The check is `python3 tools/diff_leaf.py --case 80030ba4`. It executes the
ten published instruction words and `tools/diff_leaf_driver.cpp`, which
calls `call_80030ba4`. When `build/disc/SLUS_004.91` is present, the tool
also checks those words against the file.

The object words start at 1, 2, and 3. The adds are `0x10`, `0x20`, and
`0x30`. The stored words are `0x11`, `0x22`, and `0x33`. `v0` is `0x22`.

Scope: this leaf only. The check does not boot the game or show which
caller runs every frame. It is not a compiler byte match of the C++. The
native game does not link the driver or the interpreter.

The public test is `tests/test_diff_leaf.py`.
