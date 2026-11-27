// FM Kit: a drum a note, ringing out by itself; notes tune it from C-4; T and B move Tone and
// Morph; several hits overlap; every preset sounds; a cut fades quickly.
#include "engine/Engine.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
using namespace tracker;

static std::vector<float> renderFrames(Engine& e, int count) {
    std::vector<float> b(size_t(count) * 2);
    e.render(b.data(), unsigned(count));
    for (float v : b) assert(std::isfinite(v) && std::abs(v) <= 1);
    return b;
}
static double energy(const std::vector<float>& b) { double sum = 0; for (float x : b) sum += double(x) * x; return sum / double(b.size()); }
static int crossings(const std::vector<float>& b) { int n = 0; for (size_t i = 2; i < b.size(); i += 2) n += (b[i - 2] < 0) != (b[i] < 0); return n; }
static Engine* make(SynthPatch p) {
    auto* e = new Engine;
    e->samples[0].synth = true;
    Command c{Command::SynthParameters, 0}; c.patch = p; assert(e->push(c));
    e->push({Command::Tempo, 120});
    return e;
}
static void cell(Engine& e, int row, int track, int note, int effect = NoEffect, int value = 0) {
    Command c{Command::Edit, row, track, note, 100, 0, effect, value};
    c.pattern = 0; c.column = 0;
    assert(e.push(c));
}

int main() {
    const SynthPatch kick = builtInPresets(FmKitEngine)[0].patch, hat = builtInPresets(FmKitEngine)[3].patch;
    assert(builtInPresetCount(FmKitEngine) == FmKits * FmDrums && kick.controls[0] == 0 && hat.controls[0] == 3);
    // A hit sounds, then frees its voice by itself.
    {
        std::unique_ptr<Engine> e(make(kick));
        e->push({Command::On, 0, 60, 100, 0});
        assert(energy(renderFrames(*e, 4800)) > 1e-5 && e->notesOn(0) == 1);
        e->push({Command::Off, 0, 60});   // a drum ignores letting go
        renderFrames(*e, 48000 * 3);
        assert(e->notesOn(0) == 0 && energy(renderFrames(*e, 4800)) < 1e-12);
    }
    // A note tunes it: an octave up is busier.
    {
        auto hit = [&](int note) { std::unique_ptr<Engine> e(make(builtInPresets(FmKitEngine)[5].patch)); e->push({Command::On, 0, note, 100, 0}); return renderFrames(*e, 9600); };
        const int c4 = crossings(hit(60)), c5 = crossings(hit(72));
        printf("FM Kit low tom: %d crossings on C-4, %d on C-5\n", c4, c5);
        assert(c5 > c4 * 1.5);
    }
    // T and B: Tone and Morph change the sound.
    {
        auto line = [&](int effect, int value) {
            std::unique_ptr<Engine> e(make(builtInPresets(FmKitEngine)[1].patch));   // snare
            cell(*e, 0, 0, 60, effect, value);
            e->push({Command::PatternLength, 0, 64});
            e->push({Command::Play, 0, 0});
            return renderFrames(*e, 9600);
        };
        const auto plain = line(NoEffect, 0), dark = line(Timbre, 0), metal = line(Colour, 100);
        double dt = 0, dm = 0;
        for (size_t i = 0; i < plain.size(); i++) { dt += std::abs(double(plain[i]) - dark[i]); dm += std::abs(double(plain[i]) - metal[i]); }
        printf("FM Kit snare: T00 differs by %.4f, B100 by %.4f\n", dt / double(plain.size()), dm / double(plain.size()));
        assert(dt / double(plain.size()) > 1e-4 && dm / double(plain.size()) > 1e-4);
    }
    // Hits on two tracks overlap; a new hit on the same lane cuts the one before.
    {
        std::unique_ptr<Engine> e(make(builtInPresets(FmKitEngine)[4].patch));   // open hat
        cell(*e, 0, 0, 60); cell(*e, 0, 1, 60); cell(*e, 1, 0, 60);
        e->push({Command::PatternLength, 0, 64});
        e->push({Command::Play, 0, 0});
        renderFrames(*e, 3000);
        assert(e->notesOn(0) == 1 && e->notesOn(1) == 1);
        renderFrames(*e, 6000 + 2400);   // past the second step and the cut's fade
        assert(e->notesOn(0) == 1);
    }
    // Every preset makes sound.
    for (int i = 0; i < builtInPresetCount(FmKitEngine); i++) {
        std::unique_ptr<Engine> e(make(builtInPresets(FmKitEngine)[i].patch));
        e->push({Command::On, 0, builtInPresets(FmKitEngine)[i].note, 100, 0});
        assert(energy(renderFrames(*e, 4800)) > 1e-7);
    }
    printf("PASS: FM Kit: hits ring out and free themselves, notes tune, T and B, overlap and cut, %d presets\n", builtInPresetCount(FmKitEngine));
    return 0;
}
