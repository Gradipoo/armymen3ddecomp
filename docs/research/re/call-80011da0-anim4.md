# Who writes animation +4

`FUN_80048398` writes the word. `t0` is the record, copied from `a0`. `lb` at `0x800483bc` loads the byte at `0(a2)`. `beq` at `0x800483c4` goes to `0x800483d8` when that byte is 0, and `sw` there stores 0 at `4(t0)`. When the byte is not 0, `addiu` at `0x800483cc` sets `v0` to 1 and `sw` at `0x800483d4` stores that 1. The delay of the branch copies `a2` into `a1`. The delay of the jump is the store of 1.

`lbu` at `0x800483dc` reads cursor byte 1. `sb` at `0x800483e4` stores it at `+0xe`. `lbu` at `0x800483e8` reads cursor byte 2. `sb` at `0x800483f0` stores it at `+0xf`. The only caller is `jal` at `0x80011494`. `sw` at `0x800114bc` stores the returned pointer. It does not write offset 4. `FUN_80011da0` loads `4(s1)` at `0x8001209c` and does not store it.

The walk cursor begins `1, 7, 2, 0x6f`. Byte 0 is not 0, so the word at `+4` is 1. Byte `+0xe` is 7. Byte `+0xf` is 2. The record at `0x80140f5c` in `alpine-moving.sstate` holds the same word 1, byte 7, and byte 2. Count at `+0xc` is 10. Word `+8` is `0x6f`. The idle, after-cross, and after-movement states hold that same word.

`beqz` at `0x800120a4` is not taken. The Up flag at object `+0x20` is 0, so bit 2 is clear and `beqz` at `0x800120b8` goes to `0x80012110`. When the index becomes 8, `sb` at `0x8001212c` stores 2. It does not store 0. Leftover budget continues on that frame. `call_80011da0` does this when `word_at_4` is not 0. The zero-word path still stops at count minus one.

The walk caller still passes a zero word. The copy runs once that caller passes 1, 7, and 2.
