# 8. Jam

**Jam** is for playing live. Each track can play its part from a different pattern, and you launch and stop the parts as you go.

## The idea: clips

On the Jam screen, each track's part in each pattern is a **clip**. Track 1 in pattern 3 is one clip; track 2 in pattern 5 is another.

Each track plays one clip at a time, looping at that pattern's length. All the clips run on one clock, so a 16-step hi-hat can play against a 64-step chord part and stay in time.

Launching a clip on a track replaces whatever that track was playing.

## What's on screen

A grid, with the 16 tracks across and the patterns down.

| Cell | Means |
|---|---|
| Blue | The clip has notes |
| Dark | The clip is empty |
| Green | Playing. A bar shows how far through its loop it is. |
| Blinking | Launched, waiting for its moment to start |

**Launch on** sets when a launched clip starts: **now**, on the next **beat**, the next **bar**, or the next **2**, **4** or **8 bars**. NOW joins at the step the clip would be on if it had been playing all along, so it stays in time.

<!-- SCREENSHOT: handheld Jam, three or four tracks playing from different patterns, one clip blinking -->
<!-- SCREENSHOT: handheld Jam with L2 held, showing the live effect hints and the underlined tracks -->
<!-- SCREENSHOT: Mac Jam area, playing -->

## Launching and stopping

| | Handheld | Mac |
|---|---|---|
| Move | **D-pad** | **Arrows** |
| Launch the clip, on the next Launch on | **A** | **Return**, or click |
| Launch it now | **X** | **⌥Return**, or **⌥-click** |
| Launch the whole row (every track from this pattern) | **START** | **⇧Return**, or **Space** |
| Stop this track | **B+A** | **Delete**, or **⌃-click** |
| Stop everything | **B+START** | **⇧Delete** |
| Change Launch on | **L1 / R1** | **[ / ]** |
| Capture as a new pattern | **Y** | **Capture as pattern** |

A stopped track stops on the same Launch on timing. Its number blinks red until then. When the last track stops, the jam ends.

**Capturing** turns what's playing into a new pattern, called JAM 01, JAM 02 and so on. Each track gets the clip it's playing. Shorter clips repeat to fill the longest one. Stopped tracks are empty.

## Jam, song and pattern

You play either the song, a pattern, or the jam; not two at once.

- If the song or a pattern is playing, the first launch starts the jam with every track carrying on where it was.
- Starting the song, or a pattern from the Pattern screen, takes over from the jam.
- On the handheld, **START** on any other screen stops a jam that's playing.

The jam's clips run their patterns' [motions](12-shaping-the-sound.md#motion).

## Live effects

Live effects are performance effects you hold down. Let go and everything is back as it was. They never change the patterns.

| Effect | Handheld (hold **L2**, then) | Mac (hold) |
|---|---|---|
| Low-pass sweep down | **L1** | **Z** |
| High-pass sweep up | **R1** | **X** |
| Tape stop | **R2** | **C** |
| Reverb throw (the tail rings on after you let go) | **Y** | **V** |
| Repeat the last 1/16 note | **X** | **B** |

They act on every track, unless you take some out:

- **Handheld:** with L2 held, **A** takes the track under the cursor out, or puts it back in. The tracks the effects act on are underlined while L2 is held.
- **Mac:** **L** takes the track under the cursor out or in. A track that's out has a grey line under its number.

Next: [Song](09-song.md).
