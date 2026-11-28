# Third-party notices

OCKM TRKR includes the Braids macro oscillator, the Plaits macro oscillator and the Rings resonator by Emilie Gillet, the BSS and 03 basses, the FM Kit drums and OCKM GENERATOR's keys and mono basses and leads from OCKM's ockm-dsp with the MPC Plugin SDK's dsp helpers, and Signalsmith Stretch by Geraint Luff / Signalsmith Audio. This is an independent desktop instrument; it is not an official Mutable Instruments, Polyend or Dirtywave product, and does not claim M8 project compatibility.

## Braids and stmlib

- Braids source: https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/braids
- Pinned revision: `f4cfa7697095a28d292bff758beb51deb49b5a86`
- stmlib source: https://github.com/pichenettes/stmlib/tree/e3bd7c9cc00e4364166f9905c0509b6ffd0535ec
- Pinned revision: `e3bd7c9cc00e4364166f9905c0509b6ffd0535ec`
- Licence: MIT. Individual copyright years and notices are preserved in every vendored source file.
- Only the DSP subset and its generated lookup tables are included; hardware, bootloader and firmware UI are not included.
- Local change: `braids/digital_oscillator.cc` clamps the adjacent Wave Line index at the final wave. The upstream table has 64 entries; maximum Timbre could read entry 64. The regression suite exercises all model/parameter endpoints.
- Desktop build uses upstream `TEST` mode to remove embedded memory-section attributes and `-fwrapv` for fixed-point arithmetic.
- The new adapter renders the original 96 kHz oscillator in 24-frame blocks, low-pass filters and downsamples to 48 kHz, and adds OCKM TRKR's ADSR envelope. It does not incorporate the M8 firmware or copy its synth implementation.

### MIT licence (Braids / stmlib)

Copyright 2012–2015 Emilie Gillet (see individual files for their exact notices).

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

## Plaits

- Plaits source: https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/plaits
- Pinned revision: `f4cfa7697095a28d292bff758beb51deb49b5a86` (the same eurorack commit as Braids)
- stmlib is the same revision already listed above, copied under `vendor/plaits` so the two engines keep separate include paths
- Licence: MIT, the same terms as the Braids section above. Individual copyright years and notices are preserved in every vendored source file.
- Only the DSP subset and its generated lookup tables are included; hardware, bootloader, firmware UI and `stmlib/third_party` are not included.
- Local change: `stmlib/dsp/dsp.h` `Interpolate` returns the last table entry when the index lands on the guard point. A full level makes the FM velocity exactly 1, and the 17-point cube-root table was read one sample past its end. At that point the interpolation weight is 0, so the endpoint value is unchanged. Desktop builds compile with upstream `TEST` mode, which stubs the module's flash user-data read.
- Local change: `plaits/user_data.h` includes `<cstdio>` in its `TEST` block. Its mock flash functions call `printf`, which macOS headers happen to declare already but GCC on Linux does not. Behaviour is unchanged.
- Model numbers are Plaits' own engine registration order (24 engines). They are not remapped onto Braids model numbers.
- The adapter renders Plaits at 48 kHz and shapes amplitude with OCKM TRKR's ADSR. `vendor/plaits/stmlib/utils/random.cc` is not compiled; the Braids copy provides the one `stmlib::Random` state.

## Rings

- Rings source: https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/rings
- Pinned revision: `f4cfa7697095a28d292bff758beb51deb49b5a86` (the same eurorack commit as Braids and Plaits)
- Licence: MIT, the same terms as the Braids section above (the eurorack repository's README: "Code (STM32F projects): MIT license"). Individual copyright notices are preserved in every vendored source file.
- Only the DSP (`rings/dsp/`, without the string-synth "Disastrous Peace" part) and the generated lookup tables (`rings/resources.*`) are included; hardware, bootloader, drivers, firmware UI, settings and the test harness are not.
- Local change: `rings/dsp/part.h` and `part.cc` add `set_max_modal_resolution()`, an upper limit on the Modal resonator's modes (default: none, so behaviour is unchanged). The handheld sets 28, the count Rings itself gives each note when playing two, to make Modal voices cheaper on the RG40XXV.
- The Rings reverb (`rings/dsp/fx/reverb.h`) is also used, unchanged, as the shared reverb that every instrument can send to (core/engine/Reverb.cpp).
- stmlib is not copied again: Rings compiles against the Plaits copy (the same revision), and links the stmlib units and `stmlib::Random` already built for Plaits and Braids.
- The adapter plays each note on its own Rings Part at polyphony 1, struck by Rings' internal exciter, at 48 kHz in 24-sample blocks. It sums the two outputs to mono, raises the level about 10 dB with a soft knee, and shapes amplitude with OCKM TRKR's ADSR.
- Model numbers are Rings' own order: modal, sympathetic strings, string, then the bonus FM voice, quantised sympathetic strings and string with reverb.
- Not an official Mutable Instruments product.

## ockm-dsp (the BSS and 03 basses, OCKM Mono, the FM Kit drums, the keys)

- OCKM's own instrument library, the sound of the OCKM BSS and OCKM-03 apps, the OCKM FM Kit plugin and OCKM GENERATOR. Pinned revision: ockm-dsp `326b714` (v0.24.1). MIT licence, Copyright (c) 2026 OCKM; the licence is in `vendor/ockm-dsp/LICENSE`, and the library's own notices in `vendor/ockm-dsp/NOTICE.upstream.md`.
- Only what the basses, drums and keys need is included, unchanged: `instrument.h`, `instruments/bss.h`, `instruments/acid.h`, `instruments/fm_drum.h`, `instruments/v1_mono.h`, `voices/v1_mono.h`, `voices/bss_bass.h`, `voices/acid.h`, `voices/fm_drums.h`, `voices/rhodes.h`, `organ.h`, `piano.h`, `stab.h`, `hard.h` and `core/util.h`, `ramp.h`, `blep.h`, `ladder.h`, `pd.h`.
- Credited ideas, as in the library's notices: the hard stab's ladder (`core/pd.h`'s `PdBob`) follows the equations of Miller Puckette's `bob~` from Pure Data (BSD licence), written from those equations, not copied; the 03's diode-ladder filter follows public circuit notes from the GPL-3 "DW-303" project. No code from it was copied; no GPL code is included.
- The adapter (`core/synth/BassSynth.cpp`) gives each track one BSS and one 03, rendered at 48 kHz in 16-sample blocks. 03's Grit control, and its level make-up, follow the OCKM-03 app (MIT, OCKM). The presets are the apps' own.
- OCKM Mono's ten engines play through the bass adapter (`core/synth/BassSynth.cpp`), one of each per track; its presets are OCKM GENERATOR's, their levels rounded to the dB.
- The adapter for the drums and keys (`core/synth/HitSynth.cpp`) gives each voice one FM Kit drum or one voice of a keys engine (with the engine's DC cut and mix level), rendered at 48 kHz in 16-sample blocks. FM Kit's kit settings are copied into `core/synth/EngineControls.hpp` as the presets; the keys' presets are OCKM GENERATOR's, their levels rounded to the dB.

## MPC Plugin SDK dsp helpers

- `vendor/mpc-dsp/dsp/`: `math.h`, `biquad.h`, `onepole.h`, `oscillator.h` and `noise.h` from inMusic's MPC Plugin SDK (`framework/dsp/`), unchanged, used by ockm-dsp's basses and drums. MIT licence, Copyright (c) 2026 inMusic Brands, Inc.; the licence is in `vendor/mpc-dsp/LICENSE`.
- Not an official inMusic or Akai Professional product.

## Signalsmith Stretch and Signalsmith Linear

- Signalsmith Stretch (time-stretch and pitch-shift): https://github.com/Signalsmith-Audio/signalsmith-stretch, release `1.4.0` (commit `a670068d9aeb64913331d5cc29337b19a457a7df`). MIT licence, Copyright (c) 2022 Geraint Luff / Signalsmith Audio Ltd. The licence is in `vendor/signalsmith-stretch/LICENSE.txt`.
- Signalsmith Linear (the FFTs it uses): https://github.com/Signalsmith-Audio/linear, release `0.6.4` (commit `de55e6a50ffcf6f8f43f649692d94691c7025151`). MIT licence, Copyright (c) 2025 Signalsmith Audio. The licence is in `vendor/signalsmith-linear/LICENSE.txt`.
- Only the headers and their licences and READMEs are included, unchanged; tests, examples, the web build and command-line tools are not. Built with the libraries' portable C++ code (no Accelerate, IPP or PFFFT).
- Used offline: a sample with Stretch on is stretched and pitch-shifted once, off the audio thread, when its settings or the project's tempo change (`core/engine/Stretch.cpp`).

## Other materials

The local `vendor/tracker-ce` checkout is a reference only, excluded from the OCKM TRKR source distribution and build. Its files retain their own upstream terms; this project's licence does not relicense them.

The four demo samples are generated by this app's code. No third-party sample packs, Sample Play catalogue, favourites, recovery files or user projects are part of the source distribution. User-selected samples remain external files. The icon is a project asset; its creation prompt is in `platform/mac/assets/icon-prompt.txt`.

