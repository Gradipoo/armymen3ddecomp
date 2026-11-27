# Verification of 0x8008d44c

`ctest --test-dir build -R call_8008d44c` compares `call_8008d44c`
with matrices captured from `0x8008d44c` on the unrestricted Alpine
state. The angles are `0`, each single axis at `0x400`, the mixed
triple `0x200, 0x100, 0x080`, yaw `-1`, and pitch `-0x400`.

The same test checks `call_80011fe8` against two Up quotients:
`0x320000 / 0x42 = 0xc1f0` and `0x100000 / 0x42 = 0x3e0f`.

Scope: the matrix and that division. It does not play an animation
frame, and it does not replace the diagnostic mover.
