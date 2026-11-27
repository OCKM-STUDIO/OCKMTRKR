#pragma once
// OCKM BSS (the soft bass) and OCKM-03 (the acid bass), from ockm-dsp. Unlike the other synths
// these are mono, one per track: a note slides from the one before (the acid effect's SLD)
// without starting again, and makes its own envelope. Their controls are kept by id in
// projects, as in the apps: BSS has the plugin's fifteen, 03 the app's eight (Grit stands for
// drive, overdrive and muffler together, as on OCKM-03's screen).
#include <memory>

namespace tracker {

constexpr int BssEngine = 3, AcidEngine = 4;
constexpr int BassControlCount = 15;   // the most either has
constexpr bool isBassEngine(int engine) { return engine == BssEngine || engine == AcidEngine; }

// A control: its id (kept in projects, never renamed), its name, its range and default, and
// a switch's position names ("saw|square"), else "".
struct BassControl { const char* id; const char* name; int min, max, def; const char* options; };
// A page of up to four controls, as both apps show them.
struct BassPage { const char* name; int controls[4]; int count; };

inline constexpr BassControl bssControls[] = {
    {"cutoff", "Cutoff", 0, 100, 42, ""}, {"decay", "Decay", 0, 100, 40, ""}, {"reso", "Resonance", 0, 100, 25, ""},
    {"envamt", "Env amount", 0, 100, 50, ""}, {"sub", "Sub", 0, 100, 50, ""}, {"saw", "Saw", 0, 100, 30, ""},
    {"detune", "Detune", 0, 100, 10, ""}, {"glide", "Glide", 0, 100, 0, ""}, {"attack", "Attack", 0, 100, 0, ""},
    {"sustain", "Sustain", 0, 100, 25, ""}, {"release", "Release", 0, 100, 10, ""}, {"drive", "Drive", 0, 100, 0, ""},
    {"velfilt", "Vel > filter", 0, 100, 30, ""}, {"tone", "Tone", 0, 100, 30, ""}, {"swarm", "Swarm", 0, 100, 0, ""},
};
inline constexpr BassPage bssPages[] = {
    {"MAIN", {0, 1, 2, 3}, 4}, {"TONE", {4, 5, 6, 13}, 4}, {"AMP", {8, 9, 10, 12}, 4}, {"MORE", {7, 11, 14, 0}, 3},
};
inline constexpr BassControl acidControls[] = {
    {"wave", "Wave", 0, 1, 0, "saw|square"}, {"cutoff", "Cutoff", 0, 100, 38, ""}, {"reso", "Resonance", 0, 100, 60, ""},
    {"envmod", "Env mod", 0, 100, 50, ""}, {"decay", "Decay", 0, 100, 53, ""}, {"accent", "Accent", 0, 100, 50, ""},
    {"slide", "Slide time", 0, 100, 20, ""}, {"grit", "Grit", 0, 100, 0, ""},
};
inline constexpr BassPage acidPages[] = {{"MAIN", {1, 2, 3, 4}, 4}, {"MORE", {5, 6, 7, 0}, 4}};
inline constexpr int bssControlCount = int(sizeof bssControls / sizeof bssControls[0]);
inline constexpr int acidControlCount = int(sizeof acidControls / sizeof acidControls[0]);
static_assert(bssControlCount <= BassControlCount && acidControlCount <= BassControlCount);

constexpr const BassControl* bassControls(int engine) { return engine == AcidEngine ? acidControls : bssControls; }
constexpr int bassControlCount(int engine) { return engine == AcidEngine ? acidControlCount : engine == BssEngine ? bssControlCount : 0; }
constexpr const BassPage* bassPages(int engine) { return engine == AcidEngine ? acidPages : bssPages; }
constexpr int bassPageCount(int engine) { return engine == AcidEngine ? 2 : 4; }
// T and B on a step (or in a table) move these: cutoff, and the envelope's depth.
constexpr int bassTimbreControl(int engine) { return engine == AcidEngine ? 1 : 0; }
constexpr int bassColourControl(int) { return 3; }
constexpr int bassFind(int engine, const char* id) {
    for (int i = 0; i < bassControlCount(engine); i++) {
        const char* a = bassControls(engine)[i].id; const char* b = id;
        while (*a && *a == *b) { a++; b++; }
        if (!*a && !*b) return i;
    }
    return -1;
}

// One track's bass: both instruments, made ready the first time each plays. Everything runs
// on the audio thread. Notes take effect at the next 16-frame block (a third of a millisecond).
class BassUnit {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    BassUnit();
    ~BassUnit();
    BassUnit(const BassUnit&) = delete;
    BassUnit& operator=(const BassUnit&) = delete;
    // A note: velocity 0..1. slide glides from the note held (or, if it has been let go, in
    // from where it was) without a new attack.
    void noteOn(int engine, int note, float velocity, bool accent, bool slide);
    void noteOff();
    void allOff();
    // The next frame: values are the engine's controls in order; timbre and colour, when not
    // -1, replace the cutoff and envelope depth (T and B). side is the stereo spread (BSS's
    // swarm): left = mid + side, right = mid - side.
    float next(int engine, const int* values, int timbre, int colour, float& side);
};

} // namespace tracker
