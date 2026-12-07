# Retail capture at 0x8007f3c8 after Alpine Cross

Fixture: `build/research/behavior/alpine-control/after-cross.sstate` (objective text already dismissed). PCSX-Redux interpreter, OpenBIOS, USA cue. Script: `tools/pcsx/capture_render_entry.lua`. One run, first execution breakpoint on `0x8007f3c8`, VSync cap 240. Report: `build/research/behavior/render-entry-capture.jsonl`.

## First hit (frame 1 after load)

| Field | Value |
| --- | --- |
| `pc` | `0x8007f3c8` |
| `ra` | `0x8007b160` |
| `a0` | `0x80010a3c` |
| `a1` | `0x80010a64` |
| `a2` | `0x80010a64` |
| `a3` | `0x00000001` |
| CP2C 24 (`OFX`) | `0x01000000` |
| CP2C 25 (`OFY`) | `0x00780000` |
| CP2C 26 (`H`) | `0x00000200` |

Eight words at `a0` (readable main RAM):

| Offset | Word |
| --- | --- |
| `+0x00` | `0x00001000` |
| `+0x04` | `0x00000000` |
| `+0x08` | `0x00000a00` |
| `+0x0c` | `0x00000000` |
| `+0x10` | `0x00001000` |
| `+0x14` | `0x00000000` |
| `+0x18` | `0x00000000` |
| `+0x1c` | `0x0000386b` |

`ra` `0x8007b160` is the delay slot return of `jal` `0x8007f3c8` in `FUN_8007b150`, not the `FUN_800216e0` greensarge caller at `0x80021960` or `0x80021998`. This hit is still the first retail entry after the Cross-dismissed fixture state.