# Function batch 4

`0x800216e0` (`FUN_800216e0`) is now a seed in `tools/function_batch.py`. The hop limit stays 5. The straight-line rule, the 256-byte cap, and the cap of 32 stay as they were. Addresses from the first three batch notes stay excluded, along with `0x8008c29c` and the greensarge handlers.

`python3 tools/function_batch.py --exe build/disc/SLUS_004.91` on the EXE whose SHA-256 is `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`:

- considered 1869
- accepted 0 readable-candidate
- skipped 1869

The seed itself is 3688 bytes, so the selector skips it as `too-long`. Every other function within five hops is already inside the older camera, VSync, and movement seeds. Those rows are `implemented`, `excluded`, `unknown-branch`, `too-long`, `indirect-or-trap`, or `unnamed-call`. The selector did not reach 16. No body was written.

`call_batch_leaves4` links the existing library and returns 0. It does not call a new function. It is not a retail differential. Classification counts: readable candidate 0, compiled 0, differentially verified 0, rejected 0.

## Next dependency

`0x800872f0` is already named `GetDispEnv`. The selector still skips it because it calls `0x8007f598`, which is not in `tools/sdk_names.txt`, and that callee is `unknown-branch`. Do not raise the hop limit, and do not start a worker only to name `0x8007f598`. This seed has no new straight-line leaf.
