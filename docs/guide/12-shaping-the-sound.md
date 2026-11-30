# 12. Shaping the sound

There are five ways to change a sound as the music plays. They work at different scales:

| Tool | Belongs to | Changes |
|---|---|---|
| **Step effects** | One step in a pattern | One thing, on that step |
| **Shapes** | An instrument (or one note, with S) | Every note it plays, as the note goes on |
| **Motions** | The project, run by a track in a pattern | Up to four controls, step by step through the bar |
| **Instrument effects** | An instrument | Filter, drive, EQ and sends, all the time |
| **Track effects** | A track | Everything the track plays, in every pattern |

The order the sound goes through:

```
note → instrument (with its shape and motion) → filter → drive → EQ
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

On the handheld, **A+◀▶** steps through the effects in the order of this table. The Mac shows each effect as a short name (PAN, LPF, ACD and so on) in place of the letter.

| Letter | Effect | Value | Notes |
|---|---|---|---|
| **P** | Pan | 000 left, 050 centre, 100 right | |
| **O** | Sample offset | 000–099% | Starts the sample part-way in |
| **C** | Chance | 000–100% | How likely the note is to play |
| **L** | Low-pass cutoff | 000–100 (30 Hz to 18 kHz) | |
| **H** | High-pass cutoff | 000–100 | |
| **D** | Delay send | 000–100% | 000 keeps one note dry |
| **T** | Timbre | 000–100 | Synths: moves the engine's first tone control. See [Synths](11-synths.md). |
| **B** | Colour / Morph | 000–100 | Synths: moves the second tone control |
| **K** | Pitch | −24 to +24 semitones | This step only. On the Mac, **⌘K** sets it from any field. |
| **R** | Reverb send | 000–100% | Throw one snare into the reverb |
| **Q** | Chord | A chord shape (see below) | |
| **A** | Accent / slide | ACC, SLD, BTH | BSS, 03 and Mono only. See [Synths](11-synths.md#bass-bss-03-and-ockm-mono). |
| **M** | Motion | M01–M32, or OFF (00) | Switches the track's motion from this step. See [Motion](#motion). |
| **S** | Shape | S01–S13, or OFF (00) | Gives this note its own shape. See [The S effect](#the-s-effect-a-shape-for-one-note). |

**On a step with a note**, the effect applies to that note.

**On an empty step**, P, L, H, D, R, T and B change the note that's already playing in that column, without playing it again. That's how you sweep a filter over a long sound. The change stays until another step changes it or the note ends. **M** works on an empty step too.

**O** (offset), **C** (chance), **K** (pitch), **Q** (chord), **A** (accent / slide) and **S** (shape) need a note on the step.

### Chords (Q)

One note plays a whole chord in one note column. The value picks the shape:

| Value | Chord | Value | Chord |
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

The Mac shows the chord's name in the value (MI7). The handheld shows it after the Q (QMI7) and spells out the notes on the info line.

Each chord note is quieter, so a chord is about as loud as one note. The next note, an OFF or clearing the step ends the whole chord. A chord uses a voice for each note, up to four.

## Shapes

A **shape** gives each note a little movement of its own, from the moment it starts: an **arpeggio**, a **trance gate**, a **pitch drop**, a **wobble**. Each instrument can have one, and every note it plays gets it. Each note runs its own copy, from the top, for as long as it sounds (to its OFF or the next note in its column).

A shape belongs to the note. A [motion](#motion) belongs to the bar.

<!-- SCREENSHOT: handheld instrument settings, the SHAPE row on ARP MINOR -->

### Picking a ready-made shape

The quickest way is the **SHAPE** row in the instrument's settings. **A+◀▶** (**⌥← →** on the Mac) steps through the shapes by name: **OFF**, then the ready-made ones. If you've changed a shape's rows, it shows **CUSTOM**, with its length and speed.

| No. | Shape | What it does | Speed |
|---|---|---|---|
| 01 | **Arp major** | Root, major 3rd, 5th, looping | 1/32 |
| 02 | **Arp minor** | Root, minor 3rd, 5th, looping | 1/32 |
| 03 | **Arp 7th** | Root, 3rd, 5th, 7th, looping | 1/32 |
| 04 | **Arp minor 7th** | Root, minor 3rd, 5th, 7th, looping | 1/32 |
| 05 | **Arp up and down** | Root, 3rd, 5th, octave, 5th, 3rd, looping | 1/32 |
| 06 | **Octaves** | Root and the octave above, looping | 1/32 |
| 07 | **Gate 1/16** | On, off, looping | 1/16 |
| 08 | **Gate 1/32** | On, off, looping | 1/32 |
| 09 | **Gate stab** | On for one sixteenth, off for three | 1/16 |
| 10 | **Gate trance** | An eight-step on-off pattern | 1/16 |
| 11 | **Pitch drop** | Falls from an octave above to the note, then stays | 1/64 |
| 12 | **Wobble** | The low-pass filter opens and closes, looping | 1/32 |
| 13 | **Auto-pan** | Left, centre, right, centre, looping | 1/16 |

The number is the one the **S** step effect uses.

The note sets an arp's root and the shape its intervals: A-3 with Arp minor plays A, C, E, A, C, E…

- On samples, Braids, Plaits, BSS, 03 and Mono, an arp moves the one sounding note's pitch. So it suits sounds that sustain (pads, saws, long samples). On a pluck, the later notes play on its fading tail.
- The keys, FM Kit and Rings take their pitch when they're struck, so each arp note strikes them again, like a hardware arpeggiator.
- On a [MIDI out](11-synths.md#midi-out-a-synth-over-usb-handheld) instrument, an arp plays the synth one note at a time, and a gate turns the note off and on.

### The S effect: a shape for one note

**S** on a step gives that one note a shape of its own, whatever the instrument's shape is. The value is the shape's number from the table above: **S02** plays that note as Arp minor, **S07** gates it at 1/16.

**S00** (shown as OFF) plays the note with no shape at all, even if the instrument has one.

S takes the ready-made shapes as they are, not your own changes to the instrument's rows. A step without S plays the instrument's own shape, if it has one.

On the handheld the step shows **S 02**, and the info line names the shape (SHAPE ARP MINOR, THIS NOTE). On the Mac it shows **SHP** and **S02**.

### Editing a shape's rows

Underneath, a shape is a short list of up to 16 rows, like a small pattern.

<!-- SCREENSHOT: handheld Shape page, Arp minor: TSP 0 3 7 looping at 1/32, PRESET ARP MINOR at the top right -->
<!-- SCREENSHOT: Mac Shape page on the Instrument screen, the same arpeggio -->

Each row has:

- **TSP**: transpose, in semitones from the note (±48);
- **VOL**: volume, 0 to 100;
- two **effect columns**, which take the step effects P, O, L, H, D, T, B, K and R. Not C, Q, A, M or S, since a shape changes a note that's already playing. K adds to TSP. O jumps a sample to that point, for stutters.

The line at the top:

- **ON** or **SHAPE OFF**.
- **SPEED**: how fast it moves to the next row, as a note length in time with the tempo: 1/64, 1/48, 1/32, 1/24, 1/16, 1/12, 1/8 or 1/4.
- **LENGTH**: how many rows it uses. Rows past the length are hidden but kept.
- **LOOP FROM**: the row it goes back to after the last one (marked **>**), or **LOOP OFF** to stay on the last row.
- **PRESET**, at the top right: the ready-made shape it is, or **-** once you've changed it. Change it to fill the rows with another ready-made shape, to tweak from there.

| | Handheld | Mac |
|---|---|---|
| Open it | **A** on SHAPE in the instrument's settings | **Return** on SHAPE, or **⌘T** |
| Move | **D-pad** | **Arrows** |
| Change by 1 / by 10 (an octave for TSP, 4 rows for LENGTH and LOOP) | **A+◀▶ / A+▲▼** | **⌥← → / ⌥↑↓** |
| Turn it on or off | **A** on ON. Editing a row turns it on too. | **Return** on ON |
| Clear a field | **B+A** | **Delete** |
| Hear it | **X** | **X**, or play the computer keys |
| Previous / next instrument | **L1 / R1** | **[ / ]** |
| Back | **B** | **Escape** |

Some starting points of your own:

| Sound | Shape |
|---|---|
| Stutter (samples) | One row with O 000, LENGTH 01, looping at 1/32 |
| Fifths | TSP 0, 7, looping |
| Slow fade-in | VOL 0, 25, 50, 75, 100, Loop off, at 1/8 |
| Kick drop | K falling over the first few rows, Loop off |

## Motion

A **motion** moves up to four of an instrument's controls, step by step, in time with the pattern. Sixteen steps of cutoff, env mod and resonance under an acid line, for example.

**Shapes and motions are different.** A shape belongs to each note and starts again with every note. A motion belongs to the bar: step 5 of the pattern is step 5 of the motion, whatever the notes are doing.

### How motions work

- A project holds up to 32 motions, **M01** to **M32**. Each has a name and a length of 1 to 64 steps.
- A motion is made for one **engine** (03, BSS, Plaits, samples…). It moves any instrument of that engine, so two 03s with different sounds can share one. A motion made for samples moves any sample instrument.
- It has four **lanes**. Each lane moves one control.
- Each step of a lane holds a value, or a blank (**---**). A blank changes nothing, so a lane can be just a few points.
- A lane with **glide** slides to each new value over its step. Without glide it jumps (smoothly enough not to click).

What a lane can move depends on the engine:

| Engine | Its own controls |
|---|---|
| BSS, 03, Mono, FM Kit, the keys | Any of the controls in its editor, gate and the switches included |
| Braids | Timbre, Colour |
| Plaits | Timbre, Colour (Morph), Harmonics |
| Rings | Timbre (Brightness), Colour (Damping), Harmonics (Structure), Position |
| Samples | None of their own |

Every engine can also move **Low-pass**, **High-pass**, **Pan**, **Delay send**, **Reverb send** and **Volume**.

### Running a motion

Each track chooses the motion it runs **in each pattern**:

- in [Project](04-project.md#tracks): go into the pattern, then the track, and set **MOTION** (**A+◀▶** on the handheld, **⌥← →** on the Mac). It offers every motion in the project. **A** (**Return**) on the row opens the motion's editor;
- or with the **M** step effect: M01 to M32 switches the track to that motion from that step, starting from the motion's first step. **M00** (OFF) stops it.

The motion is locked to the pattern. A shorter motion loops: a 12-step motion over a 16-step pattern drifts against it. When the pattern starts again, the track goes back to its MOTION setting, so an M step's switch lasts to the end of the pattern.

It moves notes already sounding, held and slid ones too. It only moves instruments of its own engine on that track. A step's own effect (T, L…) wins over the motion on that step.

In the pattern, the M effect shows its motion's number (M 03 on the handheld, M03 on the Mac) or OFF, and the info line names it. The jam's clips run their patterns' motions. Copying a pattern copies its motions.

### Making and editing a motion

![The motion editor on the handheld: M01 moves the cutoff (gliding) and the resonance of an 03](../images/handheld-motion.png)
*The motion editor on the handheld: M01 moves the cutoff (gliding) and the resonance of an 03.*
<!-- SCREENSHOT: handheld motion list over the instrument settings, two 03 motions and + New motion -->

In the Instrument area, go to the instrument's **MOTION** row. It shows how many motions there are for its engine. Open it for the list:

| | Handheld | Mac |
|---|---|---|
| Open the list | **A** on MOTION | **Return** on MOTION |
| Choose | **▲▼** | **↑↓** |
| Open one. **+ New motion** makes one for this engine. | **A** | **Return** |
| Delete it | **B+A** twice | **Delete** twice |
| Hear the instrument | **X** | **X** |
| Close | **B** | **Escape** |

Deleting a motion takes it off every track that ran it. M steps that named it do nothing.

The editor has three parts, top to bottom:

- **NAME** and **LENGTH**.
- The four lanes' headings: what each lane moves, with **~** after it when it glides.
- A row for each step, with the step's value in each lane, or **---**. While the pattern plays, a green arrow shows the step.

A new motion starts with its first lane on the engine's main control (the cutoff on BSS and 03, Timbre on Braids and Plaits, the low-pass filter on samples).

| | Handheld | Mac |
|---|---|---|
| Move | **D-pad** | **Arrows** |
| Name it | **A** on NAME | **Return** on NAME |
| Length | **A+◀▶** on LENGTH (**A+▲▼** by 4) | **⌥← →** (**⌥↑↓** by 4) |
| Pick what a lane moves | **A+◀▶** on its heading | **⌥← →** on its heading |
| Glide on or off | **A** on its heading | **Return** on its heading |
| Clear a lane | **B+A** on its heading | **Delete** on its heading |
| Write a value on a blank step | **A**: it writes the value the lane is already at | **Return** |
| Change a value by 1 / by 10 | **A+◀▶ / A+▲▼** | **⌥← → / ⌥↑↓** |
| Blank a step | **B+A** | **Delete** |
| Hear the instrument | **X** | **X** |
| Back to the list | **B** | **Escape** |

A switch (the 03's wave, a gate length) shows its setting's name and changes a position at a time. A control with a small range, like a switch, moves by 1 even with **A+▲▼**.

## Instrument effects

Every instrument has its own effects, which apply to every note it plays.

| Effect | Settings |
|---|---|
| **Filter** | Off, low-pass (softens the highs) or high-pass (removes the lows), and **Cutoff** (0–100). Two-pole, no resonance. |
| **Drive** | **Amount** (0 is off) and **Drive type**: **Soft** (warm, like tape), **Hard** (clipped, gritty), **Fold** (peaks fold back, metallic) or **Crush** (fewer bits, a lower sample rate) |
| **EQ** | **Low** (below 120 Hz), **Mid** (at a frequency from 200 Hz to 8 kHz, set by **MID AT**) and **High** (above 8 kHz), each ±12 dB |
| **Delay send** | How much goes to the shared delay |
| **Reverb send** | How much goes to the shared reverb |
| **Level** | See [Instrument](06-instrument.md#level-and-matching) |

Soft, Hard and Fold drive keep about the same level as you turn them up, so they get dirtier rather than louder. Each note is driven on its own, so a chord stays clear.

They're rows in the instrument's settings on both devices: **FILTER**, **CUTOFF**, **DRIVE**, **DRIVE TYPE**, **EQ**, **DELAY SEND** and **REVERB SEND**. Change them with **A+◀▶** (**A+▲▼** by 10) on the handheld, or **⌥← →** (**⌥↑↓** by 10) on the Mac. On the Mac, **⌘E** jumps to the FILTER row.

The EQ is one row, showing its bands (`L+3 M-2 H0`, or `FLAT`).

<!-- SCREENSHOT: handheld EQ box open over the instrument settings -->

**On the handheld**, **A** on EQ opens a box:

| Button | Does |
|---|---|
| **▲▼** | Choose LOW, MID, MID AT or HIGH |
| **A+◀▶** | Change it (**A+▲▼** by 6 dB, or by 10 for MID AT) |
| **B+A** | Make it flat |
| **X** | Hear it |
| **B** | Close |

**On the Mac**, **Return** on EQ opens the four bands as rows under it (LOW, MID, MID AT and HIGH). **⌥← →** changes them, **⌥↑↓** by 6 dB (by 10 for MID AT). **Return** on EQ closes them again.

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
| Find them | Project → a pattern → a track → **FX 1** / **FX 2** | The same, or **⇧⌘T** |
| Move between the effect and its settings | **◀▶** | **← →** |
| Change | **A+◀▶** (**A+▲▼** by 10) | **⌥← →** (**⌥↑↓** by 10) |
| Turn the slot off | **B+A** | **Delete** |

A new effect starts at sensible settings. On the handheld, each slot in use costs a little of the [voice budget](13-practicalities.md#the-voice-budget-on-the-handheld).

Next: [Practicalities](13-practicalities.md).
