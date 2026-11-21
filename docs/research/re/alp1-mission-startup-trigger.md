# ALP1 startup trigger (host latch)

Order 6 begins mission logic with one cited `ALP1.TXT` condition. This does
not run the retail script interpreter.

## Owner cite (measured ALP1)

| Item | Value |
| --- | --- |
| File | `DATA/ALP1.TXT` |
| Needle | `IF startup THEN` |
| Byte offset | `0x28c` |

The host scans the first `4096` bytes of the owner file for that exact ASCII
needle. When present, `enter_alp1_session` arms the startup latch. The first
`step_native_session` marks `startup_trigger_fired` and switches the player
marker to green until Cross toggles the diagnostic color again.

Synthetic entry without owner TXT does not arm the latch.

## API

| Piece | Path |
| --- | --- |
| Probe | `alp1_mission_startup_trigger.hpp` |
| Session latch | `NativeSession::startup_trigger_*` |
| Draw cue | `draw_native_session` green marker |

## Limits

- One condition and one TRIGGER side effect (marker color).
- No ORDER lines, delays, or win triggers.
- Not a retail script VM.