# GTE SQR

Formula from the public [psx-spx GTE general purpose commands](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-general-purpose-calculation-commands). The same page is the source for the NCLIP cross term, the RTPS multiply, the NCS steps, the GPF product, the GPL sum, and the OP cross product in `tools/recomp_pilot.py`. SQR is cop2 opcode `0x28`. `sf` is bit 19. `lm` is bit 10. The `mx`, `v`, and `cv` fields are MVMVA selectors. That page says those bits are used only by MVMVA.

The page writes the square of the signed 16-bit vector IR1, IR2, IR3 (data registers 9 through 11). It shifts each square right by `sf*12`. The page uses a logical shift. A square of a signed 16-bit value is non-negative, so that shift matches the arithmetic shift used by the other commands.

```
[MAC1,MAC2,MAC3] = [IR1*IR1, IR2*IR2, IR3*IR3] SHR (sf*12)
[IR1,IR2,IR3]    = [MAC1,MAC2,MAC3]
```

`MAC1`, `MAC2`, and `MAC3` keep the low 32 bits of each shifted square. They are not saturated. The 43-bit flag bits use the square before the shift, the same way NCS does. A square of a 16-bit value stays inside that width, so those bits stay clear.

The [saturation section](https://psx-spx.consoledev.net/geometrytransformationenginegte/#gte-saturation) of the same page clamps IR1, IR2, and IR3. `lm=1` saturates each one to `0..0x7fff`. `lm=0` saturates each one to `-0x8000..0x7fff`. The upper bound is `0x7fff` in both cases. The SQR section says the result is always positive, so `lm` does not change a negative floor on this command. A square above `0x7fff` still saturates IR to `0x7fff`. The color FIFO is not part of this formula, so SQR does not move it.

`0x4aa00428` is the command at `0x8008b6dc`: `sf=0`, `lm=1`. On IR `(2, 3, 4)` it leaves MAC1 `4`, MAC2 `9`, MAC3 `16`, and IR1 `4`. The products are `2*2`, `3*3`, and `4*4`. FLAG stays 0. RGB2 stays at the value written before the command.

`0x4aa80428` is `sf=1`, `lm=1`. On IR `(0x1000, 0x800, 0x400)` the squares are `0x1000000`, `0x400000`, and `0x100000`. The shift leaves MAC1 `0x1000`, MAC2 `0x400`, MAC3 `0x100`, and IR1 `0x1000`.

The same `0x4aa00428` with IR1 `0x100`, IR2 `0`, and IR3 `0` forms `0x100*0x100` (`0x10000`) before the shift. MAC1 keeps `0x10000`. IR1 saturates to `0x7fff`. FLAG bit 24 is set, and bit 31 is set with it (`0x81000000`). The same square with `lm=0` (`0x4aa00028`) leaves MAC1 `0x10000` and IR1 `0x7fff`. IR1 `-2` with `lm=1` leaves MAC1 `4` and IR1 `4`.
