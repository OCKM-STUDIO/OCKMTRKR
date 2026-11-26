#pragma once
// How loud a sound is while it sounds, for matching instrument levels: K-weighted (as in
// ITU-R BS.1770, the basis of LUFS, so a deep bass counts as quieter than its raw level, as
// ears hear it), then the RMS of its 10 ms blocks within 20 dB of the loudest, so silence,
// gaps and tails don't count.
// A sample or a synth preset loaded into a slot gets the LEVEL that brings this to
// MatchTarget, so new sounds start out roughly even.
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
#include "engine/Engine.hpp"

namespace tracker {

constexpr double MatchTarget = -15;       // dB, K-weighted gated RMS at velocity 127 and LEVEL 0: the middle of real samples and presets
constexpr int MinLevel = -24, MaxLevel = 12;

// Gated loudness of stereo interleaved 48 kHz audio, in dB; -100 for silence.
inline double gatedLoudness(const std::vector<float>& stereo, size_t maxFrames = 48000 * 4) {
    constexpr size_t block = 480;
    const size_t frames = std::min(stereo.size() / 2, maxFrames);
    std::vector<double> blocks;
    for (size_t at = 0; at + block <= frames; at += block) {
        double e = 0;
        for (size_t i = at; i < at + block; i++) e += .5 * (double(stereo[i * 2]) * stereo[i * 2] + double(stereo[i * 2 + 1]) * stereo[i * 2 + 1]);
        blocks.push_back(e / block);
    }
    if (blocks.empty()) return -100;
    const double loudest = *std::max_element(blocks.begin(), blocks.end());
    if (loudest < 1e-10) return -100;
    double sum = 0; int counted = 0;
    for (double e : blocks) if (e >= loudest * .01) { sum += e; counted++; }   // within 20 dB
    return 10 * std::log10(sum / counted);
}

// K-weighting at 48 kHz (ITU-R BS.1770): a high shelf (+4 dB above about 1.5 kHz), then a
// high-pass that counts the deepest lows less.
inline std::vector<float> kWeighted(const std::vector<float>& stereo, size_t maxFrames = 48000 * 4) {
    static const double b1[3] = {1.53512485958697, -2.69169618940638, 1.19839281085285}, a1[3] = {1, -1.69065929318241, 0.73248077421585};
    static const double b2[3] = {1.0, -2.0, 1.0}, a2[3] = {1, -1.99004745483398, 0.99007225036621};
    const size_t frames = std::min(stereo.size() / 2, maxFrames);
    std::vector<float> out(frames * 2);
    for (int ch = 0; ch < 2; ch++) {
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0, w1 = 0, w2 = 0;
        for (size_t i = 0; i < frames; i++) {
            const double x = stereo[i * 2 + size_t(ch)];
            const double y = b1[0] * x + b1[1] * x1 + b1[2] * x2 - a1[1] * y1 - a1[2] * y2;
            x2 = x1; x1 = x;
            const double z = b2[0] * y + b2[1] * y1 + b2[2] * y2 - a2[1] * w1 - a2[2] * w2;
            y2 = y1; y1 = y; w2 = w1; w1 = z;
            out[i * 2 + size_t(ch)] = float(z);
        }
    }
    return out;
}
inline double perceivedLoudness(const std::vector<float>& stereo) { return gatedLoudness(kWeighted(stereo)); }

// The LEVEL (whole dB) that brings a sound of this loudness to the target.
inline int matchedLevel(double loudness) {
    if (loudness <= -90) return 0;
    return std::clamp(int(std::lround(MatchTarget - loudness)), MinLevel, MaxLevel);
}

// A sample's loudness as it plays (its rendered audio, edits included).
inline double sampleLoudness(const Sample& s) { return s.synth ? -100 : perceivedLoudness(s.pcm); }

// A synth patch's loudness on `note`: held half a second, released, through a clean engine.
inline double synthLoudness(const SynthPatch& patch, int note) {
    auto e = std::make_unique<Engine>();
    e->samples[0].synth = true;
    Command c{Command::SynthParameters, 0};
    c.patch = patch;
    e->push(c);
    e->push({Command::Volume, 100});
    e->push({Command::On, 0, note, 127, 0});
    std::vector<float> out(size_t(48000) * 2 * 3 / 4), buf(480 * 2);
    for (size_t at = 0; at < out.size() / 2; at += 480) {
        if (at == 24000) e->push({Command::Off, 0, note});
        e->render(buf.data(), 480);
        std::copy(buf.begin(), buf.end(), out.begin() + long(at * 2));
    }
    // The engine's master stage is tanh(x): undo it, so a loud patch isn't under-measured.
    for (auto& x : out) x = float(std::atanh(std::clamp(double(x), -.999999, .999999)));
    return perceivedLoudness(out);
}

} // namespace tracker
