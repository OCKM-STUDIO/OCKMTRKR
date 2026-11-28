# 12. Shaping the sound

There are five ways to change a sound as the music plays. They work at different scales:

| Tool | Belongs to | Changes |
|---|---|---|
| **Step effects** | One step in a pattern | One thing, on that step |
| **Tables** | An instrument | Every note it plays, as the note goes on |
| **Motions** | A track in a pattern | Up to four controls, step by step through the bar |
| **Instrument effects** | An instrument | Filter, drive, EQ and sends, all the time |
| **Track effects** | A track | Everything the track plays, in every pattern |

The order the sound goes through:

```
note → instrument (with its table and motion) → filter → drive → EQ
     → sends to the shared delay and reverb
     → track effects FX 1 → FX 2 → track level and pan → master
```

## Step effects

Each note column has one **effect** and one **value** on every step.

| | Handheld | Mac |
|---|---|---|
| Choose an effect | **A+◀▶** in the effect field | Type its letter in the effect field |
| Set its value | **A+◀▶** (**A+▲▼** by 10) in the value field | Type it, or **⌥+arrows** |
| Remove it | **B+A** | **Delete** |

| Letter | Effect | Value | Notes |
|---|---|---|---|
| **P** | Pan | 000 left, 050 centre, 100 right | |
| **O** | Sample offset | 000–099% | Starts the sample part-way in |
| **C** | Chance | 000–100% | How likely the note is to play |
| **L** | Low-pass cutoff | 000–100 (30 Hz to 18 kHz) | |
| **H** | High-pass cutoff | 000–100 | |
| **D** | Delay send | 000–100% | 000 keeps one note dry |
| **R** | Reverb send | 000–100% | Throw one snare into the reverb |
| **T** | Timbre | 000–100 | Synths: moves the engine's first tone control. See [Synths](11-synths.md). |
| **B** | Colour / Morph | 000–100 | Synths: moves the second tone control |
| **K** | Pitch | −24 to +24 semitones | This step only. On the Mac, **⌘K** sets it from any field. |
| **Q** | Chord | A shape (see below) | |
| **A** | Accent / slide | ACC, SLD, BTH | BSS, 03 and Mono only |
| **M** | Motion | M01–M32, or M00 (off) | Switches the track's motion from this step |

**On a step with a note**, the effect applies to that note.

**On an empty step**, P, L, H, D, R, T and B change the note that's already playing in that column, without playing it again. That's how you sweep a filter over a long sound. The change stays until another step changes it or the note ends.

**O** (offset) and **C** (chance) need a note on the step.

### Chords (Q)

One note plays a whole chord in one note column. The value picks the shape:

| Value | Shape | Value | Shape |
|---|---|---|---|
| 00 | Major | 09 | 6th |
| 01 | Minor | 10 | Minor 6th |
| 02 | 7th | 11 | Add 9 |
| 03 | Major 7th | 12 | Minor 9th (no 5th) |
| 04 | Minor 7th | 13 | Minor 11th (the dub-techno stab) |
| 05 | Sus2 | 14 | Power (root and 5th) |
| 06 | Sus4 | 15 | Root, 5th and octave |
| 07 | Diminished | 16 | Octave |
| 08 | Augmented | | |

The Mac shows the shape's name in the value (MI7). The handheld shows it after the Q (QMI7) and spells out the notes on the info line.

Each chord note is quieter, so a chord is about as loud as one note. The next note, an OFF or clearing the step ends the whole chord. A chord uses a voice for each note, up to four.

## Tables

A **table** is a short list of up to 16 rows that runs by itself on every note an instrument plays. Each note runs its own copy, from the top.

Use it for arpeggios, trance gates, wobbles and pitch drops.

<!-- SCREENSHOT: handheld table, an arpeggio TSP 0 4 7 looping at 1/32 -->
<!-- SCREENSHOT: Mac Table section, the same arpeggio -->

Each row has:

- **TSP**: transpose, in semitones from the note (±48);
- **VOL**: volume, 0 to 100;
- two **effect columns**, which take the step effects from P to R (not Q, A or M, since a table changes a note that's already playing). K adds to TSP.

At the top:

- **Speed**: how fast it moves to the next row, as a note length in time with the tempo (1/64 to 1/4).
- **Length**: how many rows it uses. Rows past the length are hidden but kept.
- **Loop from**: the row it goes back to after the last one, or **Off** to stay on the last row.
- **On / off.**

| | Handheld | Mac |
|---|---|---|
| Open it | **A** on TABLE in the instrument's settings | **Table** (**⌘T**) |
| Turn it on or off | **A+◀▶** on TABLE, or **A** on its switch. Editing a row turns it on too. | **On / Off** |
| Move | **D-pad** | **Tab**, **arrows** |
| Change by 1 / by 10 (an octave for TSP) | **A+◀▶ / A+▲▼** | |
| Clear | **B+A** | |
| Hear it | **X** | |
| Previous / next instrument | **L1 / R1** | |
| Back | **B** | **Escape** |

Some starting points:

| Sound | Table |
|---|---|
| Arpeggio | TSP 0, 4, 7, looping, at 1/32 |
| Trance gate | VOL 100, 0, looping, at 1/16 |
| Wobble | L rising, then falling, looping |
| Kick drop | K falling over the first few rows, Loop off |

## Motion

A **motion** moves up to four of an instrument's controls, step by step, in time with the pattern. Sixteen steps of cutoff, env mod and resonance under an acid line, for example.

**Tables and motions are different.** A table belongs to each note and starts again with every note. A motion belongs to the bar: step 5 of the pattern is step 5 of the motion, whatever the notes are doing.

Making and editing motions is on the handheld only for now. The Mac opens, keeps and plays them.

### How motions work

- A project holds up to 32 motions, **M01** to **M32**. Each has a name and a length of 1 to 64 steps.
- A motion is made for one **engine** (03, BSS, Plaits, samples…). It moves any instrument of that engine, so two 03s with different sounds can share one.
- It has four **lanes**. Each lane moves one control: any of the engine's own controls, or, for any instrument, low-pass, high-pass, pan, delay send, reverb send and volume.
- Each step of a lane holds a value, or a blank. A blank changes nothing, so a lane can be just a few points.
- A lane with **glide** slides to each value over its step. Without glide it jumps (smoothly enough not to click).

### Running a motion

Each track chooses the motion it runs **in each pattern**:

- in [Project](04-project.md): go into the pattern, then the track, and set **MOTION** (**A+◀▶** on the handheld);
- or with the **M** step effect: M01 to M32 switches the track to that motion from that step, starting from the motion's first step. **M00** stops it.

The motion is locked to the pattern. A shorter motion loops: a 12-step motion over a 16-step pattern drifts against it.

It moves notes already sounding, held and slid ones too. It only moves instruments of its own engine on that track. A step's own effect (T, L…) wins over the motion on that step.

In the pattern, the M effect shows its motion's number (M 03) or OFF, and the info line names it. The jam's clips run their patterns' motions. Copying a pattern copies its motions.

### Making and editing a motion (handheld)

<!-- SCREENSHOT: handheld motion editor, an 03 motion with cutoff, env mod and resonance lanes, playing (green arrow) -->

In the Instrument area, go to the instrument's **MOTION** row and press **A**. A list shows the motions for its engine.

| Button | Does |
|---|---|
| **▲▼** | Choose |
| **A** | Open it. **+ New motion** makes one. |
| **B+A** twice | Delete it |
| **X** | Hear the instrument |
| **B** | Close |

In the editor:

- The top line is **NAME** (**A** names it) and **LENGTH** (**A+◀▶**; **A+▲▼** by 4).
- Under it are the four lanes' headings. **A+◀▶** picks what the lane moves. **A** turns its glide on or off (shown as **~**). **B+A** clears the lane.
- Then a row for each step. **A** on a blank step writes the value the lane is already at. **A+◀▶** changes it by 1 and **A+▲▼** by 10. **B+A** blanks it.

While the pattern plays, a green arrow shows the step.

## Instrument effects

Every instrument has its own effects, which apply to every note it plays.

| Effect | Settings |
|---|---|
| **Filter** | Off, low-pass (softens the highs) or high-pass (removes the lows), and **Cutoff** (0–100). Two-pole, no resonance. |
| **Drive** | **Amount** (0 is off) and **Type**: **Soft** (warm, like tape), **Hard** (clipped, gritty), **Fold** (peaks fold back, metallic) or **Crush** (fewer bits, a lower sample rate) |
| **EQ** | **Low** (below 120 Hz), **Mid** (at a frequency from 200 Hz to 8 kHz) and **High** (above 8 kHz), each ±12 dB |
| **Delay send** | How much goes to the shared delay |
| **Reverb send** | How much goes to the shared reverb |
| **Level** | See [Instrument](06-instrument.md#level-and-matching) |

Soft, Hard and Fold drive keep about the same level as you turn them up, so they get dirtier rather than louder. Each note is driven on its own, so a chord stays clear.

**On the handheld**, these are rows in the instrument's settings. The EQ is one row, showing its bands (`L+3 M-2 H0`, or `FLAT`). **A** opens a box:

| Button | Does |
|---|---|
| **▲▼** | Choose LOW, MID, MID AT or HIGH |
| **A+◀▶** | Change it (**A+▲▼** by 6 dB, or by 10 for MID AT) |
| **B+A** | Make it flat |
| **X** | Hear it |
| **B** | Close |

**On the Mac**, they're in the instrument's **Effects** section (**⌘E**).

Step effects (L, H, D, R) override the instrument's settings for one note.

## Track effects

Every track has two effect slots, **FX 1** and **FX 2**. They act on everything the track plays, whatever the instrument, in every pattern.

They come after each instrument's own filter, drive and EQ, and before the track's level and pan. The sends to the shared delay and reverb are taken before them, so a chorused pad goes into the reverb plain.

| Effect | Settings |
|---|---|
| **Chorus** | Rate (0.05–10 Hz), depth, mix |
| **Flanger** | Rate, depth, feedback |
| **Phaser** | Rate, depth, feedback |
| **Tremolo** | Rate (in time: 1/32 to a bar), depth, shape (sine to square) |
| **Auto-pan** | Rate (in time), depth, shape |
| **Delay** | Time (in time: 1/32 to a bar), feedback, mix |
| **Drive** | Amount, type (soft, hard, fold, crush), mix |
| **Filter** | Type (low-, band- or high-pass), cutoff, resonance |

| | Handheld | Mac |
|---|---|---|
| Find them | Project → a pattern → a track → **FX 1** / **FX 2** | Project area, under the chosen track, or **⇧⌘T** |
| Move between the effect and its settings | **◀▶** | |
| Change | **A+◀▶** (**A+▲▼** by 10) | |
| Turn the slot off | **B+A** | |

A new effect starts at sensible settings. On the handheld, each slot in use costs a little of the [voice budget](13-practicalities.md#the-voice-budget-on-the-handheld).

Next: [Practicalities](13-practicalities.md).
