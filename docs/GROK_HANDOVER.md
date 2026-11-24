> **Note (24 November 2026):** this handover predates the core split. Paths such as `src/main.mm` now live under `platform/mac/src/`, engine and synth files under `core/`, and the build is CMake (`run.sh` and `tests/run.sh` still work). See `docs/ARCHITECTURE.md`.

# OCKM TRACKR handover to Grok

Prepared for Simon and Grok on 9 November 2026. This is the working continuation brief for OCKM TRACKR **0.16**, a native Mac tracker, sampler and Braids synthesizer. Project files use **format v10**. Continue this codebase and its established workflow; the original conversation is not required to understand the implementation.

The latest requested change replaces confusing sample trim sliders with handles on the waveform. It is implemented. Simon now wants to hand development over to Grok. No further feature implementation has been requested as part of this handover.

## Start here

1. Read this document, then `README.md` for the detailed user workflow, and `THIRD_PARTY_NOTICES.md` for source provenance.
2. Work in the **TrackerMac** directory. The surrounding workspace contains other music projects; it is not all OCKM TRACKR.
3. Build with `zsh run.sh --build`. Run `zsh tests/run.sh` on macOS.
4. Inspect the current app and preserve Simon's music, preferences and any open sample editor draft before restarting it.
5. Discuss the next small musical improvement with Simon. Sample chopping is a topic of interest, not an already approved implementation specification.

The accompanying source archive contains the complete standalone Mac build source, tests, icon assets, documentation and required Braids DSP. It excludes personal samples, projects, recovery data, preferences, build products, Sample Play's catalogue and the unrelated Polyend reference checkout. It has not been uploaded to Grok or published as a repository.

## Product direction and working preferences

Simon started with the public Polyend Tracker source and wanted a fun personal Mac app for an Akai MPK mini Plus. The project evolved into **OCKM TRACKR**, an independent app inspired by tracker workflows. It does **not** execute Polyend firmware or link Polyend's sequencer, audio engine or proprietary synth libraries. It also does not contain Dirtywave M8 or Renoise code.

The aim is to learn and enjoy classic tracking while making something personal. Authentic ideas that matter include instrument choice per step, note columns, explicit note-off, step effects, keyboard editing, samples and patterns arranged into a song. Exact hardware screens and strict device limitations are not goals.

Simon's strongest preferences:

- Keyboard interaction is central, often more useful than the MPK. Use clear focus, predictable Tab order, arrows, fine/coarse adjustments and visible shortcut hints.
- **Command + Shift + a memorable letter** is the preferred model for opening major editors. The earlier suggestion of Control was explicitly corrected to Command. Existing exceptions are documented below.
- Keep the workflow simple. Simon found the M8 phrase/chain hierarchy unnecessarily complicated. Keep direct patterns and song order rather than introducing chains.
- Patterns may vary from **1 to 32 rows**. Simon explicitly accepted 32 as the maximum.
- Sample browsing should automatically audition the selected sound and lead directly to assignment into an instrument slot. Avoid competing Load Sample and Sample Library flows.
- Sample edits must leave the original files untouched.
- Synth controls need categories, favourites, understandable Timbre/Colour descriptions and named full-patch presets.
- Track gain must be able to boost a quiet sound above its default level; 100% must not be the ceiling.
- Code should remain suitable for sharing later. Simon has **not** authorised public publication yet.

Use straightforward language in updates. Implement and verify useful changes without repeatedly asking for routine permission. Do not replace the native app with a different framework or expand into a large DAW without discussing the tradeoff.

## Location and build

Simon's working app source is:

`/Users/simon/Projects/BehringerKick/KickDesk/TrackerMac`

The built application is:

`/Users/simon/Projects/BehringerKick/KickDesk/TrackerMac/build/OCKM TRACKR.app`

The standalone archive has `TrackerMac` as its top-level directory; it can be extracted elsewhere. Paths in the rest of this document are relative to that directory unless otherwise stated.

Requirements are macOS 13 or newer and Xcode Command Line Tools. The build uses Apple clang, C++17, Objective-C++ with ARC, AppKit/Cocoa, AudioToolbox, AVFoundation, CoreMIDI and UniformTypeIdentifiers. There is no Xcode project, package manager, Electron shell or network dependency needed to build the app. `run.sh` directly compiles `src/main.mm` and the vendored DSP into an app bundle.

```sh
cd /path/to/TrackerMac
zsh run.sh --build   # Build without launching
zsh run.sh           # Build and open the app
zsh run.sh --list-midi
zsh tests/run.sh
```

The build targets the host Mac's architecture. Apple Silicon is verified; Intel/universal builds, signing, notarization and a public release process have not been verified or implemented. Python is not required for the app. The historical PDF guide generator separately needs ReportLab and pypdf.

The display name is OCKM TRACKR, but these compatibility identities intentionally remain unchanged:

- Executable: `TrackerMac`
- Bundle identifier: `local.trackermac.playground`
- Project extension: `.trackermac`
- Application support directory: `Tracker Mac`

`Info.plist` contains app version 0.16. The drawn main-window version label is in `src/main.mm`; update both together. App version and project format version are separate.

There was no enclosing Git repository available at handover. Do not assume a branch, remote, commit history or clean Git baseline. The source snapshot and SHA-256 manifest in the handover archive establish this baseline. Create a repository later when Simon requests it; do not publish automatically.

## Implemented musical workflow

### Tracks and notes

- 16 tracks, each with 1–4 visible note columns. Column counts are shared across patterns.
- 48 instrument slots shared by all patterns and tracks. A slot contains a sample or Braids instrument.
- Each note column has Note, Instrument, Velocity, Effect and Value fields. Values are decimal, not hexadecimal.
- Each sequenced note column is monophonic. A new note replaces the previous voice in that column with a short anti-click tail. Different columns and tracks can sound together.
- Chords use additional note columns. Set entry spacing to 0, enter a note, Tab to the next column, and enter another note. Simultaneous MIDI notes do not automatically distribute across columns.
- Live audition is polyphonic. There is a shared 64-voice pool, including release tails; this is not an unlimited voice engine.
- A blank note row lets a voice continue; an OFF note releases that column. A sample can be stereo even though its column is monophonic.
- Entering a note writes the currently selected instrument explicitly. Cursor navigation follows an instrument when the destination cell specifies one. There is **no engine-level “inherit the preceding row's instrument” rule for a note with an empty instrument field**; stored notes require an instrument. Do not confuse a sticky UI selection with an implicit project-format rule.
- “Use on step” assigns the selected instrument, retaining an existing note/velocity or inserting C4 into a blank/OFF step. There is no dedicated global shortcut for that button; typing the instrument number in the Instrument field is the direct keyboard route.

### Patterns and song order

Up to 32 patterns, with 1–32 active rows each. New patterns start at 32 rows. Shortening hides and skips later rows without erasing their contents; lengthening restores them. Storage always retains all 32 rows. Length changes are undoable, and pattern duplication copies the length.

Song mode is a list of up to 128 pattern references. Repeating an entry reuses the same pattern; duplicating a pattern makes an independent variation. Entries can be added, reordered and removed, with at least one entry retained. Playback loops at the end. Sounds can sustain across pattern boundaries. Editing a different pattern does not automatically switch the playing pattern; writing while playing follows the sounding pattern.

Swing is 50–75%, with 50% straight. Rows are sixteenth notes, four rows per beat. Swing pairs continue across odd-length pattern boundaries rather than resetting every pattern. Tempo is 40–240 BPM.

### Sample library

The default root is `~/Music/SAMPLES_TO_GO`. Search and filters cover names, packs, categories, loop/one-shot, key, BPM, duration and broad tonal/brightness character. Selecting a row automatically previews up to ten seconds. Assignment chooses a bank slot and returns to the tracker. Choose file handles audio elsewhere; drag-and-drop from Finder or Sample Play can also assign audio.

Sample Play integration is **read-only catalogue reuse**, not an embedded Sample Play application or background analysis service. The catalogue is:

`~/Library/Application Support/Sample Play/Smartscan/catalogue.json`

Records are accepted only when the version and file-size/modification-time fingerprint match. Missing or stale analysis still permits filename browsing. Estimated metadata is labelled; unknown metadata remains unknown. OCKM TRACKR does not write that catalogue or run Smartscan itself. Sample Play is not required to compile or run the tracker.

Audio is decoded into interleaved stereo float PCM at 48 kHz. Import accepts samples up to 60 seconds. Longer files can be previewed in the library but need external trimming before import. Root defaults to MIDI 60/C4: that note plays the original speed, not necessarily a musically tuned C. Pitch transposition also changes sample duration. One-shot ignores sample key release; otherwise it releases with a short fade.

### Sample editing and the final change

Open the sample editor with **Command-Shift-E**. It stops tracker playback and pauses MIDI entry while its sheet is open. A separate dry preview auditions the draft at original speed, independently of instrument FX, mixer and master level.

Implemented edits: trim, linear fade in/out, reverse and linked stereo peak normalisation to −1 dBFS. Processing order is **trim → reverse → fades → normalise**. The waveform shows the original decoded audio; highlighted audio is kept. Fade guides follow playback direction, including reverse.

Version 0.16 replaces both trim sliders with actual waveform handles:

- START tab at the top and END tab at the bottom, keeping both reachable even for a very short region.
- The focused handle is amber. The editor initially focuses Start.
- Tab moves Start → End → other controls; Shift-Tab moves backwards.
- Drag a handle to move it. Clicking its tab selects without jumping. Clicking waveform background selects the nearer handle without moving it.
- Command-Left/Right nudges the selected handle by 1 ms; add Shift for 10 ms or Option for one decoded frame, approximately 0.021 ms.
- Plain Left/Right also nudges a focused handle. S/E selects Start/End while a handle has focus.
- Command-Up zooms in; Command-Down zooms out, centred on the selected marker where possible. Tab to an offscreen marker pans it into view. Keyboard nudging also keeps it visible.
- Fit trim and Show all remain. Precise millisecond fields remain; only fade controls retain sliders.
- Handles cannot cross: at least one decoded frame remains. Shortening clamps fades to a valid length.
- A drag is one undo action; a clamped no-op nudge adds no undo entry.
- Command-P toggles preview; Command-Z/Shift-Command-Z undoes/redoes the draft; Command-Return applies; Escape cancels.

Sample edits are metadata plus a generated in-memory playback buffer. They apply to every reference to that instrument slot in every pattern. Originals are never overwritten or exported. Reopening reconstructs the edit from the original source, avoiding cumulative processing. Applied sample edits are not in pattern undo; draft undo is separate. Replacing a sample clears its sample edit metadata.

This is **single-region trimming**, not sample chopping. There are no multiple slice markers, transient detection, slice-per-step commands, sample loop points or edited-audio export yet.

### Braids

47 original Braids models, with stable numeric model IDs, categories, model favourites and model-specific explanations of Timbre and Colour. Categories only filter the menu; browsing a category must not silently change the active sound.

A patch stores model, Timbre, Colour, Attack, Decay, Sustain and Release. Envelope time controls map from 2 ms to 5 seconds. Named presets snapshot all seven values, persist across launches/projects and appear in Favourites. Recalling a preset copies its settings into a slot. Editing or updating a preset must not retroactively change other instruments or existing songs. Projects embed patches and play without the user's preset library.

The adapter renders original Braids DSP at 96 kHz in 24-frame blocks, low-pass filters and downsamples to 48 kHz, then applies OCKM TRACKR's ADSR. Percussion models may finish internally before a long envelope would; an ADSR cannot extend an already finished source. This is Braids, **not Plaits**. Plaits was discussed but not integrated.

### Effects and mixer

One effect command per row per note column: PAN, OFF sample offset, CHN probability, LPF, HPF, DLY send, TIM Braids Timbre and COL Braids Colour. OFF effect and OFF note are different concepts.

PAN/LPF/HPF/DLY/TIM/COL work on rows without notes, modifying the currently sounding sequenced voice in that column. They do not affect unrelated tracks or live audition. New notes start from instrument defaults unless their own row overrides them. Starting playback halfway through does not reconstruct earlier sustained notes or automation. Sample offset and chance need a note.

Fill From/To writes evenly spaced row values across the captured selection, including blank-note rows and all columns of selected tracks. It preserves notes, instruments and velocity and is undone as one pattern edit. It is stepped row automation with some parameter smoothing, not a continuous automation curve editor.

Instrument effects offer a two-pole low-pass or high-pass filter without resonance, plus send to one shared tempo-synchronised stereo delay. Delay divisions are 1/16, 1/8, dotted 1/8, 1/4 and 1/2; feedback 0–85%; return 0–100%. No chorus or reverb is implemented.

The mixer has 16 tracks with level 0–400%, pan, mute, solo and meters, plus master level. 100% is unity; 200% is about +6 dB, 400% about +12 dB. Live audition follows the selected track's mix. Delay sends follow track level/mute/solo; existing echoes decay until Stop/Panic clears them. Master output uses soft saturation, not a separate mastering limiter. Mixer, instrument FX and synth patch changes save with the project but are not pattern undo operations.

## Keyboard reference

| Context | Shortcut | Action |
| --- | --- | --- |
| Main grid | Return | Toggle writing notes |
| Main grid | Space / Shift-Space | Play-stop / pattern from cursor |
| Main grid | Command-Shift-Space | Play song |
| Main grid | Escape | Panic and clear selection; does not stop sequencer |
| Note field | A W S E D F T G Y H U J K O L P ; | Play chromatic notes |
| Note field | Z / X | Octave down/up |
| Note field | Period | Enter OFF note |
| Main grid | Arrows | Move through rows and fields |
| Main grid | Tab / Shift-Tab | Next/previous note column |
| Main grid | Control-Tab / Control-Shift-Tab | Next/previous track |
| Main grid | Command-] / Command-[ | Add/remove note column |
| Main grid | [ / ] | Entry spacing down/up, 0–16 |
| Main grid | Shift-arrows | Extend selection |
| Main grid | Command-A | Select current track's fields |
| Main grid | Command-C / X / V / D | Copy/cut/paste/duplicate block |
| Main grid | Option-arrows | Fine/coarse value change; semitone/octave for notes |
| Main grid | Command-F | Fill From/To |
| Main grid | Command-Option-Left/Right | Change edited pattern |
| Main grid | Command-Shift-L | Focus pattern length |
| Main grid | Command-P | Song order |
| Main grid | Command-Shift-B | Show/hide instrument bank |
| Main grid | Command-B | Sample library |
| Main grid | Command-Shift-S | Braids editor |
| Main grid | Command-Shift-E | Sample editor |
| Main grid | Command-Shift-M | Mixer |
| Main grid | Command-E | Instrument filters and delay |
| Main grid | Command-G | Focus swing |
| Main grid | Command-S / Command-O | Save/open project |
| Main grid | ? | Keyboard help |
| Synth editor | Command-1 / 2 / 3 | Category/model/preset focus |
| Synth editor | Command-Shift-F | Star model |
| Synth editor | Command-Shift-P | Save full patch preset |
| Synth editor | Command-P | Audition C4 |
| Sample editor | Command-arrows | Nudge left/right; zoom up/down |
| Sample editor | Command-P | Preview/stop |
| Sample editor | Command-Return / Escape | Apply/cancel |

Shortcuts are contextual. In particular, Command-P opens song order in the main view and auditions in the sample/synth editors. Do not globally remap it without checking every window. The README covers mixer navigation and further editing details.

## Architecture and code map

The app is intentionally compact. Several `.hpp` files contain Objective-C implementations or method fragments included inside `TrackerView`'s implementation in `main.mm`. They are not all standalone C++ headers. Do not compile them as independent translation units without first restructuring their inclusion relationships.

| File | Responsibility |
| --- | --- |
| `src/main.mm` | App/window setup, TrackerView state, AudioUnit lifecycle/callback, CoreMIDI bridge, instrument loading, project save/restore/recovery, drawing main controls |
| `src/Engine.hpp` | Audio-thread sequencer, command queue, voice allocation, note-column playback, song order, swing, mixing |
| `src/PatternGrid.hpp` | Pattern grid layout, drawing, hit testing, scrolling and column/length-related view logic |
| `src/PatternEditing.hpp` | Keyboard handling, cell/block edits, clipboard, undo and help |
| `src/SongPanel.hpp` | Pattern bank and song arrangement UI/operations |
| `src/SampleEditing.hpp` | Sample/SampleEdit data and pure trim/reverse/fade/normalise processing |
| `src/SampleEditor.hpp` | Draft sheet, waveform, focusable trim handles, preview engine and draft undo |
| `src/AudioFile.hpp` | ExtAudioFile loading and conversion to 48 kHz stereo |
| `src/SampleLibrary.hpp` | File enumeration, metadata validation, classification, filtering and sorting |
| `src/LibraryBrowser.hpp` | Library window, async scan/filter, automatic preview, favourites and slot assignment |
| `src/BraidsSynth.hpp` | Synth patch format, Braids voice adapter and envelope mapping |
| `src/BraidsModelInfo.hpp` | Stable models, categories and model-specific parameter descriptions |
| `src/SynthPanel.hpp`, `src/SynthWindow.hpp` | Synth editing, menus, keyboard focus and favourites |
| `src/SynthPresets.hpp` | Full-patch preset validation, storage, recall, save/update UI |
| `src/AudioEffects.hpp` | Filter and stereo delay processing |
| `src/EffectsPanel.hpp` | Instrument filter/send and shared delay UI |
| `src/MixerPanel.hpp`, `src/MixerWindow.hpp` | Track/master controls, keyboard actions and meters |
| `src/Automation.hpp`, `src/FillPanel.hpp` | Fill interpolation and selection-based fill UI |
| `src/ProjectFormat.hpp` | JSON validation, serialisation helpers and migration to v10 |
| `src/MidiParser.hpp` | MIDI byte parsing |
| `tests/` | DSP, editing, persistence and workflow regression tests |
| `braids-build.sh` | Vendored DSP source list and compiler flags |
| `run.sh`, `Info.plist`, `assets/` | App bundle build, identity and icon |

### Audio and state ownership

`Engine.hpp` constants are Tracks=16, Instruments=48, Rows=32, Voices=64, NoteColumns=4, MaxPatterns=32, MaxSong=128, Rate=48000 and MaxTrackLevel=400. Changing these is a schema/UI/test migration, not just a one-line capacity change.

The main thread owns UI state. Engine updates travel through a bounded single-producer/single-consumer queue of 16,384 Command slots. The audio callback consumes commands and renders without waiting for the UI. Queue overflow stops playback and resets voices rather than continuing with inconsistent state. MIDI callbacks dispatch to the main thread before issuing engine commands; preserve the single-producer assumption.

The editor maintains patterns/cells, patch defaults, instrument FX, mixer and song state separately from the engine's playback copies. Edits must update both, mark the project changed, and keep controls in sync. Inspect the existing send/remember/markChanged paths before adding a feature. Instrument PCM replacement and bank installation occur with the AudioUnit stopped; do not mutate a vector while the render callback reads it. Do expensive file decoding/processing outside the audio callback.

The render thread exposes atomic playback and meter values. The UI refresh timer runs at roughly 30 Hz. Library scan/filter tasks use generation tokens to discard stale asynchronous results. The sample preview also has a generation guard for completion callbacks.

A `Cell` stores note, velocity, instrument, effect and value. Note -1 is blank; -2 is OFF. Instrument -1 is unset. A pattern stores `[32 rows][16 tracks][4 columns]` even when fewer are active/visible. UI instrument numbers are 1–48; stored indices are 0–47. Song entries and pattern indices are also zero-based internally.

### Sample edit invariants

`SampleEdit` stores decoded 48 kHz frame positions, not milliseconds or the original file's native frame rate. End is exclusive and -1 means the full decoded source. A valid region is non-empty; each fade is strictly shorter than its kept length. Stereo channels stay paired when reversing; normalisation uses one shared gain.

`Sample.original` retains an immutable shared source only once needed. `Sample.pcm` holds playback audio. `prepareSampleEdit` always processes the original source. The editor captures a slot generation, and Apply rejects a stale draft if that slot was replaced. Do not remove this guard.

`SampleTrimHandle` is a focusable NSControl inside the flipped `SampleWaveform`. It uses separate top/bottom label hit targets and narrow line targets. `SampleEditWindow` intercepts Command-arrow keys before normal text-field handling. Only fade controls are in the `sliders` array now, with tags 2 and 3; `fields` still contains start/end/fade-in/fade-out. This changed in 0.16, so older code assuming four sliders is invalid.

## Persistence and compatibility

Project files are JSON and reference external sample paths. Audio is **not embedded**. Moving or modifying source files can prevent faithful restoration. A portable “collect samples” project export is not implemented.

Top-level v10 fields are `version`, `patternLengths`, `mixer`, `swing`, `delay`, `bpm`, `volume`, `instruments`, `patterns`, `columns` and `song`. A serialized cell is `[note, velocity, instrument, effect, value]`. Instruments store path, root, oneShot, demo ID, filter, cutoff, send, sampleEdit, type and synth patch. Read `normalizeProject` rather than hand-parsing a subset.

Migration history:

| Version | Addition |
| --- | --- |
| 1 | Original four-track format |
| 2 | Sixteen tracks and separate instrument bank |
| 3 | Per-step effects |
| 4 | Instrument filters and shared delay |
| 5 | Braids patches and swing |
| 6 | Track mixer |
| 7 | Gain up to 400% |
| 8 | Note columns, pattern bank and song order |
| 9 | Non-destructive sample edit metadata |
| 10 | Per-pattern active lengths, preserving all stored rows |

Versions 1–9 load with 32 active rows per pattern. Pre-v9 sample edits default to disabled. Opening a project validates it and loads required audio before replacing the current session. Preserve that transactional behaviour. Future schema changes must update migration, validation and persistence tests, and must not silently discard older work.

Local state locations:

| State | Location |
| --- | --- |
| Session recovery | `~/Library/Application Support/Tracker Mac/Recovery.trackermac` |
| Sample favourites | `~/Library/Application Support/Tracker Mac/Favourites.json` |
| App preferences | `~/Library/Preferences/local.trackermac.playground.plist` through NSUserDefaults |
| Model favourites key | `braidsFavouriteModels` |
| Full synth presets key | `braidsPresetsV1` |
| Sample Play catalogue, read only | `~/Library/Application Support/Sample Play/Smartscan/catalogue.json` |

Recovery saves about every two seconds after edits and on normal close, independently of a named project. It restores stopped. Old-format recovery gets a separate backup before migration is written. Failed recovery is preserved and automatic replacement blocked. Tests should use their isolation mechanisms, never Simon's normal recovery/preferences as scratch data.

Pattern undo covers cell edits, block operations, fill and pattern length. It returns to the relevant pattern across pattern changes. Song order, pattern creation, column count changes, synth patches, mixer, instrument FX, instrument replacement and applied sample edits are not included. Draft sample undo is separate and bounded to 128 entries.

## Validation at handover

The 0.16 release build succeeded with the project's warning flags. The source archive was also extracted to a separate temporary folder and built successfully there, verifying that the standalone package contains its build dependencies. The complete `zsh tests/run.sh` suite passed on this Mac on 9 November 2026, using AddressSanitizer and UndefinedBehaviorSanitizer. Additional sample handle mouse/focus regressions were then added and checked separately; see `HANDOVER_VALIDATION.txt` for the final run output.

The suite builds these groups:

- C++: engine, effects, synth, mixer, arrangement, pattern_length and sample_edit.
- Objective-C++: persistence, editor, workflow, sample_editor, synth_browser, synth_presets and pattern_length.
- Foundation library metadata/filter tests.

Coverage includes all 47 Braids models and endpoints, pitch/envelopes, effects, voice/column isolation, song timing, swing across odd patterns, hidden-row preservation, project migrations, malformed/missing samples, source-file byte preservation, sample processing, draft undo, synth categories/favourites/presets, keyboard entry, block editing and automation.

The original fixed-point Braids DSP intentionally wraps some signed arithmetic and shifts negative values. Its test objects disable those two undefined-behaviour checks while retaining address/bounds checks. The app and adapter retain normal checks. Do not “fix” upstream arithmetic by changing its sound without understanding the DSP.

Visual and keyboard checks confirmed the new sheet layout, visible Start/End tabs, initial Start focus, Tab/Shift-Tab switching, Command-Right 1 ms movement, Command-Shift-Left 10 ms movement and Command-Up/Down zoom. Test edits were cancelled. The recovery JSON matched its pre-check snapshot afterward.

The native automation tool could not perform a physical mouse drag (`AXError.notImplemented`). Drag handlers, one-gesture undo and close-marker hit targets have direct regression tests; an actual hand-operated drag remains a useful first manual smoke check. No fresh physical MPK performance/latency measurement was made during this handover. Do not describe that as tested.

For Objective-C++ tests, `TRACKER_TEST_MAIN` suppresses the normal entry point and `testMode=true` must be set before constructing TrackerView, preventing normal audio/MIDI/recovery/preference startup. Tests use temporary fixtures. The optional `TRACKR_TEST_LIBRARY` environment variable enables a read-only library scan.

The historical `docs/build_quick_guide.py` generates a version 0.8 PDF. It is **outdated** and omits later features. `README.md` and this handover describe 0.16; regenerating the old PDF script alone does not update its contents.

## Remaining limits and possible next work

There is no required feature work left from the sample-handle request. These are known limits or discussion topics, not commitments to implement all of them:

1. **Sample chopping:** Simon asked whether trackers support it. A future design could store multiple slices against one immutable source and sequence slice selection. Decide how a step chooses a slice, how slicing interacts with trim/reverse/pitch, whether manual slicing comes first, and how projects migrate before implementing it. Avoid consuming one instrument slot per slice by accident unless that is explicitly chosen.
2. **Plaits:** discussed as a possible alternative to Braids; no port started. Treat it as a new separately reviewed engine, not a drop-in version upgrade that can reinterpret existing Braids model IDs or saved patches.
3. **Sample capabilities:** no loop points, time stretching, transient detection, sample recording, edited-audio export or song bouncing. The simple interpolated pitch resampler can alias at large upward transpositions.
4. **MIDI:** notes, velocity, sustain CC64, panic CC120/123 and Start/Continue/Stop are supported; Start/Continue restart pattern playback. There is no MIDI clock synchronisation, separate pad kit mapping, pitch-wheel mapping, knob mapping or MIDI output instrument engine.
5. **Project portability:** external absolute sample paths remain a limitation. Preset library export/import and collect-all-samples packaging do not exist.
6. **Editing depth:** automatic MIDI chord distribution, extra effect columns, continuous automation curves and broader undo are absent. No M8-style chains are desired at present.
7. **Release:** no public repository, installer, signed/notarized bundle or verified universal Mac build. Update the PDF manual when needed.

Potential future maintainability work includes separating the large TrackerView controller into clearer units and caching waveform peak summaries for zoomed-out drawing. These are suggestions from the code structure, not user requests or diagnosed failures. Keep musical behaviour and tests stable during any refactor.

## Licensing and source sharing

The app and adapter are MIT licensed under `LICENSE`. Required Braids/stmlib code and generated tables are local under `vendor/braids`, with upstream notices preserved. Pinned revisions:

- Braids from `pichenettes/eurorack`: `f4cfa7697095a28d292bff758beb51deb49b5a86`.
- stmlib: `e3bd7c9cc00e4364166f9905c0509b6ffd0535ec`.

There is one documented upstream DSP fix: `braids/digital_oscillator.cc` clamps the adjacent Wave Line index at the final wave, preventing an out-of-bounds access at maximum Timbre. Preserve it and its regression test. The desktop build uses upstream TEST mode and `-fwrapv`.

The optional local `vendor/tracker-ce` checkout is reference-only, at the revision documented in README. It is not part of the build or handover archive. OCKM TRACKR's MIT licence does not relicense that checkout. The four demo samples are generated in code; third-party sample packs and Simon's music are not distributable app assets. The app icon and its creation prompt are in `assets`.

Nothing has been published or sent to Grok by this handover process. Simon can provide the document and source archive himself. For a later public repo, retain all licence files and notices, keep the source distribution separate from personal music, and get Simon's explicit instruction to publish.

## Suggested opening message to Grok

Continue developing my native Mac music app, OCKM TRACKR. Read `docs/GROK_HANDOVER.md` and `README.md` in the attached source first. The current app is version 0.16 and saves project format v10. Build and test the existing implementation before proposing substantial changes. Preserve my saved songs, external samples, preferences and keyboard workflow. The latest waveform trim-handle update is complete; first check that dragging feels right on my Mac. I want a personal, approachable tracker with strong Mac keyboard controls, and I prefer direct patterns plus song order to M8-style chains. We have discussed sample chopping and Plaits, but neither is implemented or an agreed next specification. Keep the code shareable, but do not publish anything until I ask.
