# 8. Jam

**Jam** is for playing live. Each track can play its part from a different pattern, and you launch and stop the parts as you go. It works the same on the handheld and the Mac.

## The idea: clips

On the Jam screen, each track's part in each pattern is a **clip**. Track 1 in pattern 3 is one clip; track 2 in pattern 5 is another.

Each track plays one clip at a time, looping at that pattern's length. All the clips run on one clock, so a 16-step hi-hat can play against a 64-step chord part and stay in time.

Launching a clip on a track replaces whatever that track was playing.

## What's on screen

A grid, with the 16 tracks across and the patterns down. The handheld shows 15 patterns at a time and scrolls to show more.

| Cell | Means |
|---|---|
| Blue | The clip has notes |
| Dark | The clip is empty |
| Green | Playing. A line along the bottom shows how far through its loop it is. |
| Blinking | Launched, waiting for its moment to start |

The top line shows **Launch on** and, while the jam plays, where the clock is as bar and beat (**BAR 3.2**). The bottom line names the track and pattern under the cursor, and says whether that track is playing this clip or another one (**NOW 05**).

**Launch on** sets when a launched clip starts: **now**, on the next **beat**, the next **bar** (to start with), or the next **2**, **4** or **8 bars**. A clip launched **now** joins at the step it would be on if it had been playing all along, so it stays in time. A clip launched on a beat or bar starts from its first step.

![Jam on the handheld: every track playing from pattern 02 (green), the cursor on a clip in pattern 03](../images/handheld-jam.png)
*Jam on the handheld: every track playing from pattern 02 (green), the cursor on a clip in pattern 03.*
<!-- SCREENSHOT: handheld Jam with L2 held, showing the live effect hints and the underlined tracks -->
![Jam on the Mac](../images/mac-jam.png)
*Jam on the Mac.*

## Launching and stopping

| | Handheld | Mac |
|---|---|---|
| Move | **D-pad** | **Arrows** |
| Launch the clip, on the next Launch on | **A** | **Return**, or click |
| Launch it now | **X** | **⌥Return**, or **⌥-click** |
| Launch the whole row (every track from this pattern) | **START** | **⇧Return** |
| Stop this track | **B+A** (or A then B) | **Delete**, or **⌃-click** or right-click |
| Stop everything | **B+START** | **⇧Delete** |
| Change Launch on | **L1 / R1** | **[ / ]** |
| Capture as a new pattern | **Y** | **Y** |

On the Mac, **Space** launches the whole row at once if nothing is jamming, and stops everything if it is.

A stopped track stops on the same Launch on timing. Its number blinks red until then. When the last track stops, the jam ends and playback stops.

**Capturing** turns what's playing into a new pattern, named after its number: JAM 05 if it becomes pattern 5. Each track gets the clip it's playing. Shorter clips repeat to fill the longest one. Stopped tracks are empty. A project holds up to 32 patterns, so capturing needs a free one.

## Jam, song and pattern

You play either the song, a pattern, or the jam; not two at once.

- If the song or a pattern is playing, the first launch starts the jam with every track carrying on where it was.
- If nothing is playing, the first launch starts the jam with every other track stopped.
- Starting the song, or a pattern from the Pattern screen, takes over from the jam.
- On the handheld, **START** on any other screen stops a jam that's playing.

The jam's clips run their patterns' [motions](12-shaping-the-sound.md#motion).

## Live effects

Live effects are performance effects you hold down. Let go and everything is back as it was. They never change the patterns. You can hold more than one at once.

| Effect | Handheld (hold **L2**, then) | Mac (hold) |
|---|---|---|
| Low-pass sweep down, over about a second and a half | **L1** | **Z** |
| High-pass sweep up, over about a second and a half | **R1** | **X** |
| Tape stop | **R2** | **C** |
| Reverb throw (the tail rings on after you let go) | **Y** | **V** |
| Repeat the last 1/16 note | **X** | **B** |

On the handheld, the top line turns amber while L2 is held and lists the effects.

They act on every track, unless you take some out:

- **Handheld:** with L2 held, **A** takes the track under the cursor out, or puts it back in. While L2 is held, the tracks the effects act on are underlined.
- **Mac:** **L** takes the track under the cursor out or in. A track that's out has a grey line under its number. While you hold an effect, the tracks it acts on are underlined.

The reverb throw sends the tracks into the shared reverb, whose settings are on the [Mixer](07-mixer.md#the-shared-delay-and-reverb).

Next: [Song](09-song.md).
