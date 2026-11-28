#pragma once
// OCKM BSS (the soft bass) and OCKM-03 (the acid bass), from ockm-dsp. Unlike the other synths
// these are mono, one per track: a note slides from the one before (the acid effect's SLD)
// without starting again, and makes its own envelope. Their controls are kept by id in
// projects, as in the apps: BSS has the plugin's fifteen, 03 the app's eight (Grit stands for
// drive, overdrive and muffler together, as on OCKM-03's screen).
#include <memory>
#include "synth/EngineControls.hpp"

namespace tracker {

// One track's bass: both instruments, made ready the first time each plays. Everything runs
// on the audio thread. Notes take effect at the next 16-frame block (a third of a millisecond).
class BassUnit {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    BassUnit();
    ~BassUnit();
    BassUnit(const BassUnit&) = delete;
    BassUnit& operator=(const BassUnit&) = delete;
    // A note: values are the engine's controls (OCKM Mono's first picks its engine); velocity
    // 0..1. slide glides from the note held (or, if it has been let go, in from where it was)
    // without a new attack.
    void noteOn(int engine, const int* values, int note, float velocity, bool accent, bool slide);
    void noteOff();
    void allOff();
    // The next frame: values are the engine's controls in order; timbre and colour, when not
    // -1, replace the cutoff and envelope depth (T and B). side is the stereo spread (BSS's
    // swarm): left = mid + side, right = mid - side.
    float next(int engine, const int* values, int timbre, int colour, float& side);
};

} // namespace tracker
