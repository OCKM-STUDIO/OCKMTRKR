// FM Kit's drums (ockm-dsp's FmDrumInstrument) and the keys (one voice of ockm-dsp's Rhodes,
// organ, piano, stab or hard stab, with the engine's 20 Hz DC cut, its mix level and the
// instrument's level, as the engines sum them), rendered 16 frames at a time.
#include "synth/HitSynth.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include "ockm/instruments/fm_drum.h"
#include "ockm/voices/hard.h"
#include "ockm/voices/organ.h"
#include "ockm/voices/piano.h"
#include "ockm/voices/rhodes.h"
#include "ockm/voices/stab.h"

namespace tracker {
namespace {
constexpr int Block = 16;
constexpr double SampleRate = 48000;
int seeds = 307;   // each piano voice's own hammer noise, as the engine seeds them
}

struct HitVoice::Impl {
    int engine = -1;
    ockm::FmDrumInstrument drum;
    bool drumReady = false;
    ockm::rhodes::Voice rhodes;
    ockm::organ::Voice organ;
    ockm::piano::Voice piano;
    ockm::stab::Voice stab;
    ockm::hard::Voice hard;
    bool keysReady = false;
    ockm::PdHip dc;
    float gain = 1;
    std::array<float, Block> out{};
    int position = Block;
    int quiet = 0;   // frames in a row under -100 dB: once 2400 (50 ms), the note is over

    void keys(const int* values, int timbre, int colour) {
        float k[4];
        for (int i = 0; i < 4; i++) k[i] = float(values[i]) * .01f;
        if (timbre >= 0) k[engineTimbreControl(engine)] = float(timbre) * .01f;
        if (colour >= 0) k[engineColourControl(engine)] = float(colour) * .01f;
        const float mix = engine == RhodesEngine ? .13f : engine == OrganEngine ? .135f : engine == PianoEngine ? .4f : engine == StabEngine ? .37f : .42f;
        gain = mix * std::pow(10.f, float(values[4]) / 20.f);
        switch (engine) {
        case RhodesEngine: rhodes.set({k[0], k[1], k[2], k[3]}); break;
        case OrganEngine: organ.set({k[0], k[1], k[2], k[3]}); break;
        case PianoEngine: piano.set({k[0], k[1], k[2], k[3]}); break;
        case StabEngine: stab.set({k[0], k[1], k[2], k[3]}); break;
        default: hard.set({k[0], k[1], k[2], k[3]}); break;
        }
    }
    void render() {
        out.fill(0);
        if (engine == FmKitEngine) { drum.process(nullptr, 0, out.data(), Block); return; }
        switch (engine) {
        case RhodesEngine: rhodes.process(out.data(), Block); break;
        case OrganEngine: organ.process(out.data(), Block); break;
        case PianoEngine: piano.process(out.data(), Block); break;
        case StabEngine: stab.process(out.data(), Block); break;
        default: hard.process(out.data(), Block); break;
        }
        for (float& x : out) x = dc.tick(x) * gain;
    }
};

HitVoice::HitVoice() : impl(new Impl) {}
HitVoice::~HitVoice() = default;

void HitVoice::start(int engine, const int* values, int note, float velocity, int timbre, int colour) {
    Impl& u = *impl;
    u.engine = engine; u.quiet = 0;
    velocity = std::clamp(velocity, 0.f, 1.f);
    if (engine == FmKitEngine) {
        if (!u.drumReady) { u.drum.prepare(SampleRate, Block); u.drumReady = true; }
        for (int i = 0; i < engineControlCount(engine); i++) {
            float v = float(values[i]);
            if (i == engineTimbreControl(engine) && timbre >= 0) v = float(timbre);
            if (i == engineColourControl(engine) && colour >= 0) v = float(colour);
            if (i == 0) { if (int(v) != int(u.drum.get(0))) u.drum.setType(int(v)); continue; }   // the drum first: it resets the rest
            u.drum.setParam(engineControls(engine)[i].id, v);
        }
        // The note tunes it from C-4, within the Tune control's range.
        u.drum.setParam("tune", std::clamp(float(values[1]) + float(note - 60), -24.f, 24.f));
        ockm::Event e;
        e.type = ockm::Event::NoteOn; e.note = uint8_t(std::clamp(note, 0, 127)); e.velocity = velocity;
        u.out.fill(0);
        u.drum.process(&e, 1, u.out.data(), Block);   // it plays from this block's first frame
        u.position = 0;
        return;
    }
    if (!u.keysReady) {
        u.rhodes.prepare(float(SampleRate)); u.organ.prepare(float(SampleRate)); seeds *= 1319; u.piano.prepare(float(SampleRate), seeds);
        u.stab.prepare(float(SampleRate)); u.hard.prepare(float(SampleRate)); u.dc.set(20.f, float(SampleRate));
        u.keysReady = true;
    }
    // Nothing is reset: oscillators run on from the last note, as the engines' free-running ones
    // do, and a voice taken mid-note ramps from where it was rather than clicking.
    u.keys(values, timbre, colour);
    const float n = float(std::clamp(note, 1, 127));
    switch (engine) {
    case RhodesEngine: u.rhodes.hit(n, velocity); break;
    case OrganEngine: u.organ.hit(n, velocity); break;
    case PianoEngine: u.piano.hit(n, velocity); break;
    case StabEngine: u.stab.hit(n, velocity); break;
    default: u.hard.hit(n, velocity); break;
    }
    u.render();
    u.position = 0;
}

float HitVoice::next(const int* values, int timbre, int colour) {
    Impl& u = *impl;
    if (u.position == Block) {
        if (isKeysEngine(u.engine)) u.keys(values, timbre, colour);
        u.render(); u.position = 0;
    }
    const float x = u.out[size_t(u.position++)];
    u.quiet = std::abs(x) < 1e-5f ? u.quiet + 1 : 0;
    return x;
}

bool HitVoice::busy() const { return impl->engine >= 0 && impl->quiet < 2400; }

} // namespace tracker
