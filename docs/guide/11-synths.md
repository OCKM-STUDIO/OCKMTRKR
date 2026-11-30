# 11. Synths

OCKM TRKR has a set of built-in synths, and one instrument that plays a synth of your own over MIDI. They come in five families:

| Family | Engines | Good for |
|---|---|---|
| **Synth** | Plaits, Braids, Rings | Everything: leads, pads, plucks, bells, drums, noise |
| **Bass** | BSS, 03, OCKM Mono | Bass lines and mono leads, with accent and slide |
| **Drums** | FM Kit | Kicks, snares, claps, hats, toms, percussion |
| **Keys** | Rhodes, organ, piano, stab, hard stab | House and dub chords |
| **MIDI** | MIDI out (handheld only for now) | A hardware synth plugged in over USB |

Plaits, Braids and Rings are Mutable Instruments' modules, from Emilie Gillet's open-source code. BSS, 03, Mono, FM Kit and the keys come from OCKM's own instruments and sound the same as the apps and plugins.

## Making a synth instrument

Both devices do it the same way, from the Instrument area's "what goes here?" menu:

| | Handheld | Mac |
|---|---|---|
| Open the menu | **A** on a slot in the instrument list | **Return** on a slot in the list (**←** gets you to the list) |
| Choose | **▲▼**, then **A** | **↑↓**, then **Return** |
| Back up a level, or close | **B** | **Escape** |

Choose a family (**Synth…**, **Bass…**, **Drums…** or **Keys…**), then an engine. A family with one engine goes straight to its presets. The slot becomes that engine on its first preset, with the preset list open, so you hear it straight away. **A** (**Return** on the Mac) keeps the one you're on. **B** (**Escape**) puts the slot back as it was and takes you back to the menu.

On the handheld, **MIDI…** is in the same menu. See [MIDI out](#midi-out-a-synth-over-usb-handheld).

There are quicker ways too:

- **TYPE**, the top row of the instrument's settings, changes the slot's engine straight away: **A+◀▶** on the handheld, **⌥← →** on the Mac.
- On the Mac, **⇧⌘S** opens the synth editor for a synth slot, or the menu's synths for any other. In the Instrument area, **⌥⌘4** to **⌥⌘9** put Braids, Plaits, Rings, BSS, 03 or FM Kit in the slot.

In the instrument list, each synth slot is marked with a letter: **P** Plaits, **B** Braids, **R** Rings, **b** BSS, **3** 03, **M** Mono, **F** FM Kit, **K** keys, and **~** MIDI out.

## The synth editor

![The handheld's synth editor: an 03 on its MAIN page](../images/handheld-sound.png)
*The handheld's synth editor: an 03 on its MAIN page.*
<!-- SCREENSHOT: handheld preset list open over the synth editor -->
<!-- SCREENSHOT: Mac synth editor on the Instrument screen, a Plaits with its PRESET, MODEL and tone rows -->

The editor shows the sound's controls as rows with a bar each, and under them what the model and the row you're on do.

| | Handheld | Mac |
|---|---|---|
| Open it | **A** on MODEL in the instrument's settings, or **Edit** in the menu | **Return** on MODEL, or **⇧⌘S** |
| Move between controls | **▲▼** | **↑↓** |
| Change by 1 / by 10 | **A+◀▶ / A+▲▼** | **⌥← → / ⌥↑↓**, or drag a bar |
| Reset a control | **B+A** | **Delete** |
| Turn the page (BSS, 03, Mono, FM Kit, keys) | **◀▶** | **← →** |
| Hear it | Hold **X**: it plays while you hold it | Hold **X**, or play the computer keys |
| Previous / next instrument | **L1 / R1** | **[ / ]** |
| Back | **B** | **Escape** |

The note **X** plays is the preset's own note: a bass preset plays low, a lead higher. Change the model while you hold X and you hear the new one.

### Presets

Every engine has built-in presets. The top row of the editor is **PRESET**.

| | Handheld | Mac |
|---|---|---|
| Next / previous preset | **A+◀▶** | **⌥← →** |
| Jump a group | **A+▲▼** | **⌥↑↓** |
| Open the list | **A** | **Return** |

In the list:

| | Handheld | Mac |
|---|---|---|
| Choose, and hear it | **▲▼** | **↑↓** |
| Jump a group | **B+▲▼** | **⇧↑↓** |
| Play | **X** | **X** |
| Keep it | **A** | **Return** |
| Cancel, and put your sound back | **B** | **Escape** |
| Choose with the mouse | | Click to hear, double-click to keep |

**Init**, at the top of the list, is a blank sound to start from. Each preset sets the level to match the others, so you can swap presets without the volume jumping.

Change a preset as much as you like. The editor shows **edited** beside its name, and the project keeps the sound you made. Projects keep their own copy of every sound, so they play the same on any device.

Saving presets of your own to use in other projects isn't part of the beta. To reuse a sound, copy the instrument: **Y+A** copies it and **Y+B** pastes it into another slot on the handheld.

<!-- CHECK: Mac preset saving. ⇧⌘P still opens "Save preset…" (and the synth page's bottom bar advertises it), but it only saves Braids, Plaits and Rings sounds (a BSS or 03 is saved into the Braids list), and the new preset list on the Instrument screen shows only built-in presets, so a saved one can't be recalled there. The guide now says saving your own presets isn't in the beta. Keep that (and hide ⇧⌘P), or finish it? -->

## Plaits, Braids and Rings

These three play any note at its true pitch. For their drum models, the note tunes the drum.

They share an envelope: **Attack**, **Decay** and **Release** (2 ms to 5 seconds) and **Sustain**. Percussion models have their own decay, which the envelope can't lengthen.

**MODEL** is a row of its own in the instrument's settings as well as in the editor. **A+◀▶** (**⌥← →** on the Mac) steps one model; **A+▲▼** (**⌥↑↓**) steps ten.

### Plaits

24 models, from Analog VCF to the hi-hat. Its tone controls are **Harmonics**, **Timbre** and **Morph**. The T step effect moves Timbre and B moves Morph. 39 presets.

### Braids

47 models: classic analogue shapes, FM and metallic sounds, wavetables, vocal formants, plucked strings and wind, drums and noise. Its tone controls are **Timbre** and **Colour**, and the editor explains what they do on each model. T moves Timbre and B moves Colour. 36 presets.

### Rings

A resonator: each note strikes or plucks it. Six models: Modal resonator, Sympathetic strings, String, FM voice, Sympathetic strings in key, and String and reverb. Its controls are **Structure**, **Brightness**, **Damping** and **Position**. T moves Brightness and B moves Damping. 21 presets.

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
| MORE | Accent, slide time, grit, wave (saw or square) |
| NOTE | Gate |

**Grit** goes from drive to overdrive to a muffler, with the level kept even. 17 presets. **T** moves the cutoff and **B** the env mod. For the echo of the original app, send it to the shared delay.

### Gate (BSS and 03)

**Gate** is how long a note from the pattern lasts before it lets go and its release rings on: **1**, **2**, **4**, **8** or **16 steps**, or **Hold** (until the next note or an OFF). It starts at 1 step, like a 303, so a lone note doesn't drone.

- A note followed by a slide (SLD or BTH) holds on until the slide, however far away, so slid notes always tie.
- A note you play live, on the keys or with **X**, lasts as long as you hold it.
- Projects made before Gate existed open with it at 1 step.

**T** and **B** also work on empty steps under a held or sliding note, and in shapes, so you can sweep the filter during a note.

### OCKM Mono: basses and leads

Ten engines in one instrument. **Engine** chooses one:

- **Basses:** FM bass, wide bass (a reese), donk, raw bass, pulse bass.
- **Leads:** DX lead, sync lead, analogue lead, supersaw, raw lead.

Each engine has three knobs of its own, named on screen, then **Decay** and **Level**. Choosing another engine starts it from its own knobs. A note lets go by itself, so Decay is how long it sounds. **T** and **B** move the first two knobs. 30 presets, three for each engine.

## Drums: FM Kit

Eight FM drums: kick, snare, clap, closed hat, open hat, low tom, high tom and perc.

**An FM Kit instrument is one drum.** So a beat uses an instrument for each drum, as it would with samples. The 64 presets are eight kits (Init, Deep House, Warehouse, Minimal, Industrial, Rumble, Lo-Fi House, Acid Partner), with one preset for each drum.

| Page | Controls |
|---|---|
| MAIN | Drum, tune, decay, tone |
| MORE | Morph, drive, level |
| FEEL | Variation, velocity to morph |

- Choosing another **Drum** starts it from the Init kit's settings for that drum.
- **C-4** plays the drum as set. Other notes tune it up or down.
- A hit rings out on its own. A new hit in the same note column cuts the last one; hits on different tracks or columns overlap. OFF cuts it short.
- **T** moves Tone and **B** moves Morph, on the hit's step.

## Keys

Five keyboard sounds. Each has four knobs (MAIN) and a level in dB (MORE), and three or four presets.

| Keys | What it is | T moves | B moves |
|---|---|---|---|
| **Rhodes** | FM electric piano, with tine, bark and tremolo | Tone | Bark |
| **Organ** | Sine drawbars, a click and a sub | Drawbars | Click |
| **Piano** | The house piano | Brightness | Octave |
| **Stab** | Four detuned saws, from a dub stab to a slow pad | Brightness | Detune |
| **Hard stab** | Wide saws through a driven filter | Cutoff | Resonance |

Every note rings out on its own, for as long as its **Length** knob says. A new note in the same column cuts the last one. For chords, use a note in each note column, or the **Q** effect.

## MIDI out: a synth over USB (handheld)

<!-- SCREENSHOT: handheld synth editor for a MIDI out instrument, OUT and CHANNEL rows and the "Sends to" line naming the device -->

A **MIDI out** instrument makes no sound of its own. Its notes go out over MIDI to a synth plugged into the handheld's USB-C port, with the same timing as everything else. Put it on a track and write notes for it like any other instrument.

To make one, choose **MIDI…** in the "what goes here?" menu. Its "presets" are where its notes go: **Out 1** or **Out 2**, on channel 1, 2, 3 or 10 (the usual drum channel). Pick one, then change it in the editor if you need another:

| Control | Range | What it is |
|---|---|---|
| **Out** | 1 to 4 | Which USB MIDI device. The first one plugged in is out 1; more through a USB hub become 2, 3 and 4, in the order the handheld finds them. |
| **Channel** | 1 to 16 | The MIDI channel the synth listens on |

The instrument's settings show **SENDS TO** with the out, the channel and the device's name, or say nothing is plugged into that out. **A** on that row opens the editor. In the instrument list it's marked **~**.

What works:

- Velocity, chords (**Q**), **K** and shapes. An arp shape plays the synth one note at a time.
- Muting or soloing the track mutes it.
- **X** in the editor plays a note, to check it's connected.

What doesn't: it has no level, filter, drive, EQ, sends or motion, since the sound happens in the other synth. The step effects that change a sound (P, L, H, D, R, T, B) do nothing to it, and its audio isn't in an export. It costs nothing from the [voice budget](13-practicalities.md#the-voice-budget-on-the-handheld).

MIDI clock and MIDI delay are in the handheld's **MENU**. See [Playing a synth over MIDI](13-practicalities.md#playing-a-synth-over-midi-handheld).

MIDI out is handheld only in the beta. The Mac opens and saves projects with MIDI out instruments, but doesn't send MIDI yet, so on the Mac those tracks are silent.

Next: [Shaping the sound](12-shaping-the-sound.md).
