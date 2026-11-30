# OCKM TRKR: detailed notes (developer reference)

> **Note (30 November 2026):** this was the project README until the beta. It is a long, detailed reference written mostly about the Mac app before its rework into six tabs, and parts of it are out of date (for example the Scope section, the Table name, now Shape, and the Mac's old panels). For how the app works now, read the [user guide](../guide/index.md). For building and testing, read [building.md](building.md).

A personal macOS sampler with Braids, Plaits and Rings synthesizers and a simplified tracker interface. This first prototype is a new native Mac implementation; it does **not** run the Polyend firmware, original UI, sequencer, or audio engine. The upstream source was inspected and is retained under `vendor/tracker-ce` as a reference for future porting work (commit `998b06d40bd0d99de9ce92874bf2732298ca3fa7`). No Polyend code or proprietary synth libraries are linked. The MIT-licensed Braids and Plaits DSP by Emilie Gillet are vendored separately and built into the app; see THIRD_PARTY_NOTICES.md for pinned revisions and the documented local Braids fix.

The app was previously called OCKM TRACKR, and before that Tracker Mac. Its executable name, bundle id and support folder are unchanged, so saved sessions, favourites and MIDI preferences still open. Projects are now saved as `.trkr`; older `.trackermac` projects still open, and the session recovery file is carried over to `Recovery.trkr` the first time.

## Open

Double-click `build/OCKM TRKR.app`. To rebuild, run `./run.sh`; it needs the Xcode Command Line Tools and CMake 3.20 or newer (`brew install cmake`). macOS 13 or newer is required. The build targets the architecture of the Mac on which it runs. `./run.sh --build` builds without opening; `./run.sh --list-midi` lists the MIDI inputs macOS exposes.

## The six areas

The Mac is laid out like the handheld: one window with a tab bar for **Project** (⌘1), **Pattern** (⌘2), **Instrument** (⌘3), **Mixer** (⌘4), **Jam** (⌘5) and **Song** (⌘6), also in the View menu. The transport, tempo, level, swing and MIDI input stay at the top whichever area is showing. Outside Pattern, **Tab** moves through the area's controls and **Escape** goes back to the pattern. All six are in their tabs now.

**Jam** is the handheld's JAM: every track plays its own pattern as a clip, launched on the quantise (**Launch on**: now, a beat, a bar, 2, 4 or 8 bars; **[ ]** change it). The grid has the tracks across and the patterns down; a blue cell has notes, green is playing (with a bar showing how far through), and a blinking cell is waiting to launch. **Arrows** move; **Return** launches the clip under the cursor on the quantise, **Option-Return** at once, **Shift-Return** the whole row; **Delete** stops the track, **Shift-Delete** everything; **Space** starts the row or stops. Click launches, Option-click now, Control-click (or right-click) stops. **Live effects** are held keys: **Z** low-pass, **X** high-pass, **C** tape stop, **V** reverb throw, **B** repeat, on the tracks marked for them (**L** takes the track under the cursor in or out; an unmarked track has a grey line under its number). **Capture as pattern** turns what's jamming into a new pattern, each track from its clip.

**Project** is the overview, as on the handheld. The **patterns** are on the left, with their length and how often the song plays each; **+ New**, **Duplicate** and **Edit** (to the Pattern area), and the length **new patterns start at**. On the right, the chosen pattern's **name** and **length**, then its sixteen **tracks**: name, note columns, the motion each runs in this pattern, and how many notes. Under them, the chosen track: its **name**, **− / + Column**, its **motion in this pattern** (from step 1; motions are made in Instrument › Motion), and its **track effects** (FX 1 and FX 2, the same in every pattern; **Track Effects… / Shift-Command-T** comes here). The pattern and track you pick here are the Pattern area's too. Duplicating a pattern copies its tracks' motions.

**Instrument** lists the 48 instruments on the left; pick one and its **Sound** (the synth page: model, presets and controls, or Create synth for an empty or sample slot), **Effects** (filter, delay send, level, drive, EQ, reverb), **Shape** and **Motion** show on the right, one at a time. **Synth… / Shift-Command-S**, **Effects… / Command-E** and **Shape… / Command-T** go straight to their section. **Edit Sample…** (Shift-Command-E) still opens the sample editor as a sheet over the window, with its own Apply and Cancel, and **Library…** the sample library. With Command-1 to 6 now the areas, the synth's own number keys take Option: **Option-Command-1, 2, 3** focus Category, Model and Presets, and **Option-Command-4 to 9** show the Braids, Plaits, Rings, BSS, 03 and FM Kit pages (with Shift, use that engine). **Command-P** auditions while the synth shows.

## Play

1. Connect the MPK mini Plus over USB. It should be selected automatically when an input containing “MPK” appears. Otherwise choose it in **MIDI INPUT**; **Refresh MIDI** rescans devices. Explicit selections are remembered across launches, including “No MIDI input.” A selected device is reconnected when it returns; unrelated MIDI notifications no longer interrupt held notes.
2. Select a track by clicking its column, then choose an instrument in the **Instrument Bank** menu. Play the keyboard or click **Audition C4**. The bank has 48 slots; instruments 01–04 start with generated demo sounds.
3. Open **Sample Library…**, choose a sound, choose an instrument slot, and click **Assign to slot**. **Choose file…** inside the library lets you browse audio elsewhere on your Mac (WAV, AIFF and other formats supported by macOS). Samples up to 60 seconds are decoded into stereo memory at 48 kHz. Set **Root note** to the note at which the sample should play at its original speed. The default is MIDI 60 (C4).
4. **One-shot** lets percussion finish after releasing a key. Otherwise key release fades the note out. Sustain pedal CC64 is supported. MIDI keys and pads both play the selected instrument chromatically, on any MIDI channel. There is no separate drum-pad mapping yet.

With the grid’s Note field selected, the computer keyboard plays notes: `A W S E D F T G Y H U J K O L P ;`. `Z` / `X` change octave. Click the grid first if a control has keyboard focus.

Audio uses the Mac’s default output. **Level** controls the mix. **Panic** silences active voices; **Stop** also stops the sequencer. Moving focus to another window releases held computer-key notes. MIDI playback remains available in the background.

## Sample library and Sample Play

Open **Sample Library…** (or **Command-B**) to browse `~/Music/SAMPLES_TO_GO`. Search filenames, packs and folders; filter by pack, sound category, loop/one-shot, key, BPM range, duration and dark/bright/tonal character. Sort by name, pack, BPM or duration.

Select a row to automatically hear up to ten seconds without changing the tracker’s instruments. Selecting another sound stops the previous preview; arrow keys work too. Use **Preview** to replay the selected sound or **Stop preview** to silence it. Choose an **Instrument slot**, then **Assign to slot**. The slot menu shows each instrument number and its current sound, or **Empty**. Successful assignment returns you to the tracker with that instrument selected. The browser defaults to the selected instrument if it is empty; otherwise it suggests the first empty slot. **Choose file…** adds a file from elsewhere on your Mac to the current browsing session so it follows the same preview-and-assign flow. You can also drag a row, or an audio file from **Sample Play** or Finder, onto a tracker step: this reuses an existing matching sample or fills an empty bank slot, and inserts it at that step. A drop outside the grid adds the sound to the bank without changing notes. Loading preserves that instrument’s root note and one-shot setting; adjust those for the new sound. Replacing an instrument changes every step referencing it; the app asks before replacing one that is used in the pattern. Key metadata is a pitch class, not a reliable root-note octave, so it is not applied automatically.

**Favourite** adds or removes a file from OCKM TRKR’s own collection, and **Favourites only** filters it. These references live in `~/Library/Application Support/Tracker Mac/Favourites.json`; they do not move or copy samples or modify Sample Play packs.

The browser reads Sample Play’s existing Smartscan catalogue, checking file size and modification time before using each record. Estimated tempo and key show **≈**, with their source below the selected sample. Instrument categories use filename and folder keywords. Unknown data remains blank and does not match a specific musical filter. New or changed files remain searchable without analysis: open Sample Play to let Smartscan analyse them, then use **Refresh library** in OCKM TRKR. The browser does not write to Sample Play’s catalogue or rerun its audio analysis.

Samples over 60 seconds remain available for preview but cannot be loaded into this prototype until trimmed externally. Library loading and filtering run in the background. Original sample files remain in place.

## Braids synth instruments

Press **Shift-Command-S** or click **Synth…**. The editor suggests the first empty instrument slot when the current slot contains a sample. Press **Space** on **Create synth in this slot**; focus moves to **Category**. Choose a family, then a model: Classic synths, FM & metallic, Wavetables & digital, Voices & formants, Plucked strings & wind, Drums & percussion, or Noise & textures. **All models** retains the full 47-model list. Browsing categories leaves the active sound unchanged until you select a model. This is the Braids oscillator in an independent desktop adapter, not a copy of the M8 firmware.

**Tab / Shift-Tab** moves between enabled controls; **arrows** adjust by 1, **Shift-arrows** by 10. **Timbre** and **Colour** each have a model-specific explanation beneath their slider, also available as a tooltip and accessibility help. Attack, Decay and Release range from 2 ms to 5 seconds; Sustain sets the held level. Changes affect sounding synths, except parameters overridden by their tracker row. Changing a model restarts its oscillator, so choose it between notes for a seamless performance. Patch settings are saved but are not part of pattern undo.

**Option-Command-1** focuses Category; **Option-Command-2** focuses Model. Use Space to open either menu, arrows to browse and Return to choose. **Option-Command-4** shows the Braids page and **Option-Command-5** shows the Plaits page. Browsing a page does not change the slot. **Shift-Option-Command-4** puts Braids in the current slot and **Shift-Option-Command-5** puts Plaits there. Each switch starts from that engine's own default model; a Braids model number is never reused as a Plaits model. **Shift-Command-F** toggles the active model as a favourite; the **Favourites** category shows your starred choices. Model stars are remembered across app launches and projects, separately for each engine. Saved presets also appear here, prefixed **Preset ·**, and recall the full sound into the engine that saved it. **Command-P** auditions C4 while the synth window is active.

## Plaits synth instruments

Plaits sits beside Braids. A slot is a sample, a Braids patch, or a Plaits patch. Open the synth window with **Shift-Command-S**, then **Option-Command-5** for the Plaits page (or choose **Plaits page** at the top). Pick a model to fill the current slot. Plaits has 24 models in firmware order, from Analog VCF through the hi-hat. Its tone controls are **Harmonics**, **Timbre** and **Morph**. Pattern steps still store only the instrument number. **TIM** automates Timbre and **COL** automates Morph. Harmonics stays with the patch.

Plaits presets are a separate list from Braids presets. Saving on a Plaits slot writes to the Plaits list. Recalling that preset always opens Plaits, even if the slot was Braids. A Braids preset always opens Braids. The two lists can use the same name. Favourites are separate as well.

## Rings synth instruments

Rings, Mutable Instruments' resonator, is the third engine. **Option-Command-6** shows the Rings page; **Shift-Option-Command-6** makes the current slot Rings. Each note strikes or plucks it with Rings' own exciter, and each note is its own voice, so the track's pan, filter and envelope apply. Rings has six models in its own order: Modal resonator, Sympathetic strings, String, and its bonus modes FM voice, Sympathetic strings in key, and String and reverb. Its tone controls are **Structure**, **Brightness**, **Damping** and **Position**; **TIM** automates Brightness and **COL** automates Damping. A new Rings slot holds at full and releases slowly, so Damping shapes the ring, and a new note on the same column lets the last one ring out over its release instead of cutting it. Rings has its own preset and favourite lists.

## BSS and 03 bass instruments

**BSS** (OCKM BSS's soft bass) and **03** (OCKM-03's acid bass) come from OCKM's ockm-dsp, the same sound as the apps. Unlike the other synths they are **mono, one note at a time on each track**. A new note takes over the one sounding, which is what lets it slide, and each makes its own envelope (TRKR's attack, decay, sustain and release don't apply). Chords (Q) play just their root.

- **BSS** has sixteen controls in four pages, as the plugin: MAIN (cutoff, decay, resonance, env amount), TONE (sub, saw, detune, tone), AMP (attack, sustain, release, vel > filter) and MORE (glide, drive, swarm, gate). The sub sounds an octave below the note. 19 presets: the plugin's nine and the app's ten.
- **03** has the app's eight and a gate: MAIN (cutoff, resonance, env mod, decay), MORE (accent, slide time, grit, wave) and NOTE (gate). Grit is drive, then overdrive, then a muffler, with the level kept even, as in OCKM-03. 17 presets: the app's own, without its echo (send to TRKR's delay instead).
- **A** on a step (shown ACD on the Mac): **ACC** an accent, **SLD** a slide from the note before (it glides there without a new attack; BSS's glide time is its Glide control, 03's its Slide time) and **BTH** both. A slide after an OFF glides in from where the last note was.
- **Gate**: how long a note from a pattern lasts, in steps (1, 2, 4, 8 or 16), before it lets go and its release rings on; **Hold** keeps it until the next note or an OFF. Both start at 1 step, like a 303, so a lone note doesn't drone. If the next note in the column slides (SLD or BTH), the note holds on until it, so slid notes tie however far apart. A note played live lasts as long as it's held.
- **T** moves the cutoff and **B** the envelope depth (BSS's env amount, 03's env mod), on a note's step, on blank steps under a held or sliding note, and in tables, so a table sweeps the filter within a step.

On the handheld they're **Bass… → BSS…** and **Bass… → 03…** in an instrument's menu. The Synth editor shows one page at a time; **◀▶** turns the page. In the instrument list they're marked **b** and **3**. On the Mac, the Synth window has a **BSS page (⌥⌘7)** and an **03 page (⌥⌘8)**; Shift with the number uses that engine in the current slot. Each shows a slider for every control, in page order, in place of the model browser, and the Presets menu holds the built-in sounds (saving your own BSS and 03 presets isn't there yet). Patterns show and type **A** as ACD. On the handheld a BSS costs about 4.5% of the processor (3% without Swarm) and an 03 about 6.8%, measured with `voice_bench --bass`; the voice budget counts them. Projects saved before Gate existed open with it at 1 step.

## OCKM Mono: basses and leads

**Mono** is OCKM GENERATOR's ten mono engines, from ockm-dsp, the same sound, in one instrument: **Engine** picks FM bass, wide bass (a reese), donk, raw bass, pulse bass, DX lead, sync lead, analogue lead, supersaw or raw lead. Each engine has its own three knobs, named for it on screen (the DX lead's are brightness, character and detune; the supersaw's spread, cutoff and drift), then a decay and a level in dB. Choosing another engine starts it from its own knobs. 30 presets: v1's sounds for each engine.

Like BSS and 03 it's **mono, one note at a time on each track**, and takes **A** on a step: **ACC** accent, **SLD** slide, **BTH** both. A note lets go by itself shortly after it starts, so its Decay is how long it sounds. **T** and **B** move the first two knobs. On the handheld it's **Bass… → Mono…**, marked **M** in the instrument list; on the Mac, the **Mono page** in the Synth window's page menu. On the handheld, measured with `voice_bench --mono`, FM bass costs about 2.2% of the processor a track, DX and sync lead 3.3–3.8%, donk 4.3%, and the filtered engines (wide, raw, pulse, analogue, supersaw, raw lead) 10–12.6%, so four or five of those fill the budget.

## FM Kit drums

**FM Kit** is OCKM FM Kit's eight FM drums, from ockm-dsp, the same sound as the plugin. An FM Kit instrument is **one drum**: the kit is the instrument type and each drum is a preset. The 64 presets are the plugin's eight kits (Init, Deep House, Warehouse, Minimal, Industrial, Rumble, Lo-Fi House, Acid Partner), one for each drum: kick, snare, clap, closed hat, open hat, low tom, high tom and perc. So a beat uses an instrument for each drum, as samples do.

- A hit rings out on its own envelope and frees itself; letting go doesn't stop it. A new hit in the same note column cuts the one before with a short fade, and an OFF cuts it within 35 ms. Hits on different tracks or columns overlap.
- The note tunes the drum from **C-4** (C-4 plays it as set; C-5 an octave up), up to the Tune control's ±24 semitones.
- Nine controls in three pages: MAIN (drum, tune, decay, tone), MORE (morph, drive, level) and FEEL (variation, vel > morph). Choosing another drum starts it from the Init kit's settings for that drum, as on the plugin.
- **T** moves Tone and **B** moves Morph on the hit's step (a drum takes them as it starts).

On the handheld, an instrument's menu is grouped so it stays short: **Sample…**, **Synth…** (Plaits, Braids, Rings), **Bass…** (BSS, 03, Mono) and **Drums…** (FM Kit) and **Keys…** (Rhodes, organ, piano, stab, hard stab). A family with one engine goes straight to its presets; **B** goes back up. In the instrument list FM Kit is marked **F**. On the Mac it's the **FM Kit page (⌥⌘9)** in the Synth window; ⇧⌥⌘9 uses it in the current slot. An FM Kit hit costs about 2% of the handheld's processor, measured with `voice_bench --drums`.

## Keys: Rhodes, organ, piano, stab and hard stab

Five keys from OCKM GENERATOR, from ockm-dsp, the same sound: **Rhodes** (FM body, tine, bark, tremolo), **Organ** (sine drawbars, a click, a sub), **Piano** (the house piano), **Stab** (four detuned saws, from a dub stab to a slow pad) and **Hard stab** (wide saws through a driven ladder filter). Each has v1's four knobs (MAIN) and a level in dB (MORE), and v1's three or four sounds as presets.

- Every note is a voice of its own and rings out on its own envelope (its Length); letting go doesn't stop it. A new note in the same column cuts the one before with a short fade, and an OFF cuts it within 35 ms.
- A chord goes across a track's note columns, a note in each, or with **Q**.
- **T** and **B** move the first two knobs (Rhodes: tone and bark; organ: drawbars and click; piano: brightness and octave; stab: brightness and detune; hard stab: cutoff and resonance), and follow a table as the note plays.

On the handheld they're under **Keys…** in an instrument's menu, marked **K** in the instrument list. On the Mac each has a page in the Synth window's page menu. On the handheld, measured with `voice_bench --keys`, a note costs about 1.9% of the processor (stab), 2% (organ), 2.9% (Rhodes), 4.7% (piano) or 10% (hard stab, whose seven layers make it the dearest by far).

The built-in presets (Plaits, Braids, Rings, BSS, 03, Mono, FM Kit and the keys) are listed in each page's Presets menu under your own saved ones.

**Shift-Command-P** in the synth window opens **Save preset…**. Give the sound a name and press Return to save its model, Timbre, Colour, Attack, Decay, Sustain and Release. **Option-Command-3** focuses the Presets menu; choose a name to recall it into the current synth slot (or an empty slot). Presets are available across projects and launches, and are also listed in Favourites. Filters, delay and track mix remain separate.

Tweaking a recalled preset marks it **(edited)**; the saved version stays unchanged until you save again. Saving an existing name asks before replacing that preset; a different name makes a new copy. Updating a preset never changes other instruments or previously saved songs. Songs embed their patch settings, so they still play without your personal preset library. Presets are stored locally in the app's preferences.

**Return / Escape** returns to the pattern. In the Note field, use the usual note keys and Write notes toggle, or your MIDI keyboard. A note generates that pitch; the sample Root and One-shot controls are disabled for synths. An **OFF note** releases the envelope. A new note on the same note column cuts the previous one with a short fade. **Audition C4** holds a synth for 0.6 seconds then releases it; **Silence / Panic** stops immediately. For a longer audition, hold a computer or MIDI key. Percussion models have their own internal decay; an envelope cannot extend a sound the model has already finished generating. For drum patches, try Sustain 0 with a short Attack and suitable Decay.

Synths use the same filters, pan, chance and delay as samples. Sample offset has no effect on a synth. In the FX field, **T** selects **TIM** (Timbre) and **B** selects **COL** (Colour); values are 0–100. Both work on blank-note rows and in **Command-F → Fill From/To**. They affect only the sounding sequenced voice in that note column, not live keyboard notes or other tracks. New notes start from the patch defaults unless their row supplies an override. Sample instruments ignore TIM and COL. There is still one effect command per row in each note column.

### Swing

**Command-G** focuses the Swing slider above the instrument bank. Use arrows to adjust; **Return / Escape** returns to note entry. **50%** is straight; **67%** is approximately a triplet feel; **75%** is the maximum. Swing delays alternate sixteenth-note rows: at 60%, each pair divides into 60% + 40%. Pair/bar length and BPM stay unchanged. It affects every sequenced track (including automation), not live notes or the delay's tempo clock. Swing saves with the project. Changes take effect on subsequent row intervals.

## Track mixer

Open the **Mixer** tab (**Command-4**, or **Mixer…** / **Shift-Command-M**). All sixteen tracks have a volume fader (0–400%, default 100%), stereo balance (centre by default), **Mute**, **Solo** and an output meter. Several tracks may be soloed together; a muted track stays silent even if it is soloed. On the handheld's MIXER, **Y** solos the track alone (clearing any other solo) and Y again on it brings every track back; **B+Y** adds a track to the solo or takes it out. **X** mutes. **Clear mute / solo** restores normal monitoring while keeping levels and pan positions. The mixer also exposes the existing master level. **100% is the original level**, not the ceiling: 200% gives about +6 dB and 400% about +12 dB. This lets you raise a quiet bass directly. Boost also raises that track’s delay send. The master still controls the overall mix; strong boosts can drive its existing soft saturation.

The controls follow **tracks**, not instrument slots: the same synth or sample can have different levels on different tracks. Live keyboard notes and audition follow the selected track's mix. Muted voices keep running, so unmuting resumes sustained sounds rather than retriggering them. Library previews remain independent.

Keyboard controls inside the mixer:

- **[ / ]**: previous / next track, focusing its volume fader.
- **Tab / Shift-Tab**: volume, pan, mute, solo, then the next track.
- **Arrows**: adjust the focused slider by 1; **Shift-arrows** by 10.
- **M / S**: toggle mute / solo for the track containing the focused control.
- **Space**: play / stop. **Return / Escape**: return to the pattern.

Faders and balance act after note velocity, row PAN and instrument filtering. Their changes are smoothed. Delay sends follow the faders, mute and solo; echoes already in the shared delay fade naturally. **Stop / Panic** clears them immediately. Track meters show the signal after the track controls, before master volume and the shared delay return; orange indicates a level at or above 0 dBFS at that point.

Mixer settings save in the current project format and in session recovery. Version 6 preserves every existing mixer value. Versions 1–5 open with all tracks at 100%, centred and neither muted nor soloed, preserving their previous sound. Named older projects are changed only when you save; old recovery is backed up before writing the new format. Mixer changes are not part of pattern undo. The main window is resizable; the mixer is a separate wide window.

## Patterns

Sixteen sample/synth tracks, 1–64 active rows per pattern (up to four bars), four rows per beat. New patterns start at the project's **new pattern length**, 32 rows unless you change it: on the Mac at the top of **Patterns & Song…** (Command-P), on the handheld as **NEW** on the PROJECT screen's strip (A+◀▶ by one, A+▲▼ jumps between 8, 16, 32, 48 and 64). The window opens wider and can be resized; scroll horizontally to reach every track. **Shift-Command-B** shows/hides the instrument bank to make more room. Keyboard navigation scrolls the cursor into view. Each track starts with one note column and can expand to four with **+ Column** / **Command-]**. **− Column** / **Command-[** removes the last column only when it has no notes, instruments or effects in any pattern. Counts are shared across patterns.

Each note column has **Note / Instrument / Velocity / Effect / Value**, with a `TRACK 01 · NOTE 1` header. Columns can use different instruments. They share their track's mixer controls, but each has independent note-off and step effects. Numbers are decimal. To enter a chord: set **Entry spacing to 0**, turn writing on with **Return**, enter a note, press **Tab**, enter the next note, and repeat. Move down with the arrows for the next chord. Simultaneously played MIDI/computer notes still record into the selected column; automatic chord distribution is not implemented. For a chord in a single note column, use the **Q** (chord) step effect.

**Length: … rows / Shift-Command-L** sets the current pattern’s length from 1 to 64. Shortened rows are hidden and skipped in playback, but their notes and effects are preserved; extend the length to restore them. Note entry, selection, paste and automation stay within the active rows. **Command-Z** undoes length changes. Copying a whole pattern copies its length. Swing pairs continue across pattern boundaries, including odd lengths.

Use the **Pattern** menu to choose a pattern, **+ Pattern** to create an empty one or **Copy… / Shift-Command-C** to copy a track or a whole pattern (up to 32 patterns; see Copying tracks and patterns). **Command-Option-Left / Right** changes the edited pattern. **▶ Pattern** loops that pattern; **Shift-Space** starts it from the cursor. Switching the editor does not switch a playing pattern.

Open the **Song** tab (**Command-6**, or **Song… / Command-P**) to arrange up to 128 pattern entries. The **Rows** column shows each pattern’s length; playback moves straight to the next entry after that many rows. Choose a pattern and **Add after selection**; repeat an entry to reuse that pattern. Changes to a repeated pattern affect every occurrence. **Move up / down** reorders entries; **Remove entry** removes the occurrence, not its pattern. At least one entry remains. Select an entry and **Play from entry**; the song loops at the end. In the list, arrows select, **Space** plays/stops, and **Return** edits the selected pattern. **Tab** visits buttons and the pattern chooser; **Escape** returns to the tracker. **Command-Shift-Space** starts song playback from the selected entry (or entry 1). Main-grid Space resumes the last chosen playback mode; the **▶ Pattern** button explicitly returns to pattern playback. The top display identifies the playing pattern/order position, independently of the edited pattern. Notes may sustain across pattern boundaries until retriggered or released.

**Return** toggles **Write notes**. While stopped, entering a note advances by **Entry spacing** (0–16 rows; 0 stays on the same row). **[ / ]** changes spacing without leaving the grid. During playback, notes are written into the currently sounding pattern and row; the editor follows that pattern when recording. Writing a note preserves its existing effect. A track can alternate instruments from step to step; the same instrument can play on several tracks. Each note column is monophonic: new notes replace the previous sound in that column with a short anti-click fade. Blank steps let it continue; **.** in the Note field inserts an OFF step with a release fade and advances by the entry spacing. Live audition remains polyphonic, with a shared pool of 64 voices including release tails.

| Shortcut | Action |
| --- | --- |
| Arrows | Move between fields and rows, continuing across note columns and tracks |
| Tab / Shift-Tab | Next / previous note column, same field |
| Control-Tab / Control-Shift-Tab | Next / previous track |
| Command-] / Command-[ | Add / remove a note column |
| Command-P | Patterns and song order |
| Command-Shift-B | Show / hide instrument bank |
| Shift-arrows or Shift-click | Extend a rectangular field selection |
| Command-A | Select all fields in the current track |
| Command-C / X / V | Copy / cut / paste selected fields |
| Command-D | Duplicate the selection immediately below |
| Command-F | Fill From/To automation across selected rows and tracks |
| Option-Left / Right | Adjust selected values by one; notes transpose by a semitone |
| Option-Up / Down | Adjust by ten; notes transpose by an octave |
| Delete | Clear selected fields (clearing an instrument also clears its note) |
| Command-Z / Shift-Command-Z | Undo / redo pattern edits |
| Space / Shift-Space | Play-stop from row 1 / restart from the cursor |
| Escape | Silence voices and clear the selection; Space stops the sequencer |
| ? | Open keyboard and effects help |
| Command-B | Open the sample library |

In the **Instrument** field, type 01–48 to choose a bank slot. In **Velocity**, type 001–127. Type digits consecutively; a 1.5-second pause starts a new number. The selected step’s instrument follows the cursor into the bank menu. You can also choose an instrument there and click **Use on step**; this retains an existing note and velocity, or inserts C4 into a blank/OFF step. Root note and one-shot are shared instrument settings.

Copy/paste is field-based: start the paste in the same field type that starts your selection. A note-only paste uses the current instrument if its destination has none. Paste and duplicate stop at the pattern edge without wrapping. Block value adjustments affect only the cursor’s field type; to transpose a block, leave the cursor in a Note field. Blank notes and OFF steps are not transposed. **Clear track** clears the active rows of the selected track; **Demo pattern** replaces only the current pattern. Both can be undone. Undo includes notes, instrument assignments, velocity, effects and block edits; Undo returns to the pattern being undone. It does not include pattern creation, song-order changes, column counts, sample replacements or instrument settings.

### Per-step effects

Select **FX** and press **P**, **O**, **C**, **L**, **H**, **D**, **T**, **B**, **K**, **R**, **Q** or **A**, then move right to type the value. **Command-K** sets **PIT** (K) on the current step from any field. Delete in FX removes the effect. On a note row, effects apply to that note. On a row with no note, **PAN, LPF, HPF and DLY** change the sequenced sound already playing in that note column, without retriggering it. Changes remain on that voice until another command changes them or the sound ends. New notes begin with instrument defaults unless their own row overrides them. These commands do not affect live audition voices or other tracks. An automation row with no active sound stays silent; starting playback halfway through does not reconstruct earlier notes. OFF notes still release that note column; their effect fields are ignored. Sample offset and probability require a note.

- **CHD** (Q): a chord from one note. The step's note plays with the shape's other notes, all in that note column, so one column holds a whole chord. The value picks the shape: 00 major, 01 minor, 02 7th, 03 major 7th, 04 minor 7th, 05 sus2, 06 sus4, 07 diminished, 08 augmented, 09 6th, 10 minor 6th, 11 add 9, 12 minor 9th (no 5th), 13 minor 11th (the dub-techno stab), 14 power (root and 5th), 15 root, 5th and octave, 16 octave. The Mac shows the shape's name in the value (MI7). The handheld shows it after the Q (QMI7) and spells out the notes underneath. Each chord note is quieter, so a chord is about as loud as one note. The next note, an OFF or clearing the step ends the whole chord, and PAN, LPF and the other changes on blank rows apply to every note of it. A chord uses a voice per note (up to four). A chord step can't carry another effect. Tables can't start chords, since they change a note that's already playing. On the handheld, A+◀ from no effect goes straight to Q, and X plays the chord.
- **ACD** (A): for BSS and 03 only. 00 ACC accent, 01 SLD slide from the note before, 02 BTH both (see BSS and 03 above). Other instruments ignore it.
- **PAN**: stereo balance, 000 left / 050 centre / 100 right. Defaults to centre.
- **OFF**: sample start offset, 000–099 percent of the sample. Defaults to the beginning. This FX code is separate from an OFF note, which releases that note column.
- **PIT** (K): this step's pitch, up or down by up to 24 semitones, shown as +07 or −03. Press **K** in the effect field, or **Command-K** from any field: that sets K at no change and moves to the value. Type the semitones (00–24); **minus** flips the direction; **Option-Left / Right** nudges it. It works on samples, slices and synths, for that step only.

### Instrument level and matching

Every instrument has a **Level** (−24 to +12 dB, in **Effects… ⌘E** on the Mac, the LEVEL row on the handheld) applied to every note it plays. When a sample or a synth preset is loaded, its level is **matched**: TRKR measures how loud it sounds while it plays (K-weighted, as loudness meters do, so a deep bass gets the lift ears need; silence and tails don't count) and sets the level that brings it to a common loudness, so new sounds start out even. **Match** (A on LEVEL on the handheld) does it again; set it by hand to taste. Previews play at the matched level, so what you hear while choosing is what a step plays (at velocity 100). The track mixer and the master volume then balance the whole arrangement.

### Notes are real pitches

A note means the same pitch on every instrument: **C4 is middle C** (MIDI note 60, as on Roland gear; Ableton calls it C3), and A4 is 440 Hz. Braids, Plaits and Rings play notes at those pitches; for their drum models the note is the drum's tuning. A sample's **ROOT** is the note it really is: when a sample is loaded, its pitch is detected and ROOT set to the nearest note, so an A3 bass played on A3 sounds as recorded and a bass line written from note names is in key. Detection finds the right note about 9 times in 10 but can be an octave out on bright sounds; correct ROOT by an octave if so. Drums and noise have no clear pitch and get C4, which plays them as recorded. The note an instrument is auditioned on is always shown (a preset's own note, a sample's ROOT).

### Slices on keys

Tick **Slices on keys** beside One-shot and the instrument's notes choose its chops instead of its pitch: **C-4 plays slice 1, C#4 slice 2**, and so on up to 64. The pattern shows them as **#01, #02…** in gold, or red when the sample hasn't got that slice (those steps are silent). With no chops, #01 is the whole sample. The first time you apply chops in the sample editor, Slices on keys switches on by itself; untick it to play the sample by pitch again, keeping the chops. Because the note picks the slice, the step's effect stays free: a chop can have a filter, pan, delay, chance, offset (within the slice) or K. **Pitch** and **Fine** in the sample editor pitch the whole sample, every note and slice: −24 to +24 semitones and −50 to +50 cents.

### Tempo and pitch, apart (Loop BPM, Sync, Stretch)

In the sample editor, **Loop BPM** is the loop's own tempo: guessed from its file name ("Break 120", "124 BPM") or its length when it's loaded. Tick **Sync** and it plays at the project's tempo. With **Stretch** off, that's turntable style: faster is higher, as is Pitch. With **Stretch** on, tempo and pitch are independent: a synced loop keeps its key at any tempo, and Pitch changes the key without changing the tempo. Stretching is done once, in the background, when a setting or the project's tempo changes (Signalsmith Stretch); slices and trims move with it. Drums stretch cleanly; vocals and chords are best within about ±10%.
- **CHN**: probability, 000–100 percent. Defaults to 100. A skipped note leaves the previous voice playing.
- **LPF** / **HPF**: low-pass / high-pass cutoff, 000–100 mapped exponentially from 30 Hz to 18 kHz. Defaults to 070 / 030. Overrides the instrument filter for that note.
- **DLY**: delay send, 000–100 percent. Defaults to 050. Overrides the instrument send for that note, including zero to keep one note dry.
- **REV** (key **R**): reverb send, 000–100 percent. Defaults to 050. Overrides the instrument's reverb send for that note: throw one snare into the reverb, or keep one note dry.

### Fill From/To automation

1. Select a range with **Shift-arrows** (or **Command-A** for the whole current track).
2. Press **Command-F** or click **Fill From/To…**.
3. Choose **Low-pass cutoff**, **High-pass cutoff**, **Delay send**, **Pan**, **Timbre** or **Colour / Morph**. Use the popup’s arrow keys to choose; **Tab / Shift-Tab** moves between controls.
4. Enter **From** and **To** values, 0–100. **Return** fills; **Escape** cancels.

The sheet shows the captured row and track range. Fill replaces **FX + Value** in **all note columns** of the selected tracks on every row in that range, including rows without notes, regardless of which field you used to make the selection. It preserves all notes, instrument numbers and velocities. Selections spanning several tracks receive the same ramp on each track. Values are evenly spaced and rounded to whole numbers, top to bottom; descending and constant ramps work too. A single-row fill uses From. **Command-Z** undoes the whole fill, and Shift-Command-Z redoes it.

For a filter sweep, trigger a sufficiently long sample on row 1, select rows 1–16, then fill **LPF 020 → 080**. Later rows change the already-playing sample; no repeated notes are needed. A short drum hit cannot keep sweeping after it has ended. These are per-row values with short smoothing for pan/filter/send changes, not continuously drawn automation curves. A later DLY command can change delay send while leaving a previous filter command active on the same sustained voice. The single FX column still permits one command per row.

### Instrument filters and delay

Open **Effects…** or press **Command-E**. Choose an instrument, then **Off**, **Low-pass** (softens highs) or **High-pass** (removes lows), and adjust **Cutoff**. The panel shows the actual frequency as well as the 0–100 tracker value. Filters are two-pole, without resonance. **Delay send** feeds that instrument into the shared stereo delay. These defaults apply to live audition and sequenced notes, and remain with the instrument slot when its sample is replaced. Changes affect currently sounding voices smoothly, except where a row has explicitly overridden the setting.

The shared delay offers **1/16, 1/8, dotted 1/8, 1/4 and 1/2 note** spacing, synced to the project tempo. **Feedback** controls repeats (0–85%); **Delay return** controls their level (0–100%). Feedback crosses the stereo channels. Filtered audio feeds the delay; changing the filter does not re-filter echoes already in the delay. Stop, Panic, changing a sample, or opening a project clears the tail. Playback restarts can retain an existing tail unless you stop first. Library previews remain dry.

Start with **Delay send 35%**, **1/8 note**, **Feedback 35%**, **Delay return 40%**. Use **Audition C4** in the panel, or start the pattern before opening it. Tab moves through the controls and arrow keys adjust them; Return returns to the pattern. The filter and delay settings save with the project, but are not included in pattern undo. Step LPF/HPF/DLY edits are undoable. A row has one effect column, so use instrument defaults when you want filtering and delay together.

### Drive, EQ and the shared reverb

The right-hand side of **Effects…** has, for each instrument: **Drive type** and **Drive** (0 is off), a three-band **EQ** (Low below 120 Hz, Mid at a frequency you choose from 200 Hz to 8 kHz, High above 8 kHz, each ±12 dB) and its **Reverb send**. Every note the instrument plays goes through its filter, then drive, then EQ. The drive types are **Soft** (warm, tape-like), **Hard** (clipped, gritty), **Fold** (loud peaks fold back down, metallic) and **Crush** (fewer bits and a lower sample rate). Soft, Hard and Fold keep about the same level as you turn them up, so they get dirtier rather than louder. Each note is driven on its own, so a chord stays clear rather than turning to mush.

The **shared reverb** is Mutable Instruments Rings' plate reverb: **Size** (small room to long hall), **Tone** (dark to bright) and **Reverb level**. Every instrument can send to it, and the R step effect sets the send for one note. On the handheld, the same settings are on the Instrument screen (scroll down past CUTOFF) and on the Project screen (SHARED REVERB). The EQ is one row there, showing its bands (L+3 M-2 H0, or FLAT); **A** opens a box with LOW, MID, MID AT and HIGH: ▲▼ picks one, A+◀▶ changes it, B+A makes it flat, X plays and B closes. Effects on whole tracks will come later.

These are this app’s first effect commands, not Polyend/M8 project-compatible commands. The keyboard design borrows the M8’s consistent fine/coarse editing and contextual help, using familiar Mac selection and clipboard shortcuts. [M8 operation manual](https://cdn.shopify.com/s/files/1/0455/0485/6229/files/m8_operation_manual_v20260421.pdf?v=1776791699).

**New** (or **Command-N**) starts a fresh project: one empty 32-row pattern (new patterns start at 32 rows), 120 BPM, straight swing, default mixer and effects, the demo sounds in instruments 01–04 and the other 44 slots empty. It asks first if there are unsaved changes, clears pattern undo, and forgets the previous file name so the next **Save…** asks where to save. Synth presets, favourites and MIDI selection are kept, as they are not part of a project.

**Save…** writes a `.trkr` JSON project (re-saving an older `.trackermac` project offers the same name with `.trkr`) containing all patterns and song order, tempo, level, root notes, one-shot settings, and absolute paths to samples. Keep the original sample files in place; audio is not embedded. **Open…** validates the project and loads all required samples before replacing the current project. Your current session is saved automatically about every two seconds after edits, and again on normal close. It reopens with playback stopped. Recovery lives in `~/Library/Application Support/Tracker Mac/Recovery.trackermac`; it is separate from named project files. Use **Command-S** to save a named project and **Command-O** to open one. Opening another project or starting a new one prompts you to save unsaved changes. If automatic recovery cannot be written, closing offers a manual save or cancellation. A failed recovery is preserved rather than replaced silently. Recovery still references original sample files, so keep those files in place. A crash can lose the most recent two seconds of edits; named project saves remain useful backups.

If a sample isn't at its saved path, **Open…** looks for it relative to the project's folder, then by file name anywhere in the project's folder, then in `~/Music/SAMPLES_TO_GO`. So a project saved on the handheld (whose paths start `/userdata/samples`) opens here as long as the same files are in your library.

### Track effects

Every track has two effect slots, **FX 1** and **FX 2**. They act on everything the track plays, whichever instruments and in every pattern, after each instrument's own filter, drive and EQ and before the track's level and pan. The sends to the shared delay and reverb are taken before them, so a chorused pad goes into the reverb plain. Each effect has three settings:

| Effect | Settings |
|---|---|
| Chorus | RATE (0.05–10 Hz), DEPTH, MIX |
| Flanger | RATE, DEPTH, FEEDBACK |
| Phaser | RATE, DEPTH, FEEDBACK (four stages, sweeping 200 Hz to about 4 kHz) |
| Tremolo | RATE (in time: 1/32 to a bar), DEPTH, SHAPE (sine to square) |
| Auto-pan | RATE (in time), DEPTH, SHAPE |
| Delay | TIME (in time: 1/32 to a bar, up to 1.37 s), FEEDBACK, MIX; Stop clears its echoes |
| Drive | AMOUNT, TYPE (soft, hard, fold, crush), MIX |
| Filter | TYPE (low-, band- or high-pass), CUTOFF, RESONANCE |

On the handheld, go into a track on the PROJECT screen (A on a pattern, A on a track). On an **FX** row, ◀▶ moves between the effect and its three settings, A+◀▶ changes the chosen one (A+▲▼ by ten), and B+A turns the slot off. A new effect starts at sensible settings. On the Mac, **File → Track Effects…** (Shift-Command-T) shows the selected track's two slots.

On the handheld each slot in use counts towards the voice budget, as measured on the RG40XXV with `voice_bench --track-fx`: from 0.5% (a filter) to 1.7% (a phaser) of the CPU per slot, about the cost of a sample voice or half a synth voice.

When a new note won't fit in the budget, TRKR makes room first: notes already fading, then the oldest, and a chord's notes last. A note given up for room fades out over 4 ms rather than stopping dead. Under that, the handheld times every audio buffer: one that takes over 85% of its time lowers the budget by a tenth (down to half) and frees notes to fit at once, and buffers under 70% let it back up over a second or so. So if something costs more than the table says, you lose notes rather than hear crackles. The meter in the title bar shows the load against the budget as it stands.

### Shapes: arps, gates and drops

A **shape** gives each note a little movement of its own, from the moment it starts: an **arpeggio**, a **trance gate**, a **pitch drop**, a **wobble**. Each instrument can have one, and every note it plays gets it, each note running its own copy for as long as it sounds (to its OFF or the next note in its column). A step can pick another for that one note with **S** (below). Motion is the bar's movement; a shape is the note's.

**Ready-made shapes** fill it in for you, to use as they are or tweak: Arp major, Arp minor, Arp 7th, Arp minor 7th, Arp up and down, Octaves, Gate 1/16, Gate 1/32, Gate stab, Gate trance, Pitch drop, Wobble and Auto-pan. The note sets an arp's root and the shape its intervals: A-3 with Arp minor plays A, C, E, A, C, E… On samples, Braids, Plaits, BSS, 03 and Mono an arp moves the one sounding note's pitch, so it suits sounds that sustain (pads, saws, long samples), and on a pluck the later notes play on its fading tail. The keys (Rhodes, organ, piano, stab, hard stab), FM Kit and Rings take their pitch when they're struck, so there each arp note strikes them again, like a hardware arpeggiator.

Underneath, a shape is up to 16 rows. A row has **TSP** (transpose, ±48 semitones from the note), **VOL** (0–100) and two effect columns that take the pattern's letters (P, O, L, H, D, R, T, B, K; K adds to TSP). **Speed** sets how fast it moves, as a note length in time with the tempo (1/64 to 1/4); **Length** is how many rows it uses; **Loop from** is the row it goes back to after its last, or **Off** to stay on the last row.

**S** on a step (SHP on the Mac): **S01** onwards pick a ready-made shape for that note, in the order above (S02 Arp minor, S07 Gate 1/16…); **S00** plays the note with no shape, even if its instrument has one. Under the cursor the handheld names it (SHAPE ARP MINOR, THIS NOTE). So one pad can play a plain chord on one step, an arp on the next and a gated chord after.

On the handheld, the Instrument screen has a **SHAPE** row that names it (OFF, ARP MINOR, GATE 1/16…, or CUSTOM once you've changed its rows): **A+◀▶** picks one, and a tap of **A** opens its rows. In them, the top line ends with **PRESET**: A+◀▶ there steps through the ready-made shapes, filling it in as you go (X plays). A shape that's off opens on its red **SHAPE OFF** switch; editing any row turns it on. Only the rows it uses are shown; rows past **Length** are kept. The D-pad moves, A+◀▶ changes by one (A+▲▼ by ten, or an octave for TSP), B+A clears, L1/R1 change instrument and B goes back. On the Mac it's Instrument › **Shape** (**Command-T**, **Shape…**), with a **Ready-made…** menu at the top. Projects still call it `table`.

`examples/Shape demo.trkr` shows them: one pad playing A minor four ways, a bar each (plain, Arp minor, a Gate 1/16 chord, Arp minor 7th) over a kick and hats; `make_shape_demo` (built with the core) remakes it and renders it to a WAV.

### Exporting audio (Mac)

**File › Export Audio…** (**Shift-Command-R**) renders the **song**, or the **current pattern** played 1, 2, 4 or 8 times, faster than real time and without stopping what's playing. Tick **The mix** (one file, as you hear it: mutes, solos, levels and the master) and/or **Stems** (a file a track that has notes and isn't muted, each with its own delay and reverb sends, so it sounds as it does in the mix). Choose **WAV** or **FLAC** (lossless, about half the size), both 24-bit at 48 kHz, then a folder. Files are named after the project: `My song – Mix.wav`, `My song – 03 Bass.wav` (the track's name, or Track). After the last step the notes are let go and the tail rings on until it's quiet (10 seconds at most). The stems summed come close to the mix but not exactly, as the master saturates gently and a little differently for one track than for all of them. Chance steps fall the same way every export; synths with noise in them vary very slightly from one render to the next. The handheld can't export yet.

### Motion

A **motion** moves up to four of an instrument's parameters, step by step, in time with the pattern, whatever the notes are doing: 16 steps of cutoff, env mod and resonance under an 03 line, say. A table belongs to each note and starts again with it; a motion belongs to the bar.

- The project holds up to 32 motions, **M01–M32**, each with a name and a length of 1–64 steps. Each is made for an engine (03, BSS, Plaits, samples…) and moves any instrument of that engine, so two 03s with different sounds can share one.
- Each of its four **lanes** is assigned, like an MC-101's C1/C2 knobs, to one parameter: any of the engine's own controls (the 03's cutoff, resonance, env mod, decay, accent, slide time, grit; every BSS, Mono, FM Kit or keys control), Braids/Plaits/Rings timbre, colour, harmonics and position, or for any instrument low-pass, high-pass, pan, delay send, reverb send and volume.
- A step holds a value or a blank. A blank changes nothing, so a lane can be a few points. A lane with **glide** slides into each value over its step; otherwise it jumps, smoothed so it doesn't click.
- Each pattern's track picks the motion it runs. It's locked to the pattern: step 5 of the pattern is step 5 of the motion, and a shorter motion loops (12 against 16 drifts). The **M** step effect (M01–M32) switches the track to another motion from that step, starting it from its own first step; **M00** stops it. A step's own effect (T, LPF…) wins over the motion on that step.
- It moves notes already sounding, held and slid ones too, and only instruments of its engine on that track. The jam's clips run their patterns' motions.
- Projects keep motions from version 24; older projects open with none.

**On the handheld:** an instrument's **MOTION** row lists the motions for its engine; **A** opens the list, **+ New motion** makes one, **B+A** twice deletes one. In the editor the top line is **NAME** (A names it) and **LENGTH**; under it are the four lanes' controls (**A+◀▶** picks what a lane moves, **A** turns its glide on or off, shown ~, **B+A** clears the lane), then a row a step: **A** on a blank step writes where the lane already is, **A+◀▶** changes it by 1 and **A+▲▼** by 10, **B+A** blanks it. While playing, a green arrow shows the step. A pattern's track picks its motion in the Project overview (PATTERNS ▸ pattern ▸ track ▸ **MOTION**, A+◀▶; A opens it). In patterns, M shows its motion's number (M 03) or OFF, and the line underneath names it. Copying a pattern copies its tracks' motions.

**On the Mac:** Instrument › **Motion** shows the motions for the chosen instrument's engine. **+ New motion** makes one; **Delete…** removes one (tracks that ran it run none). Give it a **Name** and a **Length**; above each of the four lanes, a menu picks what it moves and **Glide** makes it slide. In the grid (a row a step), **arrows** move; type a number to write it (a minus first for the few controls that go below zero); **Option-↑/↓** nudges by 1 (with Shift, by 10); **Return** on a blank step writes where the lane already is; **Delete** blanks it; **G** turns the lane's glide on or off. Drag across a lane to draw it: left to right is the value, down is the steps. A track picks its motion in the Project area, and patterns take the **M** step effect (type M in the effect column; M01–M32, OFF to stop).

### Copying tracks and patterns

Copy a track, with all its note columns, or a whole pattern to another place. Choose **From**: a pattern, and **All tracks** or one track. Then choose **To**: a pattern, or a new one at the end, and the track it goes to. With All tracks, every track goes to the same track, and the pattern's length comes too. A single track keeps the destination's length, and the destination track gets as many note columns as the source, so nothing copied is hidden. All 32 stored rows are copied, including rows hidden by a shorter length.

On the Mac, **Copy… / Shift-Command-C** opens the Copy sheet. It says what will happen before you copy, and the button reads **Copy and replace** when the destination already has notes. **Command-Z** undoes a copy into an existing pattern. A copy into a new pattern selects it; add it to the song with Command-P.

On the handheld, open the Copy page from any screen with **SELECT+Y**, or with **Copy track or pattern** in the MENU. On the SONG screen, **Y+A** opens it too. It starts from the pattern you're on (the song entry's pattern on SONG) and copies to a new one. From the Pattern screen, choosing a track with A+▶ starts at the track you were on. **▲▼** choose a row, and **A+◀▶** changes it (**A+▲▼** in bigger steps). **A** on COPY copies. If the destination has notes, the button turns red and A again replaces them. **B+A** undoes the last copy while the page is open, and **B** goes back to where you were. A new pattern isn't added to the song: choose it on an entry with A+◀▶.

### The project overview on the handheld

**PROJECT** is the first tab: the whole project on one screen. Along the top is a strip with the tempo, swing, master volume and **NEW** (the length new patterns start at). ▲ from the top of the list moves onto it; ◀▶ picks one and A+◀▶ changes it (A+▲▼ in bigger steps). Below it you go down a level with **A** and back up with **B**; a line shows where you are (PATTERNS ▸ 03 VERSE ▸ TRACK 01 KICK). **X** leaves for the pattern editor, at that pattern and track, from any level.

- **PATTERNS**: every pattern, with its name, length in steps and bars, which tracks have notes, and how many times the song plays it. A goes into it, A+◀▶ changes its length by a step and A+▲▼ by a bar, **Y+A** copies it on the Copy page, and **B+A** twice deletes a pattern the song doesn't play (the later ones move up a number). **+ NEW PATTERN** at the bottom adds one at the NEW length.
- **A pattern**: its **NAME** (A names it) and **LENGTH**, then its 16 tracks, each with how many notes it has in this pattern and the instrument it plays most. A goes into a track.
- **A track**: its **NAME** (A names it), **NOTE COLUMNS** (A+◀▶ adds or takes off one; only an empty last one comes off), **COPY** (opens the Copy page from this track) and **CLEAR** (A twice clears its notes in this pattern). A track's name and note columns are the same in every pattern.

From the pattern editor, ▲ past the first row moves onto the track titles. ◀▶ picks a track and **A** opens its page here, for that pattern; **X** goes back to the pattern.

Names are up to 16 characters. The naming keyboard's **X** adds a word: Intro, Verse, Drop… for patterns, Kick, Bass, Pad… for tracks. Pattern names appear on the Song screen and under the pattern; track names appear in the pattern's track headers and on the mixer. The length of a pattern is set here, not on a song entry. On the Mac, **Edit → Name Pattern…** and **Name Track…** name the selected pattern and track, and the names show in the pattern menus, the song list and the track headers.

The handheld's **MIXER** has the shared effects as two return strips between the tracks and MASTER: **DL** (delay) and **RV** (reverb). Their fader is the return's level. ▲▼ picks the other settings, shown under the strip: **T**ime and **F**eedback for the delay, **S**ize and **T**one for the reverb. A+◀▶ changes the chosen one, and B+A resets the strip.

### JAM on the handheld

**JAM** is the last tab: a grid with the 16 tracks across and the patterns down. Each cell is one track's part in one pattern, a clip, lit blue if it has notes. Every track plays its own clip, looping at that pattern's length, all on one clock, so a 16-step hat can run against a 64-step chord. Green is playing (with a line for how far through its loop it is); a launched clip blinks until it starts.

- **A** launches the clip under the cursor, on the next boundary of **LAUNCH ON** (L1/R1: NOW, 1 BEAT, 1 BAR, 2, 4 or 8 BARS). NOW joins at the step the clip would be on had it been playing all along, so it stays in time. **X** launches it now whatever the setting.
- **B+A** (or A then B) stops the track, on the same boundary (its number blinks red until then). When the last track stops, the jam ends and the transport stops.
- **START** launches a whole row, every track from that pattern; **B+START** stops everything. On any other screen, START stops a jam that's playing.
- **Y** captures what's playing as a new pattern (named JAM nn): each track from its clip, shorter clips repeated to the longest one's length, stopped tracks empty.
- From the song or a playing pattern, the first launch starts the jam with every track carrying on where it was. Starting the song (or a pattern from the Pattern screen) takes over from the jam again.

**Live effects** are held on JAM with **L2**: L2+**L1** sweeps a low-pass down, L2+**R1** a high-pass up, L2+**R2** is a tape stop, L2+**Y** throws the tracks into the shared reverb (its tail rings on after you let go), and L2+**X** repeats the last 1/16 note. Let go and the tracks are back as they were; the pattern is never changed. They act on every track; L2+**A** takes the cursor's track out (or back in), and with L2 held the tracks they act on are underlined.

### Colours on the handheld

**MENU → Colours** changes the colour scheme with ◀▶, straight away, for every project: AMBER (the original), ICE, MOSS, ROSE, PAPER (light), CONTRAST (black, white and yellow), SUNSET, OCEAN, ACID, POCKET, COBALT, MONO, LAVA, SAKURA (light), TEAL NIGHT and NEON. It's an app setting, kept in `settings.txt` beside the app (one `key=value` a line, such as `colours=OCEAN`), so copying a new build over leaves it alone. The Mac follows the system's dark appearance.

### Audio buffer on the handheld

**MENU → Audio buffer** is 512 frames (about 11 ms) or 256 (about 5 ms), chosen with ◀▶ and kept in `settings.txt` (`buffer=512`). It takes effect the next time TRKR starts; a * shows a change is waiting. 512 is the default: the handheld sometimes holds TRKR's audio up for 3 to 4 ms, which at 256 can make a busy jam click. 256 answers the buttons a little quicker when you play live. The log's start says which is open.

### Starting up on the handheld

On Knulli's Ports screen TRKR shows a picture of the pattern editor and its dot-matrix logo, from `images/OCKM TRKR-image.png`, `-thumb.png` and `-marquee.png` beside the launcher (Knulli finds them by name; the game list isn't edited). If they don't appear straight away, use **Update gamelists** in Knulli's menu or restart it.

TRKR shows its loading screen straight away and loads the project behind it. The step row fills as loading gets through each stage. The line underneath is workshop nonsense. Any button skips the last moment of it. A project's samples are looked for at the path saved in the project, then beside the project, and only then in the samples folder, where the search stops as soon as the file turns up. Each stage's time goes to `ockmtrkr/log.txt`, in lines starting `Start-up:`.

### Saving on the handheld

The menu (**MENU** button) has **Save**, **Open**, **Rename**, **Export with samples** and **New project**. Projects live in the `projects` folder next to the app. **Save** gives a new project an automatic name (Song 001, Song 002…); **Rename** opens a keyboard to name it (A types, B deletes, Y switches capitals, X adds a word, L1/R1 move the cursor, START is done, SELECT cancels) and renames its file. A `*` after the name means unsaved changes. The project is also kept every few seconds in `projects/.recovery.trkr`, so after a flat battery or a quit the handheld carries on where you left off. **Open** lists saved projects, newest first, and saves the current one first if it has changes; so does **New project**.

**Export with samples** writes `projects/Exports/<name>/`: the project plus a `Samples` folder with a copy of every sample it uses, its paths made relative. Copy that folder to the Mac and open the `.trkr` inside it.

Project format **v21** adds `trackFx`: for each of the 16 tracks, two slots of `[type, a, b, c]`, the type one of `off`, `chorus`, `flanger`, `phaser`, `tremolo`, `autopan`, `delay`, `drive` or `filter`. Older projects open with every slot off. Project format **v20** adds `patternNames` (one per pattern) and `trackNames` (16), each up to 16 printable characters, "" for none. Older projects open with no names. Project format **v19** stores 64 rows in every pattern (lengths 1–64) and the project's `newPatternLength`. Older projects open with their 32 stored rows and the rest empty, and new patterns at 32. Project format **v18** adds the Q (chord) step effect, stored as effect 11 with the shape (0–16) as its value, and each instrument's `table` (`on`, `speed` 0–7, `length` 1–16, `loop` −1–15 and 16 `rows` of `[transpose, volume, fx1, value1, fx2, value2]`). Older projects open with tables off. Project format **v17** adds each instrument's `drive`, `driveType` (`soft`, `hard`, `fold` or `crush`), `reverb` send and EQ (`eqLow`, `eqMid`, `eqFreq`, `eqHigh`), the project's shared `reverb` (`size`, `tone`, `mix`) and the R (reverb send) step effect. Older projects open with these off and the reverb silent. Project format **v16** adds each instrument's `level` (dB). Project format **v15** adds each sample's own tempo (`"bpm"`, 0 if unknown) and its `sync` and `stretch` switches. Project format **v14** adds slices on keys (`"keys": "slices"` or `"pitch"`) and each sample's `tune` and `fine`, and replaces the SLC step effect with K (pitch, stored 0–48 with 24 as no change). Older projects open with their SLC steps cleared. Project format **v13** adds Rings: a synth slot can be `rings`, and every synth patch stores a Position (used by Rings). A Rings slot is only accepted in v13; apps before this build cannot open v13 saves. Project format **v12** records whether a synth slot is Braids or Plaits, plus Plaits Harmonics. Versions 1–11 open as before: a synth slot with no engine is Braids, and a Plaits slot is only accepted in v12. Apps before this build cannot open v12 saves. Project format **v11** adds chop markers on a sample and the SLC step command. Versions 1–10 open with no chops, so existing songs play as before. Apps before this build cannot open v11 saves. Project format **v10** adds per-pattern lengths while preserving all 32 stored rows. Versions 1–9 open at 32 rows per pattern. Apps before 0.15 cannot open v10 saves. Project format **v9** adds sample-edit settings (decoded-frame trim/fade positions, reverse and normalise). Versions 1–8 open with edits disabled. Apps before 0.12 cannot open v9 saves. Project format **v8** added four note columns per track, a 32-pattern bank and song order. Versions 1–7 migrate to a single pattern with one note column on each track and one song entry. Apps before 0.11 cannot open v8 saves. Project format v7 allows track gain up to 400%; v6 introduced track mixer settings. Version 5 added instrument types, full Braids patches and swing; v1–v4 projects open as samples with straight timing (50% swing). Versions before 0.10 cannot read v7 saves. The format stores all sixteen tracks, all 48 instrument slots, per-step effects, instrument filters/sends and shared delay settings. Existing v3 projects preserve their row effects and start with filters off and delay sends at zero. Existing v2 projects open with their notes and instruments unchanged and effects unset. Existing v1 four-track projects open automatically: their samples become instruments 01–04, their notes retain the corresponding instrument numbers, and tracks 05–16 start empty. Original named files are only changed on an explicit save. A legacy recovery file is backed up beside the recovery file before migration is saved.

## Scope

This is a sample playground, not a complete Polyend Tracker port. No Polyend project import, original firmware screens, reverb, resonance, sample loop points, time-stretch, transient detection, MIDI clock sync, pitch wheel, knob mappings, or audio export yet. The synth engines are Braids and Plaits. Chops are markers on one sample: a step picks the slice. MIDI Start/Continue restart the pattern; Stop stops it. Pitch changes also change sample duration. The simple interpolated resampler is intended for experimentation and can alias at large upward transpositions.

## Sample editor

Select a loaded sample instrument and click **Edit sample…**, or press **Shift-Command-E**. Braids and Plaits instruments keep their separate synth editor. Opening the sample editor stops tracker playback. MIDI input pauses while it is open, so a draft audition does not record notes accidentally.

The waveform shows the **original decoded audio**, with the retained area highlighted and fade guides. Drag the labelled **START / END** handles directly on the waveform. Start has a tab at the top; End has a tab at the bottom, so both remain reachable for very short trims. The focused handle is amber. Clicking elsewhere on the waveform selects the nearest handle without moving it. The handles cannot cross; at least one decoded frame is retained. **Trim start / Trim end** time fields remain available for exact values. All times are milliseconds measured from the original file; the end position is exclusive. **Zoom in / out**, **Fit trim** and **Show all** make short edits easier. **Command-Up / Down** zooms in/out around the selected handle. Selecting an offscreen handle with Tab pans it into view; nudging beyond the view pans with it. **S / E**, while a handle has focus, selects Start/End. **Fade in / Fade out** are linear fades in playback direction, so reversing moves their waveform guides to the appropriate ends. Each fade must be shorter than the kept sound; shortening the trim using a handle shortens fades as needed. Overlapping fades are allowed.

**Reverse playback** reverses stereo frames without swapping channels. **Normalise peak to −1 dB** uses one gain for both channels, preserving stereo balance. Processing is trim → reverse → fades → normalise. Normalising is peak adjustment, not compression or perceived-loudness matching; silence stays silent. Root note, one-shot, filters and mixer settings remain unchanged.

- **Tab / Shift-Tab:** visit Start, End, zoom buttons, time fields, fade sliders, checkboxes and actions. The editor opens with Start selected.
- **Command-Left / Right:** nudge the focused slice start or end, otherwise the selected chop marker, otherwise the selected trim handle, by 1 ms from anywhere in the editor. Add **Shift** for 10 ms, or **Option** for one decoded audio frame (about 0.021 ms). Plain Left/Right also works on a focused handle. Fade sliders retain arrows / Shift / Option precision. Each drag is one undo action.
- **Time fields:** type milliseconds with a decimal point; **Return** commits the field and focuses its handle or fade slider.
- **Space:** activate a focused checkbox/button, or preview when a handle has focus.
- **Command-P:** preview/stop the whole edited sample from anywhere in the editor. This plays the edited draft at original speed, dry, independently of track/master levels and instrument effects. A white PLAY cursor moves across the waveform. While that preview is playing, **K** (without Command) drops a chop marker at the playhead and leaves the zoom where it is. Command-K still drops, and also does not zoom. **Shift-Command-P** previews only the selected chop, from its start to its end. **1–0** play chops 1–10 (0 is chop 10). **Shift-1–0** play chops 11–20. Number keys use the key code, so Shift-1 plays chop 11 even though the character is !. They select that chop and preview only its slice, and they do nothing while a text field is being edited.
- **Slices:** markers cut the trimmed sample into segments. **Option-Tab** selects the next chop and zooms onto it. **Option-Shift-Tab** selects the previous chop and zooms onto it. Command-Tab is left to macOS for switching apps. Clicking a segment also selects that chop. Blue **START** and **END** handles sit on its edges. **S** focuses the start, **E** focuses the end, and **Command-Left / Right** nudges the focused edge (Shift: 10 ms, Option: one frame). Drag either handle. **Click a marker, or Command-[ / Command-],** still zooms onto that marker. **Delete** removes the selected marker.
- **Bar marks:** the waveform is ruled at the project tempo. A pale line is one bar (16 sixteenths, four beats). An amber line starts a pattern: two bars, 32 sixteenths. The line at four bars reads **4 BARS · 2 PATTERNS** when the sample ends there, so a four-bar loop is visibly two patterns long. Time sits under those lines (`2.0s` at 120 BPM is one bar). Zooming in adds quarter-note and sixteenth ticks. Swing does not move the marks; each pair of rows still spans two straight sixteenths.
- **Command-8:** split the trimmed sample into 8 equal slices. **Shift-Command-8:** split it into 16. **Clear chops** removes every marker. Apply stores them with the instrument; with Slices on keys a step's note chooses one (C-4 = #01). Trim, reverse, fades, normalisation, Tune and K apply to the slice that step plays.
- **Command-Z / Shift-Command-Z:** undo/redo draft edits. **Reset to original** clears all sample edits and can itself be undone before applying.
- **Command-Return / Apply:** update the instrument and return to the pattern. **Escape / Cancel:** discard this draft and stop preview.

Edits apply to **every step in every pattern using that instrument slot**. Apply updates an in-memory playback buffer; it never overwrites, moves or creates an audio file. Reopen the editor to revise the settings, or **Reset to original → Apply** to recover the full unprocessed sound. Loading another sample into the slot clears its old sample edits and chop markers. Draft undo is local to the editor; applied sample edits are not part of pattern undo. Edits and chops save with the project and session recovery, and are reconstructed from the original file when reopened. Keep original sample files in place. Step **OFF offset** percentages now refer to the edited sound's length. Samples longer than 60 seconds still need trimming externally before import. Loop points and export are not implemented yet.

## Sharing the code later

The app and adapter use the MIT licence in `LICENSE`; Braids/stmlib retain their original MIT notices in `vendor/braids` and `THIRD_PARTY_NOTICES.md`. The notices are also copied into the built app. Everything needed for the Mac build is local: Xcode Command Line Tools are the only build prerequisite; no network downloads or sample packs are required.

The source lives in the `OCKM-STUDIO/OCKMTRKR` repository. The platform-neutral engine and synth adapters are in `core/`, the Mac app (source, tests, icon, `Info.plist`) is in `platform/mac/`, and the vendored DSP is in `vendor/braids` and `vendor/plaits`. See `docs/dev/ARCHITECTURE.md` for the layout and the handheld plan. Exclude `build`, the reference-only `vendor/tracker-ce`, local projects, personal samples, recovery data and Sample Play's catalogue. `.gitignore` covers the generated build and local project files. The default sample folder is relative to the current user's home; **Choose file…** works on Macs without that library. Distributing a signed/notarized app is a separate later step.

## Verification

Built on Apple Silicon with Apple clang. The app window was visually inspected, and the user confirmed the first version works. The physical MPK performance path has not been independently measured by automated tests.

Run the complete suite from this folder:

```sh
zsh tests/run.sh
```

It builds everything with CMake under AddressSanitizer and UndefinedBehaviorSanitizer and runs it through `ctest`. On macOS that is the core tests (`core/tests`) and the Mac front-end tests (`platform/mac/tests`); on Linux, the core tests only. GitHub Actions runs the same on every push: a macOS job, and a Linux job that also cross-builds the core for aarch64 Cortex-A53 and runs its tests under qemu.

It covers sample and synth audio, all 47 Braids models at parameter and pitch limits, A4/octave tuning, envelopes, note-off, sustain, audition release, stealing, per-step instrument changes, blank-row modulation and lane isolation, swing timing, filters/delay, keyboard entry, fill and undo, project validation, v1–v4 migration v5 synth/swing migration, v6 mixer migration, v7 boosted-level migration, v8 multi-pattern/chord persistence, independent column playback/automation, song boundaries/repeats, cross-pattern undo, resizing, exact stereo sample edits, draft keyboard/undo controls, source-file byte preservation, v9 sample-edit round-trips, stable model IDs through category filtering, non-destructive browsing, model-specific parameter help, favourite persistence, full-patch preset save/recall/update, duplicate-name protection preset-independent project playback, mixed-length song timing, continuous swing across odd pattern boundaries, preserved hidden rows, length undo/redo, editor bounds and v10 migration. Address and undefined-behaviour checks run on the app; the original fixed-point DSP disables signed-overflow/shift checks while retaining address and bounds checks. Its maximum Wave Line scan regression is covered.

The library test uses temporary fixtures by default. Optionally set `TRACKR_TEST_LIBRARY` to a sample folder to include a read-only local scan. Tests do not modify the normal app session.
