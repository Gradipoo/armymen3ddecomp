#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Record both pads for one retail MUL1 match.
# Run from anywhere. Output stays under build/. Do not commit it.

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)

CUE="${AM3D_DISC:-${1:-}}"
if [ -z "$CUE" ]; then
    echo "run_mul1_record.sh: set AM3D_DISC or pass the cue path as the first argument." >&2
    exit 1
fi
if [ ! -f "$CUE" ]; then
    echo "run_mul1_record.sh: cue not found: $CUE" >&2
    exit 1
fi

PCSX="/Applications/PCSX-Redux.app/Contents/MacOS/PCSX-Redux"
if [ ! -x "$PCSX" ]; then
    echo "run_mul1_record.sh: PCSX-Redux not found at $PCSX" >&2
    echo "Install from tools/pcsx/README.md (macOS dev channel DMG, copy to /Applications)." >&2
    exit 2
fi

RUN_ID=$(date -u +%Y%m%d-%H%M%S)
RUN_DIR="$REPO_ROOT/build/mul1-retail-record/$RUN_ID"
mkdir -p "$RUN_DIR/pcsx-config"

COMMIT=$(CDPATH= cd -- "$REPO_ROOT" && git rev-parse --short HEAD 2>/dev/null || echo "unknown")
UNAME_LINE=$(uname -a 2>/dev/null || uname)
PCSX_VERSION=$("$PCSX" -version 2>/dev/null | python3 -c "
import json, sys
try:
    data = json.load(sys.stdin)
    print(data.get('version', 'unknown'), data.get('changeset', '')[:12])
except Exception:
    print('unknown')
" 2>/dev/null || echo "unknown")

SESSION="$RUN_DIR/session.txt"
{
    echo "run_id: $RUN_ID"
    echo "repo_commit: $COMMIT"
    echo "uname: $UNAME_LINE"
    echo "disc_cue: $CUE"
    echo "disc_serial: SLUS-00491"
    echo "emulator_path: $PCSX"
    echo "emulator_version: $PCSX_VERSION"
    echo "boot_mode:"
    echo "memory_card_slots:"
    echo "memory_card_blank:"
    echo "map: Tanks a lot (MUL1)"
    echo "pad_1:"
    echo "pad_2:"
    echo "controller_steps:"
    echo "flag2_pickup_frame:"
    echo "flag1_return_frame:"
    echo "winner_screen:"
    echo "notes:"
} >"$SESSION"

export PCSX_PADS="$RUN_DIR/pads.tape"
export PCSX_TAPE="$RUN_DIR/pad1.tape"
export PCSX_TAPE2="$RUN_DIR/pad2.tape"
export PCSX_OUT="$RUN_DIR/checkpoint.tsv"
export PCSX_WATCH="${PCSX_WATCH:-$REPO_ROOT/tools/pcsx/mul1_record_watch.txt}"

echo "run_mul1_record.sh: run directory $RUN_DIR"
echo "run_mul1_record.sh: two-pad tape -> $PCSX_PADS"
echo "run_mul1_record.sh: play map 1 Tanks a lot from a documented start."
echo "run_mul1_record.sh: record deployment, Flag2 pickup, Flag1 return, and the winner."
echo "run_mul1_record.sh: fill session.txt after the match. Quit the emulator to stop."
echo "run_mul1_record.sh: replay native with AM3D_RECOMP_INPUT_PADS=$PCSX_PADS"

cd "$REPO_ROOT"
exec "$PCSX" \
    -portable "$RUN_DIR/pcsx-config" \
    -safe -interpreter -debugger -run -iso "$CUE" \
    -exec "dofile('tools/pcsx/record_two_pad.lua')"
