// OCKM TRKR voice benchmark: how many voices this machine can play in real time.
//
// Renders the real Engine, single-threaded, in audio-sized buffers as fast as it
// can, and reports the load: time spent rendering divided by the audio's length.
// 100% means the audio thread would only just keep up. No sound device is used.
//
//   voice_bench            full run: every synth model, then the limits
//   voice_bench --quick    fewer models and shorter runs (used as a smoke test)
//   voice_bench --track-fx what each track effect costs
//   voice_bench --bass     what a track's BSS or 03 costs
//   voice_bench --mono     what a track's OCKM Mono costs, by engine
//   voice_bench --drums    what an FM Kit hit costs
//   voice_bench --keys     what a note of each keys engine costs
//   voice_bench --note-starts  what starting one note costs, per engine
//   voice_bench --buffer N buffer size in frames (default 256, 5.3 ms at 48 kHz)
//   voice_bench --rt       Linux: run like an audio thread. Pin to the last core,
//                          real-time (SCHED_FIFO) priority, memory locked in RAM.
//                          Needs root, as on Knulli.

#include "engine/Engine.hpp"
#include "synth/BuiltInPresets.hpp"
#ifdef __linux__
#include <sched.h>
#include <sys/mman.h>
#include <unistd.h>
#endif
#include "synth/PlaitsModelInfo.hpp"
#include "synth/RingsModelInfo.hpp"
#include "engine/Stretch.hpp"
#include <chrono>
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
bool driveAndEq = false;
int trackFxType = 0;       // --track-fx: this effect on every track's first slot   // --effects: every voice also through drive (soft) and all three EQ bands, sending to the reverb
constexpr double Target = 70;   // highest sustained load we'd ship with, in %

enum Kind { SampleVoice, BraidsVoiceKind, PlaitsVoiceKind, RingsVoiceKind, BssVoiceKind, AcidVoiceKind, MonoVoiceKind };

struct Setup {
    Kind kind = SampleVoice;
    int model = 0;
    bool effects = false;   // per-voice low-pass filter and delay send
    bool budget = false;    // apply the RG40XXV voice budget
};

// Loads in %: the mean, the 99th-percentile buffer and the single worst buffer.
struct Load { double average = 0, p99 = 0, worst = 0; };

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
    if (setup.budget) e->budget = rg40xxvBudget();
    if (setup.kind == SampleVoice) {
        e->samples[0] = sharedSample();
    } else {
        e->samples[0].synth = true;
        Command c{Command::SynthParameters, 0};
        c.patch.engine = setup.kind == PlaitsVoiceKind ? PlaitsEngine : setup.kind == RingsVoiceKind ? RingsEngine : setup.kind == BssVoiceKind ? BssEngine : setup.kind == AcidVoiceKind ? AcidEngine : setup.kind == MonoVoiceKind ? MonoEngine : BraidsEngine;
        if (isBassEngine(c.patch.engine)) c.patch = newSynthPatch(c.patch.engine);   // (a bass's sound is its own controls)
        if (c.patch.engine == BssEngine) c.patch.controls[size_t(engineFind(BssEngine, "sustain"))] = 100;   // held, so it sounds all through
        if (c.patch.engine == BssEngine && setup.model) c.patch.controls[size_t(engineFind(BssEngine, "swarm"))] = 100;
        if (c.patch.engine == MonoEngine) { c.patch.controls[0] = setup.model; c.patch.controls[4] = 100; }   // that engine, a long decay
        c.patch.model = usesControls(c.patch.engine) ? 0 : setup.model;
        c.patch.timbre = 50; c.patch.colour = 50; c.patch.harmonics = 50;
        c.patch.attack = 0; c.patch.sustain = 100; c.patch.release = 20;
        e->push(c);
    }
    if (setup.effects) {
        e->push({Command::InstrumentEffects, 0, 1, 60, 40});   // low-pass, cutoff 60, delay send 40
        e->push({Command::DelayEffects, 1, 35, 40});
    }
    if (trackFxType) for (int t = 0; t < Tracks; t++) { const TrackFxSlot f = trackFxDefaults(trackFxType); e->push({Command::TrackEffect, t, 0, f.type, f.a, f.b, f.c}); }
    if (driveAndEq) {
        e->push({Command::InstrumentDrive, 0, 50, DriveSoft, 40});
        e->push({Command::InstrumentEQ, 0, 4, -3, 60, 2});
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
    std::vector<double> spent(buffers);
    double total = 0;
    for (int i = 0; i < buffers; i++) {
        auto start = Clock::now();
        e->render(out.data(), bufferFrames);
        spent[i] = std::chrono::duration<double>(Clock::now() - start).count();
        total += spent[i];
    }
    // Keep the compiler from discarding the audio.
    volatile float sink = out[0];
    (void)sink;
    std::sort(spent.begin(), spent.end());
    double p99 = spent[std::min(buffers - 1, int(buffers * .99))];
    return {100 * total / (buffers * bufferSeconds), 100 * p99 / bufferSeconds, 100 * spent.back() / bufferSeconds};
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
    return k == SampleVoice ? "Sample" : k == BraidsVoiceKind ? "Braids" : k == RingsVoiceKind ? "Rings" : "Plaits";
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
        const char* name = kind == PlaitsVoiceKind ? plaitsModelNames[model] : kind == RingsVoiceKind ? ringsModelNames[model] : synthModelNames[model];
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

// Run like an audio thread. Reports what it managed; never fails the benchmark.
void realTime() {
#ifdef __linux__
    long cores = sysconf(_SC_NPROCESSORS_ONLN);
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(int(std::max(0L, cores - 1)), &set);
    bool pinned = sched_setaffinity(0, sizeof set, &set) == 0;
    sched_param param{};
    param.sched_priority = 50;
    bool fifo = sched_setscheduler(0, SCHED_FIFO, &param) == 0;
    bool locked = mlockall(MCL_CURRENT | MCL_FUTURE) == 0;
    printf("Real-time mode: core %ld %s, SCHED_FIFO %s, memory lock %s\n", cores - 1, pinned ? "pinned" : "NOT pinned",
           fifo ? "on" : "FAILED", locked ? "on" : "FAILED");
#else
    printf("Real-time mode is Linux only; running normally.\n");
#endif
}

void printGovernor() {
#ifdef __linux__
    if (FILE* f = fopen("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor", "r")) {
        char name[64] = {};
        if (fgets(name, sizeof name, f)) {
            name[strcspn(name, "\n")] = 0;
            printf("CPU governor: %s\n", name);
        }
        fclose(f);
    }
#endif
}

} // namespace

int main(int argc, char** argv) {
    bool quick = false, rt = false, limitsOnly = false;
    for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--quick")) quick = true;
        else if (!std::strcmp(argv[i], "--rt")) rt = true;
        else if (!std::strcmp(argv[i], "--limits")) limitsOnly = true;
        else if (!std::strcmp(argv[i], "--buffer") && i + 1 < argc) bufferFrames = unsigned(std::clamp(std::atoi(argv[++i]), 32, 4096));
        else if (!std::strcmp(argv[i], "--rings-modes") && i + 1 < argc) setRingsModalModes(std::atoi(argv[++i]));
        else if (!std::strcmp(argv[i], "--effects")) {   // what drive, EQ and the reverb add
            measureSeconds = 2;
            const double none = measure({SampleVoice, 0, false}, 0).average;
            const Load plain = measure({SampleVoice, 0, true}, 16);
            driveAndEq = true;
            const Load extra = measure({SampleVoice, 0, true}, 16);
            printf("Engine with no voices (mixer, delay, reverb): %.2f%%\n", none);
            printf("16 sample voices, filter and delay:           %.2f%%  (%.3f%% per voice)\n", plain.average, (plain.average - none) / 16);
            printf("16 sample voices, plus drive, EQ and reverb:  %.2f%%  (%.3f%% per voice)\n", extra.average, (extra.average - none) / 16);
            printf("Drive and EQ add %.3f%% per voice.\n", (extra.average - plain.average) / 16);
            return 0;
        }
        else if (!std::strcmp(argv[i], "--track-fx")) {   // what each track effect costs, on all 16 tracks
            measureSeconds = 2;
            const double none = measure({SampleVoice, 0, false}, 16).average;
            printf("16 sample voices on 16 tracks, no track effects: %.2f%%\n", none);
            printf("Each track effect, per track (a slot in use):\n");
            std::string line = "    b.trackFx = {0";
            for (int t = 1; t < TrackFxTypes; t++) {
                trackFxType = t;
                const double with = measure({SampleVoice, 0, false}, 16).average, each = std::max(0., (with - none) / 16);
                printf("  %-9s %.3f%%\n", trackFxName(t), each);
                char b[16]; snprintf(b, sizeof b, ", %.2ff", each); line += b;
            }
            printf("For VoiceBudget.hpp:\n%s};\n", line.c_str());
            return 0;
        }
        else if (!std::strcmp(argv[i], "--note-starts")) {   // what starting one note costs, per engine (all at once is a spike)
            const double buffer = 1e6 * bufferFrames / Rate;
            auto time = [&](auto start) {
                for (int k = 0; k < 20; k++) start();   // warm
                const int n = 400;
                const auto t0 = Clock::now();
                for (int k = 0; k < n; k++) start();
                return std::chrono::duration<double, std::micro>(Clock::now() - t0).count() / n;
            };
            auto plaits = std::make_unique<PlaitsVoice>();
            auto rings = std::make_unique<RingsVoice>();
            auto braids = std::make_unique<BraidsVoice>();
            const double p = time([&] { plaits->start(0); plaits->next(60, 0, 50, 50, 50); });
            const double r = time([&] { rings->start(0); rings->next(60, 0, 50, 50, 50, 50); });
            const double b = time([&] { braids->start(1); braids->next(60, 1, 50, 50); });
            printf("One note start (and its first sample), in microseconds, and as a share of a %u-frame buffer (%.0f us):\n", bufferFrames, buffer);
            printf("  Plaits %8.1f us  %5.1f%%\n  Rings  %8.1f us  %5.1f%%\n  Braids %8.1f us  %5.1f%%\n", p, 100 * p / buffer, r, 100 * r / buffer, b, 100 * b / buffer);
            return 0;
        }
        else if (!std::strcmp(argv[i], "--bass")) {   // what a track's BSS or 03 costs (one each a track, at most)
            measureSeconds = 2;
            const double none = measure({SampleVoice, 0, false}, 0).average;
            printf("Engine with nothing playing: %.2f%%\n", none);
            double cost[3];
            const char* names[3] = {"BSS", "BSS + swarm", "03"};
            const Setup setups[3] = {{BssVoiceKind, 0, false}, {BssVoiceKind, 1, false}, {AcidVoiceKind, 0, false}};
            for (int k = 0; k < 3; k++) {
                const Load l = measure(setups[k], 16);   // one on each track
                cost[k] = std::max(0., (l.average - none) / 16);
                printf("  %-12s %.3f%% a track (16 tracks: %.1f%%, worst buffer %.1f%%)\n", names[k], cost[k], l.average, l.worst);
            }
            printf("For VoiceBudget.hpp:\n    b.bss = %.2ff;   // with Swarm at full\n    b.acid = %.2ff;\n", std::max(cost[0], cost[1]), cost[2]);
            return 0;
        }
        else if (!std::strcmp(argv[i], "--drums") || !std::strcmp(argv[i], "--keys")) {   // what an FM Kit hit or a keys note costs, while it rings
            const bool drums = !std::strcmp(argv[i], "--drums");
            measureSeconds = 2;
            const double none = measure({SampleVoice, 0, false}, 0).average;
            printf("Engine with nothing playing: %.2f%%\n", none);
            std::vector<std::pair<std::string, SynthPatch>> sounds;
            if (drums) for (int d = 0; d < FmDrums; d++) { SynthPatch p = builtInPresets(FmKitEngine)[d].patch; p.controls[2] = 100; sounds.push_back({fmDrumNames[d], p}); }
            else for (int k = RhodesEngine; k <= HardEngine; k++) { SynthPatch p = builtInPresets(k)[0].patch; p.controls[3] = 100; sounds.push_back({synthEngineName(k), p}); }
            std::vector<double> costs;
            for (const auto& sound : sounds) {
                // Sixteen notes every 50 ms, one a track, each held long: the load over the notes
                // sounding on average.
                auto e = std::make_unique<Engine>();
                e->samples[0].synth = true;
                Command c{Command::SynthParameters, 0}; c.patch = sound.second; e->push(c);
                std::vector<float> out(bufferFrames * 2);
                const double bufferSeconds = bufferFrames / Rate;
                double spent = 0, sounding = 0; int buffers = 0, sinceHits = 1 << 30;
                for (double t = 0; t < 1 + measureSeconds; t += bufferSeconds) {
                    if (sinceHits >= 2400) { for (int k = 0; k < Tracks; k++) e->push({Command::On, k, 48 + k, 100, 0}); sinceHits = 0; }
                    auto start = Clock::now();
                    e->render(out.data(), bufferFrames);
                    const double took = std::chrono::duration<double>(Clock::now() - start).count();
                    sinceHits += int(bufferFrames);
                    if (t < 1) continue;   // warm up
                    spent += took; buffers++;
                    for (int k = 0; k < Tracks; k++) sounding += e->notesOn(k);
                }
                const double load = 100 * spent / (buffers * bufferSeconds), voices = sounding / buffers;
                const double each = voices > 0 ? std::max(0., (load - none) / voices) : 0;
                costs.push_back(each);
                printf("  %-11s %.3f%% a note (%.1f sounding, %.1f%% in all)\n", sound.first.c_str(), each, voices, load);
            }
            printf("For VoiceBudget.hpp:\n");
            if (drums) printf("    b.fmDrum = %.2ff;   // the dearest drum\n", *std::max_element(costs.begin(), costs.end()));
            else printf("    b.keys = {%.2ff, %.2ff, %.2ff, %.2ff, %.2ff};\n", costs[0], costs[1], costs[2], costs[3], costs[4]);
            return 0;
        }
        else if (!std::strcmp(argv[i], "--mono")) {   // what a track's OCKM Mono costs, by engine (one a track, at most)
            measureSeconds = 2;
            const double none = measure({SampleVoice, 0, false}, 0).average;
            printf("Engine with nothing playing: %.2f%%\n", none);
            double cost[MonoModels];
            for (int k = 0; k < MonoModels; k++) {
                // Sixteen tracks, re-struck every 50 ms (a note lets go by itself 75 ms in).
                auto e = makeEngine({MonoVoiceKind, k, false});
                std::vector<float> out(bufferFrames * 2);
                const double bufferSeconds = bufferFrames / Rate;
                double spent = 0; int buffers = 0, since = 1 << 30;
                for (double t = 0; t < 1 + measureSeconds; t += bufferSeconds) {
                    if (since >= 2400) { for (int tr = 0; tr < Tracks; tr++) e->push({Command::On, tr, 36 + tr, 100, 0}); since = 0; }
                    auto start = Clock::now();
                    e->render(out.data(), bufferFrames);
                    const double took = std::chrono::duration<double>(Clock::now() - start).count();
                    since += int(bufferFrames);
                    if (t >= 1) { spent += took; buffers++; }
                }
                const double load = 100 * spent / (buffers * bufferSeconds);
                cost[k] = std::max(0., (load - none) / Tracks);
                std::string name = monoControls[0].options;
                for (int skip = 0; skip < k; skip++) name = name.substr(name.find('|') + 1);
                name = name.substr(0, name.find('|'));
                printf("  %-14s %.3f%% a track (16 tracks: %.1f%%)\n", name.c_str(), cost[k], load);
            }
            printf("For VoiceBudget.hpp:\n    b.mono = {");
            for (int k = 0; k < MonoModels; k++) printf("%s%.2ff", k ? ", " : "", cost[k]);
            printf("};\n");
            return 0;
        }
        else if (!std::strcmp(argv[i], "--stretch")) {   // how long time-stretching 2, 8 and 30 seconds of audio takes
            for (int seconds : {2, 8, 30}) {
                std::vector<float> audio(size_t(seconds) * 48000 * 2);
                uint32_t r = 1; for (auto& x : audio) { r = r * 1664525 + 1013904223; x = float(int32_t(r)) / 4.3e9f; }
                auto t0 = std::chrono::steady_clock::now();
                auto out = stretchAudio(audio, 120.0 / 124, 0);
                double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
                printf("Stretching %2d s of audio (120 to 124 BPM): %6.0f ms\n", seconds, ms);
            }
            return 0;
        }
        else { fprintf(stderr, "usage: %s [--quick] [--rt] [--limits] [--buffer frames] [--rings-modes 4-60] [--stretch] [--effects] [--track-fx] [--bass] [--mono] [--drums] [--keys] [--note-starts]\n", argv[0]); return 2; }
    }
    if (quick) { measureSeconds = .1; warmSeconds = .02; }

    printf("OCKM TRKR voice benchmark\n");
    printf("Buffer %u frames (%.1f ms) at %.0f Hz, one thread. Limits keep the average load under %.0f%%.\n",
           bufferFrames, 1000.0 * bufferFrames / Rate, Rate, Target);
    printGovernor();
    if (rt) realTime();
    printf("\n");

    double base = measure({SampleVoice, 0, false}, 0).average;
    printf("Engine with no voices (mixer, delay): %.2f%%\n\n", base);

    // --limits skips the per-model survey and uses the heaviest models measured on the RG40XXV.
    ModelCost heavyBraids{32, 0}, heavyPlaits{12, 0};
    if (!limitsOnly) {
        std::vector<int> braidsOnly, plaitsOnly;
        if (quick) { braidsOnly = {0, 1, 20}; plaitsOnly = {0, 8, 13}; }
        printf("Cost of each synth model (8 voices held, no effects):\n");
        auto braids = modelCosts(BraidsVoiceKind, SynthModels, braidsOnly, base);
        auto plaits = modelCosts(PlaitsVoiceKind, PlaitsModels, plaitsOnly, base);
        auto rings = modelCosts(RingsVoiceKind, RingsModels, quick ? std::vector<int>{0, 2} : std::vector<int>{}, base);
        heavyBraids = heaviest(braids);
        heavyPlaits = heaviest(plaits);
        printf("\nBraids: average %.2f%% per voice, heaviest %s at %.2f%%\n", averageCost(braids), synthModelNames[heavyBraids.model], heavyBraids.perVoice);
        printf("Plaits: average %.2f%% per voice, heaviest %s at %.2f%%\n", averageCost(plaits), plaitsModelNames[heavyPlaits.model], heavyPlaits.perVoice);
        auto heavyRings = heaviest(rings);
        printf("Rings: average %.2f%% per voice, heaviest %s at %.2f%%\n\n", averageCost(rings), ringsModelNames[heavyRings.model], heavyRings.perVoice);
    }
    // Spikes are rare, so measure the limits over longer runs.
    if (!quick) measureSeconds = 5;

    printf("Voice limits (largest count under %.0f%% average load, measured over %.1f s each):\n", Target, measureSeconds);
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
        printf("  %-28s %2d voices%s  (average %4.1f%%, 99%% of buffers under %5.1f%%, worst %5.1f%%)\n", row.label, n,
               n == Voices ? " (engine maximum)" : "", l.average, l.p99, l.worst);
        fflush(stdout);
    }
    // Check the shipped cost table: ask for all 64 voices with the RG40XXV budget on,
    // and the engine should keep the load near its 70% target.
    printf("\nWith the RG40XXV voice budget (64 notes requested, filter and delay on):\n");
    const Row budgeted[] = {
        {"Samples", {SampleVoice, 0, true, true}},
        {"Braids, heaviest model", {BraidsVoiceKind, heavyBraids.model, true, true}},
        {"Plaits, heaviest model", {PlaitsVoiceKind, heavyPlaits.model, true, true}},
        {"Plaits, Chiptune (light)", {PlaitsVoiceKind, 7, true, true}},
    };
    for (const auto& row : budgeted) {
        Load l = measure(row.setup, Voices);
        int sounding = 0;
        {
            auto e = makeEngine(row.setup);
            for (int i = 0; i < Voices; i++) e->push({Command::On, i % Tracks, 36 + i, 100, 0});
            std::vector<float> out(bufferFrames * 2);
            e->render(out.data(), bufferFrames);
            sounding = e->voicesSounding;
        }
        printf("  %-28s %2d voices sounding  (average %4.1f%%, 99%% of buffers under %5.1f%%, worst %5.1f%%)\n", row.label,
               sounding, l.average, l.p99, l.worst);
        fflush(stdout);
    }
    printf("\nAny buffer above 100%% would be heard as a click. The 99%% figure shows the usual\n"
           "peak; the worst shows rare spikes, often from other programs or the CPU changing speed.\n");
    return 0;
}
