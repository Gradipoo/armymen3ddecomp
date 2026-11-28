# GTE GPF

Formula from the public [psx-spx GTE color commands](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-color-calculation-commands). The same page is the source for the NCLIP cross term, the RTPS multiply, and the NCS steps in `tools/recomp_pilot.py`. GPF is cop2 opcode `0x3d`. `sf` is bit 19. `lm` is bit 10. The `mx`, `v`, and `cv` fields are not selectors on this opcode. GPL is opcode `0x3e` and is not this command.

The command adds nothing to the product. The page's GPL shift of an old MAC is not used. Each factor is a signed 16-bit cop2 data register: IR0 is register 8, and IR1, IR2, and IR3 are registers 9 through 11.

```
MAC1 = (IR1 * IR0) SAR (sf*12)
MAC2 = (IR2 * IR0) SAR (sf*12)
MAC3 = (IR3 * IR0) SAR (sf*12)
```

`MAC1`, `MAC2`, and `MAC3` keep the low 32 bits of each shifted product. They are not saturated. The 43-bit flag bits use the product before the shift, the same way NCS does. A product of two 16-bit values does not reach that width.

`IR1`, `IR2`, and `IR3` are those shifted products. `lm=1` saturates each one to `0..0x7fff`. `lm=0` saturates each one to `-0x8000..0x7fff`. The upper bound is `0x7fff` in both cases. The color step reads MAC, not the saturated IR.

The color FIFO moves down (`RGB0 = RGB1`, `RGB1 = RGB2`). The new `RGB2` is `MAC1/16`, `MAC2/16`, `MAC3/16`, and the `CODE` byte from data register 6 (`RGBC`). Each color byte saturates to `0..0xff`. A negative quotient becomes 0. A quotient above `0xff` becomes `0xff`. Those flags are bits 21, 20, and 19. They do not set the bit 31 error flag.

`0x4b98003d` is the command at `0x8006eaf0`: `sf=1`, `lm=0`. On IR0 `0x1000`, IR1 `0x20`, IR2 `0x10`, IR3 `0x08`, and CODE `0x3a` it leaves MAC1 `0x20`, MAC2 `0x10`, MAC3 `0x08`, IR1 `0x20`, and RGB2 `0x3a000102`. The same inputs with `sf=0` (`0x4b90003d`) leave MAC1 `0x20000` and IR1 `0x7fff`. IR0 `1` and IR1 `-1` with `lm=1` (`0x4b90043d`) leave MAC1 `0xffffffff` and IR1 0. The same pair with `lm=0` leaves IR1 `0xffffffff`. IR0 `0x1000` and IR1 `0x1000` with `sf=1` leave MAC1 `0x1000`, IR1 `0x1000`, and RGB red `0xff`.
