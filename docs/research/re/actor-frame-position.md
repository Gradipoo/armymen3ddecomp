# Stores to actor +0x18

USA SLUS-00491 text image, load `0x80010000`. A scan of `sb`, `sh`, and `sw` with displacement `0x18`, `0x1c`, or `0x20` is in `build/actor-frame/`. That file is not committed. `sp` is the base for 1689 of 2471 hits. Those are stack slots. This note keeps word stores that write `0x18`, `0x1c`, and `0x20` on one object pointer.

## Init

`0x80030dac` is `sw a1, 0x18(a0)`. `0x80030db0` is `sw a2, 0x1c(a0)`. The delay of `jr ra` at `0x80030db4` is `sw a3, 0x20(a0)`. [call-80030dac.md](call-80030dac.md) names this leaf. No `jal` targets it.

The word `0x80030dac` is stored 23 times, each followed by a zero word. One site is `0x800c00e8`. The same record holds `0x80030c44` at `0x800c00d8` and `0x80030cbc` at `0x800c00e0`. The bytes at `0x800c014c` are the `GreenSarge` string. The other 22 sites use the same three pointers.

`0x80057640` is the same three `sw` instructions on `a0`, then `lhu` at `0x8005764c`. It is not the leaf above. No `call-80057640.md` exists. This note does not call it the actor init.

## Same record, add after ApplyMatrixLV

These leaves copy `a0` to `s0`, call `ApplyMatrixLV` at `0x8008b98c`, then add the three result words into `s0+0x18`, `s0+0x1c`, and `s0+0x20`. `sdk_match` names that callee. The notes do not enter it. No boot caller is known. Nothing here shows which slot runs every frame.

| Entry | Store of +0x18 | Base | Note |
| --- | --- | --- | --- |
| `0x80030c44` | `0x80030c80` `sw v0, 0x18(s0)` | `s0` (incoming `a0`) | [call-80030c44.md](call-80030c44.md) |
| `0x80030cbc` | `0x80030cf8` `sw v0, 0x18(s0)` | `s0` (incoming `a0`) | [call-80030cbc.md](call-80030cbc.md) |
| `0x80030d34` | `0x80030d70` `sw v0, 0x18(s0)` | `s0` (incoming `a0`) | [call-80030d34.md](call-80030d34.md) |
| `0x80030bcc` | `0x80030c08` `sw v0, 0x18(s0)` | `s0` (incoming `a0`) | [call-80030bcc.md](call-80030bcc.md) |

Each of these copies `a0` into `s0`, then `addiu` writes `a0` as `s0+4` for the call. `s0` stays the incoming pointer. The stores use `s0`.

`0x80030d34` and `0x80030bcc` are not in those 23 records. `0x80030d34` also stores at `0x80030d84` (`+0x1c`) and `0x80030d98` (`+0x20`). `0x80030bcc` also stores at `0x80030c1c` (`+0x1c`) and `0x80030c30` (`+0x20`). A search of the file found no pointer word equal to either entry.

## Add of three argument words

`0x80030ba4` loads `a0+0x18`, adds `a1`, and `sw` at `0x80030bb0`. It adds `a3` into `+0x20` at `0x80030bbc` and `a2` into `+0x1c` at `0x80030bc8` (the `jr` delay). Base is `a0`. [call-80030ba4.md](call-80030ba4.md) names it.

Three `jal` sites:

- `0x80018828`. The three loads are `a1` from `0x78(s0)`, `a2` from `0x7c(s0)`, `a3` from `0x80(s0)`. The delay is `addu a0, s0, zero`. No `call-80018828.md`.
- `0x80037a64`. The same three loads and the same delay. No `call-80037a64.md`.
- `0x8003de80`. The delay stores `a3` at `0x18(sp)`. The `a0` value is not stated here. No `call-8003de80.md`.

## Other add streams on the three fields

Each one loads the old word, adds, and stores `+0x18`, `+0x1c`, and `+0x20`. The next `jal` is `0x80022b9c` with `a0` set to that base plus `0x18`. No note names `0x80022b9c`. The branch after the return is unknown. This note does not take a side. The nearest preceding `addiu sp, sp, negative` is only a scan hint, not a traced entry.

| Store of +0x18 | Also writes | Base | Prologue hint | Note |
| --- | --- | --- | --- | --- |
| `0x8003d030` | `0x8003d044`, `0x8003d05c` | `s0` | `0x8003cefc` | none |
| `0x8003e28c` | `0x8003e2b0`, `0x8003e2d8` | `s0` | `0x8003e1cc` | none |
| `0x8003e95c` | `0x8003e970`, `0x8003e988` | `s4` | `0x8003e6f8` | none |

`0x8004a0ec` is `sw v0, 0x18(s1)`, then `0x8004a100` (`+0x1c`) and `0x8004a114` (`+0x20`). The added halfwords come from `s1+0x19c`, `s1+0x19e`, and `s1+0x1a0`. `bne` at `0x8004a110` is unknown. No `call-8004a0ec.md`. Prologue hint `0x8004a06c`.

`0x800782b4` stores 0 at `s0+0x20`. `0x800782e8` stores 0 at `s0+0x18`. `0x800782ec` stores 0 at `s0+0x1c`. That clears the three words. No `call-80078284.md`. Prologue hint `0x80078284`.

## What stays open

No single store is the per-frame position update. The init leaf is `0x80030dac`. The add leaves `0x80030ba4`, `0x80030c44`, `0x80030cbc`, `0x80030d34`, and `0x80030bcc`, and the inline stores `0x8003d030`, `0x8003e28c`, `0x8003e95c`, and `0x8004a0ec`, can all write the three fields. Which of those run every frame is not known. This note does not state a movement formula.
