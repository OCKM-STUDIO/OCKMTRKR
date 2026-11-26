// Time-stretch and pitch-shift: tempo and pitch independent; BPM guesses from names and
// lengths; a stretched sample's slices move with it; SYNC without STRETCH changes speed.
#include "engine/Engine.hpp"
#include "engine/Stretch.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
using namespace tracker;

// Frequency from upward zero crossings in the middle of the sound.
static double frequency(const std::vector<float>& stereo) {
    const size_t frames = stereo.size() / 2, from = frames / 4, to = frames * 3 / 4;
    int crossings = 0; size_t first = 0, last = 0;
    for (size_t i = from + 1; i < to; i++)
        if (stereo[(i - 1) * 2] <= 0 && stereo[i * 2] > 0) { if (!crossings) first = i; last = i; crossings++; }
    return crossings > 1 ? (crossings - 1) * 48000.0 / double(last - first) : 0;
}

int main() {
    std::vector<float> tone(48000 * 2);
    for (int i = 0; i < 48000; i++) tone[size_t(i) * 2] = tone[size_t(i) * 2 + 1] = .5f * std::sin(2 * M_PI * 440 * i / 48000.0);
    auto slower = stretchAudio(tone, 2, 0), higher = stretchAudio(tone, 1, 12), both = stretchAudio(tone, .5, -12);
    assert(slower->size() == 96000 * 2 && higher->size() == 48000 * 2 && both->size() == 24000 * 2);
    const double a = frequency(*slower), b = frequency(*higher), c = frequency(*both);
    printf("  440 Hz: twice as long %.1f Hz, up an octave %.1f Hz, half as long and down %.1f Hz\n", a, b, c);
    assert(std::fabs(a - 440) < 5 && std::fabs(b - 880) < 10 && std::fabs(c - 220) < 5);
    printf("PASS: tempo and pitch change independently\n");

    assert(guessBpm10("069 AT Revival Drum Loop - Break 120 Kick.wav", 0, 120) == 1200);
    assert(guessBpm10("GH2K20_Kit2_Vocal_Breakdown_124_A_major.wav", 0, 120) == 1240);
    assert(guessBpm10("Panorama Beach 2.11 125.19 bpm.wav", 0, 120) == 1252);
    assert(guessBpm10("Vocal Acapella Loop 123 BPM C# Major.wav", 0, 120) == 1230);
    assert(guessBpm10("Kick 01.wav", 48000 * 8, 124) == 1200);    // 8 s: 4 bars at 120 (16 at 120 too; 4 bars nearer 124 than 2 at 60)
    assert(guessBpm10("Pad.wav", 48000 * 2, 120) == 1200);        // 1 bar at 120
    assert(guessBpm10("Pad.wav", 0, 120) == 0);
    printf("PASS: BPM from file names and lengths\n");

    // A stretched sample: slices move with the audio (ratio 2: twice as long).
    Sample s; s.pcm = tone; s.stretch = true; s.sync = true; s.bpm10 = 1200;
    double ratio, semitones; wantedStretch(s, 60, ratio, semitones);
    assert(ratio == 2 && semitones == 0 && !stretchIsCurrent(s, 60) && stretchIsCurrent(s, 120));   // at its own tempo it needs no stretch
    s.original = std::make_shared<const std::vector<float>>(s.pcm);
    s.stretched = stretchAudio(*s.original, ratio, semitones); s.stretchedRatio = ratio; s.stretchedSemitones = semitones;
    assert(stretchIsCurrent(s, 60) && !stretchIsCurrent(s, 120));
    SampleEdit chops; chops.chops = {12000, 24000};
    Sample prepared; assert(prepareSampleEdit(s, chops, prepared));
    assert(prepared.pcm.size() == 96000 * 2 && prepared.slices.size() == 3 && prepared.slices[1].start == 24000 && prepared.slices[2].start == 48000);
    assert(prepared.edit.chops == chops.chops);   // still measured on the original
    printf("PASS: a stretched sample's slices follow the stretch\n");

    // SYNC without STRETCH: a 120 BPM loop at 240 plays twice as fast (half as long).
    Engine e; Sample loop; loop.pcm.assign(4800 * 2, .5f); loop.sync = true; loop.bpm10 = 1200; e.samples[0] = loop;
    e.push({Command::Tempo, 240});
    e.push({Command::Audition, 0, 60, 100, 0});
    std::vector<float> out(3000 * 2); e.render(out.data(), 3000);
    assert(out[2000 * 2] != 0 && out[2900 * 2] == 0);   // 4800 frames at double speed end by 2400
    printf("PASS: SYNC without STRETCH changes speed\n");
    return 0;
}
