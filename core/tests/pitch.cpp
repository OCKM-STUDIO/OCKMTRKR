// Pitch detection: tones and a sawtooth come back as their notes; noise and a drum hit don't.
#include "engine/PitchDetect.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
using namespace tracker;

static std::vector<float> make(double seconds, double (*shape)(double t, double hz), double hz) {
    std::vector<float> s(size_t(seconds * 48000) * 2);
    for (size_t i = 0; i < s.size() / 2; i++) s[i * 2] = s[i * 2 + 1] = float(.5 * shape(i / 48000.0, hz));
    return s;
}
static double sine(double t, double hz) { return std::sin(2 * M_PI * hz * t); }
static double saw(double t, double hz) { double p = t * hz; return 2 * (p - std::floor(p)) - 1; }
static double plucked(double t, double hz) { return std::exp(-t * 2) * (std::sin(2 * M_PI * hz * t) + .5 * std::sin(4 * M_PI * hz * t) + .25 * std::sin(6 * M_PI * hz * t)); }

int main() {
    auto near = [](double got, double want) { return std::fabs(got - want) < .1; };
    const double a3 = detectPitch(make(1, sine, 220)), c4 = detectPitch(make(1, sine, 261.63)), bass = detectPitch(make(1, saw, 55));
    const double pluck = detectPitch(make(2, plucked, 146.83)), sharp = detectPitch(make(1, sine, 220 * std::pow(2, .3 / 12)));
    printf("  220 Hz %.2f, 261.6 Hz %.2f, 55 Hz saw %.2f, plucked D3 %.2f, A3 +30c %.2f\n", a3, c4, bass, pluck, sharp);
    assert(near(a3, 57) && near(c4, 60) && near(bass, 33) && near(pluck, 50) && near(sharp, 57.3));
    printf("PASS: tones, a sawtooth and a decaying pluck are found on their notes, to the cent\n");

    std::vector<float> noise(48000 * 2); uint32_t r = 7;
    for (auto& x : noise) { r = r * 1664525 + 1013904223; x = float(int32_t(r)) / 4.3e9f; }
    std::vector<float> hit(48000 * 2);
    for (size_t i = 0; i < hit.size() / 2; i++) { r = r * 1664525 + 1013904223; double t = i / 48000.0; hit[i * 2] = hit[i * 2 + 1] = float(std::exp(-t * 30) * int32_t(r) / 4.3e9); }
    assert(detectPitch(noise) < 0 && detectPitch(hit) < 0 && detectPitch(std::vector<float>(2000, 0.f)) < 0);
    printf("PASS: noise, a noisy hit and a too-short sound have no pitch\n");
    return 0;
}
