// Exporting audio: the song's exact length plus its tail; a pattern looped; stems with only their
// own track; the same every time (chance steps too); a 24-bit WAV that reads back.
#include "project/Bounce.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace tracker;

static double energy(const std::vector<float>& b, size_t from, size_t to) {
    double s = 0; to = std::min(to, b.size() / 2);
    for (size_t i = from; i < to; i++) s += double(b[2 * i]) * b[2 * i] + double(b[2 * i + 1]) * b[2 * i + 1];
    return s / double(std::max<size_t>(1, to - from));
}
static Sample tone(double hz, double seconds) {
    Sample s; s.pcm.resize(size_t(Rate * seconds) * 2);
    for (size_t i = 0; i < s.pcm.size() / 2; i++) s.pcm[2 * i] = s.pcm[2 * i + 1] = float(.4 * std::sin(2 * M_PI * hz * double(i) / Rate));
    s.oneShot = true;
    return s;
}

int main() {
    Project p;
    p.bpm = 120; p.swing = 50; p.columns.fill(1);
    p.patterns.assign(2, PatternData{}); p.patternLengths = {16, 8}; p.patternNames = {"", ""};
    p.patternMotions.assign(2, [] { std::array<int, Tracks> a{}; a.fill(-1); return a; }());
    p.song = {0, 1, 0};
    // Track 0: a note on every beat of pattern 0. Track 2: one note in pattern 1. Track 5: a chance step.
    for (int r = 0; r < 16; r += 4) p.patterns[0][size_t(r)][0][0] = {60, 100, 0};
    p.patterns[1][0][2][0] = {60, 100, 1};
    p.patterns[0][2][5][0] = {60, 100, 0, Chance, 50};
    std::array<Sample, Instruments> samples{};
    samples[0] = tone(440, .1); samples[1] = tone(220, .3);

    // The song: 40 steps at 120 BPM is 5 seconds, then the tail until it's quiet.
    BounceSettings song;
    assert(bounceFrames(p, song) == 40 * 6000);
    const std::vector<float> mix = bounce(p, samples, song);
    assert(!samples[0].pcm.empty());   // lent and given back
    const size_t frames = mix.size() / 2;
    printf("Song: %zu frames (%.2f s), steps end at %ld\n", frames, frames / Rate, bounceFrames(p, song));
    assert(frames > size_t(bounceFrames(p, song)) && frames < size_t(bounceFrames(p, song) + Rate));
    assert(energy(mix, 0, 6000) > 1e-4);                   // the first beat
    assert(energy(mix, 16 * 6000, 16 * 6000 + 3000) > 1e-4);   // pattern 1's note on track 2
    assert(energy(mix, frames - 1000, frames) < 1e-8);     // it ends quiet
    assert(bounce(p, samples, song) == mix);               // and the same every time, chance and all
    printf("PASS: the song, its exact length and tail, the same every time\n");

    // A pattern looped twice.
    BounceSettings loop; loop.song = false; loop.pattern = 1; loop.loops = 2;
    assert(bounceFrames(p, loop) == 16 * 6000);
    const std::vector<float> twice = bounce(p, samples, loop);
    assert(energy(twice, 0, 3000) > 1e-4 && energy(twice, 8 * 6000, 8 * 6000 + 3000) > 1e-4);
    printf("PASS: a pattern looped\n");

    // Stems: the tracks with notes, not muted; each has only its own.
    assert((bounceTracks(p, song) == std::vector<int>{0, 2, 5}));
    p.mixer[5].mute = true;
    assert((bounceTracks(p, song) == std::vector<int>{0, 2}));
    p.mixer[5].mute = false;
    BounceSettings stem = song; stem.track = 2;
    const std::vector<float> two = bounce(p, samples, stem);
    assert(energy(two, 0, 16 * 6000) < 1e-10 && energy(two, 16 * 6000, 16 * 6000 + 3000) > 1e-4);
    stem.track = 0;
    const std::vector<float> zero = bounce(p, samples, stem);
    assert(energy(zero, 0, 6000) > 1e-4 && energy(zero, 16 * 6000, 24 * 6000) < 1e-10);
    printf("PASS: stems: each track alone\n");

    // 24-bit WAV: it reads back as it was, to 24-bit accuracy.
    const std::string path = "/tmp/ockm-bounce-test.wav";
    assert(writeWav24(path, mix));
    Sample back; std::string why;
    assert(loadWav(path, back, why));
    assert(back.pcm.size() == mix.size());
    double worst = 0; for (size_t i = 0; i < mix.size(); i++) worst = std::max(worst, std::abs(double(back.pcm[i]) - mix[i]));
    assert(worst < 1e-6);
    std::remove(path.c_str());
    printf("PASS: 24-bit WAV, read back to within %.1e\n", worst);
    return 0;
}
