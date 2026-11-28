# Function batch 5

`0x80035e8c` (`FUN_80035e8c`) is now a seed in `tools/function_batch.py`. The hop limit stays 5. The straight-line rule, the 256-byte cap, and the cap of 32 stay as they were. Addresses from the earlier batch notes stay excluded, along with `0x8008c29c` and the greensarge handlers.

`python3 tools/function_batch.py --exe build/disc/SLUS_004.91` on the EXE whose SHA-256 is `21a82128237e0da39a7ecbdb2ac85623ca535f94e4f825456699c83dd1ba46a4`:

- considered 1869
- accepted 0 readable-candidate
- skipped 1869

The seed is 244 bytes. The selector skips it as `unknown-branch` (the `beq` at `0x80035eb8`). Its direct calls are `0x80034464`, `0x80020364`, and `0x800216e0`. Sixty-seven functions sit within five hops of this seed. Their skip reasons are `unknown-branch` (19), `implemented` (25), `excluded` (13), `too-long` (8), `indirect-or-trap` (1), and `unnamed-call` (1). The unnamed call is `0x800872f0` (`GetDispEnv`) calling `0x8007f598`. No body was written. No host test was added.

Classification counts: readable candidate 0, compiled 0, differentially verified 0, rejected 0.

## Next dependency

Do not raise the hop limit. Do not start a worker only to name `0x8007f598`. This seed has no new straight-line leaf.
