# 4. Project

**Project** is the overview. It shows every pattern in the project, and lets you go into a pattern and its tracks to name them and set them up. It's the first tab.

You come here to:

- add, copy, name and delete patterns;
- set a pattern's length;
- name tracks, add note columns and choose each track's motion;
- set the tempo, swing and the length new patterns start at.

## What's on screen

**On the handheld**, the screen is a list you go down into, a level at a time:

1. **PATTERNS**: every pattern, with its name, its length in steps and bars, which tracks have notes, and how many times the song plays it.
2. **A pattern**: its NAME and LENGTH, then its 16 tracks. Each track shows how many notes it has in this pattern and the instrument it plays most.
3. **A track**: its NAME, NOTE COLUMNS, MOTION, two track effect slots (FX 1 and FX 2), COPY and CLEAR.

A line near the top shows where you are, for example `PATTERNS ▸ 03 VERSE ▸ TRACK 01 KICK`.

Above the list is a strip with the **tempo**, **swing**, **master volume** and **NEW** (the length new patterns start at).

**On the Mac**, everything is on one page. The patterns are listed on the left. On the right are the chosen pattern's name and length, then its 16 tracks (name, note columns, the motion each runs, and how many notes). Under them are the settings for the chosen track. Tempo and swing are in the strip at the top of the window.

The pattern and track you choose here are the ones the Pattern area opens.

<!-- SCREENSHOT: handheld Project, at the PATTERNS level, with four or five named patterns -->
<!-- SCREENSHOT: handheld Project, inside a track, cursor on MOTION -->
<!-- SCREENSHOT: Mac Project area, a pattern and a track selected -->

## Moving around

| | Handheld | Mac |
|---|---|---|
| Go into a pattern or track | **A** | Click it |
| Back up a level | **B** | |
| Edit this pattern in the Pattern area | **X** (from any level) | **Edit**, or **⌘2** |
| Play | **START** | **Space** |

## Patterns

| | Handheld | Mac |
|---|---|---|
| New pattern | **A** on **+ NEW PATTERN**, at the bottom of the list | **+ New** |
| Copy a pattern | **Y+A** on it (opens the Copy page) | **Duplicate**, or **⇧⌘C** |
| Change its length | **A+◀▶** by a step, **A+▲▼** by a bar | **Length** field, or **⇧⌘L** in the pattern |
| Name it | **A** on NAME, inside the pattern | Name field, or **Edit → Name Pattern…** |
| Delete it | **B+A** twice | Not on the Mac yet |

A pattern can be 1 to 64 steps long. If you shorten a pattern, the steps past the end are hidden, not deleted. Make it longer again and they come back.

You can only delete a pattern the song doesn't play. The patterns after it move up a number.

When you copy a pattern, its tracks' motions come with it.

## Tracks

Go into a pattern, then into a track.

| Row | What it does | Handheld |
|---|---|---|
| **NAME** | The track's name, the same in every pattern. Shows in the pattern's headers and on the mixer. | **A** opens the keyboard |
| **NOTE COLUMNS** | How many notes the track can play at once, 1 to 4. | **A+◀▶**. Only an empty last column can be taken off. |
| **MOTION** | The motion this track runs in this pattern, from step 1. | **A+◀▶** picks one, **A** opens it |
| **FX 1, FX 2** | The track's two effect slots. See [Track effects](12-shaping-the-sound.md#track-effects). | **◀▶** moves between the effect and its settings, **A+◀▶** changes, **B+A** turns it off |
| **COPY** | Opens the Copy page, from this track. | **A** |
| **CLEAR** | Clears this track's notes in this pattern. | **A** twice |

On the Mac, the chosen track's name, **− / + Column**, its motion in this pattern and its track effects are under the track list. **Track Effects…** (**⇧⌘T**) comes here too.

From the Pattern area you can also get to a track's page quickly. On the handheld, press **▲** past the first row to move onto the track titles, pick one with **◀▶** and press **A**. **X** goes back to the pattern.

## Naming

Names are up to 16 characters. On the handheld, the naming keyboard works like this:

| Button | Does |
|---|---|
| **A** | Types the letter |
| **B** | Deletes |
| **Y** | Switches capitals |
| **X** | Adds a word: Intro, Verse, Drop… for patterns; Kick, Bass, Pad… for tracks |
| **L1 / R1** | Move the cursor |
| **START** | Done |
| **SELECT** | Cancel |

## The strip: tempo, swing, volume and NEW

On the handheld, press **▲** from the top of the list to move onto the strip. **◀▶** picks a setting, **A+◀▶** changes it and **A+▲▼** changes it in bigger steps.

- **Tempo**, in beats per minute.
- **Swing** delays every other step. 50% (off) is straight; about 66% is a triplet feel; 75% is the most. It affects every track.
- **Master volume**: the whole mix.
- **NEW**: the length new patterns start at. **A+▲▼** jumps between 8, 16, 32, 48 and 64 steps.

On the Mac, tempo, swing (**⌘G** focuses it) and level are in the strip at the top of the window. The length new patterns start at is on the Project page.

## Copying tracks and patterns

The Copy page copies a track, or a whole pattern, to another place.

| | Handheld | Mac |
|---|---|---|
| Open it | **SELECT+Y** from anywhere, **Y+A** on a pattern, or **MENU → Copy track or pattern** | **⇧⌘C** |

Choose:

- **From**: a pattern, and **All tracks** or one track.
- **To**: a pattern, or a new one at the end, and the track it goes to.

With All tracks, every track goes to the same track, and the pattern's length comes too. A single track keeps the destination's length, and gains as many note columns as it needs.

If the destination already has notes, the copy button turns red (**Copy and replace** on the Mac). Press it again to replace them.

| | Handheld | Mac |
|---|---|---|
| Choose a row | **▲▼** | Tab |
| Change it | **A+◀▶** (**A+▲▼** in bigger steps) | Pop-up menus |
| Copy | **A** on COPY | **Copy** |
| Undo the last copy | **B+A**, while the page is open | **⌘Z** |
| Leave | **B** | **Escape** |

A new pattern isn't added to the song by itself. Add it on the [Song](09-song.md) page.

Next: [Pattern](05-pattern.md).
