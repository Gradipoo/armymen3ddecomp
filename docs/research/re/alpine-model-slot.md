# Actor slot that supplies the Alpine model

Source: `build/disc/SLUS_004.91`. Draw path: [alpine-soldier-draw.md](alpine-soldier-draw.md). `FUN_800216e0` is 3688 bytes at `0x800216e0`. `FUN_80035e8c` is 244 bytes at `0x80035e8c`.

The word at actor `+0x74` is the name. Live it is `0x80135918`, and those bytes are `greensarge`. The submit in `FUN_800216e0` reads actor `+0x194` and actor `+0x1c8`. It does not load `+0x74`.

## The two traced loads

`lw` at `0x80035f5c` loads the word at `a0+0x108`. `jal` at `0x80035f60` calls `FUN_800216e0` with that word. The traced value is `0x80139078`.

`lw` at `0x80021728` loads the word at that pointer. `lw` at `0x80021730` loads offset `0x1c` of the loaded word. `sw` at `0x8002173c` keeps the result at `0x70(sp)`. The traced result is the actor `0x80139f54`.

`addiu` at `0x80035ec0` sets `s0` to `a0+0x34`. `lw` at `0x80035ec4` loads the word at `s0+0x9c`, which is `a0+0xd0`. `addiu` at `0x80035ecc` adds 4. The words at `+0x14` and `+0x18` of that address are the arguments of `jal` `0x80034464`. `FUN_80034464` has no `jal` to `FUN_8006f19c`.

## Indexed stream

`lw` at `0x800218dc` loads actor `+0x194`. The traced word is `0x801399bc`. `lh` at `0x800218ec` loads the halfword at that object `+0xc`. A zero half branches to `0x80021bf4` and skips the submit. `lw` at `0x800218fc` loads the word at `+8`. `sll` at `0x80021908` shifts it left by 4. `addu` at `0x8002190c` adds `0x8009f170`.

The image holds 12 slots of 16 bytes at `0x8009f170`. Slot 0 is `0x8006946c`, `0x8006e6cc`, `0`, `0`. The pointer `0x8006946c` occurs once in the executable, at that slot. The traced `a0` of `jal` `0x8002198c` is `0x8006946c`, so the word at object `+8` was 0. `lw` at `0x80021910` and `lw` at `0x80021920` skip the submit when either slot word is 0. `lw` at `0x80021988` puts the second word in `a3`. In the image that word is `0x8006e6cc`. The first four words at `0x8006e6cc` are 0. [alpine-soldier-draw.md](alpine-soldier-draw.md) records the live `a3` register as 0, so the live second word can differ from this image word.

`0x8006946c` is `3MDL`, version `1`, counts `0x32` and `0x42`, scale `0x1000`. The command stream at `+0x18` is the one [alpine-soldier-draw.md](alpine-soldier-draw.md) already measured. `TORSO.PAI` begins `35, 64, -56`.

## Side stream

`lw` at `0x80021c28` loads `0x8009f820`. `bne` at `0x80021c30` leaves to `0x80021dd8` unless that word is 3. The image word is 0. The traced `jal` at `0x80021dc4` ran, so the live word was 3.

`addiu` at `0x80021c40` sets `s1` to `0x8009f310`. Each pass adds `0x1c`. `lw` at `0x80021c4c` loads actor `+0x1c8`. The traced count is 1, so the loop uses record 0. `lw` at `0x80021d48` loads record `+0x14` into `a0`. The image word is `0x8006d530`. `lw` at `0x80021dc0` loads record `+0x18` into `a3`. The image word is `0x8006e9ec`, and the first four words there are 0. A zero in either word skips the `jal`.

`jal` at `0x80021d00` calls `SetGeomOffset` (`0x8007e130` per `tools/sdk_names.txt` through `0x8008c4dc`). `a0` is record word `0xc8`. `a1` is record word `0xdb`.

`0x8006d530` is `3MDL`, version `1`, counts `0x24` and `0x31`, scale `0x1000`. The next two records, `0x8006dad8` and `0x8006e0a4`, have the same two counts. This stream is the side table. The actor index selects `0x8006946c` from the 12-slot table. `TORSO.PAI` is a different payload.

## Our code

`call_8002190c` shifts the index by 4, adds the slot base the caller supplies, and returns both words when the halfword and both words are nonzero. `call_80021d48` returns record `+0x14` and `+0x18` when the mode word is 3 and the record index is below the count. A host check uses index 0 and record 0. Those results are `0x8006946c` and `0x8006d530`. A host test is not agreement with the retail game. No ledger row is added.

## Next dependency

The store that writes the object at actor `+0x194`, and the store that writes 3 at `0x8009f820`. The name at `+0x74` is still unread on this submit.
