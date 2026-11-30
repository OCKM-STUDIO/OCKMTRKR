// Makes "Guide demo.trkr", the project the user guide's screenshots come from: four named
// patterns (INTRO, GROOVE, DROP, BREAK) in a short song, eight named tracks (KICK, CLAP, HATS,
// BASS on an 03 with a filter motion, CHORDS on a Rhodes, ARP on a pad with S Arp minor, LEAD on
// OCKM Mono, PERC), step effects on show, and a delay and reverb.
// Usage: make_guide_demo <project folder> [audio.wav]
#include "project/Bounce.hpp"
#include "project/ProjectWriter.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cstdio>
#include <string>
using namespace tracker;

static const BuiltInPreset& named(int engine, const char* name) {
    for (int i = 0; i < builtInPresetCount(engine); i++) if (std::string(builtInPresets(engine)[i].name) == name) return builtInPresets(engine)[i];
    fprintf(stderr, "no preset %s\n", name); std::exit(1);
}
static int shape(const char* name) { for (size_t i = 0; i < shapePresets().size(); i++) if (std::string(shapePresets()[i].name) == name) return int(i) + 1; std::exit(1); }

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: make_guide_demo <project folder> [audio.wav]\n"); return 2; }
    Project p;
    p.bpm = 124; p.swing = 54; p.columns.fill(1); p.columns[4] = 3;
    const int P = 4;
    p.patterns.assign(P, PatternData{}); p.patternLengths = {32, 32, 32, 16};
    p.patternNames = {"INTRO", "GROOVE", "DROP", "BREAK"}; p.song = {0, 1, 1, 2, 3, 2, 2};
    p.patternMotions.assign(P, [] { std::array<int, Tracks> a{}; a.fill(-1); return a; }());
    const char* tracks[] = {"KICK", "CLAP", "HATS", "BASS", "CHORDS", "ARP", "LEAD", "PERC"};
    for (int t = 0; t < 8; t++) p.trackNames[size_t(t)] = tracks[t];

    auto synth = [&](int slot, int engine, const BuiltInPreset& b, int level) {
        InstrumentSpec& s = p.instruments[size_t(slot)];
        s.type = synthTypeKey(engine); s.synth = b.patch; s.fx.level = level;
    };
    synth(0, FmKitEngine, builtInPresets(FmKitEngine)[0], 0);     // kick
    synth(1, FmKitEngine, builtInPresets(FmKitEngine)[2], -4);    // clap or snare
    synth(2, FmKitEngine, builtInPresets(FmKitEngine)[3], -8);    // closed hat
    synth(3, AcidEngine, builtInPresets(AcidEngine)[0], -4);      // 03 bass
    synth(4, RhodesEngine, builtInPresets(RhodesEngine)[0], -6);  // Rhodes chords
    synth(5, PlaitsEngine, named(PlaitsEngine, "Warm Pad"), -8);  // the arp
    synth(6, MonoEngine, builtInPresets(MonoEngine)[0], -8);      // lead
    synth(7, PlaitsEngine, named(PlaitsEngine, "Metal Hat"), -10);
    p.instruments[4].fx.reverb = 30; p.instruments[5].fx.reverb = 35; p.instruments[5].fx.send = 30; p.instruments[6].fx.send = 25;

    // M01: the 03's cutoff opening over 16 steps, and its resonance in a few steps.
    Motion& m = p.motions[0]; m = newMotion(AcidEngine); m.used = true; m.length = 16;
    m.lanes[0].target = 1; m.lanes[0].glide = true;
    for (int s = 0; s < 16; s++) m.lanes[0].values[size_t(s)] = s % 4 == 0 ? 20 + s * 4 : MotionBlank;
    m.lanes[1].target = 2; m.lanes[1].values[0] = 55; m.lanes[1].values[8] = 80;
    p.motionNames[0] = "OPEN UP";
    for (int i : {1, 2}) p.patternMotions[size_t(i)][3] = 0;

    // Track effects: a little chorus on the chords.
    p.trackFx[4][0] = {TFChorus, 40, 30, 50};
    p.mixer[2].pan = 60; p.mixer[7].pan = 35; p.mixer[5].level = 85;

    const int bassline[16] = {33, -1, 33, 45, -1, 33, -1, 36, 33, -1, 45, 33, -1, 38, 36, -1};
    const int chords[4][3] = {{57, 60, 64}, {53, 57, 60}, {55, 59, 62}, {52, 55, 59}};   // Am F G Em
    for (int i = 0; i < P; i++) {
        PatternData& d = p.patterns[size_t(i)];
        const int len = p.patternLengths[size_t(i)];
        const bool beat = i == 1 || i == 2;
        for (int r = 0; r < len; r++) {
            if ((beat || i == 0) && r % 4 == 0) d[size_t(r)][0][0] = {36, i == 0 ? 90 : 115, 0};
            if (beat && r % 8 == 4) d[size_t(r)][1][0] = {50, 105, 1};
            if (i != 3 && r % 2 == 0) d[size_t(r)][2][0] = {60, r % 4 == 2 ? 95 : 60, 2};
            if (beat && bassline[r % 16] >= 0) d[size_t(r)][3][0] = {bassline[r % 16], r % 4 == 0 ? 120 : 90, 3, r == 7 || r == 23 ? Acid : NoEffect, r == 7 || r == 23 ? 1 : 0};
            if (r % 8 == 0 && i != 0) for (int c = 0; c < 3; c++) d[size_t(r)][4][size_t(c)] = {chords[(r / 8) % 4][c], 80, 4};
            if (r % 8 == 6 && i != 0) for (int c = 0; c < 3; c++) d[size_t(r)][4][size_t(c)].note = -2;
            if (r % 7 == 3 && i != 3) d[size_t(r)][7][0] = {72, 70, 7, Chance, 60};
        }
        if (i != 1) d[0][5][0] = {57, 85, 5, ShapeFx, shape(i == 3 ? "Arp minor 7th" : "Arp minor")};
        if (i == 2) { d[0][6][0] = {69, 100, 6}; d[6][6][0] = {72, 100, 6, Pitch, PitchCentre + 2}; d[12][6][0] = {76, 100, 6, DelaySend, 60}; d[24][6][0] = {-2, 100, -1}; }
        if (i == 0) d[16][4][0] = {57, 70, 4, LowPass, 40};
    }

    std::string why;
    const std::string folder = argv[1];
    if (!writeProjectFile(folder + "/Guide demo.trkr", p, why)) { fprintf(stderr, "%s\n", why.c_str()); return 1; }
    printf("Wrote %s/Guide demo.trkr\n", folder.c_str());
    if (argc > 2) {
        std::array<Sample, Instruments> samples{};
        for (int i = 0; i < 8; i++) samples[size_t(i)].synth = true;
        const std::vector<float> audio = bounce(p, samples, BounceSettings{});
        if (audio.empty() || !writeWav24(argv[2], audio)) { fprintf(stderr, "couldn't render\n"); return 1; }
        printf("Wrote %s (%.1f s)\n", argv[2], audio.size() / 2 / Rate);
    }
    return 0;
}
