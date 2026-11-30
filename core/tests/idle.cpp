// Idle: when stopped and silent for a second, a render is silence and costs next to nothing, so
// the handheld can slow its processor. A note wakes it straight away (no frames lost, no click);
// a reverb tail keeps it awake until it has rung out; playback keeps it awake.
#include "engine/Engine.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <memory>
using namespace tracker;

static float peak(const std::vector<float>& b) { float p = 0; for (float x : b) p = std::max(p, std::abs(x)); return p; }

int main() {
    auto e = std::make_unique<Engine>(); e->samples[0] = demo(0);
    std::vector<float> b(512 * 2);
    auto seconds = [&](double s) { for (long n = 0; n < long(s * Rate / 512); n++) e->render(b.data(), 512); };

    // A new engine: silent, so idle after a second, not before.
    seconds(.5); assert(!e->idle);
    seconds(.6); assert(e->idle && peak(b) == 0);

    // A note wakes it in the same buffer.
    e->push({Command::On, 0, 60, 100}); e->render(b.data(), 512);
    assert(!e->idle && peak(b) > .05f);
    e->push({Command::Off, 0, 60}); seconds(2); assert(e->idle);
    printf("PASS: idle after a second of silence; a note wakes it at once\n");

    // A reverb tail: awake while it rings, idle only once it's gone.
    e->push({Command::ReverbEffects, 90, 50, 100});
    e->push({Command::InstrumentDrive, 0, 0, 0, 100});
    e->push({Command::On, 0, 60, 127}); e->render(b.data(), 512); e->push({Command::Off, 0, 60});
    seconds(1); assert(!e->idle && peak(b) > 1e-4f);
    for (int n = 0; n < 2000 && !e->idle; n++) e->render(b.data(), 512);
    assert(e->idle);
    printf("PASS: a reverb tail rings out before it goes idle\n");

    // Playing an empty pattern keeps it awake; stopping lets it rest again.
    e->push({Command::Play}); seconds(2); assert(!e->idle);
    e->push({Command::Stop}); seconds(1.2); assert(e->idle);

    // Clock sent while stopped still ticks: 24 a beat at 120 BPM is 48 a second.
    e->push({Command::MidiClock, 1}); seconds(1.2); assert(e->idle);
    Engine::MidiEvent m; while (e->popMidi(m)) {}
    seconds(1);
    int ticks = 0; while (e->popMidi(m)) ticks += m.data[0] == 0xF8;
    assert(e->idle && ticks >= 47 && ticks <= 49);
    e->push({Command::MidiClock, 0});
    printf("PASS: playback keeps it awake; clock goes on while idle\n");

    // Cost: an idle buffer against an awake, silent one.
    auto time = [&](bool awake) {
        auto t0 = std::chrono::steady_clock::now();
        for (int n = 0; n < 2000; n++) { if (awake) e->push({Command::Volume, 80}); e->render(b.data(), 512); }
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    };
    const double awake = time(true);
    seconds(1.2); assert(e->idle);
    const double asleep = time(false);
    printf("PASS: a silent buffer costs %.1f us awake, %.2f us idle\n", awake / 2000 * 1e6, asleep / 2000 * 1e6);
    assert(asleep * 10 < awake);
    return 0;
}
