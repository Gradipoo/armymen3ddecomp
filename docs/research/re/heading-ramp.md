# Left heading 221 then 266

The samples are eight calls of `FUN_80044220`. Input at actor `+0x298`
stays `-128`. The word at `+0x1ec` stays 0, so `jal` at `0x80044424`
does not enter `0x80044170`. The word at `+0x21c` stays 0, and bits
`0x100` and `0x10` of `+0x28c` stay clear. Bit `0x40` of the word at
`*(actor+0x1bc)` stays clear. The only change is the scale word at
`0x8009f874`.

From `after-cross.sstate`, Left held from VSync 12, the stores at
`0x80044418` were:

| Call | Scale | Turn after | Heading |
| --- | --- | --- | --- |
| 1 | `0x32` | 50 | 9 |
| 2 | `0x32` | 100 | 28 |
| 3 | `0x32` | 150 | 57 |
| 4 | `0x32` | 200 | 96 |
| 5 | `0x32` | 250 | 144 |
| 6 | `0x22` | 284 | 181 |
| 7 | `0x21` | 317 | 221 |
| 8 | `0x21` | 350 | 266 |

`9` then `0x1c` is still the first pair at scale `0x32`. The later
pair is the same integrator once the scale leaves `0x32`. Scales
`0..100` have one triple that stores 181, then 221, then 266 after
turn 250: `0x22`, `0x21`, `0x21`.

A second Left run from `alpine-idle.sstate` was cut off at VSync 23.
Through VSync 19 the stores are still 9, 28, 57, and 96 at scale
`0x32`, with the same turns 50, 100, 150, and 200. On that run the
word at `+0x28c` is `0x10000004` the whole time, so bit `0x100` is
set, and the headings still match the path that does not shift the
rate. At VSync 21 the scale is `0x22` and the store is `0x7f`, not
144. The step gap drops from 3 VSyncs to 2 on that same call. The
run does not reach 221 or 266. The process was aborted before it
wrote `build/research/behavior/heading-left.txt`.

## Who writes the scale

`s7` is `0x800a0000` (`lui` at `0x80023c78`). `s4` is `s7-0x7e0`
(`addiu` at `0x80023c80`), so `s4` is `0x8009f820`. `sw` at
`0x80023d54` writes `v0` at `s4+0x54`, which is `0x8009f874`.

That path runs when the word at `sp+0x3c` is 0. `jal` at `0x80023d40`
calls `FUN_8007d234` with `a0` equal to 2. `sw` at `0x80023d44` saves
the old word at `s4+0x4c` into `s4+0x50`. `sw` at `0x80023d4c` saves
the return at `s4+0x4c`. `subu` at `0x80023d50` subtracts the old
value. `sltiu` at `0x80023d60` keeps a difference below `0x65`. A
larger difference is replaced with `0x64` at `0x80023d6c`. The eight
stores above were below `0x65`, so the clamp did not replace them.

`tools/sdk_names.txt` does not name `FUN_8007d234`. For `a0` equal to
2, `sltiu` at `0x8007d278` is 0 and the function returns the saved
word. It does not take the `GetRCnt` call on that side.

The other side of `beq` at `0x80023d04` stores a different difference
at the same offset (`sw` at `0x80023d24`). The Left writes were the
`0x80023d54` side.

## Other stores of the halves

These instructions use offset `0x144` or `0x146`. Stack saves are
omitted. The Left actor was `0x80139f54`, so the halves are
`0x8013a098` and `0x8013a09a`.

| PC | Function | Store |
| --- | --- | --- |
| `0x8003241c`, `0x80032508`, `0x800325f8`, `0x800326fc` | `FUN_80032394` | `sh zero, 0x144` |
| `0x800333b4` | `FUN_80033218` | `sh zero, 0x144` |
| `0x800342d4` | `FUN_80034210` | `sh zero, 0x144` |
| `0x80041dc4` | `FUN_80041d20` | `sh v0, 0x144` |
| `0x80043c98` | `FUN_800439d0` | `sh v0, 0x144` |
| `0x800441a0`, `0x80044208`, `0x8004421c` | `FUN_80044170` | heading path when `+0x1ec` is nonzero |
| `0x80044418`, `0x80044420` | `FUN_80044220` | both halves, one value |
| `0x8004508c` | `FUN_80045030` | `sh a1, 0x144` |
| `0x80048e1c`, `0x80048e20` | `FUN_80048ddc` | `sh zero` of both halves |
| `0x80049f38`, `0x80049f3c` | `FUN_80049f0c` | both halves |
| `0x8004a4f0` | `FUN_8004a4d4` | `sh zero, 0x144` |
| `0x80051704`, `0x80051844`, `0x800568d4` | `FUN_80051274`, `FUN_80051754`, `FUN_8005637c` | `sw` of a word at `0x144` |

On the hold that stored 221 and 266, `+0x1ec` was 0 and each stored
`v0` was the `FUN_80044220` result for the turn and scale above. A
second writer is not required for this pair.

## Down and Cross

The heading listing does not read the pad word. Down is button index
6. [alpine-velocity.md](alpine-velocity.md) records that Down stored a
negative z half, moved the actor the other way, and left the heading
half at 0. The pad word at the end of that hold was `0x40`.

Cross is button index 14.
[alpine-button-sweep.md](alpine-button-sweep.md) records that Cross
copies a saved position pair at `0x800198b4` and `0x800198bc`. That
copy is not a heading store. This listing does not test bit `0x4000`.

## Next dependency

`step_native_session` still assigns scale `0x32` on every third host
frame. It does not read the delta at `0x8009f874`, so the native Left
hold does not reach 221 and 266.
