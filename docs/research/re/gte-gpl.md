# GTE GPL

Formula from the public [psx-spx GTE color commands](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-color-calculation-commands). The same page is the source for the NCLIP cross term, the RTPS multiply, the NCS steps, and the GPF product in `tools/recomp_pilot.py`. GPL is cop2 opcode `0x3e`. `sf` is bit 19. `lm` is bit 10. The `mx`, `v`, and `cv` fields are not selectors on this opcode. GPF is opcode `0x3d`. That command uses the same product and the same color FIFO, and it starts from MAC 0. GPL keeps the previous MAC.

The page shifts the previous MAC left by `sf*12`, adds the product, then shifts the sum right by `sf*12`. Each IR factor is a signed 16-bit cop2 data register: IR0 is register 8, and IR1, IR2, and IR3 are registers 9 through 11. MAC1, MAC2, and MAC3 are data registers 25 through 27, read as signed 32-bit values.

```
MAC1 = ((MAC1 << (sf*12)) + IR1 * IR0) SAR (sf*12)
MAC2 = ((MAC2 << (sf*12)) + IR2 * IR0) SAR (sf*12)
MAC3 = ((MAC3 << (sf*12)) + IR3 * IR0) SAR (sf*12)
```

`MAC1`, `MAC2`, and `MAC3` keep the low 32 bits of each shifted sum. They are not saturated. The 43-bit flag bits use the sum after the left shift and before the right shift, the same way NCS does. A 32-bit MAC shifted left by 12 stays inside that range. The page notes that a 44-bit overflow can still occur when `sf=1` and the product pushes the shifted MAC past it.

`IR1`, `IR2`, and `IR3` are those shifted sums. `lm=1` saturates each one to `0..0x7fff`. `lm=0` saturates each one to `-0x8000..0x7fff`. The upper bound is `0x7fff` in both cases. The color step reads MAC, not the saturated IR.

The color FIFO moves down (`RGB0 = RGB1`, `RGB1 = RGB2`). The new `RGB2` is `MAC1/16`, `MAC2/16`, `MAC3/16`, and the `CODE` byte from data register 6 (`RGBC`). Each color byte saturates to `0..0xff`. A negative quotient becomes 0. A quotient above `0xff` becomes `0xff`. Those flags are bits 21, 20, and 19. They do not set the bit 31 error flag.

`0x4ba8003e` is the command at `0x8006eb28`: `sf=1`, `lm=0`. On previous MAC1 `0x10`, MAC2 `0x08`, MAC3 `0x04`, IR0 `0x1000`, IR1 `0x20`, IR2 `0x10`, IR3 `0x08`, and CODE `0x3a` it leaves MAC1 `0x30`, MAC2 `0x18`, MAC3 `0x0c`, IR1 `0x30`, and RGB2 `0x3a000103`. The same IR with MAC cleared leaves MAC1 `0x20`. The extra `0x10` is the previous MAC. The same MAC1 `0x10` with IR0 `1` and IR1 `2` and `sf=0` (`0x4ba0003e`) leaves MAC1 `0x12`. Those inputs with `sf=1` leave MAC1 `0x10`, because the product `2` shifts away. Previous MAC1 `0x7fff`, IR0 `0x1000`, and IR1 `1` with `sf=1` and `lm=0` leave MAC1 `0x8000` and IR1 `0x7fff`. Previous MAC1 `-1`, IR0 `1`, and IR1 `-1` with `lm=1` and `sf=0` (`0x4ba0043e`) leave MAC1 `-2` and IR1 0. The same pair with `lm=0` leaves IR1 `-2`.
