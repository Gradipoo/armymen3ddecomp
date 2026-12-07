# How FUN_80011da0 ends a clip

The forward path increments the index at `0x80012094` after the time half matches the frame duration. The next branch is `beqz` at `0x800120a4`. It tests the word at animation `+4`. That word is unknown.

The Up sample leaves object `+0x20` at 0, so bit 2 is clear. `beqz` at `0x800120b8` tests that bit. This function does not set it.

If the word at animation `+4` is 0, or if bit 2 is set, `bne` at `0x800120cc` compares the index at object `+0x1f` with the count byte at animation `+0xc` minus one. When they are equal, `0x800120e0` stores that index minus one. It does not store 0. `0x80012104` stores that frame's duration minus one into the time half. `0x800120dc` sets bit 1 of the flag. `j` at `0x80012108` reaches `0x80012268`. The delay of `beqz` there copies the spent step into the budget, so `subu` at `0x800122f0` leaves 0 and `bnez` at `0x800122f4` does not loop. This call returns. `jalr` at `0x80012278` runs only when the word at object `+8` is not 0. That word is unknown.

If the word at animation `+4` is not 0 and bit 2 is clear, `bne` at `0x8001211c` compares the index with the byte at animation `+0xe` plus one. When they are equal, `0x8001212c` stores the byte at animation `+0xf` into the index. That byte is unknown. The listing does not show a store of 0. The budget loop can continue.

The reverse path stores 0 at `0x80012258` after the index goes negative. The Up sample does not take it. Bit 0 of the flag is clear, so `bnez` at `0x80011fc0` falls through.

A repeated cycle cannot be implemented. One end steps the index back by one and returns. The other end copies an unknown byte.

`jalr` at `0x800122e8` follows either update, and only when the word at object `+0x10` is not 0. The sampled Up steps did not take it.
