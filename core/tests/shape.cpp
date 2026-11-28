// Shapes (the per-note tables): the ready-made ones; an S step gives one note a shape of its own,
// and S00 takes the instrument's away for that note.
#include "engine/Engine.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace tracker;

static Sample sine(double hz) {
    Sample s; s.pcm.resize(size_t(Rate * 4) * 2);
    for (size_t i = 0; i < s.pcm.size() / 2; i++) s.pcm[2 * i] = s.pcm[2 * i + 1] = float(.3 * std::sin(2 * M_PI * hz * double(i) / Rate));
    s.root = 69;
    return s;
}
static int crossings(const std::vector<float>& b, size_t from, size_t to) { int n = 0; for (size_t i = from + 1; i < to; i++) n += (b[2 * i - 2] < 0) != (b[2 * i] < 0); return n; }
static double energy(const std::vector<float>& b, size_t from, size_t to) { double s = 0; for (size_t i = from; i < to; i++) s += double(b[2 * i]) * b[2 * i]; return s / double(to - from); }
static int preset(const char* name) { for (size_t i = 0; i < shapePresets().size(); i++) if (std::string(shapePresets()[i].name) == name) return int(i); assert(false); return -1; }
static void sendShape(Engine& e, int i, const InstrumentTable& t) {
    e.push({Command::TableSettings, i, t.on ? 1 : 0, t.speed, t.length, t.loop});
    for (int r = 0; r < TableRows; r++) { const TableRow& w = t.rows[size_t(r)]; Command c{Command::TableRowEdit, i, r, w.transpose, w.volume, w.fx1, w.value1, w.fx2}; c.column = w.value2; e.push(c); }
}
// A4 held on step 1, the step carrying `effect`; 2 steps (12000 frames) of it.
static std::vector<float> play(const InstrumentTable* own, int effect, int value) {
    Engine e; e.samples[0] = sine(440);
    e.push({Command::Tempo, 120});
    if (own) sendShape(e, 0, *own);
    Command c{Command::Edit, 0, 0, 69, 100, 0, effect, value}; c.pattern = 0; c.column = 0; e.push(c);
    e.push({Command::PatternLength, 0, 16}); e.push({Command::Play, 0, 0});
    std::vector<float> b(12000 * 2); e.render(b.data(), 12000); return b;
}

int main() {
    // Every preset is a valid, playing shape.
    assert(shapePresets().size() >= 10);
    for (const ShapePreset& p : shapePresets()) assert(p.table.on && p.table.length >= 2 && p.table.length <= TableRows && p.table.loop < p.table.length);
    assert(effectMaxValue(ShapeFx) == int(shapePresets().size()));
    printf("PASS: %zu ready-made shapes\n", shapePresets().size());

    // S picks Octaves for this note: in its second 1/32 (frames 3000 to 6000 at 120 BPM) it is an octave up.
    const int octaves = preset("Octaves");
    const auto plain = play(nullptr, NoEffect, 0), shaped = play(nullptr, ShapeFx, octaves + 1);
    const int low = crossings(plain, 3200, 5800), high = crossings(shaped, 3200, 5800);
    printf("S%02d Octaves: %d crossings plain, %d shaped\n", octaves + 1, low, high);
    assert(high > low * 1.7);
    // The instrument gates; S00 plays this note plain.
    const InstrumentTable& gate = shapePresets()[size_t(preset("Gate 1/16"))].table;
    const auto gated = play(&gate, NoEffect, 0), opened = play(&gate, ShapeFx, 0);
    const double off = energy(gated, 6600, 11400), on = energy(opened, 6600, 11400);
    printf("Gate 1/16 in its second step: %.2e; with S00: %.2e\n", off, on);
    assert(off < on * .01 && on > 1e-3);
    printf("PASS: S gives one note a shape; S00 takes the instrument's away\n");
    // Sounds that take their pitch when struck (the keys, FM Kit, Rings) are struck again at each
    // new arp note, so the arp moves them too.
    for (int engine : {RhodesEngine, OrganEngine, PianoEngine, FmKitEngine, RingsEngine}) {
        auto run = [&](bool arp) {
            Engine e; e.samples[0].synth = true;
            Command p{Command::SynthParameters, 0}; p.patch = builtInPresets(engine)[0].patch; e.push(p);
            e.push({Command::Tempo, 120});
            Command c{Command::Edit, 0, 0, 57, 100, 0, arp ? ShapeFx : NoEffect, arp ? octaves + 1 : 0}; c.pattern = 0; c.column = 0; e.push(c);
            e.push({Command::PatternLength, 0, 16}); e.push({Command::Play, 0, 0});
            std::vector<float> b(12000 * 2); e.render(b.data(), 12000); return b;
        };
        const auto a = run(false), b = run(true);
        double diff = 0; for (size_t i = 3200; i < 5800; i++) diff += std::abs(double(a[2 * i]) - b[2 * i]);
        printf("%s: the arp changes its second 1/32 by %.4f\n", synthEngineName(engine), diff / 2600);
        assert(diff / 2600 > 1e-3);
    }
    printf("PASS: the arp moves sounds struck at a pitch, by striking them again\n");
    return 0;
}
