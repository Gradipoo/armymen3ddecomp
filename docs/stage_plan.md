# Stage plan

Counts are from `patches/oracle-coverage.cpp`, a copy of the oracle host.
Guest behavior is unchanged. The run stops at the legal-logged bound.
`AM3D_CONTINUE=1`. Stop text: `frame 2649 screen coverage legal logged`.
Sets are `build/coverage-flip.txt` and `build/coverage-legal.txt`.

A function is counted when a `jal`, `jalr`, or callback entry falls in its
span in `docs/functions.csv`.

## What ran

| set | vblank | why | entries | functions | GAME | LIBRARY | UNKNOWN |
|---|---:|---|---:|---:|---:|---:|---:|
| first buffer activity | 0 | `gpu-dma` | 46 | 45 | 14 | 26 | 5 |
| legal screen | 2649 | legal logged | 377 | 336 | 150 | 165 | 21 |

The direct `jal`/`j` closure from `0x8007f9f8` is 945 functions (642 GAME,
301 LIBRARY, 2 UNKNOWN). That closure is every direct callee, including
functions this run did not enter. The legal-screen set is the functions
that actually ran by vblank 2649. It is smaller, and it includes 21
UNKNOWN functions the jal closure misses because they were entered by
`jalr` or a callback.

`0x8005d374` is not in the legal-screen set. It does not draw this screen.
The direct closure of that function is not the size of the screen.

Of 937 UNKNOWN functions, 916 were not entered by vblank 2649. Twenty
sampled across that unreached list:

| address | class |
|---|---|
| `0x80010000` | pointer word. The first word is `0x800b3b00`, so the row is data |
| `0x800147f0` | a `jal` exists, not taken |
| `0x8001783c` | a `jal` exists, not taken |
| `0x8001eea0` | a `jal` exists, not taken |
| `0x80026a64` | no `jal` and no stored pointer |
| `0x8002bae8` | a `jal` exists, not taken |
| `0x80032070` | no `jal` and no stored pointer. The first word is `jr ra` |
| `0x800362ec` | no `jal` and no stored pointer |
| `0x8003ba0c` | a `jal` exists, not taken |
| `0x8003e5ec` | no `jal` and no stored pointer |
| `0x8003fec8` | no `jal` and no stored pointer |
| `0x800448c0` | no `jal` and no stored pointer |
| `0x800474d8` | a `jal` exists, not taken |
| `0x8004a49c` | no `jal` and no stored pointer |
| `0x8004e934` | no `jal` and no stored pointer |
| `0x80052bdc` | no `jal` and no stored pointer |
| `0x800575ac` | no `jal` and no stored pointer |
| `0x80059844` | no `jal` and no stored pointer |
| `0x8005eefc` | no `jal` and no stored pointer |
| `0x80062780` | a `jal` exists, not taken |

Seven of the twenty have a direct call that this boot did not take.
Twelve have no direct call and no pointer word stored in the executable.
One is data.

## UNKNOWN functions that executed

These stay UNKNOWN in `docs/functions.csv`. The run entered them.

`0x80022c1c`, `0x80059bc8`, `0x8005bf80`, `0x8005c874`, `0x80062194`,
`0x800627c8`, `0x80063208`, `0x800638b8`, `0x80063b08`, `0x80064420`,
`0x8006447c`, `0x80064528`, `0x80065348`, `0x8006ed3c`, `0x8006eeb8`,
`0x80073f10`, `0x80073fb0`, `0x80077680`, `0x8007a750`, `0x8007f04c`,
`0x80097ca8`.

The first-flip set contains five of them: `0x80059bc8`, `0x80062194`,
`0x80063b08`, `0x80064420`, `0x8006447c`.

## Platform calls for the legal screen

Entered by vblank 2649, from the coverage entries and `tools/sdk_names.txt`:

| call | address | software GPU piece |
|---|---|---|
| `VSync` | `0x8008549c` | wait for the next vertical blank |
| `VSyncCallback` | `0x8008575c` | vblank callback slot |
| `SetDispMask` | `0x80086530` | show or hide the display |
| `DrawSync` | `0x800865c8` | wait until GPU DMA is idle |
| `LoadImage` | `0x80086874` | copy a rectangle into VRAM |
| `ClearOTagR` | `0x80086ab4` | build an ordering-table chain |
| `DrawPrim` | `0x80086b60` | submit one primitive |
| `PutDrawEnv` | `0x80086c2c` | set the draw environment |
| `PutDispEnv` | `0x80086df8` | set the display environment |
| `GPU_cw` | `0x8008917c` | write the GPU GP1/GP0 control word |
| `SetDefDrawEnv` | `0x8008aafc` | fill a draw-environment record |
| `SetDefDispEnv` | `0x8008abbc` | fill a display-environment record |
| `ChangeClearPAD` | `0x800856ac` | pad clear flag |
| `PadGetState` | `0x80094fe0` | controller state |
| `PadInitMtap` | `0x800973f4` | multitap init |
| `_padSendAtLoadInfo` | `0x800961e0` | pad init bytes |

`DrawOTag` (`0x80086bbc`) was not entered. The host had counted 61494 GPU
words by this vblank, from DMA of the packets `LoadImage`, `DrawPrim`,
and the ordering-table setup already submitted. The software GPU for this
screen is image upload, one-primitive submit, environment setup, and a
DMA-complete wait. It is not an ordering-table walk.
