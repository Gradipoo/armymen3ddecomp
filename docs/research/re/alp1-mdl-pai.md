# ALP1.MDL named chunks

`DATA/ALP1.MDL` begins with a count of 24. Each directory slot is 16
bytes. The name starts at byte 4 and is at most 12 bytes. Four zero
bytes follow the directory. Each chunk is then a size word and that
many payload bytes. The payload starts with `3MDL` and a version word
of 1.

The names include `TORSO.PAI`, `LLEG.PAI`, `RLEG.PAI`, `HEAD.PAI`, and
`DEFAULT.PAI`. There is no separate `GREENSARGE_000.PAI` on the disc.
`FUN_8004bea0` still builds a `%s_%03d.pai` name and asks the file
layer to open it. That call is not this directory reader.

The payload header is six words: `3MDL`, version 1, two counts, the
scale `0x1000`, and a section offset. For `TORSO.PAI` the counts are 9
and 14 and the section offset is `0x16c`. `HEAD.PAI`, `LARM.PAI`,
`LLEG.PAI`, and `RLEG.PAI` use the same six words. The section begins
with the halfword `0x0000`, then `0x00aa`, and later repeats the first
count. Records of three signed halves are separated by the bytes
`cd cd`.

Those stored halves are not the walk durations 66, 66, 99 and they do
not include the frame value 408. A gameplay savestate still holds raw
`3MDL` payloads at `0x8015f8e0`, with counts that differ from the file.
The animation record at `0x80140f5c` does not contain the magic. The
function that expands a payload into that record was not named by a
magic compare: the `MODL` check at `0x8004a750` belongs to `ALP1.OBJ`.

`read_mdl_payload_header` reads the six words. It does not expand the
section and it does not feed the diagnostic mover.
