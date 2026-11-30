# 7. Mixer

**Mixer** balances the 16 tracks. It has a strip for each track, two return strips for the shared delay and reverb, and the master. It looks and works the same on the handheld and the Mac.

The mixer works on **tracks**, not instruments. The same sound can be loud on one track and quiet on another.

## What's on screen

The strips sit side by side: tracks **01** to **16**, then **DL** (delay return), **RV** (reverb return) and **MS** (master). Each strip's number is at the top.

Each track's strip has:

- a **level** fader, from 0 to 400%. **100% is the original level**, not the top: it's marked with a line on the fader. 200% is about +6 dB and 400% about +12 dB, so you can lift a quiet sound.
- a **pan** bar under the fader, centre by default;
- **M** (mute) and **S** (solo) under the pan. M lights red when the track is muted, S lights when it's soloed;
- a **meter** beside the fader: green, amber above about -6 dB, and red when the track reaches 0 dB.

A track that can't be heard, because it's muted or another track is soloed, has a grey fader.

The line at the bottom of the screen gives the chosen strip in words: the track's number and name, its level in % and dB, its pan, and whether it's muted or soloed.

![The Mixer on the handheld, playing: 16 tracks, then the delay (DL) and reverb (RV) returns and the master (MS)](../images/handheld-mixer.png)
*The Mixer on the handheld, playing: 16 tracks, then the delay (DL) and reverb (RV) returns and the master (MS).*
![The Mixer on the Mac](../images/mac-mixer.png)
*The Mixer on the Mac.*

## Controls

| | Handheld | Mac |
|---|---|---|
| Choose a strip | **◀▶** | **← →**, or click the strip |
| Jump four strips | **L1 / R1** | **[ / ]** |
| Level (5% steps) | **A+▲▼** | **⌥↑↓**, or click or drag on the fader |
| Pan (5% steps) | **A+◀▶** | **⌥← →** |
| Mute | **X** | **M** or **X**, or click **M** |
| Solo this track alone | **Y** | **S** or **Y**, or click **S** |
| Add a track to the solo, or take it out | **B+Y** | **⇧S** or **⇧Y** |
| Reset the strip | **B+A** | **Delete** |
| Play or stop | **START** | **Space** |
| Back to the pattern | **SELECT+▲** | **Escape**, or **⌘2** |

**Solo** works the same on both. **Y** (or **S** on the Mac) solos the track on its own and clears any other solo. Press it again on that track and every track comes back. To solo several tracks, add each one with **B+Y** (**⇧S** on the Mac).

**Reset** puts a track back to 100%, centre, not muted and not soloed.

A muted track stays silent even if it's soloed. Muted tracks keep playing silently, so unmuting brings a held sound straight back.

## The shared delay and reverb

Every instrument can send to one shared **delay** and one shared **reverb**. How much each instrument sends is set on the instrument (see [Effects](12-shaping-the-sound.md#instrument-effects)). The returns, and their settings, are here in the mixer on both devices.

**Delay** (the **DL** strip)

- **Level**: how loud the echoes are. 40% to start with.
- **Time**: 1/16, 1/8, dotted 1/8, 1/4 or 1/2 note, in time with the tempo. 1/8 to start with.
- **Feedback**: how many repeats, 0 to 85%. 35% to start with. The repeats bounce between left and right.

**Reverb** (the **RV** strip) is the plate reverb from Mutable Instruments Rings.

- **Level**: how loud the reverb is. 35% to start with.
- **Size**: from a small room to a long hall, 0 to 100.
- **Tone**: from dark to bright, 0 to 100.

Choose the **DL** or **RV** strip. Its fader is the level. The other two settings are under the strip, as letters: **T** and **F** (time and feedback) on DL, **S** and **T** (size and tone) on RV. The bottom line shows all three, with the chosen one marked.

| | Handheld | Mac |
|---|---|---|
| Choose level, then the other two settings | **▲▼** | **↑↓** |
| Change the chosen setting by 1 (time by one step) | **A+◀▶** | **⌥← →** |
| Change it in bigger steps (5 for levels and feedback, 10 for size and tone) | **A+▲▼** | **⌥↑↓** |
| Back to the starting settings | **B+A** | **Delete** |

The settings belong to the project, so they're the same for every instrument.

## Master

The master is the level of the whole mix, from 0 to 100%. A new project starts at 70%.

- On both devices, it's the **MS** strip here (**A+▲▼**, or **⌥↑↓** on the Mac; **B+A** or **Delete** puts it back to 70%), and **MASTER** on the [Project](04-project.md) screen's strip.
- On the handheld it's also in **MENU → Master volume**.

The MS strip has a meter for the whole mix, but no pan, mute or solo.

Turning tracks up a long way can push the master into its soft saturation. That's fine as an effect, but turn the master or the tracks down if it sounds squashed.

Next: [Jam](08-jam.md).
