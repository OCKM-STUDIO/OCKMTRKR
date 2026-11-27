// The keys (Rhodes, organ, piano, stab, hard stab): a voice a note at the note's pitch, ringing
// out by itself; a chord across the note columns; T and B move the first two knobs, while the
// note plays; every preset sounds.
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
// Pitch by autocorrelation of the left channel (60 to 1000 Hz), after the attack.
static double frequency(const std::vector<float>& b) {
    const size_t n = b.size() / 2, from = 1200;
    int best = 0; double bestScore = -1;
    for (int lag = int(Rate / 1000); lag <= int(Rate / 60); lag++) {
        double sum = 0, norm = 1e-12;
        for (size_t i = from; i + size_t(lag) < n; i++) { sum += double(b[2 * i]) * b[2 * (i + size_t(lag))]; norm += double(b[2 * i]) * b[2 * i]; }
        if (sum / norm > bestScore) { bestScore = sum / norm; best = lag; }
    }
    return best ? Rate / best : 0;
}
static Engine* make(SynthPatch p) {
    auto* e = new Engine;
    e->samples[0].synth = true;
    Command c{Command::SynthParameters, 0}; c.patch = p; assert(e->push(c));
    e->push({Command::Tempo, 120});
    return e;
}
static void cell(Engine& e, int row, int track, int column, int note, int effect = NoEffect, int value = 0) {
    Command c{Command::Edit, row, track, note, 100, 0, effect, value};
    c.pattern = 0; c.column = column;
    assert(e.push(c));
}

int main() {
    for (int engine = RhodesEngine; engine <= HardEngine; engine++) {
        const char* name = synthEngineName(engine);
        const SynthPatch patch = builtInPresets(engine)[0].patch;
        // A note at its pitch (A-3, 220 Hz), ringing out and freeing itself.
        {
            std::unique_ptr<Engine> e(make(patch));
            e->push({Command::On, 0, 57, 100, 0});
            const auto a = renderFrames(*e, 4800);
            const double f = frequency(a);
            printf("%s: A-3 at %.1f Hz\n", name, f);
            assert(energy(a) > 1e-6 && (std::abs(f / 220 - 1) < .03 || (engine == OrganEngine && std::abs(f / 110 - 1) < .03)));   // the organ's sub sounds an octave down
            renderFrames(*e, 48000 * 6);
            assert(e->notesOn(0) == 0);
        }
        // A chord across the four columns: four voices on one track.
        {
            std::unique_ptr<Engine> e(make(patch));
            const int notes[4] = {57, 60, 64, 67};
            for (int c = 0; c < 4; c++) cell(*e, 0, 0, c, notes[c]);
            e->push({Command::PatternLength, 0, 64});
            e->push({Command::Play, 0, 0});
            assert(energy(renderFrames(*e, 2400)) > 1e-6 && e->notesOn(0) == 4);
        }
        // T and B change the sound.
        {
            auto line = [&](int effect, int value) {
                std::unique_ptr<Engine> e(make(patch));
                cell(*e, 0, 0, 0, 57, effect, value);
                e->push({Command::PatternLength, 0, 64});
                e->push({Command::Play, 0, 0});
                return renderFrames(*e, 9600);
            };
            const auto plain = line(NoEffect, 0), t = line(Timbre, patch.controls[0] > 50 ? 0 : 100), b = line(Colour, patch.controls[1] > 50 ? 0 : 100);
            double dt = 0, db = 0;
            for (size_t i = 0; i < plain.size(); i++) { dt += std::abs(double(plain[i]) - t[i]); db += std::abs(double(plain[i]) - b[i]); }
            printf("%s: T differs by %.4f, B by %.4f\n", name, dt / double(plain.size()), db / double(plain.size()));
            assert(dt / double(plain.size()) > 1e-4 && db / double(plain.size()) > 1e-4);
        }
        for (int i = 0; i < builtInPresetCount(engine); i++) {
            std::unique_ptr<Engine> e(make(builtInPresets(engine)[i].patch));
            e->push({Command::On, 0, builtInPresets(engine)[i].note, 100, 0});
            assert(energy(renderFrames(*e, 4800)) > 1e-6);
        }
        printf("PASS: %s: pitch, rings out, chords across columns, T and B, %d presets\n", name, builtInPresetCount(engine));
    }
    return 0;
}
