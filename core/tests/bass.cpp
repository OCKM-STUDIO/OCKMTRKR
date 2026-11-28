// BSS, 03 and OCKM Mono: one voice per track, slides that don't start again, accents, T and B on the
// cutoff, the instrument's own release, and (BSS and 03) the Gate on pattern notes.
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
static double peak(const std::vector<float>& b) { double p = 0; for (float x : b) p = std::max(p, double(std::abs(x))); return p; }
// Pitch by autocorrelation of the left channel, after the attack: the lag (30 to 500 Hz) that
// best matches the sound with itself.
static double frequency(const std::vector<float>& b) {
    const size_t n = b.size() / 2, from = 2400;
    int best = 0; double bestScore = -1;
    for (int lag = int(Rate / 500); lag <= int(Rate / 30); lag++) {
        double sum = 0, norm = 1e-12;
        for (size_t i = from; i + size_t(lag) < n; i++) { sum += double(b[2 * i]) * b[2 * (i + size_t(lag))]; norm += double(b[2 * i]) * b[2 * i]; }
        if (sum / norm > bestScore) { bestScore = sum / norm; best = lag; }
    }
    return best ? Rate / best : 0;
}
static void patch(Engine& e, SynthPatch p, int i = 0) { Command c{Command::SynthParameters, i}; c.patch = p; assert(e.push(c)); }
static void cell(Engine& e, int row, int track, int note, int velocity, int instrument, int effect = NoEffect, int value = 0) {
    Command c{Command::Edit, row, track, note, velocity, instrument, effect, value};
    c.pattern = 0; c.column = 0;
    assert(e.push(c));
}
static Engine* make(int engine) {
    auto* e = new Engine;
    e->samples[0].synth = true;
    patch(*e, newSynthPatch(engine));
    e->push({Command::Tempo, 120});
    return e;
}

int main() {
    for (int engine : {BssEngine, AcidEngine, MonoEngine}) {
        const char* name = synthEngineName(engine);
        // A note plays; a second on the same track takes the same voice, at the new pitch.
        {
            std::unique_ptr<Engine> e(make(engine));
            e->push({Command::On, 0, 36, 100, 0});
            auto low = renderFrames(*e, 9600);
            assert(energy(low) > 1e-5 && e->notesOn(0) == 1);
            e->push({Command::On, 0, 48, 100, 0});
            auto high = renderFrames(*e, 9600);
            assert(e->notesOn(0) == 1);
            const double f1 = frequency(low), f2 = frequency(high);
            printf("%s: C2 %.1f Hz, C3 %.1f Hz\n", name, f1, f2);
            assert(f1 > 25 && std::abs(f2 / f1 - 2) < .1);   // an octave up (BSS's sub sounds an octave below the note)
            // Let go: the voice rings out its own release and then frees itself.
            e->push({Command::Off, 0, 48});
            renderFrames(*e, 48000 * 3);
            assert(e->notesOn(0) == 0 && energy(renderFrames(*e, 4800)) < 1e-9);
            // Another track has a bass of its own.
            e->push({Command::On, 0, 36, 100, 0});
            e->push({Command::On, 1, 43, 100, 0});
            renderFrames(*e, 4800);
            assert(e->notesOn(0) == 1 && e->notesOn(1) == 1);
        }
        // From the pattern: a slide keeps one voice; the accent is louder; T moves the cutoff.
        {
            std::unique_ptr<Engine> e(make(engine));
            cell(*e, 0, 0, 36, 90, 0);
            cell(*e, 2, 0, 43, 90, 0, Acid, AcidSlide);
            cell(*e, 4, 0, -2, 100, -1);
            e->push({Command::PatternLength, 0, 8});
            e->push({Command::Play, 0, 0});
            for (int i = 0; i < 40; i++) { renderFrames(*e, 1200); assert(e->notesOn(0) <= 1); }
            e->push({Command::Stop});
            renderFrames(*e, 4800);
        }
        // A slid note differs from the same note played again: it glides in, without a new attack.
        {
            auto line = [&](int effect, int value) {
                std::unique_ptr<Engine> e(make(engine));
                patch(*e, builtInPresets(engine)[engine == BssEngine ? 4 : engine == AcidEngine ? 1 : 3].patch);   // Rubber Glide, Classic Squelch, Reese
                cell(*e, 0, 0, 36, 90, 0);
                cell(*e, 2, 0, 43, 90, 0, effect, value);
                e->push({Command::PatternLength, 0, 64});
                e->push({Command::Play, 0, 0});
                renderFrames(*e, 12000);   // two steps at 120 BPM
                return renderFrames(*e, 4800);
            };
            const auto played = line(NoEffect, 0), slid = line(Acid, AcidSlide);
            double diff = 0;
            for (size_t i = 0; i < played.size(); i++) diff += std::abs(double(played[i]) - slid[i]);
            printf("%s: slid against played, mean difference %.4f\n", name, diff / double(played.size()));
            assert(diff / double(played.size()) > 1e-3);
        }
        auto loudness = [&](int effect, int value) {
            std::unique_ptr<Engine> e(make(engine));
            cell(*e, 0, 0, 36, 90, 0, effect, value);
            e->push({Command::PatternLength, 0, 64});
            e->push({Command::Play, 0, 0});
            return renderFrames(*e, 4800);
        };
        const double plain = peak(loudness(NoEffect, 0)), accent = peak(loudness(Acid, AcidAccent));
        const double dark = energy(loudness(Timbre, 5)), bright = energy(loudness(Timbre, 95));
        printf("%s: peak %.3f, accented %.3f; T05 %.2e, T95 %.2e\n", name, plain, accent, dark, bright);
        assert(accent > plain * 1.05);
        assert(std::abs(bright - dark) > dark * .1);
        // Gate: a lone note from a pattern lets go after its steps; Hold keeps it until an OFF.
        if (engineGateControl(engine) >= 0) {
            auto after = [&](int gate) {
                std::unique_ptr<Engine> e(make(engine));
                SynthPatch p = newSynthPatch(engine); p.controls[size_t(engineGateControl(engine))] = gate; patch(*e, p);
                cell(*e, 0, 0, 36, 90, 0);
                e->push({Command::PatternLength, 0, 64});
                e->push({Command::Play, 0, 0});
                renderFrames(*e, 6000 * 3 + 100);   // three steps at 120 BPM
                return e->notesOn(0);
            };
            assert(after(0) == 0 && after(1) == 0 && after(2) == 1 && after(5) == 1);   // 1 and 2 steps over; 4 and Hold still on
            // Played live, a note lasts as long as it's held, whatever the Gate.
            std::unique_ptr<Engine> e(make(engine));
            e->push({Command::On, 0, 36, 100, 0});
            renderFrames(*e, 48000);
            assert(e->notesOn(0) == 1);
        }
        // Every preset makes sound.
        for (int i = 0; i < builtInPresetCount(engine); i++) {
            std::unique_ptr<Engine> e(make(engine));
            patch(*e, builtInPresets(engine)[i].patch);
            e->push({Command::On, 0, builtInPresets(engine)[i].note, 100, 0});
            assert(energy(renderFrames(*e, 9600)) > 1e-6);
        }
        printf("PASS: %s: one voice per track, slides, accents, T on the cutoff, release, %d presets\n", name, builtInPresetCount(engine));
    }
    return 0;
}
