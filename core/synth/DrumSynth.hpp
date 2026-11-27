#pragma once
// OCKM FM Kit's drums, from ockm-dsp: one per voice, as a sample is. A hit rings out on its own
// envelope; the note tunes it from C-4.
#include <memory>
#include "synth/EngineControls.hpp"

namespace tracker {

class DrumVoice {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    DrumVoice();
    ~DrumVoice();
    DrumVoice(const DrumVoice&) = delete;
    DrumVoice& operator=(const DrumVoice&) = delete;
    // A hit: values are the engine's controls in order; timbre and colour, when not -1, replace
    // Tone and Morph (T and B). velocity 0..1.
    void start(int engine, const int* values, int note, float velocity, int timbre, int colour);
    float next();
    bool busy() const;
};

} // namespace tracker
