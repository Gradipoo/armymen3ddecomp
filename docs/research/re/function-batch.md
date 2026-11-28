# Function batch

Selector: `tools/function_batch.py`. It reads `docs/research/re/game-functions.tsv` and the local PS-X EXE. The report is `build/function-batch/candidates.tsv`. That file is under `build/` and is not committed. It has addresses, sizes, names, and classifications. It has no instruction listing.

Seeds are `0x80018c28` (camera update), `0x80023c18` (frame and VSync dispatcher), `0x80011da0` (movement), and `0x8007cc18` (VSync addend). A function is on the path when a `jal` chain reaches it in two hops. The worker exclude list and every `components/exe/call_*.cpp` address are removed from the new set. A row is kept when the body is at most 64 instructions, ends in `jr ra`, has no branch, jump, `jalr`, or coprocessor op, and every `jal` is named in `tools/sdk_names.txt`. Exact duplicate bodies keep the lowest address. A branch is a skip.

The batch is 17 functions: 12 drafts the tool still reports, and 5 compiled below. A later run of the tool classifies those 5 as skipped, reason `implemented`.

## Check

`python3 tools/function_batch.py` on `build/disc/SLUS_004.91`:

- considered 1869
- accepted 12 readable-candidate
- skipped 1857, including five compiled leaves now present as `call_*.cpp`

`python3 -m unittest tests/test_function_batch.py` passed. The unit tests use synthetic rows and do not read the EXE. A missing EXE makes the tool exit 1 with `PS-X EXE not found`.

`call_batch_leaves` is a host check of the five compiled bodies. It is not a byte match and not a retail differential.

## Compiled

These five are straight-line leaves on the seed path. Each has `components/exe/call_*.cpp` and a case in `tests/test_call_batch_leaves.cpp`.

| Address | Role |
| --- | --- |
| `0x80018b4c` | Stores three arguments and the constant 3 into the record. Reached from `0x80018c28`. |
| `0x80033954` | Loads record+28, then the word at +24, arithmetic shift right 10. Reached from `0x80023c18`. |
| `0x80033968` | Same chase at inner +28, then 255 minus that shift. Reached from `0x80023c18`. |
| `0x80064470` | Returns the word at record+16. Reached from `0x80023c18`. |
| `0x8007c35c` | Updates the word at gp+56. The header GP is 0, so the absolute address stays unnamed. Reached from `0x80018c28`. |

## Readable candidates still drafts

`0x80018aec`, `0x80018b44`, `0x80065294`, `0x80071294`, `0x80071500`, `0x8007acb0`, `0x8007c05c`, `0x8007c098`, `0x8007c19c`, `0x80086230`, `0x8008abbc`, `0x8008c77c`.

`0x8007acb0` calls `RotMatrix` and `MulMatrix`. Those SDK bodies were not entered. The other drafts are straight-line and were left as drafts under the cap of five integrated functions.

## Next dependency

The camera word at gp+56 has no absolute address while the header GP stays 0. The two loads in `0x80033954` and `0x80033968` need the retail record that `0x80023c18` passes before they can be checked against a trace.
