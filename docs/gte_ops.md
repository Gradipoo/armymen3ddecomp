# GTE operations

Counts are from Capstone bytes in the splat function spans.
mfc2, mtc2, cfc2, and ctc2 use the rd field as the GTE register.
lwc2 and swc2 use the rt field. A cop2 command is the low 25 bits.
game is every GAME tag. libgte is every function tagged libgte.
other is every remaining span, including untagged code.

## game

| op | register or command | count |
|---|---:|---:|
| lwc2 | 0 | 4 |
| lwc2 | 1 | 4 |
| lwc2 | 2 | 3 |
| lwc2 | 3 | 3 |
| lwc2 | 4 | 3 |
| lwc2 | 5 | 3 |
| mfc2 | 24 | 1 |
| mtc2 | 0 | 1 |
| mtc2 | 1 | 1 |
| mtc2 | 8 | 2 |
| mtc2 | 9 | 2 |
| mtc2 | 10 | 2 |
| mtc2 | 11 | 2 |
| mtc2 | 12 | 1 |
| mtc2 | 13 | 1 |
| mtc2 | 14 | 1 |
| mtc2 | 16 | 1 |
| mtc2 | 17 | 1 |
| mtc2 | 18 | 1 |
| mtc2 | 19 | 1 |

## libgte

| op | register or command | count |
|---|---:|---:|
| lwc2 | 0 | 1 |
| lwc2 | 1 | 1 |
| lwc2 | 6 | 2 |
| lwc2 | 9 | 5 |
| lwc2 | 10 | 5 |
| lwc2 | 11 | 5 |
| lwc2 | 20 | 1 |
| lwc2 | 21 | 1 |
| lwc2 | 22 | 1 |
| mfc2 | 24 | 1 |
| mfc2 | 31 | 3 |
| mtc2 | 8 | 5 |
| mtc2 | 9 | 3 |
| mtc2 | 10 | 3 |
| mtc2 | 11 | 3 |
| mtc2 | 12 | 1 |
| mtc2 | 13 | 1 |
| mtc2 | 14 | 1 |
| mtc2 | 16 | 1 |
| mtc2 | 17 | 2 |
| mtc2 | 18 | 2 |
| mtc2 | 19 | 2 |
| mtc2 | 30 | 3 |

## other

| op | register or command | count |
|---|---:|---:|
| none | 0 | 0 |
