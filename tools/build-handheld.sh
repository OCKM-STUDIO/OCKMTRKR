#!/bin/zsh
# Build the handheld programs for the RG40XXV (aarch64, Cortex-A53) in Docker and
# assemble a Knulli ports folder in build/knulli:
#
#   build/knulli/OCKM TRKR.sh          the app
#   build/knulli/ockmtrkr/ockm-trkr, ockm-play
#   build/knulli/ockmtrkr/projects/      (add one with tools/bundle-project.py)
#   build/knulli/ockmtrkr/tests/         core tests and voice_bench
#   build/knulli/images/OCKM TRKR-*.png  the Ports screen's picture, thumbnail and logo, found
#                                        by name (Batocera's local art), so no game list is edited
#
# Copy it to the device with:
#   scp -r build/knulli/* root@<device-ip>:/userdata/roms/ports/
#
# Needs Docker and the ockm-linux-check image (Debian 12, GCC 12, arm64). The
# binaries need glibc 2.36 or newer (Knulli Scarab has 2.40) and use the device's
# own SDL2 (2.32 on Knulli). The C++ runtime is linked in.
set -e
cd "${0:A:h}/.."
docker run --rm -v "$PWD":/src -w /src ockm-linux-check bash -c '
set -e
if ! command -v cmake >/dev/null || ! [ -f /usr/include/SDL2/SDL.h ]; then
  apt-get update -qq
  apt-get install -y -qq --no-install-recommends cmake libsdl2-dev >/dev/null 2>&1
fi
cmake -S . -B build/handheld -DCMAKE_BUILD_TYPE=Release -DOCKM_MAC=OFF -DOCKM_HANDHELD=ON \
  -DCMAKE_C_FLAGS=-mcpu=cortex-a53 -DCMAKE_CXX_FLAGS=-mcpu=cortex-a53 \
  -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc" >/dev/null
cmake --build build/handheld --parallel
SDL_AUDIODRIVER=dummy ctest --test-dir build/handheld --output-on-failure
'
out=build/knulli
rm -rf $out
mkdir -p $out/ockmtrkr/projects $out/ockmtrkr/tests
cp "platform/handheld/knulli/OCKM TRKR.sh" $out/
mkdir -p $out/images && cp platform/handheld/knulli/images/*.png $out/images/
cp build/handheld/platform/handheld/ockm-trkr build/handheld/platform/handheld/ockm-play $out/ockmtrkr/
cp build/handheld/core/core_*_test build/handheld/core/voice_bench $out/ockmtrkr/tests/
cp LICENSE THIRD_PARTY_NOTICES.md $out/ockmtrkr/
chmod +x "$out/OCKM TRKR.sh" $out/ockmtrkr/ockm-trkr $out/ockmtrkr/ockm-play
echo "Built $out. Add a project with: python3 tools/bundle-project.py <project.trkr> $out/ockmtrkr/projects"
