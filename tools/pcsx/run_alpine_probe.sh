#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Load the local Alpine savestate and write a short activity report.
# Frames and the report stay under build/. Do not commit them.

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
cd "$REPO_ROOT"

CUE="${AM3D_DISC:-${1:-}}"
if [ -z "$CUE" ] || [ ! -f "$CUE" ]; then
    echo "run_alpine_probe.sh: set AM3D_DISC or pass the cue path." >&2
    exit 1
fi

PCSX="/Applications/PCSX-Redux.app/Contents/MacOS/PCSX-Redux"
if [ ! -x "$PCSX" ]; then
    echo "run_alpine_probe.sh: PCSX-Redux is not installed at $PCSX" >&2
    exit 2
fi

STATE="${PCSX_STATE:-$REPO_ROOT/build/coordination/alp1-b1-gameplay.sSbt2Y/before-input.sstate}"
CARD="${PCSX_MEMCARD:-$REPO_ROOT/build/coordination/alp1-b1-gameplay.sSbt2Y/memcard1.mcd}"
if [ ! -f "$STATE" ]; then
    echo "run_alpine_probe.sh: savestate not found: $STATE" >&2
    exit 1
fi

export PCSX_STATE="$STATE"
export PCSX_FRAMES="${PCSX_FRAMES:-180}"
export PCSX_OUT="${PCSX_OUT:-$REPO_ROOT/build/research/behavior/alpine-probe.txt}"
export PCSX_PROBE_DIR="${PCSX_PROBE_DIR:-$REPO_ROOT/build/research/behavior/alpine-probe}"
mkdir -p "$PCSX_PROBE_DIR" "$REPO_ROOT/build/research/pcsx/alpine-probe"

"$PCSX" \
    -portable "$REPO_ROOT/build/research/pcsx/alpine-probe" \
    -safe -no-ui -interpreter -debugger -run \
    -iso "$CUE" \
    -memcard1 "$CARD" \
    -dofile "$REPO_ROOT/tools/pcsx/alpine_probe.lua"
