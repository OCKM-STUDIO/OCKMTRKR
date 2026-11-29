#pragma once
// Synth engines whose sound is a table of their own controls, kept by id in projects (as in
// the OCKM apps they come from): OCKM BSS and OCKM-03 (mono, one per track: BassSynth.hpp),
// OCKM FM Kit's drums and OCKM GENERATOR's keys (a note a voice, ringing out: HitSynth.hpp).
// The screens show the controls in pages of up to four.

namespace tracker {

constexpr int BssEngine = 3, AcidEngine = 4, FmKitEngine = 5;
constexpr int RhodesEngine = 6, OrganEngine = 7, PianoEngine = 8, StabEngine = 9, HardEngine = 10, MonoEngine = 11;
// MIDI out: no sound of its own. Its notes go to a synth plugged in over USB (project version 25).
constexpr int MidiEngine = 12;
constexpr int EngineControlCount = 16;   // the most any has
// Mono, one voice a track, sliding from note to note: BSS, 03 and OCKM Mono.
constexpr bool isBassEngine(int engine) { return engine == BssEngine || engine == AcidEngine || engine == MonoEngine; }
// One drum a note, ringing out by itself.
constexpr bool isDrumEngine(int engine) { return engine == FmKitEngine; }
// OCKM GENERATOR's keys: a note a voice, each on its own envelope.
constexpr bool isKeysEngine(int engine) { return engine >= RhodesEngine && engine <= HardEngine; }
// Each note its own voice, ringing out by itself: the drums and the keys.
constexpr bool ringsOut(int engine) { return isDrumEngine(engine) || isKeysEngine(engine); }
// The engines whose sound is their own controls, below (not the Braids, Plaits and Rings knobs).
constexpr bool isMidiEngine(int engine) { return engine == MidiEngine; }
constexpr bool usesControls(int engine) { return isBassEngine(engine) || ringsOut(engine) || isMidiEngine(engine); }

// A control: its id (kept in projects, never renamed), its name, its range and default, and
// a switch's position names ("saw|square"), else "".
struct EngineControl { const char* id; const char* name; int min, max, def; const char* options; };
// A page of up to four controls, as the apps show them.
struct EnginePage { const char* name; int controls[4]; int count; };

inline constexpr EngineControl bssControls[] = {
    {"cutoff", "Cutoff", 0, 100, 42, ""}, {"decay", "Decay", 0, 100, 40, ""}, {"reso", "Resonance", 0, 100, 25, ""},
    {"envamt", "Env amount", 0, 100, 50, ""}, {"sub", "Sub", 0, 100, 50, ""}, {"saw", "Saw", 0, 100, 30, ""},
    {"detune", "Detune", 0, 100, 10, ""}, {"glide", "Glide", 0, 100, 0, ""}, {"attack", "Attack", 0, 100, 0, ""},
    {"sustain", "Sustain", 0, 100, 25, ""}, {"release", "Release", 0, 100, 10, ""}, {"drive", "Drive", 0, 100, 0, ""},
    {"velfilt", "Vel > filter", 0, 100, 30, ""}, {"tone", "Tone", 0, 100, 30, ""}, {"swarm", "Swarm", 0, 100, 0, ""},
    {"gate", "Gate", 0, 5, 0, "1 step|2 steps|4 steps|8 steps|16 steps|hold"},
};
inline constexpr EnginePage bssPages[] = {
    {"MAIN", {0, 1, 2, 3}, 4}, {"TONE", {4, 5, 6, 13}, 4}, {"AMP", {8, 9, 10, 12}, 4}, {"MORE", {7, 11, 14, 15}, 4},
};
inline constexpr EngineControl acidControls[] = {
    {"wave", "Wave", 0, 1, 0, "saw|square"}, {"cutoff", "Cutoff", 0, 100, 38, ""}, {"reso", "Resonance", 0, 100, 60, ""},
    {"envmod", "Env mod", 0, 100, 50, ""}, {"decay", "Decay", 0, 100, 53, ""}, {"accent", "Accent", 0, 100, 50, ""},
    {"slide", "Slide time", 0, 100, 20, ""}, {"grit", "Grit", 0, 100, 0, ""}, {"gate", "Gate", 0, 5, 0, "1 step|2 steps|4 steps|8 steps|16 steps|hold"},
};
inline constexpr EnginePage acidPages[] = {{"MAIN", {1, 2, 3, 4}, 4}, {"MORE", {5, 6, 7, 0}, 4}, {"NOTE", {8, 0, 0, 0}, 1}};
// OCKM FM Kit: one drum, its sound picked by Drum. Tune is in semitones; a note tunes it
// further from C-4. Its eight kits are the presets (fmKits).
inline constexpr EngineControl fmControls[] = {
    {"type", "Drum", 0, 7, 0, "kick|snare|clap|closed hat|open hat|low tom|high tom|perc"},
    {"tune", "Tune", -24, 24, 0, ""}, {"decay", "Decay", 0, 100, 50, ""}, {"tone", "Tone", 0, 100, 30, ""},
    {"level", "Level", 0, 100, 80, ""}, {"morph", "Morph", 0, 100, 50, ""}, {"drive", "Drive", 0, 100, 0, ""},
    {"variation", "Variation", 0, 100, 0, ""}, {"velmorph", "Vel > morph", 0, 100, 0, ""},
};
inline constexpr EnginePage fmPages[] = {{"MAIN", {0, 1, 2, 3}, 4}, {"MORE", {5, 6, 4, 0}, 3}, {"FEEL", {7, 8, 0, 0}, 2}};
// OCKM FM Kit's kits (ockm-dsp's instruments/fm_drum.h, MIT, OCKM): {Tune, Decay, Tone, Level,
// Morph} for each drum in Drum's order, and each kit's {Variation, Vel > morph, Drive}.
constexpr int FmKits = 8, FmDrums = 8;
inline constexpr const char* fmKitNames[FmKits] = {"Init", "Deep House", "Warehouse", "Minimal", "Industrial", "Rumble", "Lo-Fi House", "Acid Partner"};
inline constexpr const char* fmDrumNames[FmDrums] = {"Kick", "Snare", "Clap", "Closed Hat", "Open Hat", "Low Tom", "High Tom", "Perc"};
inline constexpr int fmKits[FmKits][FmDrums][5] = {
    {{0, 50, 30, 80, 50}, {0, 45, 35, 80, 50}, {0, 45, 50, 80, 50}, {0, 30, 60, 70, 50},
     {0, 50, 60, 65, 50}, {0, 50, 25, 75, 50}, {0, 50, 25, 75, 50}, {0, 30, 45, 70, 50}},
    {{-2, 55, 20, 85, 35}, {-2, 40, 20, 70, 40}, {-1, 60, 35, 75, 60}, {-3, 25, 40, 60, 30},
     {-3, 45, 40, 55, 30}, {-2, 55, 15, 70, 40}, {-2, 55, 15, 70, 40}, {-5, 25, 25, 65, 45}},
    {{-4, 75, 35, 90, 70}, {0, 35, 50, 70, 70}, {0, 40, 60, 75, 55}, {2, 20, 80, 70, 75},
     {0, 60, 85, 65, 80}, {-3, 35, 30, 70, 60}, {-1, 30, 30, 70, 60}, {5, 10, 60, 65, 20}},
    {{0, 20, 60, 85, 55}, {3, 15, 40, 70, 20}, {2, 15, 40, 70, 0}, {5, 8, 50, 65, 20},
     {5, 25, 50, 55, 25}, {2, 20, 40, 65, 85}, {4, 15, 40, 65, 85}, {12, 5, 50, 70, 0}},
    {{-5, 60, 75, 90, 95}, {-3, 50, 90, 75, 100}, {-2, 50, 85, 75, 80}, {0, 30, 100, 70, 100},
     {-2, 70, 100, 65, 100}, {-6, 50, 70, 70, 100}, {-4, 50, 70, 70, 100}, {0, 45, 90, 70, 75}},
    {{-6, 90, 25, 90, 30}, {0, 40, 40, 65, 50}, {0, 50, 50, 70, 50}, {4, 15, 60, 65, 60},
     {3, 35, 60, 55, 60}, {-14, 85, 30, 70, 10}, {-5, 50, 30, 65, 45}, {0, 25, 45, 60, 25}},
    {{-3, 50, 15, 85, 25}, {-4, 55, 25, 80, 35}, {-3, 70, 20, 75, 70}, {-7, 30, 20, 60, 15},
     {-7, 50, 20, 55, 15}, {-5, 55, 15, 70, 30}, {-5, 55, 15, 70, 30}, {-7, 30, 20, 60, 50}},
    {{0, 35, 40, 85, 60}, {2, 30, 45, 70, 55}, {1, 35, 55, 80, 45}, {3, 20, 70, 70, 55},
     {2, 65, 70, 65, 60}, {0, 40, 30, 70, 50}, {2, 35, 30, 70, 50}, {7, 40, 60, 65, 90}}};
inline constexpr int fmKitFeel[FmKits][3] = {{0, 0, 0}, {25, 30, 10}, {15, 40, 45}, {10, 50, 0}, {20, 30, 80}, {15, 25, 35}, {40, 20, 25}, {15, 35, 30}};

// OCKM GENERATOR's keys (ockm-dsp's instruments/rhodes.h, organ.h, piano.h, stab.h, hard.h,
// MIT, OCKM): v1's four knobs each, and a level in dB.
inline constexpr EngineControl rhodesControls[] = {
    {"tone", "Tone", 0, 100, 50, ""}, {"bark", "Bark", 0, 100, 40, ""}, {"tremolo", "Tremolo", 0, 100, 30, ""},
    {"length", "Length", 0, 100, 50, ""}, {"level", "Level dB", -24, 12, 0, ""}};
inline constexpr EngineControl organControls[] = {
    {"drawbars", "Drawbars", 0, 100, 50, ""}, {"click", "Click", 0, 100, 40, ""}, {"sub", "Sub", 0, 100, 30, ""},
    {"length", "Length", 0, 100, 40, ""}, {"level", "Level dB", -24, 12, 0, ""}};
inline constexpr EngineControl pianoControls[] = {
    {"brightness", "Brightness", 0, 100, 50, ""}, {"octave", "Octave", 0, 100, 30, ""}, {"snap", "Snap", 0, 100, 40, ""},
    {"length", "Length", 0, 100, 40, ""}, {"level", "Level dB", -24, 12, 0, ""}};
inline constexpr EngineControl stabControls[] = {
    {"brightness", "Brightness", 0, 100, 45, ""}, {"detune", "Detune", 0, 100, 50, ""}, {"attack", "Attack", 0, 100, 0, ""},
    {"length", "Length", 0, 100, 32, ""}, {"level", "Level dB", -24, 12, 0, ""}};
inline constexpr EngineControl hardControls[] = {
    {"cutoff", "Cutoff", 0, 100, 45, ""}, {"resonance", "Resonance", 0, 100, 60, ""}, {"drive", "Drive", 0, 100, 60, ""},
    {"length", "Length", 0, 100, 30, ""}, {"level", "Level dB", -24, 12, 0, ""}};
inline constexpr EnginePage keysPages[] = {{"MAIN", {0, 1, 2, 3}, 4}, {"MORE", {4, 0, 0, 0}, 1}};

// OCKM Mono: OCKM GENERATOR v1's ten bass and lead engines (ockm-dsp's instruments/v1_mono.h,
// MIT, OCKM), picked by Engine. Each has its own three knobs (k1 to k3, named for the engine
// on screen), a decay and a level in dB.
constexpr int MonoModels = 10;
inline constexpr EngineControl monoControls[] = {
    {"type", "Engine", 0, MonoModels - 1, 0, "fm bass|wide bass|donk|raw bass|pulse bass|dx lead|sync lead|analogue lead|supersaw|raw lead"},
    {"k1", "Knob 1", 0, 100, 40, ""}, {"k2", "Knob 2", 0, 100, 35, ""}, {"k3", "Knob 3", 0, 100, 45, ""},
    {"decay", "Decay", 0, 100, 40, ""}, {"level", "Level dB", -24, 12, 0, ""}};
inline constexpr EnginePage monoPages[] = {{"MAIN", {0, 1, 2, 3}, 4}, {"MORE", {4, 5, 0, 0}, 2}};
inline constexpr const char* monoKnobNames[MonoModels][3] = {
    {"Brightness", "Ratio", "Env"}, {"Cutoff", "Detune", "Env amount"}, {"Brightness", "Bounce", "Hollow"},
    {"Cutoff", "Resonance", "Wave"}, {"Cutoff", "Width", "PWM"}, {"Brightness", "Character", "Detune"},
    {"Sync", "Tone", "Sweep"}, {"Cutoff", "Emphasis", "Contour"}, {"Spread", "Cutoff", "Drift"}, {"Cutoff", "Resonance", "Wave"}};
// Each engine's own starting knobs and decay (v1's).
inline constexpr int monoDefaults[MonoModels][4] = {
    {40, 35, 45, 40}, {45, 50, 35, 50}, {50, 50, 35, 45}, {30, 75, 60, 35}, {35, 35, 30, 45},
    {45, 10, 25, 50}, {40, 55, 50, 45}, {55, 30, 40, 45}, {55, 55, 30, 50}, {55, 82, 70, 35}};
inline constexpr const char* monoDescriptions[MonoModels] = {
    "FM bass: one sine bending another, punchy and metallic.", "Wide bass: three detuned saws beating, dark and wide (a reese).",
    "Donk: a hollow tone that bounces down onto each note and rings out.", "Raw bass: a saw or square through a resonant filter.",
    "Pulse bass: a pulse with PWM and a square sub through a 24 dB filter.", "DX lead: two-operator FM, from electric piano to reed, bell or glass.",
    "Sync lead: a hard-synced saw sweeping with the envelope.", "Analogue lead: three oscillators driven into a ladder, big and warm.",
    "Supersaw: seven detuned saws, from one saw to a hoover.", "Raw lead: a saw or square through a resonant filter, brighter."};

// MIDI out: which output (the USB MIDI devices found, in order) and channel its notes go to.
constexpr int MidiOuts = 4;
inline constexpr EngineControl midiControls[] = {{"out", "Out", 0, MidiOuts - 1, 0, "1|2|3|4"}, {"channel", "Channel", 1, 16, 1, ""}};
inline constexpr EnginePage midiPages[] = {{"MIDI", {0, 1, 0, 0}, 2}};

inline constexpr int bssControlCount = int(sizeof bssControls / sizeof bssControls[0]);
inline constexpr int acidControlCount = int(sizeof acidControls / sizeof acidControls[0]);
inline constexpr int fmControlCount = int(sizeof fmControls / sizeof fmControls[0]);
static_assert(bssControlCount <= EngineControlCount && acidControlCount <= EngineControlCount && fmControlCount <= EngineControlCount);
// BSS and 03: Gate, how many steps a note from a pattern lasts before it lets go (its release
// then rings on), or -1 for Hold (until the next note or an OFF). A slide starts the count again,
// so slid notes tie. A note played live lasts as long as it's held.
constexpr int engineGateControl(int engine) { return engine == BssEngine ? 15 : engine == AcidEngine ? 8 : -1; }
constexpr int gateSteps(int value) { return value >= 0 && value < 5 ? 1 << value : -1; }

constexpr int KeysControlCount = 5;
constexpr const EngineControl* engineControls(int engine) {
    return engine == AcidEngine ? acidControls : engine == FmKitEngine ? fmControls : engine == RhodesEngine ? rhodesControls
        : engine == OrganEngine ? organControls : engine == PianoEngine ? pianoControls : engine == StabEngine ? stabControls
        : engine == HardEngine ? hardControls : engine == MonoEngine ? monoControls : engine == MidiEngine ? midiControls : bssControls;
}
constexpr int engineControlCount(int engine) {
    return engine == AcidEngine ? acidControlCount : engine == BssEngine ? bssControlCount : engine == FmKitEngine ? fmControlCount
        : isKeysEngine(engine) ? KeysControlCount : engine == MonoEngine ? 6 : engine == MidiEngine ? 2 : 0;
}
constexpr const EnginePage* enginePages(int engine) { return engine == AcidEngine ? acidPages : engine == FmKitEngine ? fmPages : isKeysEngine(engine) ? keysPages : engine == MonoEngine ? monoPages : engine == MidiEngine ? midiPages : bssPages; }
template <class T, int N> constexpr int pageCountOf(const T (&)[N]) { return N; }
constexpr int enginePageCount(int engine) {
    return engine == AcidEngine ? pageCountOf(acidPages) : engine == FmKitEngine ? pageCountOf(fmPages) : isKeysEngine(engine) ? pageCountOf(keysPages)
        : engine == MonoEngine ? pageCountOf(monoPages) : engine == MidiEngine ? pageCountOf(midiPages) : pageCountOf(bssPages);
}
// T and B on a step (or in a table) move these: the basses' cutoff and envelope depth; a
// drum's Tone and Morph; the keys' first two knobs; OCKM Mono's first two.
constexpr int engineTimbreControl(int engine) { return engine == AcidEngine || engine == MonoEngine ? 1 : engine == FmKitEngine ? 3 : 0; }
constexpr int engineColourControl(int engine) { return engine == FmKitEngine ? 5 : isKeysEngine(engine) ? 1 : engine == MonoEngine ? 2 : 3; }
// A control's name on screen: OCKM Mono's knobs are named for the engine it's set to.
inline const char* engineControlName(int engine, const int* values, int k) {
    if (engine == MonoEngine && k >= 1 && k <= 3) { const int t = values[0] < 0 ? 0 : values[0] >= MonoModels ? MonoModels - 1 : values[0]; return monoKnobNames[t][k - 1]; }
    return engineControls(engine)[k].name;
}
constexpr int engineFind(int engine, const char* id) {
    for (int i = 0; i < engineControlCount(engine); i++) {
        const char* a = engineControls(engine)[i].id; const char* b = id;
        while (*a && *a == *b) { a++; b++; }
        if (!*a && !*b) return i;
    }
    return -1;
}

// What each control does, for the Synth editors' help.
inline const char* engineHelp(int engine, int k) {
    static const char* bss[] = {
        "Cutoff - how open the filter is. T on a step moves it.", "Decay - how long the filter and the pluck take to close.",
        "Resonance - the filter's peak at the cutoff.", "Env amount - how far each note opens the filter. B on a step moves it.",
        "Sub - the sine an octave below.", "Saw - the bright saw on top.", "Detune - the saws pulled apart for width.",
        "Glide - how long a slide (A: SLD) takes to reach the new note.", "Attack - how fast the note comes in.",
        "Sustain - the level held while the note is on.", "Release - how long it fades after the note ends.",
        "Drive - warm saturation.", "Vel > filter - how much harder notes open the filter.", "Tone - the high end, from dark to bright.",
        "Swarm - six more detuned saws, spread wide.", "Gate - how many steps a pattern note lasts before it lets go, or Hold. A slide ties notes."};
    static const char* acid[] = {
        "Wave - saw or square.", "Cutoff - the filter's opening. T on a step moves it.", "Resonance - the squelch.",
        "Env mod - how far each note opens the filter. B on a step moves it.", "Decay - how long the filter takes to close.",
        "Accent - how much an accented step (A: ACC) punches.", "Slide time - how long a slide (A: SLD) takes.",
        "Grit - drive, then overdrive, then a muffler; the level stays level.",
        "Gate - how many steps a pattern note lasts before it lets go, or Hold. A slide ties notes."};
    static const char* fm[] = {
        "Drum - which of the kit's eight this plays.", "Tune - in semitones. The note tunes it further: C-4 as set.",
        "Decay - how long it rings.", "Tone - dark to bright. T on a step moves it.", "Level - the drum's own loudness.",
        "Morph - from round and simple to hard and metallic. B on a step moves it.", "Drive - saturation.",
        "Variation - every hit a little different, like a real player.", "Vel > morph - harder hits push Morph up, softer pull it down."};
    if (engine == AcidEngine) return k >= 0 && k < acidControlCount ? acid[k] : "";
    if (engine == FmKitEngine) return k >= 0 && k < fmControlCount ? fm[k] : "";
    static const char* keys[5][4] = {
        {"Tone - the FM body's brightness and the tine. T on a step moves it.", "Bark - how hard the body bites when hit hard. B on a step moves it.",
         "Tremolo - the 4.5 Hz wobble.", "Length - how long a note rings."},
        {"Drawbars - the octave and twelfth over the note. T on a step moves them.", "Click - the percussive click as a key goes down. B on a step moves it.",
         "Sub - a sine an octave below.", "Length - how long a note holds before it closes."},
        {"Brightness - how slowly the upper partials fall away. T on a step moves it.", "Octave - the even partials up, for a hollower piano. B on a step moves it.",
         "Snap - how quickly the strike settles.", "Length - how long a note rings."},
        {"Brightness - the filter's opening. T on a step moves it.", "Detune - the four saws pulled apart. B on a step moves it.",
         "Attack - from a stab (0) to a slow pad.", "Length - how long a note rings."},
        {"Cutoff - the ladder filter's opening. T on a step moves it.", "Resonance - the filter's peak. B on a step moves it.",
         "Drive - how hard it's pushed.", "Length - how long a note rings."}};
    if (engine == MonoEngine) {
        static const char* mono[] = {"Engine - which of OCKM GENERATOR's ten basses and leads.", "", "", "",
            "Decay - how long a note takes to fall away.", "Level - its loudness, in dB."};
        return k >= 1 && k <= 3 ? (k == 1 ? "The engine's first knob. T on a step moves it." : k == 2 ? "The engine's second knob. B on a step moves it." : "The engine's third knob.")
             : k >= 0 && k < 6 ? mono[k] : "";
    }
    if (engine == MidiEngine) return k == 0 ? "Out - which USB MIDI device: the first found is 1, the next 2." : k == 1 ? "Channel - the MIDI channel its notes go out on." : "";
    if (isKeysEngine(engine)) return k == 4 ? "Level - its loudness, in dB." : k >= 0 && k < 4 ? keys[engine - RhodesEngine][k] : "";
    return k >= 0 && k < bssControlCount ? bss[k] : "";
}
// The control at position k when the pages are read in order (every control is on one page).
constexpr int engineControlInPageOrder(int engine, int k) {
    int n = 0;
    for (int g = 0; g < enginePageCount(engine); g++)
        for (int j = 0; j < enginePages(engine)[g].count; j++) { if (n == k) return enginePages(engine)[g].controls[j]; n++; }
    return k;
}
// Every control is on exactly one page, so the editors show them all.
constexpr bool pagesHoldEveryControl(int engine) {
    int seen[EngineControlCount] = {}, total = 0;
    for (int g = 0; g < enginePageCount(engine); g++)
        for (int j = 0; j < enginePages(engine)[g].count; j++) { const int c = enginePages(engine)[g].controls[j]; if (c < 0 || c >= engineControlCount(engine)) return false; seen[c]++; total++; }
    for (int c = 0; c < engineControlCount(engine); c++) if (seen[c] != 1) return false;
    return total == engineControlCount(engine);
}
static_assert(pagesHoldEveryControl(BssEngine) && pagesHoldEveryControl(AcidEngine) && pagesHoldEveryControl(FmKitEngine)
    && pagesHoldEveryControl(RhodesEngine) && pagesHoldEveryControl(MonoEngine) && pagesHoldEveryControl(MidiEngine), "a control missing from its engine's pages");

} // namespace tracker
