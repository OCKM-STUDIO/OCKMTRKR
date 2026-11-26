#pragma once
// Time-stretch and pitch-shift of a whole sound, with Signalsmith Stretch (MIT, vendor/).
// Kept in its own file (engine/Stretch.cpp) so the heavy library compiles once, optimised.
#include <memory>
#include <string>
#include <vector>
#include "engine/SampleEditing.hpp"

namespace tracker {

// Stereo interleaved 48 kHz in; the same out, `timeRatio` times as long and shifted by
// `semitones`, with tempo and pitch independent. Slow: run it off the audio thread.
std::shared_ptr<const std::vector<float>> stretchAudio(const std::vector<float>& stereo, double timeRatio, double semitones);

// A loop's tempo in tenths of a BPM (1225 = 122.5), or 0 if there's no good guess. First
// from its file name ("Break 120", "Loop 124 BPM", "128bpm"), else from its length as 1,
// 2, 4, 8 or 16 bars of 4/4, whichever lands nearest `projectBpm` between 70 and 180.
int guessBpm10(const std::string& fileName, int frames, int projectBpm);

// A sample's settings and original audio without its rendered audio: cheap to copy, and
// safe to hand to a background thread (the original is shared and never changes).
inline Sample sampleSettings(const Sample& in) {
    Sample s;
    s.root = in.root; s.oneShot = in.oneShot; s.synth = in.synth; s.sliceKeys = in.sliceKeys;
    s.tune = in.tune; s.fine = in.fine; s.bpm10 = in.bpm10; s.sync = in.sync; s.stretch = in.stretch;
    s.edit = in.edit;
    s.original = in.original ? in.original : std::make_shared<const std::vector<float>>(in.pcm);
    return s;
}
// The sample made again for `tempo`: stretched and pitch-shifted if its settings ask for it,
// then its trim, fades and chops applied. Slow when it stretches: off the audio thread.
inline bool restretch(const Sample& settings, int tempo, Sample& out) {
    Sample base = sampleSettings(settings);
    double ratio, semitones;
    wantedStretch(base, tempo, ratio, semitones);
    if (ratio != 1 || semitones != 0) {
        base.stretched = stretchAudio(*base.original, ratio, semitones);
        base.stretchedRatio = ratio; base.stretchedSemitones = semitones;
    }
    return prepareSampleEdit(base, base.edit, out);
}

} // namespace tracker
