#!/bin/zsh
# Build (and by default open) the Mac app. A thin wrapper around CMake.
#   ./run.sh              build and open build/OCKM TRKR.app
#   ./run.sh --build      build only
#   ./run.sh --list-midi  list the MIDI inputs macOS exposes
set -euo pipefail
cd "${0:A:h}"
# Rename older bundles so there is one app, preserving its identity and settings.
if [[ -d 'build/Tracker Mac.app' && ! -e 'build/OCKM TRKR.app' ]]; then
    mv 'build/Tracker Mac.app' 'build/OCKM TRKR.app'
fi
if [[ -d 'build/OCKM TRACKR.app' && ! -e 'build/OCKM TRKR.app' ]]; then
    mv 'build/OCKM TRACKR.app' 'build/OCKM TRKR.app'
elif [[ -d 'build/OCKM TRACKR.app' ]]; then
    rm -rf 'build/OCKM TRACKR.app'
fi
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release -DOCKM_CORE_TESTS=OFF > /dev/null
cmake --build build/cmake --target TrackerMac --parallel
if [[ "${1:-}" == '--build' ]]; then exit 0; fi
if [[ "${1:-}" == '--list-midi' ]]; then exec 'build/OCKM TRKR.app/Contents/MacOS/TrackerMac' --list-midi; fi
open 'build/OCKM TRKR.app'
