# 2. How a project is organised

Everything you make lives in a **project**. One project is one piece of music, saved as one `.trkr` file.

Here is what's inside a project, from the biggest part to the smallest.

```
PROJECT
├── Patterns (up to 32)
│   └── 16 tracks each
│       └── steps (up to 64): note, instrument, velocity, effect
├── Tracks: a name, note columns and two track effects, the same in every pattern
├── Song: the patterns in order (up to 128 entries)
├── Instruments (48 slots): samples, synths or MIDI out
│   ├── Shape: runs on every note the instrument plays
│   └── Effects: filter, drive, EQ, delay and reverb sends
├── Motions (M01–M32): controls that move with the pattern
└── Mixer: a level, pan, mute and solo for each track
```

<!-- SCREENSHOT: a diagram version of this tree, for the website -->

## Patterns

A **pattern** is a short loop of music, usually a bar or two. It has **16 tracks** side by side, and time runs down the screen.

Each row is one **step**. Four steps make a beat, so 16 steps is one bar. A pattern can be 1 to 64 steps long. New patterns start at 32 steps (two bars), and you can change that.

A project can hold up to 32 patterns, numbered 01 to 32. A verse, a chorus and a break are three patterns.

## Tracks and steps

A **track** is one lane in a pattern: the kick, say, or the bass. On each step a track can play a note. A step holds:

- a **note** (C-4, F#3…), or **OFF** to let the last note go;
- an **instrument** (01–48): which sound plays the note;
- a **velocity** (1–127): how hard it's played;
- an **effect** and its **value**: a change for that step only, such as a filter cutoff or a pan.

A track plays one note at a time. If you need chords, a track can have up to four **note columns**, each playing its own note. There's also a chord effect that plays a whole chord from one note.

A track's name, its number of note columns and its two **track effects** (such as chorus, phaser or delay) are the same in every pattern. Its notes, and the motion it runs, are different in each.

## The song

The **song** is the patterns in the order they play: intro, verse, verse, chorus, and so on. It can have up to 128 entries. Each entry in the song plays one pattern once. A pattern can appear as many times as you like. Change the pattern and every place it appears changes too.

## The jam

The **jam** is a way to play live. Each track can play its part from a different pattern: the drums from pattern 1, the bass from pattern 4, the chords from pattern 7. You launch and stop parts as you go. When you like what you hear, you can turn it into a new pattern.

The song and the jam are two ways of playing the same patterns. You use one or the other at a time.

## Instruments

An **instrument** is a sound. The project has **48 instrument slots**, 01 to 48. Each slot holds one of:

- a **sample**: an audio file, played at different pitches, or cut into slices;
- a **synth**: one of the built-in sound engines, such as an acid bass, a Rhodes or an FM kick;
- a **MIDI out** instrument, which plays a hardware synth plugged into the handheld's USB port (handheld only).

Any track can play any instrument, and a track can change instrument from step to step.

Each instrument also has its own:

- **effects**: a filter, drive, a three-band EQ, and sends to the shared delay and reverb;
- **shape**: a short list of up to 16 rows that runs on every note it plays, for arpeggios, gates, wobbles and pitch drops. You can start from a ready-made one, such as *Arp minor*, *Gate 1/16* or *Pitch drop*.

A single step can also play its note with a ready-made shape of its own, using the **S** step effect, without changing the instrument.

## Motions

A **motion** moves up to four of an instrument's controls in time with the pattern: the cutoff rising over a bar, say, or the resonance stepping up and down. It can be up to 64 steps long.

A shape belongs to each note and starts again with every note. A motion belongs to the bar: step 5 of the pattern is step 5 of the motion, whatever the notes are doing. A shorter motion loops.

A project can hold up to 32 motions, M01 to M32. Each is made for one kind of sound: a motion made for the 03 bass moves any 03 instrument, and one made for samples moves any sample. You choose which motion each track runs in each pattern, and the **M** step effect switches to another from any step.

## The mixer

The **mixer** has a strip for each of the 16 tracks, with a level, a pan, mute and solo, and returns for the shared delay and reverb.

## Putting it together

A typical way to work:

1. Put some sounds in instrument slots.
2. Write a pattern: a beat on track 1, a bass on track 2, chords on track 3.
3. Copy it and change the copy, to make a second pattern.
4. Balance the tracks in the mixer.
5. Arrange the patterns into a song, or jam with them live.

Next: [The six areas and getting around](03-getting-around.md).
