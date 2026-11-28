#pragma once
// Exporting audio: the song (or one pattern, looped) rendered faster than real time by an engine
// of its own, so playback carries on undisturbed. A mix is everything, as the mixer has it; a
// stem is one track soloed, its delay and reverb sends included, so the stems sound as they do in
// the mix (summed, they come close to the mix, but not exactly: the master saturates gently, and
// it does so a little differently for one track than for all of them). After the last step the
// notes are let go and the release and the effects' tails ring on until they're quiet.
#include <array>
#include <functional>
#include <memory>
#include <vector>
#include "project/Project.hpp"

namespace tracker {

struct BounceSettings {
    bool song = true;        // the song order, else `pattern` played `loops` times
    int pattern = 0, loops = 1;
    int track = -1;          // -1: the mix; else that track alone
    double maxTail = 10;     // seconds at most of ringing on after the last step
};

// The patterns played, in order.
inline std::vector<int> bouncePatterns(const Project& p, const BounceSettings& b) {
    std::vector<int> order;
    if (b.song) { for (int e : p.song) if (e >= 0 && e < int(p.patterns.size())) order.push_back(e); }
    else for (int i = 0; i < std::max(1, b.loops); i++) order.push_back(std::clamp(b.pattern, 0, int(p.patterns.size()) - 1));
    return order;
}
// How many frames the steps take, swing and all, as the engine counts them.
inline long bounceFrames(const Project& p, const BounceSettings& b) {
    int steps = 0;
    for (int i : bouncePatterns(p, b)) steps += p.patternLengths[size_t(i)];
    const double step = Rate * 60. / std::clamp(p.bpm, 40, 240) / 4.;
    double frames = 0;
    for (int s = 0; s < steps; s++) frames += step * (s % 2 ? (100 - p.swing) / 50. : p.swing / 50.);
    return long(std::ceil(frames));
}
// The tracks with notes in what's exported, and not muted: the stems there are to make.
inline std::vector<int> bounceTracks(const Project& p, const BounceSettings& b) {
    std::array<bool, Tracks> used{};
    for (int i : bouncePatterns(p, b))
        for (int r = 0; r < p.patternLengths[size_t(i)]; r++)
            for (int t = 0; t < Tracks; t++)
                for (const Cell& c : p.patterns[size_t(i)][size_t(r)][size_t(t)]) used[size_t(t)] = used[size_t(t)] || c.note >= 0;
    std::vector<int> tracks;
    for (int t = 0; t < Tracks; t++) if (used[size_t(t)] && !p.mixer[size_t(t)].mute) tracks.push_back(t);
    return tracks;
}

// Renders it: interleaved stereo at 48 kHz. `samples` is lent to the export engine and given back.
// `progress` (0 to 1) may return false to stop early; then the result is empty.
inline std::vector<float> bounce(const Project& p, std::array<Sample, Instruments>& samples, const BounceSettings& b,
                                 const std::function<bool(double)>& progress = nullptr) {
    auto e = std::make_unique<Engine>();
    applyProject(*e, p, std::move(samples));
    if (b.track >= 0)   // the one track, at its own level and pan
        for (int t = 0; t < Tracks; t++) {
            const TrackMix& m = p.mixer[size_t(t)];
            e->push({Command::TrackMixer, t, m.level, m.pan, t == b.track ? 0 : 1, 0});
        }
    const std::vector<int> order = bouncePatterns(p, b);
    std::vector<float> out;
    {   // a quarter second of nothing first, so the mixer's levels have settled where the project has them
        std::vector<float> settle(size_t(Rate / 4) * 2);
        e->render(settle.data(), unsigned(Rate / 4));
    }
    if (!order.empty()) {
        if (b.song) e->push({Command::PlaySong, 0, 0});
        else e->push({Command::Play, 0, order.front()});
        const long steps = bounceFrames(p, b), most = steps + long(b.maxTail * Rate);
        constexpr unsigned Block = 512;
        std::vector<float> block(Block * 2);
        long done = 0, quiet = 0;
        out.reserve(size_t(steps + Rate * 2) * 2);
        bool finished = false;
        while (done < most) {
            unsigned n = Block;
            if (!finished && done + n > steps) n = unsigned(steps - done);   // the last step ends exactly
            if (n == 0) { e->push({Command::Finish}); finished = true; continue; }
            e->render(block.data(), n);
            out.insert(out.end(), block.begin(), block.begin() + long(n) * 2);
            done += n;
            if (finished) {   // ringing on: stop after a quarter second under -90 dB
                float peak = 0;
                for (unsigned i = 0; i < n * 2; i++) peak = std::max(peak, std::abs(block[i]));
                quiet = peak < 3e-5f ? quiet + n : 0;
                if (quiet > long(Rate / 4)) break;
            }
            if (progress && done % (Block * 64) < Block && !progress(std::min(1., double(done) / double(steps + Rate)))) { out.clear(); break; }
        }
    }
    samples = std::move(e->samples);
    return out;
}

} // namespace tracker
