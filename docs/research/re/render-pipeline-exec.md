# NCLIP at 0x8006f7bc for command 0x0000003a

Traced fact from the USA PS-X EXE, [call-80070970.md](call-80070970.md), and [call-80070a14.md](call-80070a14.md). Re-check on a disc you own. The executable stays in `build/`.

The fetch at `0x8006f784` has already read `0x0000003a` at `0x8006d698`. Handler `0x80070a14` jumps to `NCLIP` at `0x8006f7bc`. `docs/gte_ops.md` names that word `NCLIP`. `t9 & 3` is 2, so the three zero checks fall through. `t1` is 0. `mfc2` at `0x8006f7e4` reads cop2 data register 24 (`MAC0`) into `t3`. `xor` with `t1` leaves `t3` unchanged. `blez` at `0x8006f7f0` tests that register.

`NCLIP` reads cop2 data registers 12, 13, and 14 (`SXY0`, `SXY1`, `SXY2`). It does not read the vertex words in registers 0 through 5. The screen words were loaded earlier in this stream:

| Register | Slot | Load | Command |
| --- | --- | --- | --- |
| `SXY0` (rd 12) | `a1+0x18` | `lwc2` at `0x80070988` | `0x00300240`, record index 3 |
| `SXY1` (rd 13) | `a1+0x10` | `lwc2` at `0x800709bc` | `0x00300240`, record index 2 |
| `SXY2` (rd 14) | `a1+0` | `lwc2` at `0x80070a28` | `0x0000003a`, record index 0 |

`a1` is the argument reloaded at `0x8006f240`. Both handler notes say the cop2 words are the record words at `a1`, and both notes say they do not state those words. This check does not invent them. The vertex words `0xfac0f560`, `0x0860f320`, and `0x0540f560` stay in registers 0 through 5.

## MAC0

The PS1 `NCLIP` writes this signed 32-bit cross term to `MAC0`:

`SX0*SY1 + SX1*SY2 + SX2*SY0 - SX0*SY2 - SX1*SY0 - SX2*SY1`

`SX` and `SY` are the signed 16-bit halves of each SXY word. `tools/render_nclip.py` computes that sum from the three words. The greensarge words are absent, so the sum is not run for this command. `MAC0` stays unknown.

`blez` at `0x8006f7f0` has no taken side. No GPU primitive is stored on a known path. The word after `0x8006d698` is not read.

A supplied `MAC0` decides the side. `MAC0 <= 0` branches to the fetch at `0x8006f784` and stores no primitive. `MAC0 > 0` falls through to `0x8006f7f8`. The next test there is `bltz` at `0x8006f804`, which needs the word at scratch `0x1f8003e0` and `s1`. That side is not entered for this command.

## Next missing input

The three screen words at `a1+0x18`, `a1+0x10`, and `a1+0`. Those are `SXY0`, `SXY1`, and `SXY2` for this `NCLIP`.

`tools/render_nclip.py` recomputes `MAC0` when those words are passed in. It does not hardcode this branch. PsyCross and PsyZ are not imported.
