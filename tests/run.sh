#!/bin/zsh
# Build and run every test with AddressSanitizer and UndefinedBehaviorSanitizer.
# On macOS this runs the core and Mac front-end tests; on Linux, the core tests.
set -euo pipefail
cd "${0:A:h:h}"
cmake -S . -B build/tests -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS_DEBUG='-O1 -g' -DCMAKE_OBJCXX_FLAGS_DEBUG='-O1 -g' -DCMAKE_C_FLAGS_DEBUG='-O1 -g' \
  -DOCKM_SANITIZE=ON -DOCKM_APP_DIR= > /dev/null
jobs=$( (sysctl -n hw.ncpu 2>/dev/null || nproc) )
cmake --build build/tests --parallel "$jobs"
ctest --test-dir build/tests --output-on-failure --parallel "$jobs"
