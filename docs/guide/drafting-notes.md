# Drafting notes for Simon

Things I wasn't sure about while writing the first draft, and decisions I've left for you. Each open question is also marked in its chapter with `<!-- CHECK: … -->`, which won't show when the Markdown is rendered.

## Questions about how things work

1. **Voice costs (chapter 13).** The README gives costs for the bass, Mono, FM Kit, keys and track effects, but not for a sample or for Plaits, Braids and Rings. I put a sample at "about 1%", worked back from the track-effects line ("about the cost of a sample voice"). Please give real figures, or I can run `voice_bench` if you'd like.
2. **Instrument type letters on the Mac (chapter 6).** The handheld's list shows S, #, P, B, R, b, 3, M, F, K. I didn't check whether the Mac's list shows them too.
3. **Saving your own presets (chapter 11).** The README says saving your own BSS and 03 presets "isn't there yet" on the Mac. Is preset saving there for Mono, FM Kit and keys? Is there any preset saving on the handheld?
4. **Unsigned Mac app (chapter 13).** If the release isn't notarised, people need to right-click and Open the first time. Should the guide say so?
5. **Mac export with samples (chapter 13).** There's no Mac equivalent of the handheld's Export with samples. Moving a project from Mac to handheld means copying samples by hand. Worth adding before the guide goes public?
6. **The Library and Sample Play (chapter 10).** The Mac library reads Sample Play's Smartscan catalogue and defaults to `~/Music/SAMPLES_TO_GO`. Other people won't have either. I kept the description general; should the default folder change, or should the guide explain how to point it elsewhere?
7. **"What it doesn't do yet" (chapter 1).** No audio export, no MIDI clock sync, a 60-second sample limit. Is this right, and do you want it in a public guide?

## Things I found that look inconsistent

These are in the code or README, not the guide. I haven't changed any code.

- **Y+B or Y+X pastes an instrument?** On the handheld, a comment in `main.cpp` (line 244) says "Y + X pastes it into another slot", but the code and the hints use **Y+B**. The guide says Y+B.
- **A+◀ from no effect.** The README says it "goes straight to Q". Since M (motion) was added, it now wraps to **M**, the last effect. The guide just says "A+◀▶ chooses an effect".
- **README, shared reverb.** It says the reverb settings are on the Project screen (SHARED REVERB). They're now on the Mixer's RV strip.
- **README, Scope section.** It says there's no reverb, resonance, time-stretch or transient detection, and that the engines are Braids and Plaits. All of those now exist.
- **README, "Patterns & Song… (Command-P)".** ⌘P also auditions in the synth page. It works because of focus, but it may confuse people. The guide uses ⌘6 for Song.
- **Handheld sample search order.** The README's handheld start-up section says saved path, beside the project, then the samples folder. The Mac also searches the project's folder by name. The guide describes both as they are.

## Decisions I left for you

- **The website's format and tooling.** I've written plain Markdown, one file per chapter, with relative links between them (`04-project.md#tracks`). That works on GitHub, in most static site generators (MkDocs, Docusaurus, Jekyll, Hugo, Astro) and in Notion or a CMS by paste. I haven't chosen one. What does your website use?
- **How the guide treats the two devices.** I wrote one guide with Handheld and Mac columns side by side, as asked. If most readers will only own one device, two separate guides (or a switch on the website) might read better. Worth deciding before the screenshots.
- **Chapter split.** The brief's "each area in turn" became six chapters (4–9), one per area, so the website can link straight to each.
- **Notation.** I used ◀▶▲▼ for the D-pad, **A+◀▶** for "hold A, press ◀ or ▶", and Mac symbols (⌘ ⌥ ⇧). These need a font with the arrow glyphs.
- **Level of detail.** I left out the project-format version history, the build instructions and Sample Play internals. I kept the voice-cost table because handheld users will hit the budget.
