// ockm/instruments/bss.h - OCKM BSS's soft bass as an ockm::Instrument (engine "bss").
// Same knobs as the plugin, minus its Volume and Echo (the host has its own).
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../instrument.h"
#include "../voices/bss_bass.h"

namespace ockm {

class BssInstrument : public Instrument
{
public:
    BssInstrument() { resetParams(); }
    const char* id() const override { return "bss"; }
    const char* name() const override { return "soft bass"; }
    int numParams() const override { return kN; }
    const Param& param(int i) const override { return kParams[i]; }
    const char* parts() const override { return "bass"; }
    int numPages() const override { return 4; }
    const Page& page(int i) const override { return kPages[i]; }
    int numPresets() const override { return 9; }
    const Preset& preset(int i) const override { return kPresets[i]; }

private:
    static constexpr Page kPages[4] = {
        {"main", {"cutoff", "decay", "reso", "envamt"}},
        {"tone", {"sub", "saw", "detune", "tone"}},
        {"amp", {"attack", "sustain", "release", "velfilt"}},
        {"more", {"glide", "drive", "swarm"}},
    };
    static constexpr PresetValue kP0[] = {{"", 0}};
    static constexpr PresetValue kP1[] = {{"cutoff", 10}, {"decay", 3}, {"sub", 70}};
    static constexpr PresetValue kP2[] = {{"cutoff", 18}, {"decay", 55}, {"saw", 10}, {"sub", 70}};
    static constexpr PresetValue kP3[] = {{"cutoff", 48}, {"decay", 20}};
    static constexpr PresetValue kP4[] = {{"cutoff", 36}, {"decay", 60}, {"glide", 35}, {"reso", 40}};
    static constexpr PresetValue kP5[] = {{"cutoff", 78}, {"decay", 50}, {"drive", 20}};
    static constexpr PresetValue kP6[] = {{"cutoff", 14}, {"decay", 85}, {"release", 35}, {"detune", 30}};
    static constexpr PresetValue kP7[] = {{"cutoff", 100}, {"decay", 92}, {"reso", 35}, {"detune", 25}};
    static constexpr PresetValue kP8[] = {{"cutoff", 24}, {"decay", 30}, {"reso", 55}};
    static constexpr Preset kPresets[9] = {
        {"init soft bass", kP0, 0},
        {"kick thud", kP1, 3},
        {"deep round sub", kP2, 4},
        {"warm house pluck", kP3, 2},
        {"rubber glide", kP4, 4},
        {"buzzy techno", kP5, 3},
        {"muffled dub", kP6, 4},
        {"full growl", kP7, 4},
        {"open sweep", kP8, 3},
    };
    enum { kCutoff, kDecay, kReso, kEnvAmt, kSub, kSaw, kDetune, kGlide, kAttack, kSustain, kRelease, kDrive, kVelFilt, kTone, kSwarm, kN };
    static constexpr Param kParams[kN] = {
        {"cutoff", "Cutoff", 0, 100, 42, "%"},
        {"decay", "Decay", 0, 100, 40, "%"},
        {"reso", "Resonance", 0, 100, 25, "%"},
        {"envamt", "Env Amount", 0, 100, 50, "%"},
        {"sub", "Sub", 0, 100, 50, "%"},
        {"saw", "Saw", 0, 100, 30, "%"},
        {"detune", "Detune", 0, 100, 10, "%"},
        {"glide", "Glide", 0, 100, 0, "%"},
        {"attack", "Attack", 0, 100, 0, "%"},
        {"sustain", "Sustain", 0, 100, 25, "%"},
        {"release", "Release", 0, 100, 10, "%"},
        {"drive", "Drive", 0, 100, 0, "%"},
        {"velfilt", "Vel>Filter", 0, 100, 30, "%"},
        {"tone", "Tone", 0, 100, 30, "%"},
        {"swarm", "Swarm", 0, 100, 0, "%"},       // six more detuned saws, spread wide (0: off, the plugin's sound)
    };

    void onPrepare() override { voice_ = {}; voice_.prepare(sr_); voice_.reset(); held_ = -1; }
    void applyParams() override
    {
        bss::Knobs k;
        k.cutoff = values_[kCutoff] * 0.01f; k.decay = values_[kDecay] * 0.01f; k.reso = values_[kReso] * 0.01f;
        k.envAmt = values_[kEnvAmt] * 0.01f; k.sub = values_[kSub] * 0.01f; k.saw = values_[kSaw] * 0.01f;
        k.detune = values_[kDetune] * 0.01f; k.glide = values_[kGlide] * 0.01f; k.attack = values_[kAttack] * 0.01f;
        k.sustain = values_[kSustain] * 0.01f; k.release = values_[kRelease] * 0.01f; k.drive = values_[kDrive] * 0.01f;
        k.velFilt = values_[kVelFilt] * 0.01f; k.tone = values_[kTone] * 0.01f; k.swarm = values_[kSwarm] * 0.01f;
        voice_.setKnobs(k);
    }
    void onEvent(const Event& e) override
    {
        const int vel = e.accent ? 127 : 1 + (int)(e.velocity * 126.0f + 0.5f);
        if (e.type == Event::NoteOn)
        {
            if (e.slide && held_ >= 0 && voice_.glideOn()) voice_.glideTo(e.note, vel);
            else voice_.trigger(e.note, vel);
            held_ = e.note;
        }
        else if (e.type == Event::NoteOff) { if (e.note == held_) { voice_.release(); held_ = -1; } }
        else { voice_.release(); held_ = -1; }
    }
    void render(float* out, int n) override { voice_.renderStereo(out, side_ ? side_ + (out - outBase_) : nullptr, n); }

public:
    // As process(), and the swarm's side into side (left = out + side, right = out - side). process() leaves it out.
    void processStereo(const Event* ev, int numEvents, float* out, float* side, int n)
    {
        side_ = side; outBase_ = out;   // (process() renders in pieces between events: the side follows the same offsets)
        process(ev, numEvents, out, n);
        side_ = nullptr;
    }

private:
    float* side_ = nullptr;
    float* outBase_ = nullptr;

    bss::BassVoice voice_;
    int held_ = -1;
};

} // namespace ockm
