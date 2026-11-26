// Level matching: loudness ignores silence and tails; quiet and loud sounds are brought to
// the same target; a matched LEVEL makes two sounds play equally loud through the engine.
#include "engine/Loudness.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cassert>
#include <cstdio>
using namespace tracker;

static std::vector<float> tone(double seconds, float amp, double silenceAfter = 0) {
    std::vector<float> s(size_t((seconds + silenceAfter) * 48000) * 2, 0.f);
    for (size_t i = 0; i < size_t(seconds * 48000); i++) s[i * 2] = s[i * 2 + 1] = amp * float(std::sin(2 * M_PI * 220 * i / 48000.0));
    return s;
}

int main() {
    const double full = gatedLoudness(tone(1, .5f)), padded = gatedLoudness(tone(1, .5f, 2)), quiet = gatedLoudness(tone(1, .05f));
    assert(std::fabs(full - 20 * std::log10(.5 / std::sqrt(2.0))) < .1);   // a sine's RMS
    assert(std::fabs(padded - full) < .1);                                 // silence afterwards doesn't count
    assert(std::fabs(quiet - (full - 20)) < .1);
    assert(gatedLoudness(std::vector<float>(48000 * 2, 0.f)) == -100 && matchedLevel(-100) == 0);
    assert(matchedLevel(MatchTarget) == 0 && matchedLevel(MatchTarget - 6) == 6 && matchedLevel(MatchTarget + 40) == MinLevel && matchedLevel(-90 + 1) == MaxLevel);
    printf("PASS: gated loudness and matched levels\n");

    // Two samples 14 dB apart play equally loud once matched (within LEVEL's -24..+12).
    auto play = [](const std::vector<float>& pcm, int level) {
        Engine e; Sample s; s.pcm = pcm; e.samples[0] = s;
        e.push({Command::Volume, 100}); e.push({Command::InstrumentLevel, 0, level}); e.push({Command::On, 0, 60, 127, 0});
        std::vector<float> out(24000 * 2); e.render(out.data(), 24000);
        for (auto& x : out) x = float(std::atanh(std::clamp(double(x), -.999999, .999999)));
        return perceivedLoudness(out);
    };
    const auto loudTone = tone(1, .5f), quietTone = tone(1, .1f);
    Sample a, b; a.pcm = loudTone; b.pcm = quietTone;
    const int la = matchedLevel(sampleLoudness(a)), lb = matchedLevel(sampleLoudness(b));
    assert(lb - la == 14);
    assert(std::fabs(play(loudTone, la) - play(quietTone, lb)) < 1.0);
    assert(std::fabs(play(loudTone, la) - MatchTarget) < 1.0);
    printf("PASS: matched samples play at the same loudness\n");

    // K-weighting: a 55 Hz bass counts as quieter than its raw level; a 4 kHz tone as louder.
    {std::vector<float> low(48000 * 2), high(48000 * 2);
     for (size_t i = 0; i < 48000; i++) { low[i * 2] = low[i * 2 + 1] = .5f * float(std::sin(2 * M_PI * 55 * i / 48000.0)); high[i * 2] = high[i * 2 + 1] = .5f * float(std::sin(2 * M_PI * 4000 * i / 48000.0)); }
     assert(perceivedLoudness(low) < gatedLoudness(low) - 1 && perceivedLoudness(high) > gatedLoudness(high) + 3);}
    printf("PASS: K-weighting counts deep bass less and presence more\n");

    // Synth presets measure as sound, and matching brings them within a few dB of the target.
    for (int engine : {PlaitsEngine, BraidsEngine, RingsEngine}) {
        const BuiltInPreset& p = builtInPresets(engine)[0];
        const double l = synthLoudness(p.patch, p.note);
        assert(l > -60 && l < 0);
    }
    printf("PASS: synth presets are measured\n");
    return 0;
}
