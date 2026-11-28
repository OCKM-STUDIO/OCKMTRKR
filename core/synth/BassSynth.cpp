// The BSS and 03 basses and OCKM Mono: ockm-dsp's BssInstrument, AcidInstrument and OCKM
// GENERATOR's ten mono engines (vendor/ockm-dsp), one of each per track, rendered 16 frames at
// a time.
#include "synth/BassSynth.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include "ockm/instruments/acid.h"
#include "ockm/instruments/bss.h"
#include "ockm/instruments/v1_mono.h"
#include <memory>

namespace tracker {
namespace {
constexpr int Block = 16;
constexpr double SampleRate = 48000;
// OCKM-03's Grit: drive first, overdrive from a tenth of the way, muffler from half way, and a
// level made up so turning it doesn't change the loudness (the app's own curve, o3_app.cpp).
struct Grit { float drive, overdrive, muffler, gain; };
Grit grit(float g) {
    auto ramp = [](float x) { return x < 0 ? 0.f : x > 1 ? 1.f : x; };
    const float x = ramp(g / 100.f);
    static const float db[6] = {0.0f, 2.6f, -4.3f, -6.1f, -6.9f, -7.4f};   // at Grit 0, 20, 40, 60, 80, 100
    const float at = std::clamp(g, 0.f, 100.f) / 20.f;
    const int i = std::min(4, int(at));
    const float level = db[i] + (db[i + 1] - db[i]) * (at - float(i));
    return {50.f * ramp(x / .4f), 70.f * ramp((x - .1f) / .6f), 60.f * ramp((x - .5f) / .5f), std::pow(10.f, level / 20.f)};
}
} // namespace

struct BassUnit::Impl {
    ockm::BssInstrument bss;
    ockm::AcidInstrument acid;
    bool bssReady = false, acidReady = false;
    // OCKM Mono's engines, in Engine's order: made here (not on the audio thread), readied
    // the first time each plays.
    std::array<std::unique_ptr<ockm::Instrument>, MonoModels> mono{
        std::make_unique<ockm::FmBassInstrument>(), std::make_unique<ockm::ReeseInstrument>(), std::make_unique<ockm::DonkInstrument>(),
        std::make_unique<ockm::RawBassInstrument>(), std::make_unique<ockm::PulseBassInstrument>(), std::make_unique<ockm::DxLeadInstrument>(),
        std::make_unique<ockm::SyncLeadInstrument>(), std::make_unique<ockm::MiniLeadInstrument>(), std::make_unique<ockm::SupersawLeadInstrument>(),
        std::make_unique<ockm::RawLeadInstrument>()};
    std::array<bool, MonoModels> monoReady{};
    int engine = -1;   // OCKM Mono: MonoEngine * 16 + its engine, so changing engine is a change of instrument
    std::array<int, EngineControlCount> applied{};
    bool appliedAny = false;
    float gain = 1;   // 03's Grit make-up
    std::array<ockm::Event, 8> events{};
    int eventCount = 0;
    std::array<float, Block> mid{}, side{};
    int position = Block;

    static int key(int e, const int* values) { return e == MonoEngine ? MonoEngine * 16 + std::clamp(values[0], 0, MonoModels - 1) : e; }
    void use(int e, const int* values) {
        const int k = key(e, values);
        if (k == engine) return;
        engine = k; appliedAny = false; eventCount = 0;
        if (e == MonoEngine) { const int t = k - MonoEngine * 16; if (!monoReady[size_t(t)]) { mono[size_t(t)]->prepare(SampleRate, Block); monoReady[size_t(t)] = true; } else { ockm::Event off; off.type = ockm::Event::AllOff; push(off); } }   // back to one used before: from silence
        if (e == BssEngine && !bssReady) { bss.prepare(SampleRate, Block); bssReady = true; }
        if (e == AcidEngine && !acidReady) { acid.setAccentAttack(2.0f); acid.prepare(SampleRate, Block); acidReady = true; }   // 2 ms, as OCKM-03
    }
    void push(const ockm::Event& e) { if (eventCount < int(events.size())) events[size_t(eventCount++)] = e; }
    void apply(int e, const int* values, int timbre, int colour) {
        std::array<int, EngineControlCount> want{};
        const int n = engineControlCount(e);
        for (int i = 0; i < n; i++) want[size_t(i)] = values[i];
        if (timbre >= 0) want[size_t(engineTimbreControl(e))] = timbre;
        if (colour >= 0) want[size_t(engineColourControl(e))] = colour;
        if (appliedAny && want == applied) return;
        if (e == MonoEngine) {   // k1-k3, decay and level, as the instrument's five
            ockm::Instrument& m = *mono[size_t(std::clamp(want[0], 0, MonoModels - 1))];
            for (int i = 0; i < 5; i++) m.setParam(i, float(want[size_t(1 + i)]));
            gain = 1;
        } else if (e == AcidEngine) {
            const char* ids[] = {"wave", "cutoff", "reso", "envmod", "decay", "accent", "slide"};
            for (int i = 0; i < 7; i++) acid.setParam(ids[i], float(want[size_t(i)]));
            const Grit g = grit(float(want[7]));
            acid.setParam("drive", g.drive); acid.setParam("odrive", g.overdrive); acid.setParam("muffle", g.muffler);
            gain = g.gain;
        } else {
            for (int i = 0; i < n; i++) bss.setParam(bssControls[i].id, float(want[size_t(i)]));
            // A slide is legato even with Glide at 0: the pitch moves at once, without a new pluck.
            if (want[7] == 0) bss.setParam("glide", .5f);
            gain = 1;
        }
        applied = want; appliedAny = true;
    }
};

BassUnit::BassUnit() : impl(new Impl) {}
BassUnit::~BassUnit() = default;

void BassUnit::noteOn(int engine, const int* values, int note, float velocity, bool accent, bool slide) {
    impl->use(engine, values);
    ockm::Event e;
    e.type = ockm::Event::NoteOn; e.note = uint8_t(std::clamp(note, 0, 127)); e.velocity = std::clamp(velocity, 0.f, 1.f);
    e.accent = accent; e.slide = slide;
    impl->push(e);
}
void BassUnit::noteOff() { ockm::Event e; e.type = ockm::Event::AllOff; impl->push(e); }
void BassUnit::allOff() { noteOff(); }

float BassUnit::next(int engine, const int* values, int timbre, int colour, float& side) {
    Impl& u = *impl;
    u.use(engine, values);
    if (u.position == Block) {
        u.apply(engine, values, timbre, colour);
        u.mid.fill(0); u.side.fill(0);
        if (engine == MonoEngine) u.mono[size_t(std::clamp(values[0], 0, MonoModels - 1))]->process(u.events.data(), u.eventCount, u.mid.data(), Block);
        else if (engine == BssEngine) u.bss.processStereo(u.events.data(), u.eventCount, u.mid.data(), u.side.data(), Block);
        else u.acid.process(u.events.data(), u.eventCount, u.mid.data(), Block);
        u.eventCount = 0; u.position = 0;
    }
    side = u.side[size_t(u.position)] * u.gain;
    return u.mid[size_t(u.position++)] * u.gain;
}

} // namespace tracker
