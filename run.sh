#!/bin/zsh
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
mkdir -p 'build/OCKM TRKR.app/Contents/MacOS' build/plaits
source ./braids-build.sh
plaits_objects=()
for file in "${plaits_sources[@]}"; do
  object="build/plaits/${file//\//_}.o"
  clang++ -std=c++17 -O2 -fwrapv -mmacosx-version-min=13.0 "${plaits_flags[@]}" -c "$file" -o "$object"
  plaits_objects+=("$object")
done
clang++ -std=c++17 -O2 -fobjc-arc -Wall -Wextra -Wno-unused-parameter -mmacosx-version-min=13.0 "${braids_flags[@]}" src/main.mm "${braids_sources[@]}" "${plaits_objects[@]}" -framework AVFoundation -framework Cocoa -framework AudioToolbox -framework CoreMIDI -framework UniformTypeIdentifiers -o 'build/OCKM TRKR.app/Contents/MacOS/TrackerMac'
cp Info.plist 'build/OCKM TRKR.app/Contents/Info.plist'
mkdir -p 'build/OCKM TRKR.app/Contents/Resources'
cp assets/TrackerMac.icns 'build/OCKM TRKR.app/Contents/Resources/TrackerMac.icns'
cp LICENSE THIRD_PARTY_NOTICES.md 'build/OCKM TRKR.app/Contents/Resources/'
if [[ "${1:-}" == '--build' ]]; then exit 0; fi
if [[ "${1:-}" == '--list-midi' ]]; then exec 'build/OCKM TRKR.app/Contents/MacOS/TrackerMac' --list-midi; fi
open 'build/OCKM TRKR.app'
