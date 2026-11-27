// OCKM FM Kit's drums: ockm-dsp's FmDrumInstrument (vendor/ockm-dsp), rendered 16 frames at a time.
#include "synth/DrumSynth.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include "ockm/instruments/fm_drum.h"

namespace tracker {
namespace {
constexpr int Block = 16;
constexpr double SampleRate = 48000;
}

struct DrumVoice::Impl {
    ockm::FmDrumInstrument drum;
    bool ready = false;
    std::array<float, Block> out{};
    int position = Block;
    int quiet = 0;   // frames in a row under -100 dB: once 2400 (50 ms), the hit is over
};

DrumVoice::DrumVoice() : impl(new Impl) {}
DrumVoice::~DrumVoice() = default;

void DrumVoice::start(int engine, const int* values, int note, float velocity, int timbre, int colour) {
    Impl& u = *impl;
    if (!u.ready) { u.drum.prepare(SampleRate, Block); u.ready = true; }
    const int n = engineControlCount(engine);
    for (int i = 0; i < n; i++) {
        float v = float(values[i]);
        if (i == engineTimbreControl(engine) && timbre >= 0) v = float(timbre);
        if (i == engineColourControl(engine) && colour >= 0) v = float(colour);
        if (i == 0) { if (int(v) != int(u.drum.get(0))) u.drum.setType(int(v)); continue; }   // the drum first: it resets the rest
        u.drum.setParam(engineControls(engine)[i].id, v);
    }
    // The note tunes it from C-4, beyond the Tune knob's own range if need be.
    u.drum.setParam("tune", std::clamp(float(values[1]) + float(note - 60), -24.f, 24.f));
    ockm::Event e;
    e.type = ockm::Event::NoteOn; e.note = uint8_t(std::clamp(note, 0, 127)); e.velocity = std::clamp(velocity, 0.f, 1.f);
    // A hit cuts the one before (as on the kit), and plays from the next sample.
    u.out.fill(0);
    u.drum.process(&e, 1, u.out.data(), Block);
    u.position = 0; u.quiet = 0;
}

float DrumVoice::next() {
    Impl& u = *impl;
    if (u.position == Block) { u.out.fill(0); u.drum.process(nullptr, 0, u.out.data(), Block); u.position = 0; }
    const float x = u.out[size_t(u.position++)];
    u.quiet = std::abs(x) < 1e-5f ? u.quiet + 1 : 0;
    return x;
}

bool DrumVoice::busy() const { return impl->ready && impl->quiet < 2400; }

} // namespace tracker
