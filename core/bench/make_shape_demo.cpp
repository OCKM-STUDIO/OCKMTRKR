// Makes "Shape demo.trkr" and renders it: one pad playing the same A minor four ways, a bar
// each: plain, arpeggiated (S Arp minor), gated (S Gate 1/16) and arpeggiated in sevenths
// (S Arp minor 7th), over a kick and hats. Usage: make_shape_demo <project folder> <audio.wav>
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
    if (argc < 3) { fprintf(stderr, "usage: make_shape_demo <project folder> <audio.wav>\n"); return 2; }
    Project p;
    p.bpm = 124; p.columns.fill(1); p.columns[2] = 3;
    p.patterns.assign(1, PatternData{}); p.patternLengths = {64}; p.patternNames = {"Shapes"}; p.song = {0, 0};
    p.patternMotions.assign(1, [] { std::array<int, Tracks> a{}; a.fill(-1); return a; }());
    p.trackNames[0] = "Kick"; p.trackNames[1] = "Hat"; p.trackNames[2] = "Pad";
    auto synth = [&](int slot, int engine, const BuiltInPreset& b, int level) {
        InstrumentSpec& s = p.instruments[size_t(slot)];
        s.type = synthTypeKey(engine); s.synth = b.patch; s.fx.level = level;
    };
    synth(0, FmKitEngine, builtInPresets(FmKitEngine)[0], 0);    // kick
    synth(1, FmKitEngine, builtInPresets(FmKitEngine)[3], -6);   // closed hat
    synth(2, PlaitsEngine, named(PlaitsEngine, "Warm Pad"), -3);
    p.instruments[2].fx.reverb = 25;
    PatternData& d = p.patterns[0];
    for (int r = 0; r < 64; r += 4) d[size_t(r)][0][0] = {36, 110, 0};
    for (int r = 2; r < 64; r += 4) d[size_t(r)][1][0] = {60, 80, 1};
    const int chord[3] = {57, 60, 64};   // A-3, C-4, E-4
    for (int c = 0; c < 3; c++) d[0][2][size_t(c)] = {chord[c], 90, 2};                         // bar 1: the chord, plain
    d[16][2][0] = {57, 90, 2, ShapeFx, shape("Arp minor")};                                       // bar 2: one A-3, arpeggiated
    for (int c = 0; c < 3; c++) d[32][2][size_t(c)] = {chord[c], 90, 2, ShapeFx, shape("Gate 1/16")};   // bar 3: the chord, gated
    d[48][2][0] = {57, 90, 2, ShapeFx, shape("Arp minor 7th")};                                   // bar 4: sevenths
    for (int bar : {15, 31, 47, 63}) for (int c = 0; c < 3; c++) d[size_t(bar)][2][size_t(c)].note = -2;   // OFF: each part ends with its bar
    std::string why;
    const std::string folder = argv[1];
    if (!writeProjectFile(folder + "/Shape demo.trkr", p, why)) { fprintf(stderr, "%s\n", why.c_str()); return 1; }
    std::array<Sample, Instruments> samples{};
    for (int i = 0; i < 3; i++) samples[size_t(i)].synth = true;
    BounceSettings b;
    const std::vector<float> audio = bounce(p, samples, b);
    if (audio.empty() || !writeWav24(argv[2], audio)) { fprintf(stderr, "couldn't render\n"); return 1; }
    printf("Wrote %s/Shape demo.trkr and %s (%.1f s)\n", folder.c_str(), argv[2], audio.size() / 2 / Rate);
    return 0;
}
