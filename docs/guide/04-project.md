# 4. Project

**Project** is the overview. It shows every pattern in the project, and lets you go into a pattern and its tracks to name them and set them up. It's the first tab.

You come here to:

- add, copy, name and delete patterns;
- set a pattern's length;
- name tracks, add note columns, choose each track's motion and set its track effects;
- set the tempo, swing, master volume and the length new patterns start at.

## What's on screen

The handheld and the Mac show the same screen. At the top are the project's name and a **strip** with the tempo, swing, master volume and **NEW** (the length new patterns start at).

Under the strip is a list you go down into, a level at a time:

1. **PATTERNS**: every pattern, with its number, its name, its length in steps (and in bars, when it's a whole number of bars), a little map of which tracks have notes, and how many times the song plays it (x2, or -- if the song doesn't play it). The number of the pattern you're editing is lit. The last line is **+ NEW PATTERN**.
2. **A pattern**: its NAME and LENGTH, then its 16 tracks. Each track shows its name, how many notes it has in this pattern and the instrument it plays most.
3. **A track**: its NAME, NOTE COLUMNS, MOTION, two track effect slots (FX 1 and FX 2), COPY and CLEAR. Under them, a line says how many notes the track has in this pattern.

A line above the list shows where you are, for example `PATTERNS ▸ 03 VERSE ▸ TRACK 01 KICK`.

The pattern and track you choose here are the ones the Pattern area opens.

![The Project screen on the handheld, at the PATTERNS level: four named patterns and how often the song plays each](../images/handheld-project.png)
*The Project screen on the handheld, at the PATTERNS level: four named patterns and how often the song plays each.*
<!-- SCREENSHOT: handheld Project, inside a track, cursor on MOTION -->
![The Project area on the Mac](../images/mac-project.png)
*The Project area on the Mac.*

## Moving around

| | Handheld | Mac |
|---|---|---|
| Choose a line | **▲▼** | **↑↓**, or click |
| Go into a pattern or track | **A** | **Return**, or double-click |
| Back up a level | **B** | **Escape**, or click the line that shows where you are |
| Edit this pattern (or track) in the Pattern area | **X** (from any level) | **X**, or **⌘2** |
| Play / stop | **START** | **Space** |

On the Mac, **Escape** at the PATTERNS level goes to the Pattern area.

## Patterns

| | Handheld | Mac |
|---|---|---|
| New pattern | **A** on **+ NEW PATTERN** | **Return** on **+ NEW PATTERN** |
| Copy a pattern | **Y+A** on it (opens the [Copy page](#copying-tracks-and-patterns)) | **C** on it (opens the Copy sheet) |
| Change its length | **A+◀▶** by a step, **A+▲▼** by a bar, on the pattern or on its LENGTH | **⌥←→** by a step, **⌥↑↓** by a bar, the same; **⇧⌘L** from anywhere goes to LENGTH |
| Name it | **A** on NAME, inside the pattern | **Return** on NAME, inside the pattern |
| Delete it | **B+A** twice | Not on the Mac yet |

A project holds up to 32 patterns. A new pattern starts at the NEW length.

A pattern can be 1 to 64 steps long. "By a bar" goes to the next or previous whole bar of 16 steps. If you shorten a pattern, the steps past the end are hidden, not deleted. Make it longer again and they come back.

You can only delete a pattern the song doesn't play. The patterns after it move up a number.

## Tracks

Go into a pattern, then into a track.

| Row | What it does | Handheld | Mac |
|---|---|---|---|
| **NAME** | The track's name, the same in every pattern. Shows in the Pattern area's headers and on the mixer. | **A** opens the keyboard | **Return** opens a box to type in |
| **NOTE COLUMNS** | How many notes the track can play at once, 1 to 4. The same in every pattern. Only an empty last column can be taken off. | **A+◀▶** | **⌥←→** |
| **MOTION** | The [motion](12-shaping-the-sound.md#motion) this track runs in this pattern, from step 1. You can only pick a motion that's been made. | **A+◀▶** picks one, **A** opens it | **⌥←→** picks one, **Return** opens it |
| **FX 1, FX 2** | The track's two effect slots, the same in every pattern. See [Track effects](12-shaping-the-sound.md#track-effects). | **◀▶** moves between the effect and its three settings, **A+◀▶** changes (**A+▲▼** by 10), **B+A** turns it off | **←→** moves, **⌥←→** changes (**⌥↑↓** by 10), **Delete** turns it off |
| **COPY** | Opens the Copy page, from this track. | **A** | **Return** (the sheet opens on All tracks: choose the track) |
| **CLEAR** | Clears this track's notes in this pattern. | **A** twice | **Return** twice (**⌘Z** undoes it) |

On the Mac, **⇧⌘T** (Track Effects…) comes straight to the chosen track's FX 1.

From the Pattern area you can also get to a track's page quickly. On the handheld, press **▲** past the first row to move onto the track titles, pick one with **◀▶** and press **A**. **X** goes back to the pattern.

## Naming

Pattern and track names are up to 16 characters. A project's own name (handheld: **MENU → Rename**) can be up to 32.

On the Mac, a box opens: type the name and press **Return**. Leave it empty for no name.

On the handheld, a keyboard opens:

| Button | Does |
|---|---|
| **D-pad** | Moves over the keys |
| **A** | Types the letter |
| **B** | Deletes |
| **Y** | Switches capitals |
| **X** | Adds a word, a different one each press: Intro, Verse, Drop… for patterns; Kick, Bass, Pad… for tracks |
| **L1 / R1** | Move the cursor |
| **START** | Done |
| **SELECT** | Cancel |

## The strip: tempo, swing, master and NEW

Press **▲** from the top of the list to move onto the strip, and **▼** to come back down.

| | Handheld | Mac |
|---|---|---|
| Pick a setting | **◀▶** | **←→**, or click it |
| Change it | **A+◀▶** | **⌥←→** |
| Change it in bigger steps | **A+▲▼** | **⌥↑↓** |

- **Tempo**: 40 to 240 beats per minute. Bigger steps are 10.
- **Swing** delays every other step. 50% (OFF) is straight; about 66% is a triplet feel; 75% is the most. It affects every track. Bigger steps are 5%.
- **Master**: the volume of the whole mix, 0 to 100%. Bigger steps are 5%.
- **NEW**: the length new patterns start at, 1 to 64 steps. The bigger steps jump between 8, 16, 32, 48 and 64.

On the Mac, the tempo, level and swing are also at the top of the window, whichever area is showing. **⌘G** goes to the swing slider there.

## Copying tracks and patterns

The Copy page copies a track, or a whole pattern, to another place.

| | Handheld | Mac |
|---|---|---|
| Open it | **SELECT+Y** from anywhere, **Y+A** on a pattern, **A** on a track's COPY, or **MENU → Copy track or pattern** | **⇧⌘C** from anywhere, **C** on a pattern, or **Return** on a track's COPY |

Choose:

- **From**: a pattern, and **All tracks** or one track.
- **To**: a pattern, or a new one at the end, and the track it goes to.

It starts from the pattern you're on, and goes to a new pattern unless you choose another.

With All tracks, every track goes to the same track, and the pattern's length comes too. A single track keeps the destination's length, and the destination track gains as many note columns as it needs. All 64 steps are copied, even ones hidden past the pattern's end.

The copy is of the notes and effects only. The tracks' motions in the destination pattern stay as they were; a new pattern starts with none. Set them on each track's MOTION row.

If the destination already has notes, the handheld asks first: the button turns red, and pressing **A** again replaces them. On the Mac the button says **Copy and replace**.

| | Handheld | Mac |
|---|---|---|
| Choose a row | **▲▼** | **Tab** |
| Change it | **A+◀▶** (**A+▲▼** in bigger steps) | Pop-up menus |
| Copy | **A** on COPY | **Copy**, or **Return** |
| Undo the last copy | **B+A**, while the page is open | **⌘Z** (not for a copy to a new pattern) |
| Leave | **B** | **Escape** |

A new pattern isn't added to the song by itself. Add it on the [Song](09-song.md) page.

Next: [Pattern](05-pattern.md).
