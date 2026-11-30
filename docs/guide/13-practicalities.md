# 13. Installing, saving and moving projects

## Installing on the Mac

OCKM TRKR needs macOS 13 or newer.

1. Download `OCKM-TRKR-mac-vX.Y.zip` and unzip it.
2. Move **OCKM TRKR** to your Applications folder.
3. Open it.

<!-- CHECK: the app isn't signed or notarised yet. Should this say "right-click and choose Open the first time"? -->

To play it from a MIDI keyboard, plug the keyboard in and choose it under **MIDI input** at the top of the window. **Refresh MIDI** looks again. Notes on any MIDI channel play the chosen instrument.

## Installing on the handheld

OCKM TRKR runs on the Anbernic RG40XXV with **Knulli** installed. It's a "port": a folder and a launcher in Knulli's Ports list.

1. Download `ockmtrkr-knulli-vX.Y.zip`.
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
    ├── settings.txt      colours and audio buffer
    └── log.txt
```

Put your samples in `/userdata/samples`. That folder is made the first time OCKM TRKR starts.

To update, copy the new version over the old one. Your projects and settings are kept.

**To quit**, choose **MENU → Quit to Knulli**, or hold **START** and **SELECT** together for two seconds.

**Battery.** While anything is playing or sounding, or you're pressing buttons, OCKM TRKR runs the handheld's processor at full speed so the audio never stutters. Three seconds after it goes quiet, it lets the processor slow down and redraws the screen less often, which saves a lot of battery while you think. The first button you press brings it straight back to full speed. Even so, quit OCKM TRKR before putting the handheld to sleep, and switch it off from Knulli's menu (or hold the power button) rather than with a short press, which only puts it to sleep and still uses the battery.

<!-- SCREENSHOT: Knulli's Ports list with OCKM TRKR's picture -->
<!-- SCREENSHOT: the loading screen -->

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

A new project has one empty 32-step pattern, 120 BPM and no swing. Instruments 01 to 04 hold demo sounds; the rest are empty.

## Samples and projects

A project doesn't contain its samples. It remembers where each one is. So:

- keep samples where they are once you've used them;
- if you move a project, move its samples too, or use Export with samples.

When a project opens and a sample isn't where it was, OCKM TRKR looks for it:

- **on the Mac**: next to the project, then by name anywhere in the project's folder, then in `~/Music/SAMPLES_TO_GO`;
- **on the handheld**: next to the project, then in `/userdata/samples`.

## Moving projects between the Mac and the handheld

**From the handheld to the Mac**

1. On the handheld, choose **MENU → Export with samples**. This writes a folder, `projects/Exports/<name>/`, with the project and a `Samples` folder holding a copy of every sample it uses.
2. Copy that folder to the Mac.
3. Open the `.trkr` file inside it.

**From the Mac to the handheld**

1. Copy the `.trkr` file into `ockmtrkr/projects` on the handheld.
2. Copy the samples it uses into `/userdata/samples`, or into a folder next to the project.
3. On the handheld, **MENU → Open**.

The Mac doesn't have Export with samples yet, so you copy the samples yourself.

<!-- CHECK: worth adding a Mac export before the guide goes up? -->

The project format is the same on both. A project saved by an older version of OCKM TRKR opens in a newer one. A project saved by a newer version may not open in an older one, so keep both devices up to date.

## The voice budget on the handheld

The handheld's processor is much smaller than a Mac's. Every note that sounds costs some of it, so OCKM TRKR keeps a **voice budget**.

The meter at the top right of the screen shows how much is in use: green, then amber, then red as it fills.

Some sounds cost far more than others. As a rough guide, here's what one note costs:

| Sound | Cost |
|---|---|
| A sample | About 1% |
| A track effect slot | 0.5% (filter) to 1.7% (phaser) |
| FM Kit hit | About 2% |
| Stab, organ | About 2% |
| FM bass (Mono) | About 2.2% |
| Rhodes | About 2.9% |
| DX lead, sync lead (Mono) | 3.3–3.8% |
| BSS | About 4.5% (3% without Swarm) |
| Donk (Mono), piano | About 4.3–4.7% |
| 03 | About 6.8% |
| Hard stab | About 10% |
| Wide, raw, pulse and analogue basses, supersaw, raw lead (Mono) | 10–12.6% |

<!-- CHECK: sample voice cost and Plaits/Braids/Rings costs are not in the README. The track-effects line says a slot is "about the cost of a sample voice or half a synth voice", so I've put a sample at about 1%. Please give real figures. -->

So four or five of the filtered Mono engines fill the budget on their own, while you can have dozens of sample notes.

**When a new note won't fit**, OCKM TRKR makes room by letting go of notes that are already fading, then the oldest notes, and chord notes last. A note let go this way fades out quickly rather than stopping with a click.

**If the processor gets too busy anyway**, the budget shrinks for a moment and notes are let go, then it grows back over a second or so. You lose notes rather than hear crackles.

To get more out of the budget:

- use samples for drums where you can;
- give long sounds a shorter release;
- use one filtered Mono lead rather than several;
- turn off track effects you're not using.

## Handheld settings

These are in the **MENU** and apply to every project. They're kept in `settings.txt`, so updating the app keeps them.

- **Colours**: 16 colour schemes, from AMBER (the original) to NEON. Two are light: PAPER and SAKURA. Change with **◀▶**; it changes straight away.
- **Audio buffer**: 512 (the default, about 11 ms) or 256 (about 5 ms). 256 makes the buttons feel a little quicker when you play live, but a busy jam may click. It takes effect next time OCKM TRKR starts; a `*` shows a change is waiting.
- **Master volume**.
- **MIDI clock**: which MIDI outs get clock (24 a beat), with Start when you play and Stop when you stop: OFF, OUT 1, OUT 2, 1+2 and so on. The clock runs while stopped too, so a synth's arpeggiator keeps time.
- **MIDI delay**: moves the MIDI later (+) or earlier (-), in milliseconds, to line a synth up with OCKM TRKR's own sound.

The Mac follows the system's light or dark appearance.

## Playing a synth over MIDI (handheld)

Plug a USB MIDI synth into the handheld's USB-C port: an M-VAVE FM-1, say. A message names it as **MIDI out 1**. Plug in more through a USB hub and they become **out 2**, **3** and **4**, in the order the handheld finds them.

To play it, make an instrument **MIDI...** in the "what goes here?" menu and pick where its notes go: an out and a channel. Put it on a track like any other instrument. Its notes go out with the same timing as everything else, with their velocity. Chords (Q), K and shapes work too, so an arp shape plays the synth one note at a time. Muting or soloing the track mutes it. It makes no sound in OCKM TRKR, so its audio doesn't appear in Export.

**X** plays the note to check it's connected. The Synth editor says where it sends, and **unplugged** if nothing is on that out.

The Mac opens and saves projects with MIDI out instruments, but doesn't send MIDI yet.
