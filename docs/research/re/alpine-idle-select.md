# Idle clip after Up is released

The ordinal is unknown. Playback is unchanged.

[alpine-velocity.md](alpine-velocity.md) leaves the pad word at `0x800dd74c` at 0 after Up, and the actor velocity halves at 0. [call-80011da0-anim4.md](call-80011da0-anim4.md) records the walk cursor `1, 7, 2` at `0x80140f5c` in the idle, after-cross, and after-movement states. That is still the walk record. Those states do not show a second clip.

## What the pad word does not select

`lhu` at `0x8001bf18` reads record `+4`. The record base is `0x800dd748`. Index 0 is `0x800dd74c`. `andi` at `0x8001bff8` tests bit `0x10`. The clear side adjusts the words at `s7` and `s3`. It does not pass a clip ordinal. `andi` at `0x80056708` in `FUN_8005637c` is the same kind of test. `andi` at `0x800442e4` is the heading scale. Those three are not the idle clip.

`FUN_800495d0` stores slot 0 at `0x80049680` when actor `+0x138` is 0 or 3. `FUN_8004969c` stores slot 2 at `0x80049730` when that word is 0 or 1. Slot 2 is the walk pair. The caller is `FUN_8004ca18`. It reads a half at `a0+0xa0` plus `0xe` and tests bit `0x800`. It does not read `0x800dd74c`.

## The open branch

`lw` at `0x8004257c` reads actor `+0x28c`. `andi` at `0x80042584` tests bit `0x10`. [call-80043df4.md](call-80043df4.md) stores the pad half there when the controller index is 0. That index is still unknown, so this half is not yet the word at `0x800dd74c`.

When the bit is clear, `jal` at `0x800425ec` calls `FUN_80018aec`. `a1` is 1 unless the word at `0x8009f820` is 4, in which case `a1` is 11. If the word at `[actor+0x1bc]` has bit `0x20`, the earlier jump at `0x80042574` calls the same function with `a1` 6 and never reaches this test. `FUN_80018aec` copies entry `a1` from the 24-byte table at `0x8009e948` and stores `a1` at the child `+0xc`. Nothing traced reads that half as an `RIFLE.LCA` ordinal.

The image word at `0x8009f820` is 0. One soldier-draw trace saw 3. Neither sample is the released-Up state. The word at `[actor+0x1bc]` is unknown there. 1, 6, and 11 stay unselected.

## Next dependency

Watch actor `+0x28c`, the word at `[actor+0x1bc]`, the word at `0x8009f820`, and the slot byte at `0x80139da8+0x1e`, in `alpine-after-movement.sstate`, while `0x800dd74c` is 0.
