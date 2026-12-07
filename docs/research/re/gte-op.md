# GTE OP

Formula from the public [psx-spx GTE general purpose commands](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-general-purpose-calculation-commands). The same page is the source for the NCLIP cross term, the RTPS multiply, the NCS steps, the GPF product, and the GPL sum in `tools/recomp_pilot.py`. OP is cop2 opcode `0x0c`. `sf` is bit 19. `lm` is bit 10. The `mx`, `v`, and `cv` fields are MVMVA selectors. That page says those bits are used only by MVMVA.

The page writes the cross product of two signed 16-bit vectors. The first vector is IR1, IR2, IR3 (data registers 9 through 11). The second vector is D1, D2, D3, the rotation-matrix diagonal RT11, RT22, RT33 (the low halves of control registers 0 and 2, and control register 4). The page shifts that difference right by `sf*12`.

```
MAC1 = (IR3*D2 - IR2*D3) SAR (sf*12)
MAC2 = (IR1*D3 - IR3*D1) SAR (sf*12)
MAC3 = (IR2*D1 - IR1*D2) SAR (sf*12)
[IR1,IR2,IR3] = [MAC1,MAC2,MAC3]
```

`MAC1`, `MAC2`, and `MAC3` keep the low 32 bits of each shifted difference. They are not saturated. The 43-bit flag bits use the difference before the shift, the same way NCS does. A difference of two 16-bit products stays inside that width, so those bits stay clear.

The [saturation section](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-saturation) of the same page clamps IR1, IR2, and IR3. `lm=1` saturates each one to `0..0x7fff`. `lm=0` saturates each one to `-0x8000..0x7fff`. The upper bound is `0x7fff` in both cases. The page says `lm` should usually be zero for this command. The color FIFO is not part of this formula, so OP does not move it.

`0x4b70000c` is `sf=0`, `lm=0`. On IR `(2, 3, 4)` and diagonal `(5, 6, 7)` it leaves MAC1 `3`, MAC2 `-6`, MAC3 `3`, and IR2 `-6`. The products are `4*6-3*7`, `2*7-4*5`, and `3*5-2*6`. FLAG stays 0. RGB2 stays at the value written before the command.

`0x4b78000c` is the command at `0x8008b7cc` and at `0x8008b7ec`: `sf=1`, `lm=0`. On IR `(0x1000, 0x2000, 0x3000)` and diagonal `(0x4000, 0x5000, 0x6000)` the same products are `3`, `-6`, and `3` in 4.12 units, so the shift leaves MAC1 `0x3000`, MAC2 `0xffffa000`, MAC3 `0x3000`, and IR2 `0xffffa000`.

The same word with IR1 `0x7fff`, IR2 `0`, IR3 `0`, and RT33 `0x1001` forms `0x7fff*0x1001` (`0x8006fff`) before the shift. MAC2 keeps `0x8006`. IR2 saturates to `0x7fff`. FLAG bit 23 is set, and bit 31 is set with it (`0x80800000`). The same IR `(2, 3, 4)` and diagonal `(5, 6, 7)` with `lm=1` (`0x4b70040c`) leave MAC2 `-6` and IR2 0.
