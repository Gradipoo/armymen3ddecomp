#!/bin/sh
# Run the host image to its own budget and require the milestones that
# already passed. No extra cap. The image stops itself.
set -eu
cd "$(dirname "$0")/.."
if [ ! -x build/f6/am3d_f6 ]; then
    echo "missing build/f6/am3d_f6" >&2
    exit 1
fi
set +e
AM3D_CONTINUE=1 ./build/f6/am3d_f6
rc=$?
set -e
# Exit 2 is the image's own budget stop. A missing binary or a signal is not.
if [ "$rc" -ne 0 ] && [ "$rc" -ne 2 ]; then
    echo "image exit $rc" >&2
    exit "$rc"
fi
log=build/g3-file-read.log
need() {
    if ! grep -q "$1" "$log"; then
        echo "regress missing: $1" >&2
        exit 1
    fi
}
need "read ret v0 0003c014"
need "data cb 8007466c"
need "pad poll "
need "mission.ini lba 539"
need "pc 8008f614"
need "cd irq 2 cmd 09 resp 02 lba 21134"
need "date cmp v0 00000000 39393931 38303230 30303131 30303030"
need "gettn 01 21"
need "cdda play"
echo "regress ok"
