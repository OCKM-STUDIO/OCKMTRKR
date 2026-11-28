# 7. Mixer

**Mixer** balances the 16 tracks. It has a strip for each track, two return strips for the shared delay and reverb, and the master.

The mixer works on **tracks**, not instruments. The same sound can be loud on one track and quiet on another.

## What's on screen

Each track's strip has:

- a **level** fader, from 0 to 400%. **100% is the original level**, not the top: 200% is about +6 dB and 400% about +12 dB, so you can lift a quiet sound.
- a **pan**, centre by default;
- **M** (mute) and **S** (solo);
- a **meter**. Orange means the track is at or over 0 dB.

On the handheld, the strips are side by side, with the track names under them. After track 16 come **DL** (delay return), **RV** (reverb return) and **MS** (master).

<!-- SCREENSHOT: handheld Mixer, playing, one track soloed, cursor on the RV strip -->
<!-- SCREENSHOT: Mac Mixer area, playing -->

## Controls

| | Handheld | Mac |
|---|---|---|
| Choose a strip | **◀▶** | **[ / ]**, or **Tab / ⇧Tab** through every control |
| Level | **A+▲▼** | Drag, or **arrows** (**⇧+arrows** by 10) |
| Pan | **A+◀▶** | Drag, or **arrows** |
| Mute | **X** | **M**, or click |
| Solo | **Y** | **S**, or click |
| Back to the pattern | | **Escape** |

**Solo on the handheld.** **Y** solos a track on its own, clearing any other solo. **Y** again on that track brings every track back. **B+Y** adds a track to the solo, or takes it out.

**Solo on the Mac.** You can solo several tracks. **Clear mute / solo** brings everything back without touching the levels.

A muted track stays silent even if it's soloed. Muted tracks keep playing silently, so unmuting brings a held sound straight back.

## The shared delay and reverb

Every instrument can send to one shared **delay** and one shared **reverb**. The amount each sends is set on the instrument (see [Effects](12-shaping-the-sound.md#instrument-effects)). On the handheld, the returns are here in the mixer.

**Delay**

- **Level**: how loud the echoes are.
- **Time**: 1/16, 1/8, dotted 1/8, 1/4 or 1/2 note, in time with the tempo.
- **Feedback**: how many repeats, 0 to 85%. The repeats bounce between left and right.

**Reverb** is the plate reverb from Mutable Instruments Rings.

- **Level**: how loud the reverb is.
- **Size**: from a small room to a long hall.
- **Tone**: from dark to bright.

On the handheld, choose the **DL** or **RV** strip. Its fader is the level. **▲▼** picks the other settings, shown under the strip, **A+◀▶** changes the chosen one, and **B+A** resets the strip.

On the Mac, the shared delay (**Echo spacing**, **Feedback**, **Delay return**) and reverb (**Size**, **Tone**, **Reverb level**) are in the Instrument area's **Effects** section (**⌘E**), beside the instrument's own sends. They're the same for every instrument.

A good place to start with the delay: send 35%, 1/8 note, feedback 35%, level 40%.

## Master

The master is the level of the whole mix. On the handheld it's the **MS** strip, the Project strip or **MENU → Master volume**. On the Mac it's **Level** at the top of the window.

Turning tracks up a long way can push the master into its soft saturation. That's fine as an effect, but turn the master down if it sounds squashed.

Next: [Jam](08-jam.md).
