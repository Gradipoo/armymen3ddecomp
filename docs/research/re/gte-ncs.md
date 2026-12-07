# GTE NCS

Formula from the public [psx-spx GTE color commands](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-color-calculation-commands). The same page is the source for the NCLIP cross term and the RTPS multiply in `tools/recomp_pilot.py`. NCS is cop2 opcode `0x1e`. `sf` is bit 19. `lm` is bit 10. The `mx`, `v`, and `cv` fields are not selectors on this opcode.

The command is two MVMVA steps, then the color FIFO. The lines marked for `NCCx` and `NCDx` on that page (the `R*IR` shift and the far-color blend) are not part of NCS.

Light step, with no background color. The matrix is cop2 control registers 8 through 12. The vector is data registers 0 and 1:

```
MAC1 = (L11*VX0 + L12*VY0 + L13*VZ0) SAR (sf*12)
MAC2 = (L21*VX0 + L22*VY0 + L23*VZ0) SAR (sf*12)
MAC3 = (L31*VX0 + L32*VY0 + L33*VZ0) SAR (sf*12)
```

`IR1`, `IR2`, and `IR3` are those shifted results. `lm=1` saturates each one to `0..0x7fff`. `lm=0` saturates each one to `-0x8000..0x7fff`. The second step reads those saturated IR values, not the unsaturated MAC.

Color step. The matrix is cop2 control registers 16 through 20. The background color is control registers 13 through 15, each added as a 32-bit value shifted left by 12:

```
MAC1 = (RBK*0x1000 + LR1*IR1 + LR2*IR2 + LR3*IR3) SAR (sf*12)
MAC2 = (GBK*0x1000 + LG1*IR1 + LG2*IR2 + LG3*IR3) SAR (sf*12)
MAC3 = (BBK*0x1000 + LB1*IR1 + LB2*IR2 + LB3*IR3) SAR (sf*12)
```

`MAC1`, `MAC2`, and `MAC3` keep the low 32 bits of each shifted sum. They are not saturated. The 43-bit flag bits use the sum before the shift, on both steps, the same way MVMVA does. IR is saturated again from the color step. Flags from the light step stay set.

The color FIFO moves down (`RGB0 = RGB1`, `RGB1 = RGB2`). The new `RGB2` is `MAC1/16`, `MAC2/16`, `MAC3/16`, and the `CODE` byte from data register 6 (`RGBC`). Each color byte saturates to `0..0xff`. A negative quotient becomes 0. A quotient above `0xff` becomes `0xff`. Those flags are bits 21, 20, and 19. They do not set the bit 31 error flag.

`0x4ac8041e` is the documented `COP2 0C8041Eh` form: `sf=1`, `lm=1`.
