#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Load one existing Alpine savestate and watch actor writes.
# The savestate and the memory card stay under build/. Do not commit them.

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
cd "$REPO_ROOT"

CUE="${AM3D_DISC:-${1:-}}"
if [ -z "$CUE" ]; then
    echo "run_alpine_watch.sh: set AM3D_DISC or pass the cue path." >&2
    exit 1
fi
if [ ! -f "$CUE" ]; then
    echo "run_alpine_watch.sh: cue not found: $CUE" >&2
    exit 1
fi

PCSX="/Applications/PCSX-Redux.app/Contents/MacOS/PCSX-Redux"
if [ ! -x "$PCSX" ]; then
    echo "run_alpine_watch.sh: PCSX-Redux is not installed at $PCSX" >&2
    echo "Install the macOS dev build from tools/pcsx/README.md." >&2
    exit 2
fi

STATE="${PCSX_STATE:-$REPO_ROOT/build/coordination/alp1-b1-gameplay.sSbt2Y/before-input.sstate}"
CARD="${PCSX_MEMCARD:-$REPO_ROOT/build/coordination/alp1-b1-gameplay.sSbt2Y/memcard1.mcd}"
if [ ! -f "$STATE" ]; then
    echo "run_alpine_watch.sh: savestate not found: $STATE" >&2
    echo "The Alpine reference on this machine is that savestate, not a new boot." >&2
    exit 1
fi

RUN_DIR="$REPO_ROOT/build/research/behavior"
mkdir -p "$RUN_DIR" "$REPO_ROOT/build/research/pcsx/alpine-watch"
export PCSX_STATE="$STATE"
export PCSX_OUT="${PCSX_OUT:-$RUN_DIR/alpine-watch.jsonl}"
export PCSX_WATCH="${PCSX_WATCH:-0x80139f6c,0x80139f70}"
export PCSX_PC="${PCSX_PC:-0x80030ba4,0x80030dac,0x8003d030}"
export PCSX_HITS="${PCSX_HITS:-8}"
export PCSX_FRAMES="${PCSX_FRAMES:-180}"
export PCSX_PAD="${PCSX_PAD:-4}"
rm -f "$PCSX_OUT"

"$PCSX" \
    -portable "$REPO_ROOT/build/research/pcsx/alpine-watch" \
    -safe -no-ui -interpreter -debugger -run \
    -iso "$CUE" \
    -memcard1 "$CARD" \
    -dofile "$REPO_ROOT/tools/pcsx/watch_store.lua"
