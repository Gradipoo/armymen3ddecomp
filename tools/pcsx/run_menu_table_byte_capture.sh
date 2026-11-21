#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# PCSX session for Path A table-byte hooks at 0x80064f1c and 0x80064f34.
# Run from anywhere. Output stays under build/coordination/ (gitignored).

set -e

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
REPO_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)

CUE="${AM3D_DISC:-${1:-}}"
if [ -z "$CUE" ]; then
    echo "run_menu_table_byte_capture.sh: set AM3D_DISC or pass the cue path." >&2
    exit 1
fi
if [ ! -f "$CUE" ]; then
    echo "run_menu_table_byte_capture.sh: cue not found: $CUE" >&2
    exit 1
fi

PCSX="/Applications/PCSX-Redux.app/Contents/MacOS/PCSX-Redux"
if [ ! -x "$PCSX" ]; then
    echo "run_menu_table_byte_capture.sh: PCSX-Redux not found at $PCSX" >&2
    echo "Install from tools/pcsx/README.md" >&2
    exit 2
fi

RUN_ID=$(date -u +%Y%m%d-%H%M%S)
RUN_DIR="$REPO_ROOT/build/coordination/retail-screen/menu-table-byte/$RUN_ID"
mkdir -p "$RUN_DIR" "$RUN_DIR/pcsx-config"

COMMIT=$(CDPATH= cd -- "$REPO_ROOT" && git rev-parse --short HEAD 2>/dev/null || echo "unknown")
UNAME_LINE=$(uname -a 2>/dev/null || uname)

SESSION="$RUN_DIR/session.txt"
{
    echo "run_id: $RUN_ID"
    echo "repo_commit: $COMMIT"
    echo "uname: $UNAME_LINE"
    echo "disc_cue: $CUE"
    echo "emulator_path: $PCSX"
    echo "disc_serial: SLUS-00491"
    echo "hook_first_byte_pc: 0x80064f1c"
    echo "hook_second_byte_pc: 0x80064f34"
    echo "operator_skip_intro: Return held ~200 ms on Green Plastic News"
    echo "operator_menu_gate: NEW GAME visible before gated window"
    echo "operator_down: Down ~100 ms between NEW GAME and OPTIONS"
    echo "memory_card_notes:"
    echo "frame_gate:"
} >"$SESSION"

export PCSX_MENU_OUT="$RUN_DIR/hits.jsonl"
export PCSX_MENU_PAD_LOG="$RUN_DIR/pad-input.tsv"
export PCSX_MENU_HITS="${PCSX_MENU_HITS:-600}"

echo "run_menu_table_byte_capture.sh: run directory $RUN_DIR"
echo "run_menu_table_byte_capture.sh: JSONL -> $PCSX_MENU_OUT"
echo "run_menu_table_byte_capture.sh: pad log -> $PCSX_MENU_PAD_LOG"
echo "run_menu_table_byte_capture.sh: summarize: python3 tools/menu_table_byte_summarize.py \"$RUN_DIR\""
echo "run_menu_table_byte_capture.sh: fill session.txt after the run."

cd "$REPO_ROOT"

exec "$PCSX" \
    -portable "$RUN_DIR/pcsx-config" \
    -interpreter -debugger -run -iso "$CUE" \
    -exec "dofile('tools/pcsx/menu_table_byte_capture.lua')"