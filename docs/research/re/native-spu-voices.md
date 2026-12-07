# Native SPU voices

After CD music, sound effects were still silent. The runtime kept the
SPU registers and sound RAM but never played a voice.

## What the game writes

A temporary trace of key on over the owner's recording
`build/ground-shift.pads` (frontend, 1,300 VBlanks) showed:

- At startup the game keys on all 24 voices with volume 0. They play
  silent.
- In the menu one or two voices sound at a time. Volume is `0x2fff` on
  both sides, ADSR `0x80ff` and `0x1fc0`. Start addresses were `0x0e370`
  and `0x01010`, pitch `0x070b`, `0x097d` and `0x07b1`. Each sound
  lasted about 90 VBlanks.
- The first ADPCM block at each start address is zero, so a sound
  starts with 28 silent samples.

## Host mixer

`components/recomp/spu_mixer.cpp` follows
[psx-spx, SPU](https://psx-spx.consoledev.net/soundprocessingunitspu/).

- A write to key on (`0x1f801d88`, `0x1f801d8a`) or key off
  (`0x1f801d8c`, `0x1f801d8e`) reaches the mixer as an event. The
  registers still hold what the game wrote. Nothing is read back by
  the game, so tapes and lockstep stay as they were.
- Key on reads the start address and the ADSR words at that moment.
  Key off starts release.
- Each voice decodes 16 byte ADPCM blocks with the five filter pairs.
  Block flags: bit 0 loop end, bit 1 repeat, bit 2 loop start. A loop
  end without repeat stops the voice and sets its level to 0.
- Pitch is a 4.12 step per 44,100 Hz output sample. Samples are
  linearly interpolated.
- ADSR follows the psx-spx rule: wait `1 << max(0, shift - 11)`,
  step `step << max(0, 11 - shift)`. Exponential attack above `0x6000`
  waits four times as long. Exponential decay and release scale the step
  by the level. Sustain level is `((low & 0xf) + 1) * 0x800`.
- Voice output is the sample times the envelope times the fixed voice
  volume, summed in 32 bits with CD audio, then clamped and scaled by
  the master volume.

## Checks

`test_spu_mixer` covers a silent first block, full sustain level, a
loop end that stops, a loop that repeats, release, and half pitch.

A window run of the owner's recording with CD audio switched off and
SDL's disk audio driver gave per second RMS of 3,880 to 13,168 in the
menu between seconds 2 and 9, silence while loading, and about 400 in
the mission.

## Open

- Volume sweep plays silent. Marked `// gap:` in the mixer.
- Reverb, noise, pitch modulation and the SPU interrupt are not
  modelled.
- Gaussian interpolation is replaced by linear interpolation.
- The ADSR and endx registers are not updated for the game to read.
- XA-ADPCM streams are not decoded.
