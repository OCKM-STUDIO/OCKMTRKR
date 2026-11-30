# 13. Installing, saving and moving projects

OCKM TRKR is in **beta**. The features are fixed for the beta: updates during it fix bugs rather than add things. Expect a few rough edges, save often, and please [tell us about bugs](#reporting-a-bug) when you find them.

## Installing on the Mac

OCKM TRKR needs a Mac with **Apple Silicon** (M1 or later) and macOS 13 or newer. It doesn't run on Intel Macs.

1. Download the Mac beta (a `.zip` file) and unzip it.
2. Move **OCKM TRKR** to your Applications folder.
3. Open it.

The beta isn't signed or notarised by Apple, so the first time you open it macOS says it can't check it and won't open it. To open it anyway:

1. Click **Done** (not **Move to Bin**).
2. Open **System Settings → Privacy & Security**.
3. Scroll down to **Security**. You'll see a line saying OCKM TRKR was blocked. Click **Open Anyway**.
4. Confirm with your password or Touch ID, then click **Open**.

You only do this once. After that it opens like any other app. When you install an update, you may need to do it again.

<!-- SCREENSHOT: System Settings, Privacy & Security, with the Open Anyway button for OCKM TRKR -->

**Settings** (**⌘,**) holds two things:

- **MIDI input**: to play from a MIDI keyboard, plug it in and choose it here. **Refresh MIDI** looks again if you plugged it in after opening. Notes on any MIDI channel play the chosen instrument.
- **Colours**: the same 16 colour schemes as the handheld, NEON to start with. The Mac always uses these, whatever your system's light or dark setting.

## Installing on the handheld

OCKM TRKR runs on the **Anbernic RG40XXV** with **Knulli** installed. Other Knulli handhelds with the same kind of chip (the H700 or A133, such as the TrimUI Brick) may work, but haven't been tested.

It's a "port": a folder and a launcher in Knulli's Ports list.

1. Download the handheld beta (a `.zip` file).
2. Unzip it into `/userdata/roms/ports/` on the handheld's card. You can reach the card over Knulli's network share, or put it in a card reader.
3. On the handheld, open **Ports** and choose **OCKM TRKR**. If it isn't there, use **Update gamelists** in Knulli's menu, or restart.

After installing, the ports folder holds:

```
ports/
├── OCKM TRKR.sh          the launcher
├── images/               the pictures Knulli shows in its list
└── ockmtrkr/
    ├── ockm-trkr         the app
    ├── projects/         your projects
    ├── settings.txt      your settings (made when you first change one)
    ├── log.txt           what happened, written fresh each time it starts
    └── …                 a test player, test tools and the licences
```

When OCKM TRKR starts for the first time with no projects, it opens a new one. Otherwise it carries on where you left off.

To update, copy the new version over the old one. Your projects and settings are kept.

**To quit**, choose **MENU → Quit to Knulli**, or hold **START** and **SELECT** together for two seconds.

<!-- SCREENSHOT: Knulli's Ports list with OCKM TRKR's picture -->
<!-- SCREENSHOT: the loading screen -->

### Battery

While anything is playing or sounding, or you're pressing buttons, OCKM TRKR runs the handheld's processor at full speed so the audio never stutters. Three seconds after it goes quiet, it lets the processor slow down and redraws the screen less often, which saves a lot of battery while you think. The first button you press brings it straight back to full speed, before the press is acted on, so the first note is on time.

Even so:

- quit OCKM TRKR before putting the handheld to sleep;
- switch it off from Knulli's menu (or hold the power button), rather than with a short press, which only puts it to sleep and still uses the battery.

## Getting samples on the handheld

Put your samples in `/userdata/samples` on the handheld's card. That folder is made the first time OCKM TRKR starts. The easiest way is over Knulli's network share; a card reader works too. You can use folders inside it.

The handheld loads **WAV** files only, up to 60 seconds long. Any bit depth and sample rate is fine. Other audio files (AIFF, FLAC, MP3, OGG) show in the sample list marked **convert**, and won't load. Convert them to WAV first, with any audio editor, and keep the name: a project that used `Bass.aif` on the Mac finds `Bass.wav` on the handheld.

<!-- CHECK: the handheld's message for a non-WAV file says "convert it on the Mac with tools/bundle-project.py". Beta testers won't have that script. Change the message, or ship the script with the beta? -->

See [Samples](10-samples.md) for loading and editing them.

## Saving and opening

| | Handheld | Mac |
|---|---|---|
| Save | **MENU → Save** | **⌘S** |
| Open | **MENU → Open** | **⌘O** |
| New project | **MENU → New project** | **⌘N** |
| Rename | **MENU → Rename** | Save under a new name |

**On the handheld**, projects live in the `projects` folder. **Save** gives a new project a name for you (Song 001, Song 002…); **Rename** changes it. **Open** lists your projects, newest first. A `*` after the name means there are unsaved changes. Open and New project save the current project first if it has changes.

**On the Mac**, Save asks where to save the first time. Open and New ask before throwing away unsaved changes.

**Nothing is lost if the power goes.** Both devices keep a recovery copy every few seconds. When you start OCKM TRKR again, it carries on where you left off. Your named project only changes when you save it.

A new project has one empty 32-step pattern, 120 BPM, no swing and the master at 70%. Instruments 01 to 04 hold demo sounds; the rest are empty.

## Samples and projects

A project doesn't contain its samples. It remembers where each one is. So:

- keep samples where they are once you've used them;
- if you move a project, move its samples too, or use Export with samples on the handheld.

When a project opens and a sample isn't where it was, OCKM TRKR looks for it by its file name:

- **on the Mac**: in the project's folder and any folder inside it, then anywhere in `~/Music/SAMPLES_TO_GO`;
- **on the handheld**: in the project's folder, then in `/userdata/samples`, and in the folders inside them. It also finds a WAV with the same name.

A sample it can't find is left silent, and the project still opens.

## Moving projects between the Mac and the handheld

**From the handheld to the Mac**

1. On the handheld, choose **MENU → Export with samples**. This writes a folder, `projects/Exports/<name>/`, with the project and a `Samples` folder holding a copy of every sample it uses.
2. Copy that folder to the Mac.
3. Open the `.trkr` file inside it.

**From the Mac to the handheld**

1. Copy the `.trkr` file into `ockmtrkr/projects` on the handheld.
2. Copy the samples it uses into `/userdata/samples`, or into a folder next to the project. Convert any that aren't WAV.
3. On the handheld, **MENU → Open**.

The Mac doesn't have Export with samples yet, so you copy the samples yourself.

The project format is the same on both. A project saved by an older version of OCKM TRKR opens in a newer one. A project saved by a newer version may not open in an older one, so keep both devices on the same beta.

## Exporting audio (Mac)

On the Mac, **File → Export Audio…** (**⇧⌘R**) renders the project to audio files.

- **Export**: the song, or the current pattern played 1, 2, 4 or 8 times.
- **The mix**: one file, as you hear it.
- **Stems**: one file for each track that has notes in what you're exporting. Each stem includes the track's own delay and reverb sends, so it sounds as it does in the mix.
- **Format**: WAV or FLAC, both 24-bit at 48 kHz. FLAC is lossless and smaller.

Tick the mix, the stems or both, click **Choose Folder…**, and pick where the files go. They're named after the project: `My song – Mix.wav`, `My song – 03 Bass.wav`.

Muted tracks are left out. After the last step, the notes and the effects' tails ring on until they're quiet (up to 10 seconds). Stems added together come close to the mix but not exactly, because the master's soft saturation acts a little differently on one track than on all of them.

The export runs in the background, so you can keep playing and editing. It exports the project as it was when you started the export. When it's done, the Finder shows the files.

MIDI out instruments make no sound in OCKM TRKR, so they aren't in the export. The handheld doesn't export audio yet.

<!-- SCREENSHOT: Mac Export Audio sheet -->

## The voice budget on the handheld

The handheld's processor is much smaller than a Mac's. Every note that sounds costs some of it, so OCKM TRKR keeps a **voice budget**. The Mac has no budget: it plays up to 64 notes of anything at once.

The meter at the top right of the handheld's screen shows how much of the budget is in use: green, then amber past 70%, then red past 90%.

Some sounds cost far more than others. These costs were measured on the RG40XXV. Each is a share of one of its processor cores; the budget is 58 of them. The last column is roughly how many notes of that sound fit on their own.

| Sound | Cost of one note | About this many fit |
|---|---|---|
| A sample | 1.1 | 50 |
| Drive or EQ on the instrument | adds 1.0 to each note | |
| A track effect slot in use | 0.5 (filter) to 1.7 (phaser) | |
| FM Kit hit | 1.7–2.0 | 30 |
| Stab, organ | 1.9–2.0 | 30 |
| FM bass (Mono) | 2.2 | 26 |
| Braids | 2.3–3.3 | 20 |
| Plaits | 1.7–5.0, most about 3 | 20 |
| Rhodes | 2.9 | 20 |
| Sync lead, DX lead (Mono) | 3.3–3.8 | 16 |
| Donk (Mono) | 4.3 | 13 |
| BSS | 4.5 (3.0 without Swarm) | one a track |
| Piano | 4.7 | 12 |
| Rings | 2.8–8.1 (Modal 6.6) | 7–20 |
| 03 | 6.8 | one a track |
| Wide, raw and pulse basses, analogue lead, raw lead, supersaw (Mono) | 10.0–12.6 | 5 |
| Hard stab | 10.0 | 5 |
| MIDI out | nothing | |

The track effect slots count all the time while they're on, whatever is playing. BSS, 03 and Mono play one note at a time on each track.

So four or five of the filtered Mono sounds fill the budget on their own, while you can have dozens of sample notes. To save processor, Rings' Modal resonator uses fewer modes on the handheld than on the Mac, so it can sound a little simpler.

**When a new note won't fit**, OCKM TRKR makes room. It lets go of notes that are already fading first, then the oldest notes, and chord notes last. A note let go this way fades out over 4 ms rather than stopping with a click. MIDI out notes are never let go.

**If the processor gets too busy anyway**, for example when Knulli itself is busy, an audio buffer runs late. Each time that happens the budget shrinks by a tenth (down to half at most), and notes are let go at once to fit. It grows back over a few seconds once the buffers are on time again. You lose notes rather than hear crackles. The meter shows the load against the shrunken budget.

To get more out of the budget:

- use samples for drums where you can;
- give long sounds a shorter release;
- use one filtered Mono lead rather than several;
- turn off drive, EQ and track effects you're not using.

## Handheld settings

These are in the **MENU**. Change them with **◀▶**. They apply to every project and are kept in `settings.txt`, so updating the app keeps them.

- **Colours**: 16 colour schemes, from AMBER (the one it starts with) to NEON. Two are light: PAPER and SAKURA. It changes straight away.
- **Audio buffer**: 512 (the default, about 11 ms) or 256 (about 5 ms). 256 makes the buttons feel a little quicker when you play live, but a busy jam may click. It takes effect next time OCKM TRKR starts; a `*` shows a change is waiting.
- **MIDI clock**: which MIDI outs get clock: OFF, OUT 1, OUT 2, 1+2, OUT 3, OUT 4 or ALL. See [below](#midi-clock).
- **MIDI delay**: moves the MIDI later (+) or earlier (-), from -50 to +100 ms, to line a synth up with OCKM TRKR's own sound.

**Master volume** is in the MENU too, but it belongs to the project, not to the settings. See [Master](07-mixer.md#master).

## Playing a synth over MIDI (handheld)

On the handheld, OCKM TRKR can play a hardware synth over USB MIDI. The Mac opens and saves projects with MIDI out instruments, but doesn't send MIDI yet.

Plug a USB MIDI synth into the handheld's USB-C port: an M-VAVE FM-1, say. A message names it as **MIDI out 1**. Plug in more through a USB hub and they become **out 2**, **3** and **4**, in the order the handheld finds them.

To play it, choose **MIDI...** ("play a synth over USB") in an instrument slot's "what goes here?" menu, and pick where its notes go: an out (**1** to **4**) and a channel (**1** to **16**). Put it on a track like any other instrument. Its notes go out with the same timing as everything else, with their velocity. Chords (Q), pitch (K) and shapes work too, so an arp shape plays the synth one note at a time. Muting or soloing the track mutes the notes.

**X** plays a note to check it's connected. The synth editor says where it sends, and **unplugged** if nothing is on that out.

A MIDI out instrument makes no sound in OCKM TRKR and costs nothing from the voice budget. Its audio isn't in an export, so record the synth separately.

If the synth sounds early or late against OCKM TRKR's own sound, use **MENU → MIDI delay** to line them up.

### MIDI clock

**MENU → MIDI clock** sends clock to the outs you choose, so a synth's arpeggiator or a drum machine follows OCKM TRKR's tempo. It sends 24 clocks a beat, with **Start** when you play and **Stop** when you stop. Playing starts on beat one. The clock runs while stopped too, so an arpeggiator keeps time. It doesn't swing, even when the project does.

## Reporting a bug

This is a beta, so bugs are expected, and every report helps. When something goes wrong, please send:

- **what you did** and what happened, as step by step as you can;
- **which device** (Mac or handheld) and which beta version;
- **the project**. On the handheld, **MENU → Export with samples** gathers it and its samples into `projects/Exports/<name>/`; send that folder. On the Mac, send the `.trkr` file and the samples it uses;
- **on the handheld, `ockmtrkr/log.txt`**. It says what OCKM TRKR found at start-up, which samples were missing, and how busy the processor was. It's written fresh each time OCKM TRKR starts, so **copy it before you start OCKM TRKR again**.

If the handheld crashed or froze, the project as it was a few seconds before is in `ockmtrkr/projects/.recovery.trkr` (a hidden file). Send that too.

Open a [GitHub issue](https://github.com/OCKM-STUDIO/OCKMTRKR/issues) for each problem, and attach the files to it. Zip a folder first, as GitHub won't take one on its own. If the Mac app crashed, macOS offers to send Apple a report: click **Report…** and copy the text into the issue too.
