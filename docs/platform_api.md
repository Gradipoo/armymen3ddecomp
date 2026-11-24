# Platform API

The adopted boundary is above the game's CD layer. That layer is
documented in [cd_layer.md](cd_layer.md). It stays game code. The
platform API under it is four CD-related calls:

| call | CD-RELATED | role |
|---|---|---|
| `resolve_read(path)` | yes | loose file, `mods/` first, then the extracted disc dir |
| `track_list()` | yes | track count and positions as data, from the cue table |
| `play_track(n)` | yes | start one audio track |
| `stop_track()` | yes | stop that track |

CD-RELATED for this boundary: 4. Card save and load are a fifth and
sixth call and are not CD-related. There is no sector clock, no INT
code, and no DICR or DMA register in this list.

The libcd scan below is what the current image still calls. It is not
the boundary to implement. That scan is 158 direct `jal`/`j` calls
from GAME to LIBRARY, plus 2 indirect `libsnd` calls. Of those, 20
direct and 0 indirect are tagged libcd.

Direct calls are `jal` (opcode 3) and `j` (opcode 2) inside a
function tagged GAME whose target function is tagged LIBRARY.
That scan is the 158. Indirect calls are a GAME function that
forms a LIBRARY address with `lui` plus `addiu` or `ori`, stores
it, `jalr`s it, or loads it from a pointer slot. `jalr` with a
register that is not a constant in that window is not counted.

LIBRARY functions called from GAME: 158 direct, 2 added by the indirect scan.
CD-RELATED on the old libcd scan: 20 direct, 0 added by indirect scan.
The adopted boundary above replaces that scan. Its CD-RELATED count is 4.

## `a1` on `cb_data`

`cb_data` (`0x8005bdd0`) is entered from `ra 80086070` with
`a0 1f8010f4` and `a1 00010003`, then `a1 00010200`
(`build/oracle-bnd.log`).

`a0` is DICR. The executable stores `0x1f8010f4` at `0x800b7538`.
`0x80086040` loads it into `$a0` and the `jalr` at `0x80086068` does
not replace it.

`a1` is the DMA block-control word `CD_getsector` stores at
`0x80083558`. `0x80083548` loads `0x10000` and `0x80083554` ors it
into `$a1`. The game passes the word count: `0x200` at `0x80074960`
and `3` at `0x800749d8`, through `0x80081e44`. `0x00010200` is one
block of 512 words (2048 bytes). `0x00010003` is one block of 3 words
(12 bytes). libcd builds the word. The game chooses the count.

`0x8005bdd0` does not read `a1`. It forwards `a0` and `a1` to the
pointer at `0x800d89c4`. GUESS: that pointer consumes the transfer.
This note does not show it reading `a1`.

The return register is `v0`. A logged argument is copied from
`build/g5-window.log` or the oracle notes. Otherwise the log has
no argument values.

## Direct LIBRARY to GAME calls

| caller | callee | why |
|---|---|---|
| `0x8007f9f8` | `0x800251f8` | entry_point calls the game root |
| `0x80088360` | `0x80088610` | library helper calls the DMA callback |
| `0x80088870` | `0x80088610` | library helper calls the DMA callback |

## Callbacks passed into LIBRARY

| setter | callback | setter name |
|---|---|---|
| `0x80081a40` | `0x8005bda4` | CdSyncCallback |
| `0x80081a54` | `0x8005bdd0` | CdReadyCallback |
| `0x80081a54` | `0x8005bdfc` | CdReadyCallback |
| `0x8008572c` | `0x80088610` | DMACallback |
| `0x8008ef18` | `0x8005abd0` | MemCardCallback |
| `0x8008ef18` | `0x8005afac` | MemCardCallback |

## Added by the indirect scan

- `SsUtVibrateOn` `0x8003b558` library `libsnd` CD-RELATED no. formed by GAME `0x8003b59c`.
- `SsUtVibrateOff_8003b560` `0x8003b560` library `libsnd` CD-RELATED no. formed by GAME `0x8003b59c`.

## Called from GAME

### `__builtin_delete` `0x8001b214`

Library `other`. CD-RELATED no.
Call sites (2): `0x8001b280`, `0x8001b2a0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_800765A8` `0x800765a8`

Library `other`. CD-RELATED no.
Call sites (9): `0x80076848`, `0x800769b4`, `0x80076a10`, `0x80076c38`, `0x80076ca4`, `0x80076dcc`, `0x80076de8`, `0x80076e48`, `0x80076f70`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_800765EC` `0x800765ec`

Library `other`. CD-RELATED no.
Call sites (4): `0x80076aa4`, `0x80076cb8`, `0x80076e5c`, `0x80076f84`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_80076618` `0x80076618`

Library `other`. CD-RELATED no.
Call sites (6): `0x80076a48`, `0x80076a78`, `0x80076ac0`, `0x80076c4c`, `0x80076de0`, `0x80076dfc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_800766C8` `0x800766c8`

Library `other`. CD-RELATED no.
Call sites (3): `0x80076dac`, `0x80076dc4`, `0x80076f5c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_800770A4` `0x800770a4`

Library `other`. CD-RELATED no.
Call sites (31): `0x8001b62c`, `0x8001b730`, `0x8001d55c`, `0x80023810`, `0x80023b2c`, `0x80023bf8`, `0x8002591c`, `0x80026290`, `0x80026400`, `0x80026510`, `0x8003b158`, `0x8003b300`, `0x8003b378`, `0x8003b830`, `0x80045610`, `0x800458fc`, `0x80045908`, `0x80045a8c`, `0x8004b660`, `0x8004bdf8`, `0x8005d74c`, `0x8005d760`, `0x8005e2d0`, `0x8005e2e8`, `0x8005e300`, `0x8005e318`, `0x800643b4`, `0x800643c4`, `0x80076eec`, `0x80077000`, `0x80077304`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_80078284` `0x80078284`

Library `other`. CD-RELATED no.
Call sites (2): `0x80078ad8`, `0x80078c2c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_80078C48` `0x80078c48`

Library `other`. CD-RELATED no.
Call sites (3): `0x80045858`, `0x80045e20`, `0x80078d1c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_8007F598` `0x8007f598`

Library `libgpu`. CD-RELATED no.
Call sites (33): `0x80018b90`, `0x8001b4d4`, `0x8002136c`, `0x80026180`, `0x80026368`, `0x80038360`, `0x80039788`, `0x8003b140`, `0x8005acd4`, `0x8005aefc`, `0x8005b02c`, `0x8005b1fc`, `0x8005b758`, `0x8005b770`, `0x8005b78c`, `0x8005b7a8`, `0x8005c614`, `0x8005c730`, `0x8005c81c`, `0x80061938`, `0x80064a2c`, `0x800659a8`, `0x800659c0`, `0x80065a7c`, `0x80065a94`, `0x8006618c`, `0x800661a4`, `0x800740c4`, `0x800740e4`, `0x800746e0`, `0x80076e14`, `0x80076ff8`, `0x8007bb4c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_8007F660` `0x8007f660`

Library `libc`. CD-RELATED no.
Call sites (2): `0x8005c69c`, `0x8007a49c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_8007F854` `0x8007f854`

Library `other`. CD-RELATED no.
Call sites (58): `0x80011b24`, `0x800129e8`, `0x8001b3b8`, `0x80022f58`, `0x80022f68`, `0x80022f78`, `0x80022f88`, `0x80022f98`, `0x80022fac`, `0x80022fbc`, `0x80022fcc`, `0x80022fdc`, `0x8002326c`, `0x8002525c`, `0x8002a238`, `0x8002a288`, `0x8002b130`, `0x8002fc14`, `0x800372e0`, `0x800372f4`, `0x80037310`, `0x80037384`, `0x800398a8`, `0x8003a4c8`, `0x8003ad00`, `0x8003b094`, `0x8003b398`, `0x8003b584`, `0x8003b5dc`, `0x8003b5f8`, `0x80040718`, `0x80059d8c`, `0x8005ace4`, `0x8005af20`, `0x8005b7ec`, `0x8005c84c`, `0x80065a04`, `0x80073924`, `0x80073ce0`, `0x800742e4`, `0x80075464`, `0x80075f78`, `0x80076840`, `0x80076874`, `0x80076b14`, `0x80077340`, `0x80077fc4`, `0x80077ffc`, `0x8007826c`, `0x8007b2ec`, `0x8007b428`, `0x8007c3d4`, `0x8007cfbc`, `0x8007d4e0`, `0x8007d788`, `0x8007eaf4`, `0x8007eb08`, `0x8007ef88`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DeliverEvent` `0x8007fbcc`

Library `libapi`. CD-RELATED no.
Call sites (1): `0x8005a0b8`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `OpenEvent` `0x8007fbdc`

Library `libapi`. CD-RELATED no.
Call sites (2): `0x8007d028`, `0x8007d08c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `EnableEvent` `0x8007fbec`

Library `libapi`. CD-RELATED no.
Call sites (2): `0x8007d034`, `0x8007d098`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `EnterCriticalSection` `0x8007fbfc`

Library `libapi`. CD-RELATED no.
Call sites (7): `0x8005a0a8`, `0x8007cfd0`, `0x8007d168`, `0x8007d1d8`, `0x8007d3c8`, `0x80095754`, `0x80095818`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ExitCriticalSection` `0x8007fc0c`

Library `libapi`. CD-RELATED no.
Call sites (7): `0x8005a0c0`, `0x8007d0a0`, `0x8007d178`, `0x8007d1e8`, `0x8007d3d8`, `0x800957a4`, `0x8009583c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SwEnterCriticalSection` `0x8007fc1c`

Library `libapi`. CD-RELATED no.
Call sites (2): `0x8007eb60`, `0x8007ebf4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SwExitCriticalSection` `0x8007fc3c`

Library `libapi`. CD-RELATED no.
Call sites (2): `0x8007ebdc`, `0x8007ec44`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetRCnt` `0x8007fc5c`

Library `libapi`. CD-RELATED no.
Call sites (4): `0x8007cdf4`, `0x8007ce9c`, `0x8007d000`, `0x8007d064`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `GetRCnt` `0x8007fcf8`

Library `libapi`. CD-RELATED no.
Call sites (1): `0x8007d2a0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StartRCnt` `0x8007fd30`

Library `libapi`. CD-RELATED no.
Call sites (1): `0x8007ceac`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StopRCnt` `0x8007fd60`

Library `libapi`. CD-RELATED no.
Call sites (5): `0x8007cde0`, `0x8007d00c`, `0x8007d070`, `0x8007d110`, `0x8007d214`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ResetRCnt` `0x8007fd94`

Library `libapi`. CD-RELATED no.
Call sites (5): `0x8007cdfc`, `0x8007cea4`, `0x8007cfec`, `0x8007d050`, `0x8007d338`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `abs` `0x8007fdcc`

Library `libc`. CD-RELATED no.
Call sites (6): `0x80019770`, `0x80019798`, `0x800197bc`, `0x80019868`, `0x80019890`, `0x80019cdc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `atoi` `0x8007fdfc`

Library `libc`. CD-RELATED no.
Call sites (6): `0x80038840`, `0x800388ec`, `0x8003892c`, `0x8003a9d8`, `0x8003aa00`, `0x8003aa40`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `toupper` `0x8007ff4c`

Library `libc`. CD-RELATED no.
Call sites (6): `0x8001d490`, `0x8005ca14`, `0x8005ca34`, `0x80063f6c`, `0x80063f8c`, `0x80063ff4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `tolower` `0x8007ff80`

Library `libc`. CD-RELATED no.
Call sites (3): `0x8001d448`, `0x80061fd8`, `0x80076540`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `strcat` `0x8007ffbc`

Library `libc`. CD-RELATED no.
Call sites (3): `0x800235a8`, `0x8002362c`, `0x8006593c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `strcmp` `0x8008006c`

Library `libc`. CD-RELATED no.
Call sites (41): `0x80033284`, `0x80034250`, `0x80037114`, `0x80039cec`, `0x80039d38`, `0x80039d84`, `0x80039dd0`, `0x80039e1c`, `0x80039e68`, `0x80039eb4`, `0x80039f00`, `0x80039f4c`, `0x8003a128`, `0x8003a238`, `0x8003ad2c`, `0x8003ad6c`, `0x8003ada0`, `0x8003ade0`, `0x8003adfc`, `0x8003ae30`, `0x8003ae70`, `0x8003aee4`, `0x8003af84`, `0x8003afd8`, `0x8003b04c`, `0x8003b070`, `0x8003b0e0`, `0x8003b478`, `0x8003b4a8`, `0x8003b4d8`, `0x8003b508`, `0x8004002c`, `0x80040e70`, `0x8004a914`, `0x8004aad4`, `0x8004c0dc`, `0x8004c394`, `0x8004c3a8`, `0x8004c3bc`, `0x8004c3d0`, `0x8004fb4c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `strcpy` `0x800800dc`

Library `libc`. CD-RELATED no.
Call sites (24): `0x80010d94`, `0x8001b2f0`, `0x8002359c`, `0x80023620`, `0x8004f4ec`, `0x8004f60c`, `0x80059c8c`, `0x8005b688`, `0x8005b6f0`, `0x80062148`, `0x80062170`, `0x80062458`, `0x800625a0`, `0x800636d8`, `0x80063798`, `0x80063e08`, `0x80065930`, `0x8006668c`, `0x80077f88`, `0x80078130`, `0x80078168`, `0x8007df74`, `0x8007dfbc`, `0x8007dff4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `strlen` `0x8008012c`

Library `libc`. CD-RELATED no.
Call sites (25): `0x80010d7c`, `0x80018148`, `0x80025c8c`, `0x800388b4`, `0x80039a00`, `0x80039f98`, `0x8003a024`, `0x8003a0b0`, `0x80059d48`, `0x8005b7f4`, `0x8005ddec`, `0x8005de48`, `0x8005def0`, `0x8005df7c`, `0x8005dfdc`, `0x800636e0`, `0x8006370c`, `0x80063c20`, `0x80063dbc`, `0x800640a4`, `0x80066630`, `0x80077f90`, `0x8007df58`, `0x8007dfc4`, `0x8007dffc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `strncmp` `0x8008016c`

Library `libc`. CD-RELATED no.
Call sites (12): `0x80039cc8`, `0x80039d14`, `0x80039d60`, `0x80039dac`, `0x80039df8`, `0x80039e44`, `0x80039e90`, `0x80039edc`, `0x80039f28`, `0x80039f74`, `0x8003a000`, `0x8003a08c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `strncpy` `0x800801ec`

Library `libc`. CD-RELATED no.
Call sites (2): `0x80059d74`, `0x80066664`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `strrchr` `0x8008025c`

Library `libc`. CD-RELATED no.
Call sites (1): `0x8004c078`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `printf` `0x8008031c`

Library `libc`. CD-RELATED no.
Call sites (1): `0x8007e0d0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `sprintf` `0x80080c6c`

Library `libc`. CD-RELATED no.
Call sites (39): `0x8001b37c`, `0x80023028`, `0x8002304c`, `0x80023084`, `0x800230a8`, `0x800230cc`, `0x80023110`, `0x80023154`, `0x80023180`, `0x800232c0`, `0x800232f4`, `0x80023318`, `0x8002333c`, `0x80023360`, `0x80023384`, `0x800233d0`, `0x800233fc`, `0x80023424`, `0x80023448`, `0x8002346c`, `0x800234ac`, `0x800234d4`, `0x800234f8`, `0x8002351c`, `0x800239a0`, `0x8002586c`, `0x80025a44`, `0x800397a0`, `0x80039890`, `0x8004be88`, `0x8005e4ac`, `0x80062888`, `0x80062bec`, `0x800667b8`, `0x8007de98`, `0x8007debc`, `0x8007dee0`, `0x8007df04`, `0x8007df28`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StSetRing` `0x800814ec`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8007b7f0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdGetToc` `0x8008151c`

Library `libcd`. CD-RELATED yes.
Call sites (2): `0x80075478`, `0x80075574`.
Return convention: `v0`.
Oracle: NOTES oracle: CdGetToc (0x8008151c) stores the GetTN track count. GetTN on this disc is first 1, last 21. The frame stored from GetTD is 0.

### `func_800818CC` `0x800818cc`

Library `libcd`. CD-RELATED yes.
Call sites (3): `0x8005c06c`, `0x8005c1e0`, `0x8007b4cc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_80081964` `0x80081964`

Library `libcd`. CD-RELATED yes.
Call sites (2): `0x80074414`, `0x80075ec8`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdSyncCallback` `0x80081a40`

Library `libcd`. CD-RELATED yes.
Call sites (2): `0x8007b79c`, `0x8007b894`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdReadyCallback` `0x80081a54`

Library `libcd`. CD-RELATED yes.
Call sites (2): `0x8007b7bc`, `0x8007b8ac`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdControl` `0x80081a68`

Library `libcd`. CD-RELATED yes.
Call sites (9): `0x8005bed0`, `0x800744b0`, `0x80074610`, `0x80074af4`, `0x80074ba0`, `0x80075884`, `0x80075b28`, `0x80075c2c`, `0x80075d00`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdControlB` `0x80081cd8`

Library `libcd`. CD-RELATED yes.
Call sites (9): `0x8005c098`, `0x8005c1cc`, `0x8007b4a4`, `0x8007b4b8`, `0x8007b4e8`, `0x8007b524`, `0x8007b90c`, `0x8007b924`, `0x8007ba14`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_80081E44` `0x80081e44`

Library `other`. CD-RELATED no.
Call sites (3): `0x8007495c`, `0x800749d4`, `0x8007b3ac`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdDataCallback` `0x80081e84`

Library `libcd`. CD-RELATED yes.
Call sites (2): `0x8007b7b0`, `0x8007b8a0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdIntToPos` `0x80081ec8`

Library `libcd`. CD-RELATED yes.
Call sites (8): `0x8005c1bc`, `0x80074600`, `0x80074ae4`, `0x80074b90`, `0x800754ec`, `0x800755bc`, `0x8007b494`, `0x8007b8fc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_80081FCC` `0x80081fcc`

Library `other`. CD-RELATED no.
Call sites (7): `0x80074920`, `0x800754dc`, `0x800755ac`, `0x8007594c`, `0x80075ac8`, `0x80075b00`, `0x8007ba24`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CD_sync` `0x800825a8`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x80081a08`.
Return convention: `v0`.
Oracle: build/g5-window.log: `write CD_sync:(CdlReset) Sync=Acknowle`.

### `CD_vol` `0x80082efc`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x80081e2c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdRead` `0x80083f0c`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8005c21c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdReadSync` `0x800840a8`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8005c230`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdRead2` `0x800841dc`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8007b940`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CdDiskReady` `0x8008428c`

Library `libcd`. CD-RELATED yes.
Call sites (2): `0x8005c038`, `0x8005c14c`.
Return convention: `v0`.
Oracle: NOTES oracle: mode 1 returns busy while Getstat is 0x82 during Play. Stat 0x02 returns 2 from the mode-1 compare.

### `StUnSetRing` `0x8008457c`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8007b888`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StSetStream` `0x8008474c`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8007b818`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StFreeRing` `0x800847dc`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8007bb74`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StGetNext` `0x800848cc`

Library `libcd`. CD-RELATED yes.
Call sites (1): `0x8007b9d0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `VSync` `0x8008549c`

Library `libetc`. CD-RELATED no.
Call sites (14): `0x80059ac0`, `0x80059aec`, `0x8005c0bc`, `0x8005c0c4`, `0x8005c0cc`, `0x8005c0d4`, `0x8005c1f4`, `0x8005c1fc`, `0x8005c204`, `0x8005c20c`, `0x80062d30`, `0x8007e820`, `0x8007e828`, `0x8007e838`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ChangeClearRCnt` `0x800856bc`

Library `libapi`. CD-RELATED no.
Call sites (2): `0x8009579c`, `0x80095824`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DMACallback` `0x8008572c`

Library `libapi`. CD-RELATED no.
Call sites (1): `0x800886bc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `VSyncCallback` `0x8008575c`

Library `libetc`. CD-RELATED no.
Call sites (1): `0x8007cfc8`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetIntrMask` `0x80085848`

Library `libapi`. CD-RELATED no.
Call sites (2): `0x8008863c`, `0x800887c8`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetVideoMode` `0x8008621c`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x80075f98`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ResetGraph` `0x8008624c`

Library `libgpu`. CD-RELATED no.
Call sites (2): `0x80075f54`, `0x8007cba4`.
Return convention: `v0`.
Oracle: build/g5-window.log: `write ResetGraph:jtb=800b7580,env=800b` (twice).

### `SetGraphDebug` `0x800863c0`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x80075f5c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DrawSyncCallback` `0x800864d0`

Library `libgpu`. CD-RELATED no.
Call sites (2): `0x8007c014`, `0x8007c150`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetDispMask` `0x80086530`

Library `libgpu`. CD-RELATED no.
Call sites (2): `0x8007623c`, `0x8007625c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DrawSync` `0x800865c8`

Library `libgpu`. CD-RELATED no.
Call sites (12): `0x8004b960`, `0x8004bdd0`, `0x8004bdec`, `0x8004f884`, `0x80066aa8`, `0x80073b88`, `0x80076284`, `0x8007c134`, `0x8007c184`, `0x8007c8b4`, `0x8007ca14`, `0x8007ee50`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `LoadImage` `0x80086874`

Library `libgpu`. CD-RELATED no.
Call sites (6): `0x8002559c`, `0x8004bde4`, `0x8004f87c`, `0x8005d0dc`, `0x8005e268`, `0x8007ee48`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StoreImage` `0x800868d4`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x80066aa0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ClearOTagR` `0x80086ab4`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x8007c044`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DrawPrim` `0x80086b60`

Library `libgpu`. CD-RELATED no.
Call sites (4): `0x80073b90`, `0x800762f4`, `0x8007c8bc`, `0x8007ca1c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DrawOTag` `0x80086bbc`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x8007c160`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `PutDrawEnv` `0x80086c2c`

Library `libgpu`. CD-RELATED no.
Call sites (5): `0x80024fbc`, `0x800628cc`, `0x80062c30`, `0x80066750`, `0x80076218`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `PutDispEnv` `0x80086df8`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x800761d4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `GetDispEnv` `0x800872f0`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x8007c580`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `OpenTIM` `0x8008918c`

Library `libgpu`. CD-RELATED no.
Call sites (3): `0x8004ba68`, `0x8004f520`, `0x8004f634`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ReadTIM` `0x8008919c`

Library `libgpu`. CD-RELATED no.
Call sites (3): `0x8004ba70`, `0x8004f528`, `0x8004f63c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `LoadTPage` `0x8008aa0c`

Library `libgpu`. CD-RELATED no.
Call sites (2): `0x8004f5c8`, `0x8004f85c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetDefDrawEnv` `0x8008aafc`

Library `libgpu`. CD-RELATED no.
Call sites (5): `0x80024fb4`, `0x800628bc`, `0x80062c20`, `0x80066740`, `0x80076210`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetDefDispEnv` `0x8008abbc`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x800761bc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetLineF2` `0x8008ac5c`

Library `libgpu`. CD-RELATED no.
Call sites (1): `0x80033a40`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `rsin` `0x8008acac`

Library `libgte`. CD-RELATED no.
Call sites (18): `0x80018d38`, `0x80018db8`, `0x8001babc`, `0x8001c4a4`, `0x8002867c`, `0x8002869c`, `0x800286c4`, `0x800286f4`, `0x80028750`, `0x80034960`, `0x80034a40`, `0x80034bd4`, `0x80034ca8`, `0x8004ef84`, `0x8004efd0`, `0x8004f024`, `0x8004f078`, `0x80061d04`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `rcos` `0x8008ad7c`

Library `libgte`. CD-RELATED no.
Call sites (17): `0x80018d5c`, `0x80018ddc`, `0x8001baec`, `0x8001c4d4`, `0x8002993c`, `0x800349a0`, `0x80034a80`, `0x80034c10`, `0x80034ce4`, `0x8004efa8`, `0x8004eff4`, `0x8004f048`, `0x8004f09c`, `0x8005d9a0`, `0x8005da80`, `0x8005db14`, `0x8005dbb0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `csqrt` `0x8008b340`

Library `libgte`. CD-RELATED no.
Call sites (3): `0x8002076c`, `0x80020d24`, `0x80020d98`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `catan` `0x8008b3dc`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x80020420`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `InitGeom` `0x8008b4b4`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x80075f64`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `VectorNormal` `0x8008b66c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x80045c64`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MulMatrix0` `0x8008b87c`

Library `libgte`. CD-RELATED no.
Call sites (2): `0x80057ab8`, `0x8007afbc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ApplyMatrixLV` `0x8008b98c`

Library `libgte`. CD-RELATED no.
Call sites (9): `0x80018f2c`, `0x800191f8`, `0x80019350`, `0x800196d4`, `0x800307a8`, `0x80057910`, `0x8007afcc`, `0x8007b044`, `0x8007b0bc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ScaleMatrixL` `0x8008bc3c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x80057988`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `CompMatrixLV` `0x8008bd7c`

Library `libgte`. CD-RELATED no.
Call sites (4): `0x8001ce6c`, `0x8004f36c`, `0x80054f20`, `0x8005799c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MulMatrix` `0x8008bfcc`

Library `libgte`. CD-RELATED no.
Call sites (12): `0x8007a994`, `0x8007a9b8`, `0x8007aa9c`, `0x8007aac0`, `0x8007ab48`, `0x8007ab6c`, `0x8007acfc`, `0x8007ad4c`, `0x8007ad68`, `0x8007ad84`, `0x8007ade8`, `0x8007b084`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MulMatrix2` `0x8008c0dc`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8007b0fc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ApplyMatrix` `0x8008c1ec`

Library `libgte`. CD-RELATED no.
Call sites (2): `0x800306c0`, `0x80052f14`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ApplyMatrixSV` `0x8008c23c`

Library `libgte`. CD-RELATED no.
Call sites (2): `0x8007b178`, `0x8007b1cc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `TransMatrix` `0x8008c29c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8004f35c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ScaleMatrix` `0x8008c2cc`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8007af88`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetRotMatrix` `0x8008c40c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8001ce74`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetLightMatrix` `0x8008c43c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x80057ad4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetColorMatrix` `0x8008c46c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x80057cd4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetTransMatrix` `0x8008c49c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8001ce7c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetBackColor` `0x8008c4bc`

Library `libgte`. CD-RELATED no.
Call sites (3): `0x80026c50`, `0x80060dd4`, `0x80061ef4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetGeomOffset` `0x8008c4dc`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8007e138`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SetGeomScreen` `0x8008c4fc`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8007e15c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `OuterProduct12` `0x8008c650`

Library `libgte`. CD-RELATED no.
Call sites (2): `0x8001a0cc`, `0x8001a0ec`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `TransposeMatrix` `0x8008c77c`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x80057900`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `RotMatrix` `0x8008c7bc`

Library `libgte`. CD-RELATED no.
Call sites (2): `0x8007a918`, `0x8007acf0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `RotMatrixYXZ` `0x8008ca4c`

Library `libgte`. CD-RELATED no.
Call sites (2): `0x8007aa20`, `0x8007addc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `RotMatrixZYX` `0x8008ccdc`

Library `libgte`. CD-RELATED no.
Call sites (1): `0x8007abd4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `RotMatrixX` `0x8008cf6c`

Library `libgte`. CD-RELATED no.
Call sites (6): `0x8007a820`, `0x8007a970`, `0x8007aab4`, `0x8007ab3c`, `0x8007ac40`, `0x8007ad40`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `RotMatrixY` `0x8008d10c`

Library `libgte`. CD-RELATED no.
Call sites (6): `0x8007a86c`, `0x8007a9ac`, `0x8007aa78`, `0x8007ab60`, `0x8007ac6c`, `0x8007ad78`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `RotMatrixZ` `0x8008d2ac`

Library `libgte`. CD-RELATED no.
Call sites (8): `0x8001945c`, `0x80052ebc`, `0x8007a8b8`, `0x8007a988`, `0x8007aa90`, `0x8007ab24`, `0x8007ac98`, `0x8007ad5c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `ratan2` `0x8008d85c`

Library `libgte`. CD-RELATED no.
Call sites (4): `0x80019394`, `0x800193b8`, `0x80019f94`, `0x80019fc8`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `_bu_init` `0x8008db1c`

Library `libcard`. CD-RELATED no.
Call sites (1): `0x8008dae4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardStart` `0x8008db2c`

Library `libcard`. CD-RELATED no.
Call sites (1): `0x8007c31c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardExist` `0x8008dbdc`

Library `libcard`. CD-RELATED no.
Call sites (2): `0x80059e1c`, `0x80065868`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardAccept` `0x8008df44`

Library `libcard`. CD-RELATED no.
Call sites (2): `0x80059e8c`, `0x80059ecc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardOpen` `0x8008e254`

Library `libcard`. CD-RELATED no.
Call sites (2): `0x8005a948`, `0x8005ab00`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardClose` `0x8008e3dc`

Library `libcard`. CD-RELATED no.
Call sites (1): `0x8005a428`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardReadData` `0x8008e420`

Library `libcard`. CD-RELATED no.
Call sites (3): `0x8005a268`, `0x8005b0b4`, `0x8005b2c0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardWriteData` `0x8008e614`

Library `libcard`. CD-RELATED no.
Call sites (3): `0x8005ab40`, `0x8005ad40`, `0x8005af64`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardGetDirentry` `0x8008ecb8`

Library `libcard`. CD-RELATED no.
Call sites (4): `0x8005a198`, `0x8005a628`, `0x8005a920`, `0x8005aa84`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardCallback` `0x8008ef18`

Library `libcard`. CD-RELATED no.
Call sites (11): `0x80059e14`, `0x80059fe8`, `0x8005a174`, `0x8005a250`, `0x8005a608`, `0x8005a7f4`, `0x8005aa44`, `0x8005af54`, `0x8005b2b0`, `0x80065860`, `0x8007c314`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardSync` `0x8008ef2c`

Library `libcard`. CD-RELATED no.
Call sites (2): `0x80059ad8`, `0x800657cc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardCreateFile` `0x8008f048`

Library `libcard`. CD-RELATED no.
Call sites (2): `0x8005aa54`, `0x8005aad0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `MemCardDeleteFile` `0x8008f244`

Library `libcard`. CD-RELATED no.
Call sites (2): `0x8005a800`, `0x8005aab8`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `InitCARD` `0x8009023c`

Library `libcard`. CD-RELATED no.
Call sites (1): `0x8008dad4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StartCARD` `0x800902a8`

Library `libcard`. CD-RELATED no.
Call sites (1): `0x8008dadc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `StopCARD` `0x800902e0`

Library `libcard`. CD-RELATED no.
Call sites (1): `0x8008db04`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SysEnqIntRP` `0x8009064c`

Library `libapi`. CD-RELATED no.
Call sites (1): `0x80095774`.
Return convention: `v0`.
Oracle: build/g5-window.log: `SysEnqIntRP pri 2 struc 0x800e3ab8`.

### `SysDeqIntRP` `0x8009065c`

Library `libapi`. CD-RELATED no.
Call sites (2): `0x80095768`, `0x80095834`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DecDCTReset` `0x80090d9c`

Library `other`. CD-RELATED no.
Call sites (1): `0x8007b7cc`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DecDCTin` `0x80090f00`

Library `other`. CD-RELATED no.
Call sites (1): `0x8007be48`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DecDCToutCallback` `0x80091038`

Library `other`. CD-RELATED no.
Call sites (2): `0x8007b7d8`, `0x8007b880`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `func_800912FC` `0x800912fc`

Library `other`. CD-RELATED no.
Call sites (1): `0x800911f0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DecDCTvlc2` `0x8009145c`

Library `other`. CD-RELATED no.
Call sites (1): `0x8007bb5c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `DecDCTvlcBuild` `0x800917ac`

Library `other`. CD-RELATED no.
Call sites (1): `0x8007bc80`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `PCinit` `0x80091910`

Library `other`. CD-RELATED no.
Call sites (1): `0x8007735c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `_SpuInit` `0x80092194`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8009217c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetReverb` `0x80092ec4`

Library `libspu`. CD-RELATED no.
Call sites (2): `0x8007e350`, `0x8007e3c0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetReverbModeParam` `0x800930a4`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e380`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuReserveReverbWorkArea` `0x80093a54`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e388`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetReverbVoice` `0x80093aa4`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e890`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuClearReverbWorkArea` `0x80093d94`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e39c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetKey` `0x80093f44`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e91c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetKeyOnWithAttr` `0x80094104`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e898`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetTransferCallback` `0x80094224`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007d7c4`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetCommonAttr` `0x80094254`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e278`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetVoiceVolume` `0x800945d4`

Library `libspu`. CD-RELATED no.
Call sites (3): `0x8007e4e4`, `0x8007e554`, `0x8007e910`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetVoicePitch` `0x80094654`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e590`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetCommonCDMix` `0x80094ec4`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x80075d8c`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `SpuSetReverbModeDepth` `0x80094f04`

Library `libspu`. CD-RELATED no.
Call sites (1): `0x8007e3b0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `PadGetState` `0x80094fe0`

Library `libetc`. CD-RELATED no.
Call sites (1): `0x80064e50`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `PadSetActAlign` `0x80095320`

Library `libetc`. CD-RELATED no.
Call sites (1): `0x80064eec`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `PadSetAct` `0x800953a0`

Library `libetc`. CD-RELATED no.
Call sites (1): `0x80064eb0`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.

### `PadInitMtap` `0x800973f4`

Library `libetc`. CD-RELATED no.
Call sites (1): `0x8007c2ec`.
Return convention: `v0`.
Oracle: No argument values in build/g5-window.log.
