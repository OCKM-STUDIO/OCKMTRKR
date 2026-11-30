# 1. What OCKM TRKR is

> **OCKM TRKR is in beta.** The features are locked while it's tested: what this guide describes is what you get, and nothing new will be added until the beta ends. Details may still change before the first full release. Your feedback is welcome, especially about anything that confuses you or doesn't work as described. Send it as a [GitHub issue](https://github.com/OCKM-STUDIO/OCKMTRKR/issues).

OCKM TRKR is a tracker: a music sequencer where you write notes in a grid that runs from top to bottom, one row at a time. It plays samples and has a set of built-in synths.

It runs on two devices:

- **The Mac.** One window with six tabs, drawn like the handheld's screens and in the same colour schemes. You use the computer keyboard and the mouse and, if you like, a MIDI keyboard.
- **The Anbernic RG40XXV handheld**, running the Knulli system. Everything is done with the D-pad and buttons.

Both use **the same sound engine and the same project format**. A project is a `.trkr` file. You can start a song on the handheld on the train and finish it on the Mac, or the other way round, and it sounds the same on both. The one exception is a MIDI out instrument, which plays an external synth from the handheld; the Mac keeps it in the project but doesn't play it.

![The Pattern screen on the handheld](../images/handheld-pattern.png)
*The Pattern screen on the handheld.*

![The Pattern area on the Mac](../images/mac-pattern.png)
*The Pattern area on the Mac.*

## What it's good at

- Writing beats and bass lines step by step.
- Chopping a sample into slices and playing them from the pattern.
- Acid lines, house chords, dub stabs and FM drums, from synths built in.
- Arpeggios, gates and pitch drops from ready-made shapes, and filter sweeps that move with the bar.
- Jamming: launching parts from different patterns live, with performance effects.
- On the handheld, playing a hardware synth over USB MIDI, and sending it MIDI clock.
- On the Mac, exporting the song or a pattern as a WAV or FLAC file, as a mix or as one file for each track.

## What it doesn't do yet

These are the main gaps in the beta:

- The handheld can't export audio. Export on the Mac, or record the handheld's output.
- The Mac doesn't send MIDI. MIDI out instruments and MIDI clock are on the handheld only.
- Neither device follows MIDI clock from other gear. On the Mac, Start and Stop from a MIDI device start and stop playback, but the tempo stays OCKM TRKR's own.
- Samples can be up to 60 seconds long. Trim longer ones in another app first.
- The handheld loads WAV files only. Convert other formats on a computer first.

## Where next

Before you touch a button, read [How a project is organised](02-how-it-is-organised.md). Five minutes there will save you a lot of guessing later.
