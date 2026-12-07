# Function discovery

The word at `0x80072060` is `0x00508820`. The opcode field is 0 and funct is `0x20`, so the instruction is `add s1, v0, s0`. In the bad run `v0` was `0xffeaa404` and `s0` was `0x80106004`. Both are negative as signed 32-bit values. Their low 32 bits sum to `0x7ffb0408`, which is positive. That is signed overflow.

The [CPU ALU opcodes](https://psx-spx.consoledev.net/cpuspecifications/) say `add`, `addi`, and `sub` trap on overflow and leave the destination unchanged. `addu` and `addiu` do not trap. Cause ExcCode `0x0c` is `Ovf` (arithmetic overflow). The retail handler for that exception was not shown to return, and the BIOS path is not entered. `am3d_add` stops the translated run and does not store the sum. It does not write `0x7ffb0408` or `0x80080000` into `s1`. A sum that fits, such as `1 + 2`, is still stored.

## Cut-off epilogues

`extend_saved_restore` already follows a straight line that reloads a saved callee register and returns with `jr ra`. That is why `0x80072000` ends at `0x80073100`.

Six leads still saved a prologue callee register that the included span never reloaded. The reload sits past a branch, or several returns share one tail. Five of those tails are visible in the bytes before the next function start. The scan reads those bytes. It does not execute them. A straight block of callee `lw` instructions, then `jr ra`, extends the function through the delay slot. A new stack frame or the next function start ends the scan.

| Lead | End now |
| --- | --- |
| `0x8001d8cc` | `0x8001d9f0` |
| `0x8006f19c` | `0x80070d78` |
| `0x80071624` | `0x80071f54` |
| `0x8007d9e8` | `0x8007e09c` |
| `0x800946c4` | `0x80094cbc` |

One lead still ends early: `0x800251f8`. Its prologue saves `ra`, `fp`, and `s7` through `s1`. The next function starts at the lead end, so there is no gap in which to see the reload. The translated submit from `0x800216e0` does not enter `0x800251f8` before it stops. The first 500 boundary lines do not contain it, and the image entered list does not either. That missing tail does not cause `translated-missing 0x8007e130`.

Seventeen discovered starts are stack prologues that are neither a lead nor a `jal` target. None of them sit inside `0x8006f19c` through `0x80070d78`. The command-walk split was a different rule: `am3d_dispatch` recorded a direct `j` as `jal`, and the image seeder compiled the landing address as its own function. A landing address inside an existing function is now resumed in that function. `0x8006f598` resumes `0x8006f19c`. The image summary did not move: entered 194, `stop=add` at `0x80072060`. The boundary compare still reports `translated-missing 0x8007e130`. That rule was not the earliest discrepancy.

The image run stops on that `add`. Entered 194. 1268 calls return. `sp` is `0x800109dc`. There are 4714 stores. `gpu_data` stays 0. `gpu_ctrl` is 6. The stop line is `0x80072060 0x80072060 add`. The break at `0x8001f6b4` is not reached.

`step image pass entered=194 returned=1 stop=add why=fail target=0x80072060 pc=0x80072060 planted=0 init=0 bytes=2097152 entry=0x80010b4c sp=0x800109dc stores=4714 store=0x80010b48 last=0x800109fc scratch=1 back=1268 bug=0 gpu_data=0 gpu_ctrl=6 timer_reads=0 timer=0x00000005 chcr=0x00000401 madr=0x800ccd14 bcr=0x00000000 header=0x000e7e28 dicr=0x08000000 otc_madr=0x800ca914 otc_bcr=0x00000900 otc_chcr=0x10000002 otc_start=0x11000002 otc_cleared=1 otc_ram=0 busy_reads=0 mask_read=0x00000000 mask_write=0x00000000 mask=0x00000000 mask_reads=6 mask_stores=6 reload_seen=1 reload=0x80139f54 after=0x80024984 reached=1 cb_slot=0x800b7518 cb=0x8007cc18`

Other callee stores that stay unmatched are spills of a register after the prologue. The prologue slot for that register is already reloaded inside the lead.

## Build directories

Each pilot driver writes into a new directory under `build/recomp-pilot/` for that run. `run_submit_full`, the unaligned probe, and the other drivers do this. Two runs do not link the same path.

An object file is reused only when its source bytes are unchanged. `cpu.h` in that include directory is part of the key. The cache is `build/recomp-pilot/obj-cache/`. A small probe does not rebuild the image driver's objects.
