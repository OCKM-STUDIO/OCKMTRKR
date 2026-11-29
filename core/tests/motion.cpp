// Motion: a pattern's track runs a motion locked to its steps, moving the notes already
// sounding; blank steps change nothing; glide slides; M switches; a motion only moves its own
// engine; it round-trips through a project.
#include "engine/Engine.hpp"
#include "project/Project.hpp"
#include "project/ProjectWriter.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
using namespace tracker;

constexpr int Step = 6000;   // frames a step at 120 BPM

static std::vector<float> renderFrames(Engine& e, int count) {
    std::vector<float> b(size_t(count) * 2);
    e.render(b.data(), unsigned(count));
    for (float v : b) assert(std::isfinite(v) && std::abs(v) <= 1);
    return b;
}
static double energy(const std::vector<float>& b, int from = 0, int to = -1) {
    const size_t a = size_t(from) * 2, z = to < 0 ? b.size() : size_t(to) * 2;
    double sum = 0; for (size_t i = a; i < z; i++) sum += double(b[i]) * b[i];
    return sum / double(z - a);
}
// A long sine sample on instrument 0.
static Sample sine() {
    Sample s; s.pcm.resize(size_t(Rate * 20) * 2);
    for (size_t i = 0; i < s.pcm.size() / 2; i++) s.pcm[2 * i] = s.pcm[2 * i + 1] = float(.3 * std::sin(2 * M_PI * 440 * double(i) / Rate));
    return s;
}
static void send(Engine& e, int slot, const Motion& m) {
    assert(e.push({Command::MotionSettings, slot, int(m.used), m.engine, m.length}));
    for (int l = 0; l < MotionLanes; l++) {
        e.push({Command::MotionLaneSet, slot, l, m.lanes[size_t(l)].target, int(m.lanes[size_t(l)].glide)});
        for (int s = 0; s < MotionSteps; s++) if (m.lanes[size_t(l)].values[size_t(s)] != MotionBlank) e.push({Command::MotionStepEdit, slot, l, s, m.lanes[size_t(l)].values[size_t(s)]});
    }
}
static void cell(Engine& e, int row, int track, int note, int instrument, int effect = NoEffect, int value = 0) {
    Command c{Command::Edit, row, track, note, 100, instrument, effect, value};
    c.pattern = 0; c.column = 0;
    assert(e.push(c));
}
// A sample engine: one long note on row 0 of track 0, the pattern 16 steps long.
static Engine* sampleEngine() {
    auto* e = new Engine;
    e->samples[0] = sine();
    e->push({Command::Tempo, 120});
    cell(*e, 0, 0, 69, 0);
    e->push({Command::PatternLength, 0, 16});
    return e;
}

int main() {
    // Volume steps on a sample: 100 on step 1, 0 on step 3, blanks in between hold the value.
    {
        Motion m = newMotion(MotionSamples);
        assert(m.lanes[0].target == MotionLowPass);
        m.lanes[0].target = MotionVolume;
        m.lanes[0].values[0] = 100; m.lanes[0].values[2] = 0; m.lanes[0].values[4] = 100;
        m.length = 8;
        std::unique_ptr<Engine> e(sampleEngine());
        send(*e, 3, m);
        e->push({Command::PatternMotion, 0, 0, 3});
        e->push({Command::Play, 0, 0});
        const auto b = renderFrames(*e, Step * 10);
        const double s1 = energy(b, 1000, Step), s2 = energy(b, Step + 1000, 2 * Step), s3 = energy(b, 2 * Step + 1000, 3 * Step), s5 = energy(b, 4 * Step + 1000, 5 * Step);
        const double s9 = energy(b, 8 * Step + 1000, 9 * Step), s11 = energy(b, 10 * Step - 3000, 10 * Step);   // the motion loops at 8: step 9 is its step 1
        printf("Volume motion: steps 1 %.2e, 2 %.2e, 3 %.2e, 5 %.2e, 9 %.2e, 10 %.2e\n", s1, s2, s3, s5, s9, s11);
        assert(s1 > 1e-3 && std::abs(s2 / s1 - 1) < .05);   // a blank holds
        assert(s3 < s1 * 1e-3);                            // 0 silences the note already sounding
        assert(std::abs(s5 / s1 - 1) < .05 && std::abs(s9 / s1 - 1) < .05);
        // Without a motion on the track nothing changes; the motion is the pattern's setting.
        std::unique_ptr<Engine> plain(sampleEngine());
        send(*plain, 3, m);
        plain->push({Command::Play, 0, 0});
        const auto p = renderFrames(*plain, Step * 4);
        assert(std::abs(energy(p, 2 * Step + 1000, 3 * Step) / s1 - 1) < .05);
        printf("PASS: a motion steps a sounding sample's volume, blanks hold, it loops\n");
    }
    // Locked to the pattern: starting from step 3 plays the motion's step 3.
    {
        Motion m = newMotion(MotionSamples);
        m.lanes[0].target = MotionVolume; m.lanes[0].values[0] = 100; m.lanes[0].values[2] = 0;
        std::unique_ptr<Engine> e(sampleEngine());
        cell(*e, 2, 0, 69, 0);
        send(*e, 0, m);
        e->push({Command::PatternMotion, 0, 0, 0});
        e->push({Command::Play, 2, 0});
        assert(energy(renderFrames(*e, Step), 1000, Step) < 1e-6);
        printf("PASS: a motion is locked to the pattern's steps\n");
    }
    // Glide: from 0 to 100 over a step, so halfway through it's partway.
    {
        Motion m = newMotion(MotionSamples);
        m.lanes[0].target = MotionVolume; m.lanes[0].glide = true; m.lanes[0].values[0] = 0; m.lanes[0].values[1] = 100;
        std::unique_ptr<Engine> e(sampleEngine());
        send(*e, 0, m);
        e->push({Command::PatternMotion, 0, 0, 0});
        e->push({Command::Play, 0, 0});
        const auto b = renderFrames(*e, Step * 3);
        const double early = energy(b, Step, Step + 600), middle = energy(b, Step + 2700, Step + 3300), full = energy(b, 2 * Step + 1000, 3 * Step);
        printf("Glide: %.2e, %.2e, %.2e\n", early, middle, full);
        assert(early < middle && middle < full && middle > full * .1 && middle < full * .5);
        printf("PASS: glide slides into the next value over its step\n");
    }
    // M switches motion from its step, starting it from its own first step; M00 stops it.
    {
        Motion loud = newMotion(MotionSamples), quiet = newMotion(MotionSamples);
        loud.lanes[0].target = quiet.lanes[0].target = MotionVolume;
        loud.lanes[0].values.fill(100); quiet.lanes[0].values[0] = 0; quiet.lanes[0].values[1] = 100;
        std::unique_ptr<Engine> e(sampleEngine());
        send(*e, 0, loud); send(*e, 1, quiet);
        e->push({Command::PatternMotion, 0, 0, 0});
        cell(*e, 4, 0, -1, -1, MotionFx, 2);   // M02 on step 5, no note: the sounding note carries on
        e->push({Command::Play, 0, 0});
        const auto b = renderFrames(*e, Step * 6);
        const double before = energy(b, 3 * Step + 1000, 4 * Step), after = energy(b, 4 * Step + 1000, 5 * Step), next = energy(b, 5 * Step + 1000, 6 * Step);
        printf("M02: %.2e, then %.2e, then %.2e\n", before, after, next);
        assert(before > 1e-3 && after < before * 1e-3 && std::abs(next / before - 1) < .05);
        printf("PASS: M switches to another motion from its first step\n");
    }
    // A motion made for the 03 moves an 03's cutoff (a held note, Gate on hold), and leaves a
    // sample on the same track alone.
    {
        auto line = [&](int cutoff) {
            auto* e = new Engine;
            e->samples[1].synth = true;
            SynthPatch p = newSynthPatch(AcidEngine); p.controls[size_t(engineGateControl(AcidEngine))] = 5;
            Command c{Command::SynthParameters, 1}; c.patch = p; e->push(c);
            e->push({Command::Tempo, 120});
            cell(*e, 0, 0, 36, 1);
            e->push({Command::PatternLength, 0, 16});
            if (cutoff >= 0) {
                Motion m = newMotion(AcidEngine);
                assert(m.lanes[0].target == 1 && std::string(motionTargetName(AcidEngine, 1)) == "Cutoff");
                m.lanes[0].values[4] = cutoff;
                send(*e, 0, m);
                e->push({Command::PatternMotion, 0, 0, 0});
            }
            e->push({Command::Play, 0, 0});
            std::unique_ptr<Engine> own(e);
            return renderFrames(*own, Step * 6);
        };
        const auto plain = line(-1), dark = line(5), bright = line(95);
        const double p = energy(plain, 4 * Step + 2000, 6 * Step), d = energy(dark, 4 * Step + 2000, 6 * Step), b = energy(bright, 4 * Step + 2000, 6 * Step);
        double early = 0; for (int i = 0; i < 4 * Step * 2; i++) early += std::abs(double(plain[size_t(i)]) - dark[size_t(i)]);
        printf("03 cutoff motion from step 5: plain %.2e, 05 %.2e, 95 %.2e\n", p, d, b);
        assert(early == 0);                          // nothing changes before its first value
        assert(std::abs(b - d) > d * .2);            // and then it moves the held note
        std::unique_ptr<Engine> e(sampleEngine());
        Motion m = newMotion(AcidEngine); m.lanes[0].target = MotionVolume; m.lanes[0].values[0] = 0;
        send(*e, 0, m);
        e->push({Command::PatternMotion, 0, 0, 0});
        e->push({Command::Play, 0, 0});
        assert(energy(renderFrames(*e, Step), 1000, Step) > 1e-3);   // an 03 motion doesn't touch a sample
        printf("PASS: an 03 motion moves an 03's cutoff, and only 03s\n");
    }
    // The jam: a launched clip runs its pattern's motion.
    {
        Motion m = newMotion(MotionSamples);
        m.lanes[0].target = MotionVolume; m.lanes[0].values[0] = 0;
        std::unique_ptr<Engine> e(sampleEngine());
        send(*e, 0, m);
        e->push({Command::PatternMotion, 0, 0, 0});
        e->push({Command::JamLaunch, 0, 0, 0});
        assert(energy(renderFrames(*e, Step), 1000, Step) < 1e-6);
        printf("PASS: a jam clip runs its pattern's motion\n");
    }
    // A project keeps its motions and each pattern's settings; blanks stay blank.
    {
        Project p;
        p.patterns.assign(2, PatternData{}); p.patternLengths = {16, 32}; p.patternNames = {"", ""}; p.columns.fill(1);
        p.patternMotions.assign(2, [] { std::array<int, Tracks> a{}; a.fill(-1); return a; }());
        p.motions[4] = newMotion(AcidEngine);
        p.motions[4].length = 12; p.motions[4].lanes[0].values[3] = 70; p.motions[4].lanes[1].target = 2; p.motions[4].lanes[1].glide = true; p.motions[4].lanes[1].values[0] = 10;
        p.motions[4].lanes[2].target = MotionDelay; p.motions[4].lanes[2].values[11] = 55;
        p.motionNames[4] = "ACID BUILD";
        p.motions[9] = newMotion(MotionSamples); p.motions[9].lanes[3].target = MotionVolume; p.motions[9].lanes[3].values[0] = 100;
        p.patternMotions[1][3] = 4; p.patternMotions[0][0] = 9;
        p.song = {0};
        const std::string text = writeProject(p);
        Project back; std::string why;
        if (!parseProject(text, back, why)) { printf("%s\n", why.c_str()); assert(false); }
        assert(back.version == 25 && back.motions == p.motions && back.motionNames == p.motionNames && back.patternMotions == p.patternMotions);
        assert(writeProject(back) == text);
        {std::string bad = text; const auto at = bad.find("\"target\": \"reso\""); bad.replace(at, 16, "\"target\": \"rezo\""); assert(!parseProject(bad, back, why));}
        {std::string bad = text; const auto at = bad.find("[-1, -1, -1, 4,"); bad.replace(at, 15, "[-1, -1, -1, 5,"); assert(!parseProject(bad, back, why));}   // M06 isn't there
        printf("PASS: motions round-trip through a project (version 24)\n");
    }
    return 0;
}
