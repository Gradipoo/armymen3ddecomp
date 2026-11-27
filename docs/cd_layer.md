# Game CD layer

This is the game's own file walk. It calls libcd. It is not libcd.
Addresses are from the executable and from `build/oracle-bnd.log`.

## Calls the game makes

`0x8005bf80` is the init. `s0` is `0x800e0000 - 0x7648`, which is
`0x800d89b8`. It registers:

| call | address | pointer |
|---|---|---|
| `CdSyncCallback` | `0x80081a40` | `0x8005bda4` |
| `CdDataCallback` | `0x80081e84` | `0x8005bdd0` |
| `CdReadyCallback` | `0x80081a54` | `0x8005bdfc` |

The oracle log's first three registrations match those pointers
(`ra 8005bfb8`, `ra 8005bfc4`, `ra 8005bfd0`).

`0x8005bfe0` calls `CdDiskReady` (`0x8008428c`) with `a0` 1.
`0x8005bfec` compares that return with 2. On a match, `0x8005bffc`
ORs bit 0 into the word at `s0+4`, which is `0x800d89bc`. `cd_init`
does that store. `disk_ready` in the platform ops returns the number
and has no guest pointer to write. `0x8005c014` (`cd_poll_ready`) reads
the bit. If it is clear, it returns 0 and does not call again. That is
the call at oracle line 377 (`ra 8005c040`).
`0x8005bfec` compares the return with 2. On a match it sets bit 0 of
the word at `s0+4` (`0x800d89bc`). The oracle's first leave value is
`v0 00000002`. Later leaves are `v0 00000005` (1568 of them) or
`v0 00000002` (3 of them).

`0x8005c21c` calls `CdRead` (`0x80083f0c`). `0x8005c224` continues only
when that return is not 0 (`sltiu` against 1). `0x8005c230` calls
`CdReadSync` (`0x800840a8`). `0x8005c238` continues the success path
only when that return is 0 (`sltu` against 0, then `xori` 1). The
oracle's eight `CdReadSync` leaves are all `v0 00000000`.

`0x8005c254` reads the cursor from `0x800d89d4` and the end from
`0x800d89d8`. `0x8005c274` repeats while the cursor plus 12 is below
the end.

## Flag word

`0x800e1508` is the base used by `0x80074a90` (`addiu $s1, $v0, 0x1508`).
The word at `s1+0x24` is `0x800e152c`.

`0x80074b0c` does `ori` of `0x10` into that word and stores it when
`CdControl` (`0x80081a68`) command 6 returns nonzero. Command 6 is
ReadN. The game reaches that call only when its own `a0` byte is 2
(`0x80074aac` through `0x80074ab4`). Before the command it shifts the
word at `0x800e1574` right by 11 and passes it through `CdIntToPos`
(`0x80081ec8`) into `0x800e1548`.

Other bit stores of `0x800e152c` are listed in the research notes.
This file does not restate a bit that this pass did not read.

## What `a1` is on `cb_data`

`cb_data` is `0x8005bdd0`. The oracle enters it from `ra 80086070`
with `a0 1f8010f4` and `a1 00010003`, then `a1 00010200`.

`0x1f8010f4` is DICR. The word is stored at `0x800b7538` in the
executable. `0x80086040`, in `startIntrDMA`'s handler, loads that word
into `$a0` and does not replace it before `jalr` at `0x80086068`.
The return address `0x80086070` is the instruction after that `jalr`.

`a1` is a DMA block-control word. `CD_getsector` (`0x800834dc`) does
`or $a1, $a1, 0x10000` at `0x80083554` and stores `$a1`. The game
passes the low half:

| site | value | bytes |
|---|---:|---:|
| `0x80074960` | `0x200` | 512 words, 2048 bytes |
| `0x800749d8` | `3` | 3 words, 12 bytes |

`0x80081e44` calls `CD_getsector` and does not replace `a0` or `a1`.
`0x80083548` is `lui $v0, 1` and `0x80083554` is `or $a1, $a1, $v0`.
The same `or` is at `0x80083654` in `CD_getsector2`. The high half is
the DMA block-count field, and this instruction sets it to 1. It is
not computed from the size. The low half is the word count the caller
passed.

A third logged value with that high half is `0x00013000` (low half
`0x3000` words, 49152 bytes) in `build/oracle-bnd.log`. The other two
are `0x00010200` (512 words, 2048 bytes) and `0x00010003` (3 words,
12 bytes). The decompiled helper is `words | (1u << 16)`. It does not
contain those three log constants.

The high half is not a flag on every callback. The same log also has
`a1 00000800` and `a1 000c2800`.

Those two are not `CD_getsector` words. `startIntrDMA`'s handler at
`0x8008603c` writes `$a0` and the `jalr` at `0x80086068` has a `nop`
delay, so `$a1` is whatever the interrupted game code left there.

`0x00000800` is the immediate at `0x80073f64` and again at `0x8007400c`.
Both are `addiu $a1, $zero, 0x800` in the delay of `jal 0x80073eec`.
`0x80073eec` adds that length to a pointer and does not write `$a1`.
2048 is one sector of bytes, not a DMA block count.

`0x000c2800` is not an immediate. `0x80073f70` adds `0x800` to the word
at `0x800e1540` (`0x800e1508+0x38`). `0x80074060` loads that word into
`$a1`. `0x000c2800` is 389 steps of that add (`389 * 0x800`). It is the
byte cursor, sampled because the DMA handler does not replace `$a1`.

The helper that matches the `OR` is `cd_getsector_bcr`. It covers only
the `CD_getsector` case.

`0x8005bdd0` does not read `a1`. It loads the pointer at `0x800d89c4`
and `jalr`s it. The delay slot is `nop`, so `a0` and `a1` are passed
through. GUESS: the function stored at `0x800d89c4` is what consumes
the transfer. This pass does not show that function reading `a1`.

## Callbacks

| pointer | role | set by |
|---|---|---|
| `0x8005bda4` | sync callback | `0x8005bfb0` |
| `0x8005bdd0` | data callback | `0x8005bfbc` |
| `0x8005bdfc` | ready callback | `0x8005bfc8` |
| `0x800d89c4` | forwarded data target | load in `0x8005bdd4` |

`0x8005be28` and `0x8005be3c` store the pointer argument and return the
previous one. `0x8007494c` and `0x800749c4` call `0x8005be3c`.

## libcd commands in the oracle log

The boundary log's `CdControl`, `CdControlB`, and `CdControlF` commands
are 1, 2, 3, 6, 9, `0x0e`, `0x13`, `0x14`, `0x15`, and `0x1b`. Command
6 is ReadN. Command 9 is Pause. Command 2 is Setloc. The game function
`0x80074a90` uses its own byte 2 to mean "issue command 6". There is
no `CdSearchFile` string in the executable.

## Directory data without a sector stream

Two ways to feed this layer:

(a) The platform serves ISO9660 records and 12-byte or 2048-byte
sector reads from the extracted tree. The game keeps its directory
parser and its LBA arithmetic.

(b) A path-to-file table (`config/disc_files.tsv`) replaces the
directory parse. Sector arithmetic becomes a file and a byte offset.

(b) is the choice. The sector positions found outside
`0x80074000` through `0x80076000` and `0x8005b000` through `0x8005e000`
are `0x8007b494` and `0x8007b8fc`. Both still shift an LBA right by 11,
call `CdIntToPos`, and issue `CdControlB` command 2. That is the same
file walk, not a second consumer of raw sectors. Audio tracks stay on
`track_list` and `play_track`. The platform does not serve a sector
stream. The decompiled layer asks the resolver for a path.

## Command numbers

`0x80075198` reads the flag word at `0x800e152c` (`0x800e1508+0x24`).
Bit 0 clear returns 0 (`0x800751d0`). A command above 16 returns 0.
Otherwise it jumps through the table at `0x800c3f10`.

| cmd | address | effect |
|---:|---|---|
| 0 | `0x80075204` | stores the first argument at `0x800e1528` and returns 1 |
| 1 | `0x8007522c` | matches the bytes `cd:` or `ms:` |
| 2 | `0x800752a0` | calls `0x8005c014`, then returns 3 or 11 from the mask 6 |
| 3, 6, 8, 11, 14, 15 | `0x800753fc` | returns 0 |
| 4, 7 | `0x80075310` | returns 1 |
| 5 | `0x800752d0` | calls `0x8005cc50` |
| 9 | `0x80075318` | calls `0x800744f0` |
| 10 | `0x8007533c` | calls `0x80074da8` |
| 12 | `0x80075370` | returns 1 when `(flags & 6) == 6` and bit 6 is clear |
| 13 | `0x800753bc` | calls `0x80074360` unless mask 6 is 6 and bits `0x48` are clear |
| 16 | `0x80075404` | returns the word at `0x800e1568` unless mask 6 is 6 |

Command 12 is the status poll. `build/g3-file-read.log` line 163 is
`cmd12 flags 00000013 masked 00000002`, and line 165 is
`skip ret 00000000`. `0x13 & 6` is 2, not 6, so the return is 0.

The wait value is the register loaded at `0x80075370`. It is `a2` of
`0x80075198`, which `0x800635c8` copies from `a1` of `0x800635c0`.
The oracle log does not print that register. `dev jalr` at
`build/oracle-trace-run.log` line 161 prints `a1 02808800`, which is
the word at the device struct plus 8, loaded at `0x800635dc`, not the
wait register.

The repeated poll at `0x80062a80` uses `move $a1, $zero`, so the wait
register is 0 on the entries that produce `skip ret`. A zero register
takes `beqz` at `0x800753ac` and a single flag check is the same as
the retail path. `0x800627ac` and `0x80062dcc` pass 1. UNTESTED: the oracle log does
not enter those two sites. That value is
not cleared. The loop stops after 8 repeats and returns
`CD_COMMAND12_HANG` with the flag word and the wait register left as
they are. `0x800753b4` jumps back to the flag test at `0x80075380`.
The loop ends when `(flags & 6) == 6` and bit 6 is clear. The flag
store that satisfies it is bit 2 at `0x80074200`, together with bit 1.

## Flag word `0x800e152c`

| bit | mask | name | evidence |
|---:|---:|---|---|
| 0 | 1 | `UNKNOWN_BIT_0` | `0x800751d0` returns early when it is clear |
| 1 | 2 | `CD_FLAG_BIT1` | half of mask 6, which command 12 requires |
| 2 | 4 | `CD_FLAG_DATA_DONE` | `0x80074200`. Log `bit2 fn a0 00000002 ra 80074750` (`build/g3-file-read.log` line 1016) |
| 3 | 8 | `CD_FLAG_PAST_WINDOW` | set at `0x80074884` when the end is outside the 2048-byte window |
| 4 | `0x10` | `UNKNOWN_BIT_4` | ORed at `0x80074b10` after ReadN is accepted |
| 5 | `0x20` | `UNKNOWN_BIT_5` | tested at `0x80074a0c` |
| 6 | `0x40` | `UNKNOWN_BIT_6` | command 12 returns 0 when it is set. No watched store turns it on from a clear word |

`0x800741b8` ORs bit 2, then ANDs with `-0x81`, which clears bit 0 and
bit 7. `0x8007424c` ANDs with `-0x19`, which clears bits 3 and 4.

## What a rejected `CdRead` does

`0x8005c224` is `sltiu $v0, $v0, 1` after `CdRead`. A 0 return branches
to `0x8005c23c` and skips `CdReadSync`. `xori $v0, $v0, 1` at
`0x8005c248` makes `0x8005c1a0` return 0. This is a failed sector read,
not a path-table miss. The path table's 0 is ASSUMED.

Three callers:

`0x8005c5e0` is inside `0x8005c514`. It stores the return in `$s6`.
Zero goes to `0x8005c768`, which writes the cursor record, calls
`0x8005c3e0`, and does not take the branch back to `0x8005c558`.
The epilogue at `0x8005c7d0` returns 0.

`0x8005c7fc` is inside `0x8005c7d8`. Zero skips the 17-byte copy and
`0x8005c254`, and `0x8005c86c` returns 0. Its caller at `0x8005c8c0`
then stores 0 at `0x800d89d0`, at `s0+4`, and at `s0+8` (`0x8005c904`)
and returns. `0x8005c998` returns that 0 unchanged.

`0x8005c944` is inside `0x8005c928`. Zero skips `0x8007f750` and
returns 0. The caller at `0x8005d6ec` branches to `0x8005d760`, which
calls `0x800770a4` with the buffer, then `0x80063ed8` with
`Menu_DATrack` at `0x800c3d30`. If that returns nonzero and the word
at `sp+0xf8` is nonzero, it calls `0x800463b8`. It then clears
`sp+0x104` and joins `0x8005d7a4`.

## Window at `0x80074bd4` and `0x80074da8`

`0x80074bd4` aligns the file position down to 2048 bytes and keeps the
offset in the low 11 bits. The window cursor is `0x800e1540` (`+0x38`)
and the window end is `0x800e1544` (`+0x3c`). A length that fits in the
remaining bytes of that sector replaces the `0x800` room at `+0x58`.

Bit 3 (`CD_FLAG_PAST_WINDOW`) set takes the store at `0x80074cd0`:
`and` with `-0xd` clears bits 2 and 3. Flags `0x1f` become `0x13`.
Bit 6 set on that path also ORs `0x44`. Bit 3 clear takes `0x80074d38`,
which clears bits 2, 3, and 5 (`-0x2d`). If the sixth argument is
nonzero and bit 6 is clear, `0x80074d60` ORs `0xc`, which sets bit 2
and bit 3. `0x80074da8` queues that next window when the span end is
outside `[cursor, cursor+0x800)`.

The byte copy itself is `0x80074024`. `cd_read_span` calls it through
`copy_window`. Bits 5 and 6 stay `UNKNOWN_BIT_n`.

## Directory walker `0x8005c514`

Inputs are `a0`, the sector buffer, and `a1`, saved at `sp+0x9c`.
`a1` nonzero skips the 0x2000-byte slide at `0x8005c68c`. The function
loads the record pointer from `0x800d89d0` and the limit from
`0x800d89d4`. The loop runs while the record pointer is below that
limit. `$s6` starts at 1. It becomes the return of `0x8005c1a0`.
The function returns `$s6`: 1 when the read succeeded or the range
was empty, 0 when `CdRead` failed.

Guest writes in this function, not in its callees:

| address | store | value |
|---|---|---|
| word at the pointer from `0x800d89d0` | `0x8005c784` | `0x800d89d4` as it was at the start of the pass |
| that pointer + 4 | `0x8005c798` | `(current 0x800d89d4 - saved) \| 0x80000000` |

`0x8005c254` writes the extent, size, and name at the cursor and stores
`cursor+12` back to `0x800d89d4`. `0x8005c3e0` does not store. The
sector bytes land in `a0` through `CdRead`, which this replacement
does not call.

`cd_walk_directory` keeps that return and those two record writes. A
hit also writes the table lba and size and adds 12 to the cursor. It
does not copy 0x2000 bytes. `a1` is accepted and does not change the
result.

## Libcd callers outside this layer

The file layer is `ra` in `0x8005b000`-`0x8005e000`, `0x80074000`-`0x80076000`,
or `0x8007b000`-`0x8007c000`.

The direct libcd inventory rose from 23 to 24 distinct targets after
`0x8007b68c` was treated as a label in GAME function `0x8007b3e4`.
The only GAME call to the added target, `StCdInterrupt` (`0x800849ac`),
is the `jal` at `0x8007b69c`. Its return address `0x8007b6a4` is inside
the third file-layer window. The platform boundary still has four entries.

`CdGetSector` (`0x80081e44`) is called from `0x8007490c`, `0x800749a0`, and
`0x8007b390`. `CdPosToInt` (`0x80081fcc`) is called from `0x8007490c` and
`0x80075440` in the legal-screen trace. Those calls match the traced
bytes. `0x80075554`, `0x80075758`, `0x800759f4`, and `0x8007b95c` are
UNTESTED: the legal-screen trace never reached them. They are not new
platform entries. The platform boundary stays the four calls.

`CdControlF`, `CdDataSync`, `CD_getsector2`, `0x8008204c`, and `0x80083b84`
have no caller in those windows. The GAME tags on `0x80081e64`,
`0x800836d4`, `0x8008380c`, and `0x800839c8` were libcd bodies reached by
a pointer. They are LIBRARY. No fifth platform call.

## Boundary replay

Game-level enters are boundary lines whose `ra` is in `0x8005b000`
through `0x8005e000`, `0x80074000` through `0x80076000`, or `0x8007b000`
through `0x8007c000`. Libcd calls with any other `ra` are outside this
layer. That skip is by design.

The first five game enters match `cd_init`: the three callbacks,
`CdControlB` 1, and `CdDiskReady` 1. The sector reads inside
`0x8005c514` (`ra 8005c1d4`, `8005c224`, `8005c238`) are by design,
including `build/oracle-bnd.log` line 89. The path table replaces them.
The next game enter is line 377, `CdDiskReady` with `ra 8005c040`
inside `0x8005c014`. That call is not emitted yet. The functions stay
clean, not verified.

## By-design divergences

The decompiled file layer in `src/cd/file_layer.c` does not issue DMA
and does not pass DICR. `cd_getsector_bcr` computes the block-control word.
`cd_open_record` walks one directory record and asks the resolver for
the 8.3 name. A host test checks the open sequence against the first
game-level calls in `build/oracle-bnd.log` when that log is present.

## Hybrid payload bridge

The working hybrid's `--resolve-files` mode looks up named data extents
in `config/disc_files.tsv`. It uses the existing `resolver_read` entry
for their payload bytes. The untranslated directory reader still reads
ISO metadata and the copied host still schedules callbacks. The bridge
preserves bytes past the file end in the final sector. It adds no
platform entry. The detached completion pump and four-entry migration
are still open.
