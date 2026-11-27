#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Replay the Alpine savestate once per button. Reports stay under build/.

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
cd "$REPO_ROOT"

CUE="${AM3D_DISC:-${1:-}}"
if [ -z "$CUE" ] || [ ! -f "$CUE" ]; then
    echo "run_alpine_fixtures.sh: set AM3D_DISC or pass the cue path." >&2
    exit 1
fi

PCSX="/Applications/PCSX-Redux.app/Contents/MacOS/PCSX-Redux"
if [ ! -x "$PCSX" ]; then
    echo "run_alpine_fixtures.sh: PCSX-Redux is not installed at $PCSX" >&2
    exit 2
fi

STATE="${PCSX_STATE:-$REPO_ROOT/build/coordination/alp1-b1-gameplay.sSbt2Y/before-input.sstate}"
CARD="${PCSX_MEMCARD:-$REPO_ROOT/build/coordination/alp1-b1-gameplay.sSbt2Y/memcard1.mcd}"
if [ ! -f "$STATE" ]; then
    echo "run_alpine_fixtures.sh: savestate not found: $STATE" >&2
    exit 1
fi

OUT_DIR="$REPO_ROOT/build/research/behavior/alpine-buttons"
mkdir -p "$OUT_DIR" "$REPO_ROOT/build/research/pcsx/alpine-fixture"
export PCSX_STATE="$STATE"
export PCSX_FRAMES="${PCSX_FRAMES:-90}"

run_one() {
    name="$1"
    pad="$2"
    export PCSX_OUT="$OUT_DIR/$name.txt"
    unset PCSX_PAD
    if [ -n "$pad" ]; then
        export PCSX_PAD="$pad"
    fi
    "$PCSX" \
        -portable "$REPO_ROOT/build/research/pcsx/alpine-fixture" \
        -safe -no-ui -interpreter -debugger -run \
        -iso "$CUE" \
        -memcard1 "$CARD" \
        -dofile "$REPO_ROOT/tools/pcsx/alpine_fixture.lua"
}

run_one none ""
run_one up 4
run_one right 5
run_one down 6
run_one left 7
run_one cross 14
run_one square 15
run_one triangle 12
run_one circle 13
run_one l1 10
run_one r1 11
run_one start 3
