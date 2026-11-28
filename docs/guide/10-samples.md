# 10. Samples

A sample instrument plays an audio file. You can play it at different pitches, like a keyboard, or cut it into slices and play the slices from the pattern.

Samples are not copied into the project. The project remembers where each file is, so keep your samples where they are. (On the handheld, **Export with samples** gathers them up for you: see [Practicalities](13-practicalities.md).)

Samples can be up to 60 seconds long.

## Finding samples

**On the handheld**, samples live in one folder on the SD card, `/userdata/samples`. Put them there over the network share or with a card reader.

In the Instrument area, press **A** on an instrument and choose **Sample…**.

| Button | Does |
|---|---|
| **▲▼** | Choose |
| **B+▲▼** | Page up or down |
| **X** | Preview |
| **A** | Open a folder, or use the sample |
| **B** | Up a folder |
| Hold **B** | Close |

**On the Mac**, open the **Library** (**⌘B**). It browses `~/Music/SAMPLES_TO_GO`, and you can search and filter by pack, sound type, loop or one-shot, key, tempo, length and character (dark, bright, tonal). Click a row to hear it. Choose an **Instrument slot** and press **Assign to slot**.

- **Choose file…** adds a file from anywhere on your Mac.
- **Favourite** stars a sample; **Favourites only** shows just those.
- You can drag a sample, from the library or the Finder, straight onto a step in the pattern. It goes into a free slot and onto that step.

<!-- CHECK: the Library reads Sample Play's catalogue. Is that something other users will have, or should the guide say less about it? -->

<!-- SCREENSHOT: handheld sample browser, inside a folder, previewing -->
<!-- SCREENSHOT: Mac Library, filtered to kicks -->

## Playing a sample by pitch

By default, a sample plays higher or lower with the note, like a record sped up or slowed down.

| Setting | What it does |
|---|---|
| **Root** | The note the sample really is. When you load a sample, OCKM TRKR detects its pitch and sets Root for you. Drums and noise get C-4, which plays them as recorded. Detection is right about 9 times in 10; if it's an octave out, fix it by hand. On the handheld, **A** on ROOT detects again. |
| **Pitch** and **Fine** | Tune the whole sample: −24 to +24 semitones, and −50 to +50 cents. |
| **One-shot** | On: the sample plays to the end, even after the note is let go. Good for drums. Off: it fades out when the note ends. |

## Slices

Turn on **Slices on keys** (KEYS: SLICES on the handheld) and the notes choose slices instead of pitches:

- **C-4 plays slice 1**, C#4 slice 2, and so on, up to 64 slices.
- In the pattern, slices show as **#01**, **#02**… in gold. A slice the sample hasn't got shows in red and is silent.
- With no chops, #01 is the whole sample.
- Because the note picks the slice, the step's effect is free: each slice can have its own filter, pan, delay or pitch.

The first time you chop a sample, Slices on keys turns on by itself. Turn it off to play the sample by pitch again; the chops are kept.

On the handheld, **A** on an empty step writes the next slice: #01, #02, #03…

## The sample editor

The sample editor is where you trim, chop and set the tempo of a sample.

| | Handheld | Mac |
|---|---|---|
| Open it | **A** on SAMPLE in the instrument's settings | **Edit Sample…** (**⇧⌘E**). It opens over the window. |
| Keep your changes | They apply as you go. **B+A** undoes. | **Apply** (**⌘Return**). **Cancel** (**Escape**) throws them away. |

Edits never change the audio file. They're saved in the project and applied each time it opens. Every step that uses the instrument hears the edited sound.

<!-- SCREENSHOT: handheld sample editor, a drum loop chopped into 8, cursor on CHOPS -->
<!-- SCREENSHOT: Mac sample editor, a loop with chops and bar lines -->

### Chopping

**On the handheld**, on the **CHOPS** row:

| Button | Does |
|---|---|
| **X** | Play or stop |
| **R1** | While playing: chop where you hear it. Stopped: cut the chosen slice in half. |
| **L1** | Remove the chosen chop |
| **◀▶**, or **L2 / R2** | Choose a chop |
| **A+◀▶** | Move it |
| **Y** | Play just this slice |
| **B+▲▼** | Zoom |

**AUTO** chops it for you. **A** chops. **A+▲▼** switches between equal slices and slicing at the hits (transients). **A+◀▶** sets how many slices, or how sensitive.

**TO PATTERN** writes every slice onto the pattern you were on, one after another, evenly spaced, in the current note column. It clears that column first.

**On the Mac**:

| Key | Does |
|---|---|
| **⌘P** | Play or stop the whole sample |
| **K** | While playing: drop a chop at the playhead |
| **⌘8** / **⇧⌘8** | Cut into 8 or 16 equal slices |
| **1** to **0** | Play chops 1 to 10 (**⇧1** to **⇧0**: 11 to 20) |
| **⇧⌘P** | Play the chosen chop |
| **⌥Tab / ⌥⇧Tab** | Next / previous chop, zoomed in |
| **⌘← / ⌘→** | Nudge the chosen edge by 1 ms (**⇧** 10 ms, **⌥** one sample) |
| **Delete** | Remove the chosen chop |
| **Clear chops** | Remove them all |

The waveform is ruled at the project's tempo: a pale line for each bar, an amber line every two bars (one 32-step pattern).

### Trim, fades, reverse and normalise

- **Start** and **End** trim the sample. On the Mac, drag the handles; on the handheld, **A+◀▶** fine, **A+▲▼** coarse.
- **Fade in** and **Fade out** fade each slice, in milliseconds.
- **Reverse** plays it, and each slice, backwards.
- **Normalise** brings it (each slice, on the handheld) up to −1 dB.

On the Mac, **Zoom in / out**, **Fit trim** and **Show all** help with short edits, and **⌘↑ / ⌘↓** zoom round the chosen handle.

### Tempo: BPM, Sync and Stretch

For loops:

- **BPM** is the loop's own tempo. It's guessed from the file name ("Break 120") or its length.
- **Sync** on: the loop plays at the project's tempo.
- **Stretch** off: turntable style. Faster is higher.
- **Stretch** on: tempo and pitch are separate. A synced loop keeps its key at any tempo, and Pitch changes the key without changing the tempo.

Drums stretch cleanly. Vocals and chords sound best within about 10% of their own tempo.

Next: [Synths](11-synths.md).
