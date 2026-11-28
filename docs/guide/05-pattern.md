# 5. Pattern

**Pattern** is where you write music. It shows one pattern: 16 tracks side by side, with time running down the screen.

## What's on screen

Each row is a **step**. The row numbers are down the side. Four steps make a beat.

Each track has one or more **note columns**. A note column has five fields:

| Field | Example | Means |
|---|---|---|
| **Note** | `C-4`, `F#3`, `OFF`, `#03` | The pitch. OFF lets the last note go. #03 is slice 3 of a chopped sample. |
| **Instrument** | `05` | Which of the 48 instruments plays it. |
| **Velocity** | `100` | How hard, 1 to 127. |
| **Effect** | `L` | A step effect: a change for this step. |
| **Value** | `040` | The effect's amount. |

An empty step changes nothing: the last note carries on.

While the pattern plays, a bar moves down to show the playing step.

The info line at the bottom of the handheld's screen explains what's under the cursor: the note and instrument name, or what the effect does.

<!-- SCREENSHOT: handheld Pattern, playing, four tracks with notes, cursor on an effect value -->
<!-- SCREENSHOT: Mac Pattern area, a busy pattern, one track with two note columns -->

## Notes are real pitches

**C-4 is middle C** (MIDI note 60, as on Roland gear; Ableton calls it C3). A note means the same pitch on every instrument. A sample is set to the note it really is, so a bass line written from note names is in key.

## Moving around

| | Handheld | Mac |
|---|---|---|
| Move | **D-pad** | **Arrows** |
| Jump 16 rows, or a track | **B+D-pad** | |
| Next / previous note column | | **Tab / ⇧Tab** |
| Next / previous track | **R2 / L2** | **⌃Tab / ⌃⇧Tab** |
| Next / previous pattern | **R1 / L1** | **⌥⌘→ / ⌥⌘←** |
| Follow the playhead | **SELECT+A** | |

## Writing notes

**On the handheld**, you write with A:

| Buttons | Does |
|---|---|
| **A** on an empty step | Writes a note: the last note and instrument you used. On a chopped sample, it writes the next slice. |
| **A+◀▶** | Changes the value under the cursor by 1 (a note by a semitone) |
| **A+▲▼** | Changes it by 10 (a note by an octave) |
| **B+A** | Clears it. On an empty step, writes OFF. |
| **X** | Plays the note under the cursor |

**On the Mac**, you type:

1. Press **Return** to turn **Write notes** on.
2. In the Note field, play the computer keyboard like a piano: `A W S E D F T G Y H U J K O L P ;`. **Z** and **X** change octave.
3. Or play a MIDI keyboard.
4. **.** writes an OFF.

After each note, the cursor moves down by the **Entry spacing** (0 to 16 rows). **[** and **]** change it. At 0, it stays on the same row.

In the Instrument field, type 01 to 48. In Velocity, type 001 to 127. Type the digits one after another; a pause of a second and a half starts a new number.

While the pattern plays with Write notes on, notes go into the step that's playing.

| | Handheld | Mac |
|---|---|---|
| Change a value by 1 | **A+◀▶** | **⌥← / ⌥→** |
| Change it by 10, or an octave | **A+▲▼** | **⌥↑ / ⌥↓** |
| Clear | **B+A** | **Delete** |
| Hear it | **X** | Play the note key |
| Undo / redo | | **⌘Z / ⇧⌘Z** |

## Chords

There are two ways to play a chord on one track:

- **Note columns.** Give the track up to four note columns (in [Project](04-project.md), or **⌘]** on the Mac). Put a note in each.
- **The chord effect (Q).** One note plays a whole chord shape: major, minor, 7th, the dub-techno minor 11th and more. See [Step effects](12-shaping-the-sound.md#step-effects).

On the Mac, to type a chord across columns: set Entry spacing to 0, write a note, press **Tab**, write the next note, and so on.

## Blocks: copy, cut and paste

| | Handheld | Mac |
|---|---|---|
| Mark a block | Hold **Y** and use the **D-pad** | **⇧+arrows** or **⇧-click** |
| Select the whole track | | **⌘A** |
| Copy | **Y+A** | **⌘C** |
| Cut | **Y+X** | **⌘X** |
| Paste | **Y+B** | **⌘V** |
| Clear the block | **B+A** | **Delete** |
| Transpose the block | **A+◀▶** | **⌥←→** (a semitone), **⌥↑↓** (an octave) |
| Duplicate it just below | | **⌘D** |
| Done | **B** | **Escape** |

On the Mac, copying and pasting is by field. Start the paste in the same kind of field the copy started in. Paste stops at the end of the pattern; it doesn't wrap round.

## Filling a ramp (Mac)

**⌘F** (Fill From/To) writes a smooth ramp of an effect down a block: a filter sweep, a pan from left to right.

1. Select the rows (and tracks) with **⇧+arrows**.
2. Press **⌘F**.
3. Choose low-pass, high-pass, delay send, pan, timbre or colour.
4. Type the **From** and **To** values (0 to 100) and press **Return**.

The fill writes the effect on every row, including empty ones, and leaves the notes alone. A sample needs to be long enough to still be playing as the ramp moves. **⌘Z** undoes the whole fill.

For moving a control across the bar on the handheld, use a [motion](12-shaping-the-sound.md#motion).

## Playing

| | Handheld | Mac |
|---|---|---|
| Play the pattern / stop | **START** | **Space** |
| Play from this row | **B+START** | **⇧Space** |
| Play the song | **SELECT+START** | **⇧⌘Space** |

If a different pattern is playing, **START** on the handheld **cues** this one: it starts when the playing pattern reaches its end. Press START again to cancel. **B+START** switches straight away.

## Pattern length and swing

A pattern is 1 to 64 steps. Set its length in [Project](04-project.md). On the Mac you can also use **⇧⌘L** in the pattern. **⌘G** focuses swing.

Next: [Instrument](06-instrument.md).
