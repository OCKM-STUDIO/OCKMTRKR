# 10. Samples

A sample instrument plays an audio file. You can play it at different pitches, like a keyboard, or cut it into slices and play the slices from the pattern.

Samples are not copied into the project. The project remembers where each file is, so keep your samples where they are. (On the handheld, **Export with samples** gathers them up for you: see [Practicalities](13-practicalities.md).)

Samples can be up to 60 seconds long. Longer files have to be trimmed in another app first.

## Getting samples onto the handheld

The handheld keeps its samples in one folder on the SD card, `/userdata/samples`. You can make folders inside it, for example one per sample pack.

There are two ways to put samples there:

- **Over Wi-Fi**, with Knulli's network share. Connect the handheld to your Wi-Fi in Knulli's settings, and note its IP address. On the Mac, in the Finder, choose **Go → Connect to Server…** (**⌘K**), type `smb://` and the IP address (for example `smb://192.168.1.23`), and connect. Copy your samples into the `samples` folder on the share.
- **With a card reader.** Switch the handheld off, take out the SD card and put it in your computer. Copy your samples into the `samples` folder on the card's data partition (it becomes `/userdata/samples` on the handheld), then put the card back.

<!-- CHECK: please confirm the Knulli share's folder layout as the Finder shows it (is `samples` at the top of the share?), and whether Knulli needs a setting turned on before the share appears. -->

**The handheld loads WAV files only** during the beta: 8-, 16-, 24- or 32-bit, or floating point, at any sample rate, mono or stereo. Other audio files (AIFF, FLAC, MP3, OGG) show in the browser with **convert** beside them, and won't load. Convert them to WAV on your computer before you copy them across. The `tools/bundle-project.py` script does this for a whole Mac project: it copies every sample next to the project and turns any that aren't WAV into WAV.

## Finding samples

**On the handheld**, press **A** on an instrument in the list and choose **Sample…**. The browser opens in `/userdata/samples`. If you opened a project from somewhere else, the top of the list also has **[ This project's folder ]**, so you can use samples saved beside it.

| Button | Does |
|---|---|
| **▲▼** | Choose |
| **B+▲▼** | Jump 16 rows |
| **X** | Preview, or stop the preview |
| **A** | Open a folder, or load the sample |
| **B** | Up a folder (at the top, it closes) |
| Hold **B** | Close, leaving the instrument as it was |

Each WAV shows its length. Previews play at the level the sample will have once it's loaded.

**On the Mac**, open the **Library** (**⌘B**, or **Sample…** in the Instrument screen's menu). It browses `~/Music/SAMPLES_TO_GO`. You can search, and filter by pack, sound type, loop or one-shot, key, tempo, length and character (dark, bright, tonal). Click a row to hear it (up to 10 seconds). Choose an **Instrument slot** and press **Assign to slot**.

- **Choose file…** adds a file from anywhere on your Mac. The Mac loads WAV, AIFF and the other formats macOS can read.
- **Favourite** stars a sample; **Favourites only** shows just those.
- You can drag a sample, from the Library or the Finder, straight onto a step in the pattern. It goes into a free slot and onto that step.

The key, tempo, type and character filters use the tags from the Sample Play app's catalogue, if you have it. Without it, you can still search by file name and pack (folder). If you don't have a `~/Music/SAMPLES_TO_GO` folder, use **Choose file…** or drag files in from the Finder.

<!-- CHECK: the Library's folder is fixed at ~/Music/SAMPLES_TO_GO and its tags come from Sample Play. Should the folder be choosable before the guide goes public, or is this description enough for the beta? -->

<!-- SCREENSHOT: handheld sample browser, inside a folder, previewing -->
<!-- SCREENSHOT: Mac Library, filtered to kicks -->

### When a sample loads

When you load a sample, OCKM TRKR:

- detects its pitch and sets **ROOT** (see below);
- matches its **LEVEL** to the other instruments (see [Level and matching](06-instrument.md#level-and-matching));
- guesses its tempo from the file name ("Break 120") or its length, for the sample editor's **BPM**.

A new sample starts with no chops. On the handheld, the message line tells you the note it found. On the Mac, if you loaded it from the Instrument screen, you land on its **CHOP** row, ready to chop it.

## Playing a sample by pitch

By default, a sample plays higher or lower with the note, like a record sped up or slowed down. These rows are on the Instrument screen:

| Row | What it does |
|---|---|
| **KEYS** | **PITCH**: notes play the sample higher or lower. **SLICES**: notes choose slices (see below). |
| **ROOT** | The note the sample really is. OCKM TRKR detects it when you load a sample and shows **DETECTED**. Drums and noise get C-4, which plays them as recorded, and show **UNPITCHED**. Detection is right about 9 times in 10; if it's an octave out, fix it with **A+▲▼** (**⌥↑↓**). **A** (**Return**) on ROOT detects it again. |
| **PITCH** and **FINE** | Tune the whole sample: −24 to +24 semitones, and −50 to +50 cents. With **STRETCH** on in the sample editor, PITCH changes the key without changing the tempo. |
| **ONE-SHOT** | On: the sample plays to the end, even after the note is let go. Good for drums. Off: it fades out when the note ends. |

## Slices

Set **KEYS** to **SLICES** and the notes choose slices instead of pitches:

- **C-4 plays slice 1**, C#4 slice 2, and so on, up to 64 slices.
- In the pattern, slices show as **#01**, **#02**… in gold. A slice the sample hasn't got shows in red and is silent.
- With no chops, #01 is the whole sample.
- Because the note picks the slice, the step's effect is free: each slice can have its own filter, pan, delay or pitch.
- In the instrument list, a sliced sample shows **#** instead of **S**.

The first time you chop a sample, KEYS turns to SLICES by itself. Set it back to PITCH to play the sample by pitch again; the chops are kept.

On the handheld, **A** on an empty step writes the next slice: #01, #02, #03…

## The sample editor

The sample editor is where you trim, chop and set the tempo of a sample.

| | Handheld | Mac |
|---|---|---|
| Open it | **A** on SAMPLE in the instrument's settings, or **Edit** in its menu | **Return** on SAMPLE or CHOP, or **Sample Editor…** (**⇧⌘E**). It opens over the window. |
| Keep your changes | They apply as you go. **B+A** undoes. | **Apply** (**⌘Return**). **Cancel** (**Escape**) throws them away. **⌘Z** / **⇧⌘Z** undo and redo. |

Edits never change the audio file. They're saved in the project and applied each time it opens. Every step that uses the instrument hears the edited sound. Loading another sample into the slot clears the old one's edits and chops.

On the Mac, **Reset to original** clears every edit; press **Apply** to keep that.

<!-- SCREENSHOT: handheld sample editor, a drum loop chopped into 8, cursor on CHOPS -->
<!-- SCREENSHOT: Mac sample editor, a loop with chops and bar lines -->

### Chopping

Chopping cuts the sample into slices. Each chop is where one slice ends and the next begins.

**On the handheld**, the editor opens on the **CHOPS** row:

| Button | Does |
|---|---|
| **X** | Play or stop, from the chosen chop |
| **R1** | While playing: chop where you hear it. Stopped: cut the chosen slice in half. |
| **L1** | Remove the chosen chop |
| **◀▶**, or **L2 / R2** | Choose a chop |
| **A+◀▶** | Move it (**A+▲▼** in bigger steps) |
| **Y** | Play just this slice |
| **B+▲▼** | Zoom in or out |
| **B+◀▶** | Scroll the waveform |
| **B+A** | Undo |

The row shows which slice starts at the chosen chop, and where.

**AUTO** chops it for you. **A** chops. **A+▲▼** switches between **EQUAL** slices and slicing at the hits (**TRANSIENTS**). **A+◀▶** sets how many equal slices (2, 4, 8, 16, 32 or 64), or how sensitive the transient search is.

**TO PATTERN** writes every slice onto the pattern you were on, one after another, evenly spaced, in the current note column. It clears that column first, and turns KEYS to SLICES if it isn't already.

**On the Mac**:

| Key | Does |
|---|---|
| **⌘P** | Play or stop the whole sample |
| **K** | While playing: drop a chop at the playhead |
| **⌘8** / **⇧⌘8** | Cut into 8 or 16 equal slices |
| **1** to **0** | Play chops 1 to 10 (**⇧1** to **⇧0**: 11 to 20) |
| **⇧⌘P** | Play the chosen chop |
| **⌥Tab / ⌥⇧Tab** | Next / previous chop, zoomed in |
| **S** / **E**, then **⌘← / ⌘→** | Move the chosen slice's start or end by 1 ms (**⇧** 10 ms, **⌥** one sample frame) |
| **Delete** | Remove the chosen chop |
| **Clear chops** | Remove them all |

You can also drag the chop markers and handles with the mouse.

The waveform is ruled at the project's tempo: a pale line for each bar, an amber line every two bars (one 32-step pattern).

### Trim, fades, reverse and normalise

- **Start** and **End** trim the sample. On the Mac, drag the handles or type the time in milliseconds; on the handheld, **A+◀▶** fine, **A+▲▼** coarse (zoom in for finer steps).
- **Fade in** and **Fade out** fade each slice, in milliseconds.
- **Reverse** plays it, and each slice, backwards.
- **Normalise** brings each slice (or the whole sample, if it has no chops) up to −1 dB.

On the Mac, **Zoom in / out**, **Fit trim** and **Show all** help with short edits, and **⌘↑ / ⌘↓** zoom round the chosen handle.

### Tempo: BPM, Sync and Stretch

For loops:

- **BPM** is the loop's own tempo. It's guessed from the file name ("Break 120") or its length. On the handheld the row shows **GUESSED** until you set it; the first **A+◀▶** takes the guess.
- **Sync** on: the loop plays at the project's tempo. It needs a BPM first.
- **Stretch** off: turntable style. Faster is higher.
- **Stretch** on: tempo and pitch are separate. A synced loop keeps its key at any tempo, and **Pitch** changes the key without changing the tempo.

The editor also has **PITCH** and **FINE**, the same as on the Instrument screen.

Drums stretch cleanly. Vocals and chords sound best within about 10% of their own tempo.

Next: [Synths](11-synths.md).
