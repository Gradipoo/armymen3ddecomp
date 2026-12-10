# Mod files of any size, and new files

USA SLUS-00491. Host CD service: `components/recomp/cd_track.cpp`.
Disc-free test: `tests/test_cd_overlay.cpp`. The online hash:
`components/recomp/gameplay_inputs.cpp`, test
`tests/test_gameplay_inputs.cpp`.

## Before

`AM3D_MODS` named a folder. A file there with the path of a disc file
replaced that file's sectors. It kept the disc file's place and size, so
a larger file was cut off and a smaller one read on as zeros. A file the
disc did not have was never read. Same size mods (`MUL1.TXT`, the Flag1
`MISSION.INI`) were the only kind that worked.

## How the game finds a file

A sector log of a cold boot to the bootcamp read sector 16 (the volume
descriptor), then 22 (the root), 398 to 406 (DATA), 407 (MOVIES) and
408 (DATRACKS). It never read the path table at 18. Every later read was
inside a file.

- `FUN_8005c874` sets up the file table. It zeroes the header at
  `0x800d89d0`, takes the table's start from the game's heap
  (`0x8007f9a8`, current at `+40`, end at `+44`), and lets the walk run
  up to the heap's end.
- `FUN_8005c514` walks the directories from the root record of the
  volume descriptor. It reads each directory 4 sectors (8192 bytes) at a
  time through `FUN_8005c1a0`, which calls CdRead (`0x80083f0c`), for as
  many bytes as its record gives. A record of a folder queues that
  folder. Names whose first byte is below 2 (`.` and `..`) are skipped.
- `FUN_8005c254` adds one 12 byte entry per file and folder: the LBA,
  the size, and a hash of the 8.3 name from `FUN_80076508`.
- After the walk `FUN_8005c874` trims the table to the larger of what
  it used and the word at `0x800b5cd4`, and moves the heap's current
  pointer to its end.

On this disc the table runs from `0x800e44e0`. Its end is `0x800e5410`
after the walk, 324 entries (320 files and 4 folders), and its limit
`0x800e54e0`, 4096 bytes. With 18 new files the end was `0x800e54dc`,
341 entries, and the bootcamp ran. More files make the table longer, 12
bytes each, and move every later heap block up by as much.

So the game takes a file's place and size only from the directories it
reads. A changed copy of a directory can point it anywhere.

## What the host does

When the disc mounts, or the mods folder changes, the host builds a mod
layout:

- It reads every disc directory into memory.
- For each file in the mods folder, in byte order of its path:
  - A file with a disc file's path keeps the disc file's place when it
    fits in the disc file's sectors. A larger one gets a place past the
    disc. Its record takes the new place and size.
  - A file the disc lacks needs a disc folder and an upper case 8.3
    name. It gets a place past the disc and a new record in its folder,
    after the last record of the last sector, or in a new sector. The
    record copies the date of the folder's own record.
  - A file in a folder the disc lacks, or a new file with another name,
    is skipped with a message.
- A folder that grew moves past the disc. Its own record, its parent's
  record of it, and the parent records of its folders follow it. When
  the root moves, a changed volume descriptor points at it.

"Past the disc" starts at the larger of the volume size in the volume
descriptor and the disc's lead-out, 306,089 here, and stops before
99:59:74. Places are given in order, one file after another.

Reads then take, in order: a changed directory or volume descriptor, a
mod file, the disc. Past the disc a raw sector exists only as a mod's.
Its sync and subheader come from sector 16, its header from its own
position, mode 2. A read may run on past a file's end, as a read on the
disc runs into the next file. Past the disc the sectors after the last
placed file, up to 75 more, read as zeros. Beyond that there is no
sector.

Each mod file prints one line when the layout is built, for example
`mods: DATA/ALP8.MI9 from DIR is larger, placed past the disc`.

The online hash also lists files only the mod has, under `DATA` and
beside `MISSION.INI`, so a peer without them gets another hash.

## Checks

- `test_cd_overlay`: a same size file, a larger file moved past the
  disc with its raw header, a new file, skipped names and folders, a
  folder that outgrows its sector, and a root that moves.
- `test_gameplay_inputs`: new mod files are inputs, and their bytes
  change the hash.
- A local mod, `build/mods-big/DATA/ALP8.MI9`, 3,542 bytes against the
  disc's 1,083. The game loaded it from past the disc. Frame 1900 of
  `build/mulmaps/boot.pads` shows its six line briefing.
- A local mod, `build/mods-new`, with the 18 `ALP8.*` files copied to
  `NEW8.*` and `Bootcamp_ID = new` in `MISSION.INI`. The bootcamp loaded
  from the new files, 501 sectors past the disc, and frame 1900 shows
  the same briefing as the disc's bootcamp. Without `NEW8.SCN` it stayed
  on the loading screen; without `NEW8.TXT` it ran with no briefings.
- Cabin Fever reads its TMS 150 sectors from the start, one past the
  end of a 149 sector mod TMS. Before the zeros that read failed and the
  level load took 791 VBlanks against the disc's 185
  (`build/mulmaps/fix2.pads`, a CD sector log). With them it took 186.
  `test_cd_overlay` reads two sectors past a moved file and none 75
  beyond.
- `build/mul1-frontend` without mods: flag return at 12154 and win at
  12158, as before. With `build/mods-flag1` it still does not reach the
  flag (see [two-player-maps.md](two-player-maps.md#gameplay-inputs)).

## Open

- A mod cannot add a folder.
- Names are matched as written. A mod file must use the disc's upper
  case names.
- The default mods folder is `mods` beside the working directory when
  `AM3D_MODS` is not set, but the online hash only reads mods from
  `AM3D_MODS`.
- The game still reads one folder. The launcher keeps a list: it copies
  the mods that are on into `active-mods/` and passes that folder as
  `AM3D_MODS` (`src/launcher/launcher_core.cpp`, `assemble_mods`). It
  refuses two mods that change the same file. Mods are not in
  `settings.ini`.
