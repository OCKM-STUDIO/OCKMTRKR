#pragma once
// How loud a sound is while it sounds, for matching instrument levels: the RMS of its
// 10 ms blocks within 20 dB of the loudest, so silence, gaps and tails don't count.
// A sample or a synth preset loaded into a slot gets the LEVEL that brings this to
// MatchTarget, so new sounds start out roughly even.
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
#include "engine/Engine.hpp"

namespace tracker {

constexpr double MatchTarget = -15;       // dB, gated RMS at velocity 127 and LEVEL 0: the middle of real samples and presets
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

// The LEVEL (whole dB) that brings a sound of this loudness to the target.
inline int matchedLevel(double loudness) {
    if (loudness <= -90) return 0;
    return std::clamp(int(std::lround(MatchTarget - loudness)), MinLevel, MaxLevel);
}

// A sample's loudness as it plays (its rendered audio, edits included).
inline double sampleLoudness(const Sample& s) { return s.synth ? -100 : gatedLoudness(s.pcm); }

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
    return gatedLoudness(out);
}

} // namespace tracker
