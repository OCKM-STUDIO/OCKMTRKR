#!/bin/zsh
set -euo pipefail
cd "${0:A:h:h}"
source ./braids-build.sh
mkdir -p build/tests
objects=()
# The original fixed-point DSP intentionally wraps signed arithmetic and shifts
# negative values. Keep address/bounds checks; check UB in our adapter separately.
for file in "${braids_sources[@]}"; do
  object="build/tests/${file:t:r}.o"
  clang++ -std=c++17 -O1 -g -fwrapv -fsanitize=address,undefined -fno-sanitize=shift,signed-integer-overflow "${braids_flags[@]}" -c "$file" -o "$object"
  objects+=("$object")
done
for file in "${plaits_sources[@]}"; do
  object="build/tests/${file//\//_}.o"
  clang++ -std=c++17 -O1 -g -fwrapv -fsanitize=address,undefined -fno-sanitize=shift,signed-integer-overflow "${plaits_flags[@]}" -c "$file" -o "$object"
  objects+=("$object")
done
for test in engine effects synth mixer arrangement pattern_length sample_edit; do
  clang++ -std=c++17 -O1 -g -fsanitize=address,undefined "${braids_flags[@]}" "tests/$test.cpp" "${objects[@]}" -o "build/$test-tests"
  UBSAN_OPTIONS=halt_on_error=1 "build/$test-tests"
done
for test in persistence editor workflow sample_editor synth_browser synth_presets pattern_length; do
  clang++ -std=c++17 -O1 -g -fobjc-arc -fsanitize=address,undefined "${braids_flags[@]}" "tests/$test.mm" "${objects[@]}" -framework AVFoundation -framework Cocoa -framework AudioToolbox -framework CoreMIDI -framework UniformTypeIdentifiers -o "build/$test-tests"
  UBSAN_OPTIONS=halt_on_error=1 "build/$test-tests"
done
clang++ -std=c++17 -O1 -g -fobjc-arc -fsanitize=address,undefined tests/library.mm -framework Foundation -o build/library-tests
UBSAN_OPTIONS=halt_on_error=1 build/library-tests
