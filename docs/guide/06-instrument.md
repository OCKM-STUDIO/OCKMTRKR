# 6. Instrument

**Instrument** is where you choose and shape sounds. The project has 48 instrument slots. Each holds a sample, a synth, or nothing.

This chapter is about the screen itself. The sounds have chapters of their own: [Samples](10-samples.md), [Synths](11-synths.md), and [Shaping the sound](12-shaping-the-sound.md) for tables, motion and effects.

## What's on screen

**The instrument list** is on the left: 01 to 48, each with a letter for its type and its name.

| Letter | Type |
|---|---|
| **S** | Sample |
| **#** | Sample played as slices |
| **P** | Plaits |
| **B** | Braids |
| **R** | Rings |
| **b** | BSS (soft bass) |
| **3** | 03 (acid bass) |
| **M** | OCKM Mono (basses and leads) |
| **F** | FM Kit (drums) |
| **K** | Keys (Rhodes, organ, piano, stab, hard stab) |

<!-- CHECK: are these letters shown on the Mac's list too, or only the handheld? -->

**The instrument's settings** are on the right.

On the handheld, the settings are one list of rows:

| Row | What it is |
|---|---|
| **TYPE** | Sample, or which synth |
| **SAMPLE** or **MODEL** | The sound. **A** opens the sample editor or the synth editor. |
| **LEVEL** | Its loudness, in dB. **A** matches it to the others. |
| **TABLE** | Its table. **A** edits it, **A+◀▶** turns it on or off. |
| **MOTION** | The motions for this instrument's engine. **A** opens the list. |
| **KEYS**, **ROOT**, **PITCH**, **FINE**, **ONE-SHOT** | Samples only. See [Samples](10-samples.md). |
| **FILTER**, **CUTOFF** | Low-pass or high-pass, and where |
| **DRIVE**, **DRIVE TYPE** | Distortion after the filter |
| **EQ** | Three bands. **A** opens them in a box. |
| **DELAY SEND**, **REVERB SEND** | How much goes to the shared delay and reverb |

On the Mac, the right-hand side shows one section at a time:

| Section | Shortcut | What it is |
|---|---|---|
| **Sound** | **⇧⌘S** | The synth page: engine, model, presets and controls. Or **Create synth** for an empty or sample slot. |
| **Effects** | **⌘E** | Filter, delay send, level, drive, EQ, reverb send |
| **Table** | **⌘T** | The instrument's table |
| **Motion** | | The motions. On the Mac you can see and play them, but not edit them yet. |

**Edit Sample…** (**⇧⌘E**) opens the sample editor over the window. **Library…** (**⌘B**) opens the sample library.

<!-- SCREENSHOT: handheld Instrument, list on the left, a sample's settings on the right -->
<!-- SCREENSHOT: Mac Instrument area, an 03 showing its Sound section -->

## Choosing an instrument

| | Handheld | Mac |
|---|---|---|
| Choose an instrument | **▲▼** in the list | Click it in the list |
| Move to its settings | **▶** | Click |
| Back to the list | **◀** | |
| Previous / next instrument | **L1 / R1** (**B+▲▼** jumps 16) | |
| Hear it | **X** (on a synth, it plays while you hold X) | **⌘P** while the synth shows, or play the keyboard |
| Copy an instrument | **Y+A** | |
| Paste it into this slot | **Y+B** | |
| Empty the slot | **B+A** | |

## Putting a sound in a slot

**On the handheld**, press **A** on an instrument in the list. A short menu asks what goes there:

- **Edit**: open the sound that's already there.
- **Sample…**: browse your samples.
- **Synth…**: Plaits, Braids or Rings.
- **Bass…**: BSS, 03 or Mono.
- **Drums…**: FM Kit.
- **Keys…**: Rhodes, organ, piano, stab or hard stab.
- **Empty**: clear the slot.

A family opens to its engines, and an engine to its presets. **B** goes back up a level.

**On the Mac**, choose the slot, then:

- for a sample, open the **Library** (**⌘B**), choose a sound and **Assign to slot**, or drag an audio file onto a step in the pattern;
- for a synth, open **Sound** (**⇧⌘S**) and choose **Create synth in this slot**, then an engine and a model.

## Level and matching

Every instrument has a **Level**, from −24 to +12 dB. When you load a sample or a synth preset, OCKM TRKR measures how loud it sounds and sets the level so new sounds start out even. This is called **matching**.

To match again, press **A** on LEVEL on the handheld, or use **Match** on the Mac. Then set it by ear.

Previews play at the matched level, so what you hear while choosing is what a step plays.

Next: [Mixer](07-mixer.md).
