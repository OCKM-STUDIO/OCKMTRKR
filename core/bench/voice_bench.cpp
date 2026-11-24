// OCKM TRKR voice benchmark: how many voices this machine can play in real time.
//
// Renders the real Engine, single-threaded, in audio-sized buffers as fast as it
// can, and reports the load: time spent rendering divided by the audio's length.
// 100% means the audio thread would only just keep up. No sound device is used.
//
//   voice_bench            full run: every synth model, then the limits
//   voice_bench --quick    fewer models and shorter runs (used as a smoke test)
//   voice_bench --buffer N buffer size in frames (default 256, 5.3 ms at 48 kHz)

#include "engine/Engine.hpp"
#include "synth/PlaitsModelInfo.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace tracker;
using Clock = std::chrono::steady_clock;

namespace {

unsigned bufferFrames = 256;
double measureSeconds = 1.0, warmSeconds = 0.25;
constexpr double Target = 70;   // highest sustained load we'd ship with, in %

enum Kind { SampleVoice, BraidsVoiceKind, PlaitsVoiceKind };

struct Setup {
    Kind kind = SampleVoice;
    int model = 0;
    bool effects = false;   // per-voice low-pass filter and delay send
};

struct Load { double average = 0, worst = 0; };

// A long stereo tone, so sample voices never run out during a measurement.
Sample longSample() {
    Sample s;
    size_t frames = static_cast<size_t>(Rate * 30);
    s.pcm.resize(frames * 2);
    for (size_t i = 0; i < frames; i++) {
        double t = i / Rate;
        float v = float(.4 * std::sin(2 * 3.141592653589793 * 220 * t) + .1 * std::sin(2 * 3.141592653589793 * 661 * t));
        s.pcm[i * 2] = v;
        s.pcm[i * 2 + 1] = v;
    }
    return s;
}

const Sample& sharedSample() {
    static const Sample s = longSample();
    return s;
}

std::unique_ptr<Engine> makeEngine(const Setup& setup) {
    auto e = std::make_unique<Engine>();
    if (setup.kind == SampleVoice) {
        e->samples[0] = sharedSample();
    } else {
        e->samples[0].synth = true;
        Command c{Command::SynthParameters, 0};
        c.patch.engine = setup.kind == PlaitsVoiceKind ? PlaitsEngine : BraidsEngine;
        c.patch.model = setup.model;
        c.patch.timbre = 50; c.patch.colour = 50; c.patch.harmonics = 50;
        c.patch.attack = 0; c.patch.sustain = 100; c.patch.release = 20;
        e->push(c);
    }
    if (setup.effects) {
        e->push({Command::InstrumentEffects, 0, 1, 60, 40});   // low-pass, cutoff 60, delay send 40
        e->push({Command::DelayEffects, 1, 35, 40});
    }
    return e;
}

// Hold `voices` notes and measure the load over `measureSeconds` of audio.
Load measure(const Setup& setup, int voices) {
    auto e = makeEngine(setup);
    for (int i = 0; i < voices; i++) e->push({Command::On, i % Tracks, 36 + i, 100, 0});
    std::vector<float> out(bufferFrames * 2);
    const double bufferSeconds = bufferFrames / Rate;
    for (int i = 0, n = int(warmSeconds / bufferSeconds); i < n; i++) e->render(out.data(), bufferFrames);

    int buffers = std::max(1, int(measureSeconds / bufferSeconds));
    double total = 0, worst = 0;
    for (int i = 0; i < buffers; i++) {
        auto start = Clock::now();
        e->render(out.data(), bufferFrames);
        double spent = std::chrono::duration<double>(Clock::now() - start).count();
        total += spent;
        worst = std::max(worst, spent);
    }
    // Keep the compiler from discarding the audio.
    volatile float sink = out[0];
    (void)sink;
    return {100 * total / (buffers * bufferSeconds), 100 * worst / bufferSeconds};
}

// Largest voice count (up to the engine's 64) whose average load stays under Target.
// Load grows close to linearly, so estimate from 16 voices, then confirm by measuring.
int maxVoices(const Setup& setup, double base, Load* atLimit) {
    Load sixteen = measure(setup, 16);
    double perVoice = std::max(1e-6, (sixteen.average - base) / 16);
    int n = std::clamp(int((Target - base) / perVoice), 0, Voices);
    Load l = n > 0 ? measure(setup, n) : Load{};
    while (n > 0 && l.average > Target) { n = n * 9 / 10; l = measure(setup, n); }
    if (atLimit) *atLimit = l;
    return n;
}

const char* kindName(Kind k) {
    return k == SampleVoice ? "Sample" : k == BraidsVoiceKind ? "Braids" : "Plaits";
}

struct ModelCost { int model; double perVoice; };

std::vector<ModelCost> modelCosts(Kind kind, int count, const std::vector<int>& only, double base) {
    std::vector<ModelCost> costs;
    const int voices = 8;
    for (int model = 0; model < count; model++) {
        if (!only.empty() && std::find(only.begin(), only.end(), model) == only.end()) continue;
        Load l = measure({kind, model, false}, voices);
        double perVoice = std::max(0.0, (l.average - base) / voices);
        costs.push_back({model, perVoice});
        const char* name = kind == PlaitsVoiceKind ? plaitsModelNames[model] : synthModelNames[model];
        printf("  %-7s %2d %-28s %6.2f%% per voice  -> about %2d voices\n", kindName(kind), model, name, perVoice,
               std::min(Voices, int((Target - base) / std::max(1e-6, perVoice))));
        fflush(stdout);
    }
    return costs;
}

ModelCost heaviest(const std::vector<ModelCost>& costs) {
    return *std::max_element(costs.begin(), costs.end(), [](auto& a, auto& b) { return a.perVoice < b.perVoice; });
}

double averageCost(const std::vector<ModelCost>& costs) {
    double sum = 0;
    for (auto& c : costs) sum += c.perVoice;
    return costs.empty() ? 0 : sum / costs.size();
}

} // namespace

int main(int argc, char** argv) {
    bool quick = false;
    for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--quick")) quick = true;
        else if (!std::strcmp(argv[i], "--buffer") && i + 1 < argc) bufferFrames = unsigned(std::clamp(std::atoi(argv[++i]), 32, 4096));
        else { fprintf(stderr, "usage: %s [--quick] [--buffer frames]\n", argv[0]); return 2; }
    }
    if (quick) { measureSeconds = .1; warmSeconds = .02; }

    printf("OCKM TRKR voice benchmark\n");
    printf("Buffer %u frames (%.1f ms) at %.0f Hz, one thread. Limits keep the average load under %.0f%%.\n\n",
           bufferFrames, 1000.0 * bufferFrames / Rate, Rate, Target);

    double base = measure({SampleVoice, 0, false}, 0).average;
    printf("Engine with no voices (mixer, delay): %.2f%%\n\n", base);

    std::vector<int> braidsOnly, plaitsOnly;
    if (quick) { braidsOnly = {0, 1, 20}; plaitsOnly = {0, 8, 13}; }
    printf("Cost of each synth model (8 voices held, no effects):\n");
    auto braids = modelCosts(BraidsVoiceKind, SynthModels, braidsOnly, base);
    auto plaits = modelCosts(PlaitsVoiceKind, PlaitsModels, plaitsOnly, base);
    auto heavyBraids = heaviest(braids), heavyPlaits = heaviest(plaits);
    printf("\nBraids: average %.2f%% per voice, heaviest %s at %.2f%%\n", averageCost(braids), synthModelNames[heavyBraids.model], heavyBraids.perVoice);
    printf("Plaits: average %.2f%% per voice, heaviest %s at %.2f%%\n\n", averageCost(plaits), plaitsModelNames[heavyPlaits.model], heavyPlaits.perVoice);

    printf("Voice limits (largest count under %.0f%% average load, measured):\n", Target);
    struct Row { const char* label; Setup setup; };
    const Row rows[] = {
        {"Samples", {SampleVoice, 0, false}},
        {"Samples + filter + delay", {SampleVoice, 0, true}},
        {"Braids, heaviest model", {BraidsVoiceKind, heavyBraids.model, false}},
        {"Braids, heaviest + effects", {BraidsVoiceKind, heavyBraids.model, true}},
        {"Plaits, heaviest model", {PlaitsVoiceKind, heavyPlaits.model, false}},
        {"Plaits, heaviest + effects", {PlaitsVoiceKind, heavyPlaits.model, true}},
    };
    for (const auto& row : rows) {
        Load l;
        int n = maxVoices(row.setup, base, &l);
        printf("  %-28s %2d voices%s  (average %4.1f%%, worst buffer %5.1f%%)\n", row.label, n, n == Voices ? " (engine maximum)" : "", l.average, l.worst);
        fflush(stdout);
    }
    printf("\nThe worst buffer shows spikes; above 100%% it would be heard as a click.\n");
    return 0;
}
