# 6. Instrument

**Instrument** is where you choose and shape sounds. The project has 48 instrument slots. Each holds a sample, a synth, or nothing. On the handheld, a slot can also play a synth plugged in over USB MIDI.

This chapter is about the screen itself. The sounds have chapters of their own: [Samples](10-samples.md), [Synths](11-synths.md), and [Shaping the sound](12-shaping-the-sound.md) for shapes, motion and effects.

The Instrument screen looks and works the same on both devices. On the Mac it's the third tab (**⌘3**).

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
| **~** | MIDI out: plays a USB synth (handheld only) |

**The instrument's settings** are on the right, as a list of rows. The row you're on is highlighted, and the line at the bottom of the screen says what it does and which buttons change it.

| Row | What it is |
|---|---|
| **TYPE** | Sample, or which synth. |
| **SAMPLE** or **MODEL** | The sound. On a sample slot, it opens the sample editor (or the samples, if the slot is empty). On a synth slot, it opens the synth's Sound page: its presets and controls. |
| **CHOP** (Mac, samples only) | How many slices the sample is cut into, or NONE. It opens the sample editor. See [Chopping](10-samples.md#chopping). |
| **LEVEL** | Its loudness, in dB. Open it to match it to the others. |
| **SHAPE** | A shape that plays on every note: an arp, a gate, a pitch drop and so on. Change it to pick a ready-made shape by name; open it to edit the rows. |
| **MOTION** | How many motions there are for this instrument's engine. Open it for the list. |
| **KEYS**, **ROOT**, **PITCH**, **FINE**, **ONE-SHOT** | Samples only. See [Samples](10-samples.md). |
| **FILTER**, **CUTOFF** | Off, low-pass or high-pass, and where. |
| **DRIVE**, **DRIVE TYPE** | Distortion after the filter: soft, hard, fold or crush. |
| **EQ** | Three bands. It shows them in short, like `L+3 M-2 H0`, or FLAT. Open it to change them. |
| **DELAY SEND**, **REVERB SEND** | How much goes to the shared delay and reverb. |

Under the rows, the screen says which note **X** (or **A W S E…** on the Mac) plays, and how many steps use this instrument.

A MIDI out slot has only three rows: **TYPE**, **SENDS TO** (its out and channel) and **SHAPE**. It has no sound of its own, so it has no level or effects. See [Synths](11-synths.md).

![The Instrument screen on the handheld: the slots on the left, an 03 bass with a motion on the right](../images/handheld-instrument.png)
*The Instrument screen on the handheld: the slots on the left, an 03 bass with a motion on the right.*
![The Instrument area on the Mac](../images/mac-instrument.png)
*The Instrument area on the Mac.*

## Getting around

| | Handheld | Mac |
|---|---|---|
| Choose an instrument | **▲▼** in the list | **↑↓** in the list, or click it |
| Jump 16 instruments | **B+▲▼** | **⇧↑↓** |
| Move to its settings | **▶** | **→**, or click a row |
| Back to the list | **◀** | **←** |
| Choose a row | **▲▼** | **↑↓** |
| Change the row's value | **A+◀▶** (**A+▲▼** in bigger steps) | **⌥←→** (**⌥↑↓** in bigger steps), or click **‹ ›** beside the value |
| Open the row | **A** | **Return**, or click the row again |
| Previous / next instrument | **L1 / R1** | **[ / ]** |
| Hear it | **X** | Play **A W S E…** on the keyboard |
| Back out | **B** | **Escape** (from the list, it goes to Pattern) |
| Play or stop the pattern | **START** | **Space** |

The bigger steps are 10 for most numbers, 6 dB for LEVEL and the EQ bands, and an octave for ROOT and PITCH.

On the handheld, **X** plays a short note. On a synth's Sound page and in its presets list, it plays for as long as you hold **X**. On the Mac, a note from the keyboard plays for as long as you hold the key.

Coming to Instrument from the Pattern screen opens the instrument under the cursor.

### Copying and emptying (handheld)

| Handheld | Does |
|---|---|
| **Y+A** | Copy this instrument: its sound, settings and effects |
| **Y+B** | Paste it into this slot |
| **B+A** | Empty the slot. Its effects and shape stay. |

The Mac doesn't copy or paste instruments yet. To empty a slot on the Mac, use **Empty** in the "what goes here?" menu.

## Putting a sound in a slot

Press **A** (**Return** on the Mac, or double-click) on an instrument in the list. A short menu asks what goes there:

- **Edit**: open the sound that's already there.
- **Sample…**: choose a sample.
- **Synth…**: Plaits, Braids or Rings.
- **Bass…**: BSS, 03 or Mono.
- **Drums…**: FM Kit.
- **Keys…**: Rhodes, organ, piano, stab or hard stab.
- **MIDI…** (handheld only): play a synth plugged in over USB.
- **Empty**: clear the slot.

**Edit** and **Empty** only appear when the slot already has a sound.

A family opens to its engines, and an engine to its presets. As you move through the presets you hear each one. **A** (**Return**) keeps the one you're on. **B** (**Escape**) goes back up a level; leaving the presets this way puts the slot back as it was.

<!-- SCREENSHOT: handheld "what goes here?" menu, open on Bass… -->

**Sample…** opens the sample browser on the handheld, or the **Library** on the Mac. See [Finding samples](10-samples.md#finding-samples). On the Mac, the Library opens with this slot chosen if it's empty, or the first free slot if not; check **Instrument slot** before you press **Assign to slot**. When it loads, you're back on the Instrument screen on the new sample's **CHOP** row.

You can also change **TYPE** with **A+◀▶** (**⌥←→**). The slot turns straight into that synth, with its plain starting sound, and loses the sample or synth it had. Turning a synth back into **SAMPLE** leaves the slot empty, ready for a sample.

### From the Mac's menus

| Menu item | Shortcut | Goes to |
|---|---|---|
| **Sample Library…** | **⌘B** | The Library |
| **Sample Editor…** | **⇧⌘E** | The sample editor, for a sample slot |
| **Synth…** | **⇧⌘S** | A synth slot's Sound page, or the synths to choose from |
| **Effects…** | **⌘E** | This instrument's FILTER row |
| **Shape…** | **⌘T** | This instrument's shape |

## Samples and chopping

On a sample slot, **SAMPLE** shows the file's name. Open it to trim, chop and tune the sample in the sample editor.

On the Mac, the **CHOP** row sits straight under SAMPLE. It shows how many slices the sample has, and whether the notes play them. **Return** on CHOP opens the sample editor too. On the handheld, the sample editor opens on its **CHOPS** row.

Chopping, slices and the sample editor are in [Samples](10-samples.md#the-sample-editor).

## Synths

On a synth slot, **MODEL** shows its sound. For Plaits, Braids and Rings, **A+◀▶** (**⌥←→**) steps through the models, and **A+▲▼** (**⌥↑↓**) ten at a time. Open it for the synth's Sound page: **PRESET** at the top, then its controls. See [Synths](11-synths.md).

## Shape

**SHAPE** plays a short sequence on every note the instrument plays: an arpeggio, a gate, a pitch drop, a wobble. **A+◀▶** (**⌥←→**) picks one by name:

- Off
- Arp major, Arp minor, Arp 7th, Arp minor 7th, Arp up and down, Octaves
- Gate 1/16, Gate 1/32, Gate stab, Gate trance
- Pitch drop, Wobble, Auto-pan

Open the row to see and edit the shape's rows, like a small pattern. Once you change them, the row shows **CUSTOM** with its length and speed.

The **S** step effect picks another shape for one note. See [Shaping the sound](12-shaping-the-sound.md).

## Motion

**MOTION** shows how many motions the project has for this instrument's engine. Open it for the list. Choose one to edit it, or **+ New motion** to make one. A motion belongs to an engine, so every 03 in the project can use the same 03 motions.

| | Handheld | Mac |
|---|---|---|
| Choose | **▲▼** | **↑↓** |
| Open | **A** | **Return** |
| Delete | **B+A** twice | **⌫** twice |
| Close | **B** | **Escape** |

How motions work, and how to run one on a track, is in [Shaping the sound](12-shaping-the-sound.md).

## EQ

**EQ** has three bands: **LOW** (below 120 Hz), **MID** (around **MID AT**, from 200 Hz to 8 kHz) and **HIGH** (above 8 kHz), each from −12 to +12 dB.

**On the handheld**, **A** on EQ opens a box with the four settings. **▲▼** picks one, **A+◀▶** changes it, **B+A** makes it flat, **X** plays, and **B** closes the box.

**On the Mac**, **Return** on EQ opens the four settings as rows under it. **Return** on EQ again closes them.

<!-- SCREENSHOT: handheld EQ box, MID chosen -->

## Level and matching

Every instrument has a **Level**, from −24 to +12 dB. When you load a sample or a synth preset, OCKM TRKR measures how loud it sounds and sets the level so new sounds start out even. This is called **matching**.

To match again, press **A** (**Return**) on LEVEL. On the handheld, the row says **MATCHED** until you change it by hand. Then set it by ear.

Previews play at the matched level, so what you hear while choosing is what a step plays.

Next: [Mixer](07-mixer.md).
