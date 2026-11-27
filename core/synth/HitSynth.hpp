#pragma once
// The engines that play each note on a voice of its own, ringing out by itself, as a sample
// does: OCKM FM Kit's drums and OCKM GENERATOR's keys (Rhodes, organ, piano, stab, hard
// stab), from ockm-dsp. The note tunes a drum from C-4; the keys play the note.
#include <memory>
#include "synth/EngineControls.hpp"

namespace tracker {

class HitVoice {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    HitVoice();
    ~HitVoice();
    HitVoice(const HitVoice&) = delete;
    HitVoice& operator=(const HitVoice&) = delete;
    // A note: values are the engine's controls in order; timbre and colour, when not -1,
    // replace the controls T and B move. velocity 0..1.
    void start(int engine, const int* values, int note, float velocity, int timbre, int colour);
    // The next frame. The keys follow their controls as they move (where the instrument does).
    float next(const int* values, int timbre, int colour);
    bool busy() const;
};

} // namespace tracker
