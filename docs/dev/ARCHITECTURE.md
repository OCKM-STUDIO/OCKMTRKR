# OCKM TRKR architecture: Mac and handheld

Status: **approved** on 24 November 2026: single repo, CMake, `platform/handheld/`, and CI now. Milestone 2 is in progress. Done so far: the engine and synth adapters are in `core/engine` and `core/synth`; the Mac app is in `platform/mac`; the CMake build, CI, and the Plaits `<cstdio>` fix. Still to do: `core/project` (the `Project` model and plain C++ project format) and `core/edit`.

This document describes how one codebase will serve two front ends: the existing macOS app and a new handheld build for the Anbernic RG40XXV running Knulli. It also covers how people get each version and how work on both can run in parallel. Getting the apps onto the device itself (Knulli, packaging and the order of work) is in [HANDHELD_PLAN.md](HANDHELD_PLAN.md).

## Principles

1. **One repository, one `main` branch.** Do not use separate repositories or long-running platform branches. Both front ends read and write the same `.trkr` project format (called `.trackermac` before 26 November 2026), and separate branches would drift apart until projects no longer move between devices.
2. **A shared core with no platform headers.** Sequencing, sound, project data and editing rules live in `core/`. Front ends draw screens, read input and drive audio and MIDI devices. They do not own project data.
3. **Both builds stay green.** No change lands on `main` unless the Mac app and the handheld build both compile and their tests pass.
4. **No closed doors.** An iPad front end must be able to sit on the same core later.

## Folder layout

```
OCKMTRKR/
  core/                   plain C++17; no Cocoa, Foundation, SDL or ALSA
    engine/               Engine, AudioEffects, Automation, SampleEditing
    synth/                BraidsSynth, PlaitsSynth, RingsSynth, model info tables, built-in presets
    project/              Project model, JSON load/save, sample path resolution, WAV/AIFF loader
    edit/                 pattern operations: copy/paste, fill, transpose, clear, duplicate
    tests/                plain C++ tests; run on macOS and Linux
  platform/
    mac/                  the existing Cocoa app, moved onto the core ("OCKM TRKR.app")
      tests/              Cocoa front-end tests (the current .mm tests)
    handheld/             SDL2 front end: 640×480, button-driven, no mouse or typing
      knulli/             launcher script, port folder layout, packaging script
  vendor/
    braids/  plaits/  rings/   pinned Mutable Instruments DSP (MIT)
    dr_wav/  json/        small permissive single-header libraries (to be chosen)
    tracker-ce/           Polyend reference only; git-ignored, never linked or copied
  tests/fixtures/         .trkr projects saved by both platforms
  docs/
  CMakeLists.txt
  cmake/aarch64-knulli.cmake   cross-compile toolchain file
```

### Why "handheld" and not "rg40xx"

The handheld front end is SDL2 on Linux, and the RG40XXV is one build target of it. SDL2 also runs on macOS, so the same front end runs in a 640×480 window on a Mac with the keyboard standing in for the buttons. Most handheld UI work can be done on the Mac. The device is then needed only for checking feel and performance. Other H700 handhelds become extra targets rather than new front ends.

## Where the current files go

| Current file | Destination | Work needed |
|---|---|---|
| `Engine.hpp`, `AudioEffects.hpp`, `Automation.hpp`, `SampleEditing.hpp`, `MidiParser.hpp` | `core/engine/` | Move. No Apple dependencies. |
| `BraidsSynth.hpp`, `PlaitsSynth.hpp/.cpp`, `BraidsModelInfo.hpp`, `PlaitsModelInfo.hpp` | `core/synth/` | Move. |
| `ProjectFormat.hpp` | `core/project/` | Rewrite in plain C++ with the same JSON structure and validation. |
| `AudioFile.hpp` | `core/project/` (WAV/AIFF) and `platform/mac/` (other formats) | A portable loader for WAV/AIFF. The Mac keeps AudioToolbox for everything else. |
| `PatternEditing.hpp` | split: logic to `core/edit/`, keys and clipboard to `platform/mac/` | Untangle the editing logic from `NSEvent`, `NSPasteboard` and `NSAlert`. |
| `SynthPresets.hpp` | split: preset data to `core/`, dialogs to `platform/mac/` | Uses `NSAlert` and Foundation collections. |
| `SampleLibrary.hpp`, `LibraryBrowser.hpp` | `platform/mac/` | Sample Play's Smartscan catalogue is Mac-only. The handheld gets a folder browser. |
| `main.mm`, `*Panel.hpp`, `*Window.hpp`, `PatternGrid.hpp`, `SampleEditor.hpp` | `platform/mac/` | Cocoa UI. |
| `tests/*.cpp` | `core/tests/` | Already plain C++. |
| `tests/*.mm` | `platform/mac/tests/` | They include `main.mm` directly, so they stay Mac tests. Logic they cover moves into new core tests. |

## Corrections to the port brief

Checked against the source on 23 November 2026:

1. **Confirmed:** `Engine.hpp` is portable. "AudioUnit" appears only in a comment, which records a real rule: sample replacement happens only while audio output is paused. The SDL front end must follow the same rule, which in SDL means pausing the audio device.
2. **The project model is not in the core yet.** Patterns, cells, song order, instrument names and paths, synth patches, instrument effects, delay and mixer settings are all fields of the Cocoa `TrackerView` in `main.mm`. The core split must pull out a `Project` model that both front ends edit through the same operations. This is the largest single task in milestone 2.
3. **`PatternEditing.hpp` is mixed:** pure editing logic is tangled with Cocoa input, clipboard and alerts.
4. **`SynthPresets.hpp` is also Mac-dependent.** The brief's list leaves it out.
5. **The `.mm` tests depend on Cocoa,** as noted in the table above.
6. **There is no CMake yet.** The build is `run.sh`, `tests/run.sh` and the source lists in `braids-build.sh`.
7. **Confirmed:** `vendor/plaits/plaits/user_data.h` calls `printf` without including `<cstdio>`. Fix this in the vendored file with one include line, and record it in `THIRD_PARTY_NOTICES.md` as a local change.

## Project format across platforms

- `core/project` owns the format version, currently **v12**. Both front ends call the same load and save code.
- **Sample paths.** The Mac saves absolute paths. New saves will keep the absolute path and add a path relative to a *samples root*, plus the file name. Loading tries these in order:
  1. the relative path under the current platform's samples root;
  2. the absolute path;
  3. a search by file name under the samples root.

  Older Mac projects still open, because only the extra fields are new. Whether this needs a format bump to v13 is decided in milestone 3.
- **Fixtures.** `tests/fixtures/` holds projects saved by each platform. Both CI jobs load, save and compare them.

## Build

CMake replaces the hand-written scripts. It has three options:

- `OCKM_MAC`: builds `OCKM TRKR.app` and the Cocoa tests (macOS only).
- `OCKM_HANDHELD`: builds the SDL2 front end, for macOS or Linux.
- `OCKM_CORE_TESTS`: core tests, on by default.

Cross-compiling for the device uses `cmake/aarch64-knulli.cmake` with `-mcpu=cortex-a53`. Static or dynamic linking is chosen after checking what Knulli ships: its SDL2 version, glibc version, and whether it uses ALSA or PipeWire.

`run.sh` and `tests/run.sh` remain as thin wrappers, so the familiar commands keep working.

The DSP keeps its existing flags: `-DTEST -fwrapv`, separate include paths for Braids and Plaits, and `vendor/plaits/stmlib/utils/random.cc` excluded from the build.

## Releases: getting one version or both

Each GitHub Release carries one version number and two downloads:

- `OCKM-TRKR-mac-vX.Y.zip`: the app bundle.
- `ockmtrkr-knulli-vX.Y.zip`: the port folder and launcher, to unzip into `/userdata/roms/ports/`.

Both downloads share the project format, so a project saved on either opens on the other. People building from source enable only the CMake option for their platform, so Mac-only builders need no ARM toolchain.

The README stays the single entry point, with its sections marked by platform. Platform-specific setup lives beside each front end.

## Working on both platforms at once

- **Short-lived branches** named by area (`core/…`, `mac/…`, `handheld/…`) merge into `main` often. Long-running platform branches are not used.
- **Git worktrees:** one per branch, each with its own Claude session. For example, handheld UI work can run in one worktree while a Mac fix runs in another. Front-end changes stay in their own folders, so they rarely conflict.
- **Core changes land first and small.** A change in `core/` goes in its own commit or PR with tests. Front-end branches then rebase onto it.
- **CI (GitHub Actions)** runs on every push and pull request:
  - a **macOS job**: the Mac app, Cocoa tests, core tests and the SDL front end;
  - a **Linux job**: core tests, the SDL front end, and the aarch64 cross-build in a container that matches Knulli's glibc.

  Branch protection on `main` requires both jobs to pass. On private repositories, GitHub bills macOS minutes at ten times the Linux rate. The macOS job should therefore stay lean and skip the slow sanitiser runs when only `platform/handheld/` changed.
- **Compatibility guard:** the fixture round-trip tests run on both jobs, so a format change that breaks one platform fails CI.

## iPad later

An iPad front end would be `platform/ipad/`, written in UIKit or SwiftUI on the same core. It would not use the SDL front end. Keeping project data and editing in `core/` is what keeps this open.

## Licences and boundaries

- Braids, Plaits and stmlib are MIT-licensed and pinned at the revisions in `THIRD_PARTY_NOTICES.md`. Every local change, including the Plaits `<cstdio>` fix, is recorded there.
- `vendor/tracker-ce` (Polyend) is reference only: git-ignored, never linked, never copied.
- No Dirtywave or M8 code.

## Decisions

Approved on 24 November 2026:

1. The single-repo layout above.
2. CMake replaces the hand-written build. `run.sh` and `tests/run.sh` remain as wrappers; `braids-build.sh` is gone.
3. `platform/handheld/` is the name of the SDL2 front end.
4. CI on GitHub Actions now, with macOS and Linux jobs.
