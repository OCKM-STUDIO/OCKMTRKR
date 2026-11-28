# 11. Synths

OCKM TRKR has a set of built-in synths. They come in four families:

| Family | Engines | Good for |
|---|---|---|
| **Synth** | Plaits, Braids, Rings | Everything: leads, pads, plucks, bells, drums, noise |
| **Bass** | BSS, 03, OCKM Mono | Bass lines and mono leads, with accent and slide |
| **Drums** | FM Kit | Kicks, snares, claps, hats, toms, percussion |
| **Keys** | Rhodes, organ, piano, stab, hard stab | House and dub chords |

Plaits, Braids and Rings are Mutable Instruments' modules, from Emilie Gillet's open-source code. BSS, 03, Mono, FM Kit and the keys come from OCKM's own instruments and sound the same as the apps and plugins.

## Making a synth instrument

**On the handheld**, press **A** on an instrument in the list, choose a family (**Synth…**, **Bass…**, **Drums…** or **Keys…**), then an engine. A family with one engine goes straight to its presets.

**On the Mac**, open the instrument's **Sound** section (**⇧⌘S**) and choose **Create synth in this slot**, or pick a page and use it:

| Page | Show it | Use it in this slot |
|---|---|---|
| Braids | **⌥⌘4** | **⇧⌥⌘4** |
| Plaits | **⌥⌘5** | **⇧⌥⌘5** |
| Rings | **⌥⌘6** | **⇧⌥⌘6** |
| BSS | **⌥⌘7** | **⇧⌥⌘7** |
| 03 | **⌥⌘8** | **⇧⌥⌘8** |
| FM Kit | **⌥⌘9** | **⇧⌥⌘9** |
| Mono and the keys | The page menu | |

Looking at a page doesn't change the slot. Only choosing a model or a preset does.

## The synth editor

<!-- SCREENSHOT: handheld synth editor, an 03 on its MAIN page -->
<!-- SCREENSHOT: handheld preset list open over the synth editor -->
<!-- SCREENSHOT: Mac Sound section, Plaits page, with the Category and Model menus -->

| | Handheld | Mac |
|---|---|---|
| Open it | **A** on MODEL in the instrument's settings | **Sound** (**⇧⌘S**) |
| Move between controls | **▲▼** | **Tab / ⇧Tab** |
| Change by 1 / by 10 | **A+◀▶ / A+▲▼** | **Arrows / ⇧+arrows** |
| Reset a control | **B+A** | |
| Turn the page (BSS, 03, Mono, FM Kit, keys) | **◀▶** | All controls on one page |
| Hear it | Hold **X**: it plays while you hold it | **⌘P**, or play a key |
| Previous / next instrument | **L1 / R1** | |
| Back | **B** | **Escape** |

### Presets

Every engine has built-in presets.

**On the handheld**, the top row is the preset. **A+◀▶** steps to the next one. **A** opens the list:

| Button | Does |
|---|---|
| **▲▼** | Choose, and hear it |
| **B+▲▼** | Jump a group |
| **X** | Play |
| **A** | Keep it |
| **B** | Cancel, and put your sound back |

**On the Mac**, use the **Presets** menu (**⌥⌘3** focuses it). Your own presets come first, then the built-in ones.

- **⇧⌘P** saves the sound as a preset. Presets are kept across projects.
- Changing a recalled preset marks it **(edited)**. The saved one doesn't change until you save again.
- **⇧⌘F** stars a model as a favourite. The **Favourites** category shows them.
- Projects keep their own copy of every sound, so they play the same without your presets.

<!-- CHECK: saving your own presets — Mac only? And not yet for BSS and 03 (README). Is it there for Mono, FM Kit and keys? -->

## Plaits, Braids and Rings

These three play any note at its true pitch. For their drum models, the note tunes the drum.

They share an envelope: **Attack**, **Decay** and **Release** (2 ms to 5 seconds) and **Sustain**. Percussion models have their own decay, which the envelope can't lengthen.

### Plaits

24 models, from Analog VCF to the hi-hat. Its tone controls are **Harmonics**, **Timbre** and **Morph**. The T step effect moves Timbre and B moves Morph.

### Braids

47 models, grouped into categories: Classic synths, FM & metallic, Wavetables & digital, Voices & formants, Plucked strings & wind, Drums & percussion, and Noise & textures. Its tone controls are **Timbre** and **Colour**, and each model explains what they do under its sliders. T moves Timbre and B moves Colour.

On the Mac, **⌥⌘1** focuses Category and **⌥⌘2** Model.

### Rings

A resonator: each note strikes or plucks it. Six models: Modal resonator, Sympathetic strings, String, FM voice, Sympathetic strings in key, and String and reverb. Its controls are **Structure**, **Brightness**, **Damping** and **Position**. T moves Brightness and B moves Damping.

A new note on the same column lets the last one ring out over its release instead of cutting it.

## Bass: BSS, 03 and OCKM Mono

These are **mono**: one note at a time on each track. A new note takes over from the one sounding, which is what lets them slide. Their own envelopes shape the sound. A chord (Q) plays just its root.

They take the **A** step effect (shown as ACD on the Mac):

| Value | Means |
|---|---|
| **ACC** | Accent |
| **SLD** | Slide from the note before, without a new attack |
| **BTH** | Both |

A slide after an OFF glides in from where the last note was.

### BSS: soft bass

Sixteen controls on four pages:

| Page | Controls |
|---|---|
| MAIN | Cutoff, decay, resonance, env amount |
| TONE | Sub (an octave below), saw, detune, tone |
| AMP | Attack, sustain, release, velocity to filter |
| MORE | Glide (the slide time), drive, swarm, gate |

19 presets. **T** moves the cutoff and **B** the env amount.

### 03: acid bass

| Page | Controls |
|---|---|
| MAIN | Cutoff, resonance, env mod, decay |
| MORE | Accent, slide time, grit, wave |
| NOTE | Gate |

**Grit** goes from drive to overdrive to a muffler, with the level kept even. 17 presets. **T** moves the cutoff and **B** the env mod. For the echo of the original app, send it to the shared delay.

### Gate (BSS and 03)

**Gate** is how long a note from the pattern lasts before it lets go: 1, 2, 4, 8 or 16 steps, or **Hold** (until the next note or an OFF). It starts at 1 step, like a 303, so a lone note doesn't drone. A note followed by a slide holds on until the slide, however far away. A note you play live lasts as long as you hold it.

**T** and **B** also work on empty steps under a held or sliding note, and in tables, so you can sweep the filter during a note.

### OCKM Mono: basses and leads

Ten engines in one instrument. **Engine** chooses one:

- **Basses:** FM bass, wide bass (a reese), donk, raw bass, pulse bass.
- **Leads:** DX lead, sync lead, analogue lead, supersaw, raw lead.

Each engine has three knobs of its own, named on screen, then **Decay** and **Level**. A note lets go by itself, so Decay is how long it sounds. **T** and **B** move the first two knobs. 30 presets, three for each engine.

## Drums: FM Kit

Eight FM drums: kick, snare, clap, closed hat, open hat, low tom, high tom and perc.

**An FM Kit instrument is one drum.** So a beat uses an instrument for each drum, as it would with samples. The 64 presets are eight kits (Init, Deep House, Warehouse, Minimal, Industrial, Rumble, Lo-Fi House, Acid Partner), with one preset for each drum.

| Page | Controls |
|---|---|
| MAIN | Drum, tune, decay, tone |
| MORE | Morph, drive, level |
| FEEL | Variation, velocity to morph |

- **C-4** plays the drum as set. Other notes tune it up or down.
- A hit rings out on its own. A new hit in the same note column cuts the last one; hits on different tracks or columns overlap. OFF cuts it short.
- **T** moves Tone and **B** moves Morph, on the hit's step.

## Keys

Five keyboard sounds. Each has four knobs (MAIN) and a level (MORE), and three or four presets.

| Keys | What it is | T moves | B moves |
|---|---|---|---|
| **Rhodes** | FM electric piano, with tine, bark and tremolo | Tone | Bark |
| **Organ** | Sine drawbars, a click and a sub | Drawbars | Click |
| **Piano** | The house piano | Brightness | Octave |
| **Stab** | Four detuned saws, from a dub stab to a slow pad | Brightness | Detune |
| **Hard stab** | Wide saws through a driven filter | Cutoff | Resonance |

Every note rings out on its own. A new note in the same column cuts the last one. For chords, use a note in each note column, or the **Q** effect.

Next: [Shaping the sound](12-shaping-the-sound.md).
