// The load-based voice budget: costs, stealing order, the load meter, and that
// an engine with no budget still plays 64 voices of anything.
#include "engine/Engine.hpp"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace tracker;

static void render(Engine& e, int frames = 256) {
    std::vector<float> b(frames * 2);
    e.render(b.data(), frames);
}

// A long sustained tone, so sample voices don't end on their own during a test.
static Sample tone() {
    Sample s;
    s.pcm.assign(size_t(Rate * 10) * 2, .1f);
    return s;
}

static void synth(Engine& e, int instrument, int engine, int model) {
    e.samples[instrument].synth = true;
    Command c{Command::SynthParameters, instrument};
    c.patch.engine = engine; c.patch.model = model; c.patch.attack = 0; c.patch.sustain = 100; c.patch.release = 60;
    assert(e.push(c));
}

static void hold(Engine& e, int note, int instrument) { assert(e.push({Command::On, note % Tracks, note, 100, instrument})); }

int main() {
    // The RG40XXV table is complete: every model has a measured, plausible cost.
    VoiceBudget device = rg40xxvBudget();
    assert(device.limited() && device.sample > 0);
    for (float c : device.braids) assert(c > 1 && c < 10);
    for (float c : device.plaits) assert(c > 1 && c < 10);
    printf("PASS: RG40XXV cost table covers %d Braids and %d Plaits models\n", SynthModels, PlaitsModels);

    // No budget: 64 sample voices sound at once, and the load meter stays at zero.
    {
        Engine e; e.samples[0] = tone();
        for (int n = 0; n < 64; n++) hold(e, n, 0);
        render(e);
        assert(e.voicesSounding == 64 && e.voiceLoad == 0);
        printf("PASS: no budget plays all 64 voices\n");
    }

    // A budget of 3.5 sample voices keeps the newest three.
    {
        Engine e; e.samples[0] = tone();
        e.budget.total = 35; e.budget.sample = 10;
        for (int n = 60; n < 65; n++) { hold(e, n, 0); render(e, 16); }
        render(e);
        assert(e.voicesSounding == 3);
        assert(std::abs(e.voiceLoad - 30.f / 35) < 1e-4);
        // The oldest two were cut, so releasing 60 or 61 finds nothing to release.
        e.push({Command::Off, 0, 60}); e.push({Command::Off, 0, 61}); render(e);
        assert(e.voicesSounding == 3);
        printf("PASS: over budget, the oldest voices are cut\n");
    }

    // Fading voices go before older held ones.
    {
        Engine e; e.samples[0] = tone();
        e.budget.total = 35; e.budget.sample = 10;
        hold(e, 60, 0); render(e, 16);   // oldest, held
        hold(e, 61, 0); render(e, 16);
        hold(e, 62, 0); render(e, 16);
        e.push({Command::Off, 0, 62}); render(e, 16);   // newest, now fading (35 ms release)
        hold(e, 63, 0); render(e, 16);
        assert(e.voicesSounding == 3);
        // 60 survived: releasing it now leaves two held voices plus its tail.
        e.push({Command::Off, 0, 60});
        render(e, int(Rate * .1));
        assert(e.voicesSounding == 2);
        printf("PASS: fading voices are cut before older held ones\n");
    }

    // Costs follow the sound: a heavy synth takes more room than a sample.
    {
        Engine e; e.samples[0] = tone();
        synth(e, 1, PlaitsEngine, 12);   // Harmonic oscillator, the heaviest on the RG40XXV
        synth(e, 2, PlaitsEngine, 7);    // Chiptune, one of the lightest
        e.budget = rg40xxvBudget();
        render(e);
        for (int n = 0; n < 40; n++) hold(e, 30 + n, 1);
        render(e);
        int heavy = e.voicesSounding;
        assert(heavy == int(device.total / device.plaits[12]));
        assert(e.voiceLoad <= 1.f);
        e.push({Command::Panic});
        for (int n = 0; n < 40; n++) hold(e, 30 + n, 2);
        render(e);
        int light = e.voicesSounding;
        assert(light == int(device.total / device.plaits[7]));
        e.push({Command::Panic});
        for (int n = 0; n < 64; n++) hold(e, n, 0);
        render(e);
        int samples = e.voicesSounding;
        assert(samples == std::min(64, int(device.total / device.sample)));
        printf("PASS: RG40XXV budget holds %d Harmonic oscillator, %d Chiptune or %d sample voices\n", heavy, light, samples);
    }

    // Mixed sounds share one budget.
    {
        Engine e; e.samples[0] = tone();
        synth(e, 1, BraidsEngine, 32);   // Struck bell
        e.budget = rg40xxvBudget();
        render(e);
        for (int n = 0; n < 10; n++) hold(e, 30 + n, 1);
        for (int n = 0; n < 40; n++) hold(e, 50 + n, 0);
        render(e);
        float used = 0;
        int sounding = e.voicesSounding;
        used = e.voiceLoad * device.total;
        assert(used <= device.total + 1e-3);
        assert(used > device.total - 3.5f);   // full, to within one voice
        printf("PASS: mixed synth and sample voices share the budget (%d voices, %.1f%% of a core)\n", sounding, used);
    }
    // A voice given up for room fades out over a few milliseconds instead of stopping dead.
    {
        Engine e; e.samples[0] = tone();
        e.budget.total = 15; e.budget.sample = 10;
        hold(e, 60, 0); render(e, 4800);   // past its attack, at full level
        hold(e, 61, 0);                    // takes 60's room
        std::vector<float> b(1024 * 2);
        e.render(b.data(), 1024);
        float step = 0;
        for (size_t i = 2; i < b.size(); i += 2) step = std::max(step, std::abs(b[i] - b[i - 2]));
        render(e);
        assert(e.voicesSounding == 1);
        printf("PASS: a freed voice fades out (largest step %.4f)\n", step);
        assert(step < .005f);   // cut dead, it would step by its level, about .036
    }

    // Late buffers lower the budget and free notes at once; on-time buffers bring it back.
    {
        Engine e; e.samples[0] = tone();
        e.budget.total = 100; e.budget.sample = 10;
        for (int n = 0; n < 10; n++) hold(e, 40 + n, 0);
        render(e);
        assert(e.voicesSounding == 10);
        e.reportLoad(.95f); e.reportLoad(.95f);
        render(e);
        assert(e.voicesSounding == 8 && std::abs(e.budgetShare - .8f) < 1e-4);
        e.reportLoad(.8f);   // in between: no change
        assert(std::abs(e.budgetShare - .8f) < 1e-4);
        for (int i = 0; i < 20; i++) e.reportLoad(.99f);
        assert(std::abs(e.budgetShare - .5f) < 1e-4);   // never below half
        for (int i = 0; i < 300; i++) e.reportLoad(.4f);
        assert(e.budgetShare > .99f);
        Engine mac; mac.reportLoad(2); assert(mac.budgetShare == 1);   // no budget: nothing to lower
        printf("PASS: late buffers lower the budget, down to half, and it recovers\n");
    }
    return 0;
}
