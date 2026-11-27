# Notices

## MPC Plugin SDK dsp helpers (MIT)

ockm-dsp includes, but does not contain, these headers from inMusic's MPC Plugin SDK
(`framework/dsp/`): `math.h`, `biquad.h`, `onepole.h`, `oscillator.h`, `noise.h`.
MIT licence, Copyright (c) 2026 inMusic Brands. Projects that vendor them keep that notice.

## Plaits (MIT)

`third_party/plaits` holds the DSP of the Plaits macro oscillator by Emilie Gillet (Mutable Instruments), MIT,
Copyright 2012-2021 Emilie Gillet, at a pinned upstream revision with two small local changes. Its own notice, the
changes and the licence are in [third_party/plaits/NOTICE.md](third_party/plaits/NOTICE.md). Not an official Mutable
Instruments product.

## Ideas credited

- **The ladder of `core/pd.h`'s `PdBob`:** follows the equations of Miller Puckette's `bob~` (Pure Data's
  `extra/`, BSD licence, copyright 2015 Miller Puckette): a four-stage transistor ladder as a differential equation,
  solved by fourth-order Runge-Kutta. Written here from those equations, so instruments rebuilt from OCKM GENERATOR
  v1 sound as they did.
- **Diode-ladder filter (`voices/acid.h`):** its behaviour follows public circuit notes
  from the GPL-3 "DW-303" project. No code was copied. ockm-dsp stays MIT, and no GPL
  code may be added to it.
- **OCKM GENERATOR:** synth drum kits and other ideas there come from the PERF-1 firmware;
  credited in that project. The drum lab's 808, 909 and 909 long kits (`voices/lab_drums.h`)
  are OCKM's own settings for its own voices, after that idea; no code or sounds were copied.
