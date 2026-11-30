#!/bin/bash
# The handheld screenshots for the README and the guide, from the Guide demo, in docs/images.
# Needs the bench build (cmake --build build/bench). Usage: tools/guide-shots.sh [SCHEME]
set -e
cd "$(dirname "$0")/.."
SCHEME=${1:-NEON}
APP=./build/bench/platform/handheld/ockm-trkr
OUT=docs/images
TMP=$(mktemp -d)
shot() {   # shot NAME PRESSES [WAIT]
    SDL_AUDIODRIVER=dummy "$APP" --colours "$SCHEME" --press "$2" --wait "${3:-400}" --shot "$TMP/$1.bmp" "examples/Guide demo.trkr" >/dev/null 2>&1
    sips -s format png "$TMP/$1.bmp" --out "$OUT/handheld-$1.png" >/dev/null
    echo "handheld-$1.png"
}
R=$(printf -- '-,RIGHT,%.0s' $(seq 1 24))
I="SELECT+RIGHT,-,R1,-,R1,-,R1"
J="SELECT+RIGHT,-,SELECT+RIGHT,-,SELECT+RIGHT"
shot pattern "R1,-,R1,-,START,${R}-" 2200
shot project "SELECT+LEFT"
shot instrument "$I"
shot sound "$I,-,RIGHT,-,DOWN,-,A" 500
shot motion "$I,-,RIGHT,-,DOWN,-,DOWN,-,DOWN,-,DOWN,-,A,-,A" 500
shot mixer "START,-,SELECT+RIGHT,-,SELECT+RIGHT" 2500
shot jam "$J,-,DOWN,-,START,-,DOWN,-,RIGHT,-,RIGHT,-,RIGHT,-,A,-,RIGHT,-,RIGHT,-,A" 1700
shot song "$J,-,SELECT+RIGHT"
shot menu "MENU"
