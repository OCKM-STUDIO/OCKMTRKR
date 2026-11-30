# 5. Pattern

**Pattern** is where you write music. It shows one pattern: 16 tracks side by side, with time running down the screen.

## What's on screen

Each row is a **step**. The row numbers are down the side (from 00 on the handheld, from 01 on the Mac). Four steps make a beat, and every fourth row is shaded so you can see the beats.

Each track has one or more **note columns**. A note column has five fields:

| Field | Example | Means |
|---|---|---|
| **Note** | `C-4`, `F#3`, `OFF`, `#03` | The pitch. OFF lets the last note go. #03 is slice 3 of a chopped sample. |
| **Instrument** | `05` | Which of the 48 instruments plays it. |
| **Velocity** | `100` | How hard, 1 to 127. |
| **Effect** | `L` | A [step effect](#step-effects): a change for this step. |
| **Value** | `040` | The effect's amount. |

An empty step changes nothing: the last note carries on.

The track's name (or TRACK 01) is at the top of each column. While the pattern plays, the playing step is marked.

**On the handheld**, a thin meter under each track's title shows how loud it is. The line under the grid shows the pattern's number and name, and which rows you can see. If another pattern is playing, it says so: `EDITING 03 · PLAYING 01`. The info line at the bottom explains what's under the cursor: the note and the instrument's name, the slice, or what the effect does.

**On the Mac**, a line above the grid shows the pattern, its length, the entry spacing, the octave, and whether you're writing notes (**WRITING NOTES** or **AUDITION ONLY**). The effect field shows a short name (PAN, LPF, CHD…) rather than the letter. The bar at the bottom shows where the cursor is, what you can type there, and the main keys.

![The handheld playing the DROP pattern: the bass with an A (acid) step, and chords in three note columns](../images/handheld-pattern.png)
*The handheld playing the DROP pattern: the bass with an A (acid) step, and chords in three note columns.*
![The Pattern area on the Mac, with the CHORDS track in two note columns](../images/mac-pattern.png)
*The Pattern area on the Mac, with the CHORDS track in two note columns.*

## Notes are real pitches

**C-4 is middle C** (MIDI note 60, as on Roland gear; Ableton calls it C3). A note means the same pitch on every instrument. A sample is set to the note it really is, so a bass line written from note names is in key.

## Moving around

| | Handheld | Mac |
|---|---|---|
| Move | **D-pad** | **Arrows**, or click |
| Jump 16 rows | **B+▲▼** | |
| Next / previous note column | | **Tab / ⇧Tab** |
| Next / previous track | **R2 / L2**, or **B+◀▶** | **⌃Tab / ⌃⇧Tab** |
| Next / previous pattern | **R1 / L1** | **⌥⌘→ / ⌥⌘←** |
| Follow the playhead | **SELECT+A** (moving the cursor stops it) | |
| Show every key | **SELECT** | **?** |

On the handheld, **R1** past the last pattern makes a new one.

## Writing notes

**On the handheld**, you write with A:

| Buttons | Does |
|---|---|
| **A** on an empty step | Writes a note: the last note and instrument you used. On a chopped sample, it writes the next slice. |
| **A+◀▶** | Changes the value under the cursor by 1 (a note by a semitone) |
| **A+▲▼** | Changes it by 10 (a note by an octave) |
| **B+A** | Clears it. On an empty note, writes OFF. |
| **X** | Plays the note under the cursor (on an empty step, the note A would write) |

If you've just come from the Instrument area, A writes the instrument you were working on.

**On the Mac**, you type:

1. Press **Return** (or click **Write notes** at the top) to turn writing on. Press it again to turn it off. With it off, the keys only play.
2. In the Note field, play the computer keyboard like a piano: `A W S E D F T G Y H U J K O L P ;`. **Z** and **X** change octave.
3. Or play a MIDI keyboard. Choose it in **Settings** (**⌘,**). The velocity you play is written too.
4. **.** writes an OFF.

A note is written with the current instrument: the one on the step under the cursor, or the one you last chose in the Instrument area.

After each note, the cursor moves down by the **entry spacing** (0 to 16 rows). **[** and **]** change it. At 0, it stays on the same row.

In the Instrument field, type 01 to 48. In Velocity, type 001 to 127. In Value, type the number. Type the digits one after another; a pause of a second and a half starts a new number.

While the pattern plays with writing on, notes go into the step that's playing.

| | Handheld | Mac |
|---|---|---|
| Change a value by 1 | **A+◀▶** | **⌥← / ⌥→** |
| Change it by 10, or an octave | **A+▲▼** | **⌥↑ / ⌥↓** |
| Clear | **B+A** | **Delete** |
| Hear it | **X** | Play the note key |
| Undo / redo | | **⌘Z / ⇧⌘Z** |
| Silence everything | | **Escape**, or **Panic** at the top |

## Step effects

Each note column has one **effect** and one **value** on every step.

| | Handheld | Mac |
|---|---|---|
| Choose an effect | **A+◀▶** in the effect field, in the order below | Type its letter in the effect field |
| Set its value | **A+◀▶** (**A+▲▼** by 10) in the value field | Type it, or **⌥+arrows** |
| Remove it | **B+A** | **Delete** |

| Letter | Mac shows | Effect | Value | What it does |
|---|---|---|---|---|
| **P** | PAN | Pan | 000 left, 050 centre, 100 right | Places the note left or right. |
| **O** | OFF | Sample offset | 000–099% | Starts the sample, or the slice, part-way in. Samples only; needs a note. |
| **C** | CHN | Chance | 000–100% | How likely the note is to play. Needs a note. |
| **L** | LPF | Low-pass cutoff | 000–100 (about 30 Hz to 18 kHz) | Darkens the note. |
| **H** | HPF | High-pass cutoff | 000–100 | Thins the note. |
| **D** | DLY | Delay send | 000–100% | How much goes to the shared delay. 000 keeps one note dry. |
| **T** | TIM | Timbre | 000–100 | Moves a synth's first tone control. Samples ignore it. |
| **B** | COL | Colour / Morph | 000–100 | Moves a synth's second tone control. Samples ignore it. |
| **K** | PIT | Pitch | −24 to +24 semitones | Shifts this step only. On the Mac, **⌘K** sets it from any field; type the semitones, and **−** for down. |
| **R** | REV | Reverb send | 000–100% | How much goes to the shared reverb. Throw one snare into it. |
| **Q** | CHD | Chord | 00–16, a shape (MAJ, MI7…) | One note plays a whole chord. See [Chords](#chords). |
| **A** | ACD | Accent / slide | ACC, SLD or BTH | Accent, slide from the note before, or both. BSS, 03 and Mono only. |
| **M** | MOT | Motion | M01–M32, or OFF (00) | Switches the track to that [motion](12-shaping-the-sound.md#motion) from this step, starting at the motion's first step. OFF stops it. |
| **S** | SHP | Shape | S01–S13, or OFF (00) | Plays this note with a ready-made [shape](12-shaping-the-sound.md#shapes), whatever the instrument's own shape is. OFF plays this note with no shape. |

For T and B, what each synth's tone controls do is in [Synths](11-synths.md).

**On a step with a note**, the effect applies to that note.

**On an empty step**, P, L, H, D, R, T and B change the note that's already playing in that column, without playing it again. That's how you sweep a filter over a long sound. The change stays until another step changes it or the note ends.

A step's own effect wins over the track's motion on that step.

The shapes for **S** are:

| Value | Shape | Value | Shape |
|---|---|---|---|
| 01 | Arp major | 08 | Gate 1/32 |
| 02 | Arp minor | 09 | Gate stab |
| 03 | Arp 7th | 10 | Gate trance |
| 04 | Arp minor 7th | 11 | Pitch drop |
| 05 | Arp up and down | 12 | Wobble |
| 06 | Octaves | 13 | Auto-pan |
| 07 | Gate 1/16 | | |

On the handheld, the info line names the shape under the cursor.

There's more on step effects, chords and shapes in [Shaping the sound](12-shaping-the-sound.md#step-effects).

## Chords

There are two ways to play a chord on one track:

- **Note columns.** Give the track up to four note columns (in [Project](04-project.md#tracks), or **⌘]** and **⌘[** on the Mac). Put a note in each.
- **The chord effect (Q).** One note plays a whole chord shape: major, minor, 7th, the dub-techno minor 11th and more. The handheld spells out the chord's notes on the info line. See [Chords (Q)](12-shaping-the-sound.md#chords-q).

The bass synths (BSS, 03 and Mono) play one note at a time, so on them a Q step plays just its root.

On the Mac, to type a chord across columns: set the entry spacing to 0, write a note, press **Tab**, write the next note, and so on.

## Blocks: copy, cut and paste

| | Handheld | Mac |
|---|---|---|
| Mark a block | Hold **Y** and use the **D-pad** | **⇧+arrows** or **⇧-click** |
| Select the whole track | | **⌘A** |
| Copy | **Y+A** | **⌘C** |
| Cut | **Y+X** | **⌘X** |
| Paste | **Y+B** | **⌘V** |
| Clear the block | **B+A** | **Delete** |
| Transpose the block | **A+◀▶** (a semitone), **A+▲▼** (an octave) | **⌥←→** (a semitone), **⌥↑↓** (an octave), from the Note field |
| Duplicate it just below | | **⌘D** |
| Done | **B** | **Escape** |

On the handheld, Y+A or Y+X with no block marked copies or cuts the one step under the cursor.

On the Mac, copying and pasting is by field. Start the paste in the same kind of field the copy started in. A block's ⌥+arrows change only the kind of field the cursor is in.

On both, a paste starts at the cursor and stops at the end of the pattern; it doesn't wrap round.

## Filling a ramp (Mac)

**⌘F** (Fill From/To) writes a smooth ramp of an effect down a block: a filter sweep, a pan from left to right.

1. Select the rows (and tracks) with **⇧+arrows**.
2. Press **⌘F**.
3. Choose low-pass, high-pass, delay send, pan, timbre, colour or reverb send.
4. Type the **From** and **To** values (0 to 100) and press **Return**.

The fill writes the effect on every row, in every note column of the selected tracks, including rows with no note. It leaves the notes alone. A sample needs to be long enough to still be playing as the ramp moves. **⌘Z** undoes the whole fill.

For moving a control across the bar on either device, use a [motion](12-shaping-the-sound.md#motion).

## Playing

| | Handheld | Mac |
|---|---|---|
| Play the pattern / stop | **START** | **Space** |
| Play from this row | **B+START** | **⇧Space** |
| Play the song | **SELECT+START** | **⇧⌘Space** |

If a different pattern is playing, **START** on the handheld **cues** this one: it starts when the playing pattern reaches its end. The line under the grid shows **CUED**. Press START again to cancel. **B+START** switches straight away. If a [jam](08-jam.md) is playing, START stops it.

On the Mac there's no cueing: **Space** stops, and pressing it again plays this pattern. After you've played the song, Space plays the song again rather than the pattern, until you play a pattern.

## Pattern length and swing

A pattern is 1 to 64 steps. Set its length in [Project](04-project.md#patterns). On the Mac, **⇧⌘L** takes you there. **⌘G** goes to the swing slider at the top of the window.

Next: [Instrument](06-instrument.md).
