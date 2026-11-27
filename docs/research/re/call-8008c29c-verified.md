# Verification of 0x8008c29c

The check is `python3 tools/diff_leaf.py --case 8008c29c`. It executes
the nine instruction words and `call_8008c29c`. When the local
executable is present, the tool checks those words against the file.

The three words `0x3b640`, `0x1f29f`, and `0x871` are copied to matrix
offsets 20, 24, and 28. `v0` is the matrix pointer.

Scope: this 36-byte leaf. It does not show which caller runs during
Alpine, and it does not move the scenario actor.
