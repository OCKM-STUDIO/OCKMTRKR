# Building and testing OCKM TRKR

This page is for people working on the code. If you want to use OCKM TRKR, read the [user guide](../guide/index.md) instead.

## What's where

| Folder | What it holds |
|---|---|
| `core/` | Everything both apps share: the engine (`core/engine`), the synths (`core/synth`), projects and export (`core/project`), editing rules (`core/edit`), colour schemes (`core/ui`), tests (`core/tests`) and benches (`core/bench`). No platform headers. |
| `platform/mac/` | The macOS app (Objective-C++, AppKit, Core Audio, Core MIDI) and its tests. |
| `platform/handheld/` | The handheld app (C++ and SDL2), the Knulli launchers and the test player. |
| `vendor/` | Third-party DSP: Braids, Plaits, Rings and stmlib by Emilie Gillet (MIT). `vendor/tracker-ce` is kept for reference only and is never built or linked. |
| `docs/guide/` | The user guide. |
| `docs/images/` | Screenshots for the README and the guide. |
| `docs/dev/` | Developer notes: the architecture, the handheld plan, older handover notes and the old README. |
| `examples/` | Demo projects. |
| `tools/` | The handheld build script and the project bundler. |

[ARCHITECTURE.md](ARCHITECTURE.md) explains why it's laid out this way.

## The Mac app

You need the Xcode Command Line Tools and CMake 3.20 or newer (`brew install cmake`). The app needs macOS 13 or newer and is built for the Mac you build it on.

```bash
./run.sh
```

That builds `build/OCKM TRKR.app` and opens it. `./run.sh --build` builds without opening, and `./run.sh --list-midi` lists the MIDI inputs macOS can see.

To build a release copy into `build/OCKM TRKR.app` without the tests:

```bash
cmake -S . -B build/mac -DCMAKE_BUILD_TYPE=Release -DOCKM_CORE_TESTS=OFF
cmake --build build/mac --target TrackerMac
```

The app isn't signed with a developer certificate or notarised, so on another Mac it has to be allowed once in **System Settings → Privacy & Security → Open Anyway**.

## Tests

```bash
zsh tests/run.sh
```

This builds everything under AddressSanitizer and UndefinedBehaviorSanitizer in `build/tests` and runs it with `ctest`: the core tests and, on macOS, the Mac tests. GitHub Actions (`.github/workflows/ci.yml`) runs the same on every push, plus a Linux job that cross-builds the core for the handheld's processor and runs its tests under emulation.

For a quicker check of the core and the handheld front end without sanitisers:

```bash
cmake -S . -B build/bench -DCMAKE_BUILD_TYPE=Release -DOCKM_MAC=OFF -DOCKM_HANDHELD=ON
cmake --build build/bench
ctest --test-dir build/bench
```

## The handheld app

The handheld build runs in Docker, in an arm64 Debian 12 image called `ockm-linux-check`, and puts a ready-to-copy Knulli ports folder in `build/knulli`:

```bash
./tools/build-handheld.sh
```

The programs need glibc 2.36 or newer and use the device's own SDL2. To install over the network, copy the folder to `/userdata/roms/ports/` on the handheld (Knulli's root password is needed):

```bash
cd build/knulli && COPYFILE_DISABLE=1 tar --format ustar --no-mac-metadata --no-xattrs -cf - "OCKM TRKR.sh" ockmtrkr images | ssh root@<handheld-ip> "killall ockm-trkr 2>/dev/null; sleep 1; tar -C /userdata/roms/ports -xomf -"
```

To put a Mac project and its samples into the package (samples converted to WAV where needed):

```bash
python3 tools/bundle-project.py "My song.trkr" build/knulli/ockmtrkr/projects
```

### Running the handheld app on a Mac

The handheld front end also builds on a Mac (with `brew install sdl2`), which is handy for trying screens. The keyboard stands in for the buttons: arrows are the D-pad, X is A, Z is B, S is X, A is Y, Q and W are L1 and R1, 1 and 2 are L2 and R2, Return is Start, right Shift or Tab is Select, and Escape is Menu.

```bash
./build/bench/platform/handheld/ockm-trkr "examples/Guide demo.trkr"
```

It can also take a screenshot after a list of button presses, which is how the guide's handheld pictures are made:

```bash
SDL_AUDIODRIVER=dummy ./build/bench/platform/handheld/ockm-trkr --press "SELECT+RIGHT,-,R1" --wait 400 --shot instrument.bmp "examples/Guide demo.trkr"
```

## The guide's pictures

- **The demo project.** `examples/Guide demo.trkr` is made by `core/bench/make_guide_demo.cpp`. Run `./build/bench/core/make_guide_demo examples` to remake it.
- **Handheld screens.** `tools/guide-shots.sh` retakes them all in the NEON colour scheme, into `docs/images` (pass another scheme's name to use that instead). They're 640 × 480.
- **Mac screens.** The Mac editor test draws each of the six areas with a project loaded:

  ```bash
  OCKM_SNAPSHOTS=/tmp/shots OCKM_SNAPSHOT_PROJECT="$PWD/examples/Guide demo.trkr" build/tests/platform/mac/mac_editor_test
  ```

## Licences

OCKM TRKR is MIT licensed (`LICENSE`). The vendored DSP keeps its own MIT notices; see [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md), which is also copied into the app.
