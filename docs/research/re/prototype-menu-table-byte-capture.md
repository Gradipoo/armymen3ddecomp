# Menu table-byte PCSX capture (Path A)

PLAN row 4 needs the live bytes at [`0x80064f1c`](call-80064e58.md) and
[`0x80064f34`](call-80064f14.md). Host glue now models both branches. Retail
samples are still missing for the first byte and for the fallthrough at
`0x80064f34` when the second byte is not `0x41`.

## Expected result

One run directory under `build/coordination/retail-screen/menu-table-byte/`
with:

- `hits.jsonl` (up to 600 gated samples per hook PC)
- `pad-input.tsv` (optional edge log)
- `session.txt` (operator identity and steps)

The summarize script reports distinct `first_byte` and `second_byte` values
and branch targets. A follow-up research note cites those values. No function
status promotion from this capture alone.

## Operator steps

Match prior menu captures in [call-80064e58.md](call-80064e58.md) and
[call-80064f24.md](call-80064f24.md):

1. USA disc, interpreter, debugger, full boot, recorded BIOS and card copies.
2. Skip Green Plastic News with Return held about 200 ms.
3. Reach **NEW GAME** before the gated window.
4. Optional: Down about 100 ms and confirm **OPTIONS** for the same story as
   task 7.
5. Let the emulator stop after the hit budget or quit when done.

## Commands

From the repository root:

```sh
export AM3D_DISC='Army Men 3D (USA)/Army Men 3D (USA).cue'
sh tools/pcsx/run_menu_table_byte_capture.sh
python3 tools/menu_table_byte_summarize.py build/coordination/retail-screen/menu-table-byte/<run-id>
```

Override sample count with `PCSX_MENU_HITS=1200` if startup needs a longer
window before the menu loop runs.

## Hooks

| PC | Records |
| --- | --- |
| `0x80064f1c` | `v0` low byte, `s1`, `s2`, branch `0x80065144` vs `0x80064f24` |
| `0x80064f34` | `a2` low byte, `s1`, branch `0x80064f48` vs `0x80064f3c` |

Implementation: `tools/pcsx/menu_table_byte_capture.lua`.

## Acceptance check

Summarize output lists at least one sample at each site with stable `s2=2`
during the menu gate. If only `0x80064f34` fires with `0x41`, that matches
prior byte-41 work but still leaves the first-byte branch open. If hits are
zero before the budget, extend startup or raise `PCSX_MENU_HITS` and retry.
Do not invent table bytes for ctests from this file alone until the JSONL
exists locally.