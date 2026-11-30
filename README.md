# OCKM TRKR

**A music tracker for handheld game consoles and the Mac.** Write patterns in a grid that scrolls top to bottom, play them with samples and built-in synths, mix them, jam with them, and arrange them into songs. The same project opens on both.

> **Beta.** OCKM TRKR is in beta testing. The features are locked for the beta, but things can still change and there will be bugs. Keep copies of projects you care about, and please [report what you find](#beta-testing).

<p align="center">
  <img src="docs/images/handheld-pattern.png" width="420" alt="The Pattern screen on the handheld: a bass line and chords playing">
  &nbsp;
  <img src="docs/images/mac-mixer.png" width="420" alt="The Mixer on the Mac: sixteen tracks, the delay and reverb returns, and the master">
</p>

## What it does

- **A tracker, made for buttons.** 16 tracks, each with up to 4 note columns for chords. Patterns of up to 64 steps, 32 patterns a project, and a song of up to 128 entries.
- **Samples.** Load WAVs, trim, reverse, fade and normalise them, chop a loop into slices and play a slice a step, or sync a loop to the tempo with time-stretching.
- **Synths built in.** Braids, Plaits and Rings (Mutable Instruments' open-source synths), two acid-style basses (BSS and 03), OCKM Mono for basses and leads, an FM drum kit, and keys: Rhodes, organ, piano and stabs. All have ready-made presets.
- **Step effects.** 14 one-letter effects on any step: pan, sample offset, chance, filters, sends, timbre, pitch, chords, acid accent and slide, and more.
- **Shapes and Motion.** Shapes turn one note into an arp, a trance gate or a pitch drop. Motion changes a sound's settings step by step over the pattern, like turning knobs.
- **Mixing.** Filter, drive, EQ, delay and reverb on each instrument, two effects on each track (chorus, flanger, phaser, tremolo, auto-pan, delay, drive or filter), and a mixer with mute and solo.
- **Jam.** Launch patterns track by track, in time, and play live effects over the top.
- **Export audio (Mac).** The song or a pattern, as one mixed file or a stem a track, in WAV or FLAC.
- **MIDI.** Play the Mac from a MIDI keyboard. On the handheld, sequence a hardware synth over USB and send it MIDI clock.

## Screens

There are six areas, the same on both devices.

| | Handheld | Mac |
|---|---|---|
| **Project**: patterns, tracks and settings | <img src="docs/images/handheld-project.png" width="300" alt="Project screen on the handheld"> | <img src="docs/images/mac-project.png" width="340" alt="Project area on the Mac"> |
| **Pattern**: where you write the notes | <img src="docs/images/handheld-pattern.png" width="300" alt="Pattern screen on the handheld"> | <img src="docs/images/mac-pattern.png" width="340" alt="Pattern area on the Mac"> |
| **Instrument**: samples and synths | <img src="docs/images/handheld-instrument.png" width="300" alt="Instrument screen on the handheld"> | <img src="docs/images/mac-instrument.png" width="340" alt="Instrument area on the Mac"> |
| **Mixer**: levels, pans and returns | <img src="docs/images/handheld-mixer.png" width="300" alt="Mixer screen on the handheld"> | <img src="docs/images/mac-mixer.png" width="340" alt="Mixer area on the Mac"> |
| **Jam**: launch patterns live | <img src="docs/images/handheld-jam.png" width="300" alt="Jam screen on the handheld"> | <img src="docs/images/mac-jam.png" width="340" alt="Jam area on the Mac"> |
| **Song**: the arrangement | <img src="docs/images/handheld-song.png" width="300" alt="Song screen on the handheld"> | <img src="docs/images/mac-song.png" width="340" alt="Song area on the Mac"> |

## Getting it

During the beta, builds are shared directly with testers.

**Mac.** You need an Apple Silicon Mac (M1 or later) with macOS 13 or newer. Unzip it, move **OCKM TRKR** to Applications and open it. It isn't notarised yet, so the first time macOS will refuse to open it. Go to **System Settings → Privacy & Security** and click **Open Anyway**.

**Handheld.** OCKM TRKR runs on the Anbernic RG40XXV with [Knulli](https://knulli.org). Unzip it into `/userdata/roms/ports/` on the handheld's card, then choose **Update gamelists** in Knulli's menu. It appears under **Ports**. Other Knulli handhelds with the same kind of chip, such as the TrimUI Brick, should work but haven't been tested yet.

Samples go in `/userdata/samples` on the handheld, as WAV files. The easiest way to copy them is over Wi-Fi with Knulli's network share. [Installing, saving and moving projects](docs/guide/13-practicalities.md) has the details.

To build it yourself, see [Building and testing](docs/dev/building.md).

## Getting started

1. Open the **Guide demo**, a short track with drums, an acid bass, chords and an arp. It's `examples/Guide demo.trkr` here; on the handheld it's under **MENU → Open**. Press **Start** on the handheld, or **Space** on the Mac, to play it.
2. Move between the six areas: **Select+◀▶** on the handheld, **⌘1–⌘6** on the Mac.
3. On **Pattern**, move to an empty step and put a note in. On the handheld, press **A**, then hold **A** and press **◀▶** to change the note. On the Mac, turn on **Write notes** and play the computer keyboard like a piano (A, W, S, E, D…).
4. On **Instrument**, pick a sound for a slot: a sample, or a synth and one of its presets.
5. Read [the user guide](docs/guide/index.md). It starts with how a project is organised and then goes through each screen.

## Documentation

- **[User guide](docs/guide/index.md).** Everything about using OCKM TRKR, on both devices.
- **[Building and testing](docs/dev/building.md).** For working on the code.
- **[Architecture](docs/dev/ARCHITECTURE.md).** How one codebase serves the Mac and the handheld.

## Beta testing

Thank you for trying it. Please report bugs and suggestions as [GitHub issues](https://github.com/OCKM-STUDIO/OCKMTRKR/issues), one issue a problem. When something goes wrong, include:

- **what you did and what happened**, and what you expected instead;
- **the project file** (`.trkr`);
- **which device** (Mac or handheld) and which beta version;
- **on the handheld, the log**: `ockmtrkr/log.txt` in the ports folder, from the session where it went wrong (it's replaced each time the app starts).

Suggestions are welcome too, but new features will wait until after the beta.

## Credits and licence

OCKM TRKR is released under the [MIT licence](LICENSE).

The Braids, Plaits and Rings synths, and stmlib, are by Emilie Gillet (Mutable Instruments), used under the MIT licence. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). OCKM TRKR is an independent project. No code from other trackers is built into it.
