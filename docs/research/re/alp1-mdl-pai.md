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

The walk durations 66, 66, 99 and the frame half `-56, 54` are not
stored as those int16s anywhere under `build/disc/DATA`. The live
record at `0x80140f5c` is therefore a decoded form of one of these
payloads. `read_mdl_directory` stops at the chunk boundary. It does
not expand the body and it does not feed the diagnostic mover.
