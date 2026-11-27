# Forward playback in FUN_80011da0

`FUN_80011da0` is 1400 bytes. [call-80011da0.md](call-80011da0.md) stops
at the unknown `beq` on `s1`. A retail Up hold from the unrestricted
Alpine state takes the forward path. The flag byte at object `+0x20`
is 0, so the branch at `0x80011fc0` falls through. Reverse playback at
`0x80012130` does not run. The indirect calls at `0x80012278` and
`0x800122e8` do not run during the sampled steps.

The object is `0x80139da8`. Its animation pointer is `0x80140f5c`.
Byte `+12` of that record is 10. The duration halves start at
`0x801cae34`: 66, 66, then 99. The eight-byte displacement records
start at `0x801cae46`. Frame 0 is `-56, 54, 0`.

Each call receives budget `0x32` from the word at `0x8009f874`. It
spends `min(duration - time, budget)` on the current frame, divides
`(step << 16)` by the duration, and adds
`(frame half * quotient) >> 16` to the three halves cleared at object
`+0x14`. When the frame time reaches the duration, the index increments
and the time resets. Leftover budget loops to the next frame.

Three Up calls, each with budget `0x32`, produce:

- index 0, time 50, vector `-43, 40, 0`
- index 1, time 34, vector `-7, 164, 0`
- index 2, time 18, vector `6, 195, 0`

Those vectors are the ones `RotMatrix_gte` received on the same steps.
`call_80011da0` is this forward loop. It uses `call_80011fe8` and
`call_8001201c`. It does not load the animation record from the disc,
and it does not replace the diagnostic mover. The end-of-clip body,
reached when the index becomes the count minus one, is not included.
