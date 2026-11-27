// ockm/instruments/acid.h - OCKM-03's acid bass as an ockm::Instrument (engine "acid").
// Same knobs as the plugin's classic panel and Grit page; the plugin's Mutate, Pattern and
// Echo are the plugin's own and stay there (a groovebox has its own sequencer and effects).
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../instrument.h"
#include "../voices/acid.h"

namespace ockm {

class AcidInstrument : public Instrument
{
public:
    AcidInstrument() { resetParams(); }
    const char* id() const override { return "acid"; }
    const char* name() const override { return "acid"; }
    int numParams() const override { return kN; }
    const Param& param(int i) const override { return kParams[i]; }
    const char* parts() const override { return "bass lead"; }
    // How fast an accented note starts, in ms (0.5, the plugin's; the OCKM-03 app softens it). Before or after prepare.
    void setAccentAttack(float ms) { accentMs_ = ms; voice_.setAccentAttackMs(ms); }
    int numPages() const override { return 3; }
    const Page& page(int i) const override { return kPages[i]; }
    int numPresets() const override { return 5; }
    const Preset& preset(int i) const override { return kPresets[i]; }

private:
    static constexpr Page kPages[3] = {
        {"main", {"cutoff", "reso", "envmod", "decay"}},
        {"more", {"accent", "slide", "tune", "wave"}},
        {"grit", {"drive", "odrive", "muffle", "fullbs"}},
    };
    static constexpr PresetValue kP0[] = {{"", 0}};
    static constexpr PresetValue kP1[] = {{"cutoff", 52}, {"reso", 80}, {"envmod", 60}, {"decay", 55}, {"accent", 60}};
    static constexpr PresetValue kP2[] = {{"wave", 1}, {"cutoff", 36}, {"reso", 40}, {"envmod", 30}, {"decay", 68}, {"slide", 50}};
    static constexpr PresetValue kP3[] = {{"cutoff", 56}, {"reso", 90}, {"envmod", 70}, {"decay", 48}, {"accent", 80}, {"drive", 35}};
    static constexpr PresetValue kP4[] = {{"cutoff", 46}, {"reso", 78}, {"envmod", 65}, {"decay", 45}, {"accent", 70}, {"odrive", 45}, {"muffle", 20}, {"fullbs", 1}};
    static constexpr Preset kPresets[5] = {
        {"init acid", kP0, 0},
        {"classic squelch", kP1, 5},
        {"rubber sub", kP2, 6},
        {"acid scream", kP3, 6},
        {"grit squelch", kP4, 8},
    };
    enum { kWave, kCutoff, kReso, kEnvMod, kDecay, kAccent, kTune, kSlide, kDrive, kOverdrive, kMuffler, kFullBass, kN };
    static constexpr Param kParams[kN] = {
        {"wave", "Wave", 0, 1, 0, "", 2, "saw|square"},
        {"cutoff", "Cutoff", 0, 100, 38, "%"},
        {"reso", "Resonance", 0, 100, 60, "%"},
        {"envmod", "Env Mod", 0, 100, 50, "%"},
        {"decay", "Decay", 0, 100, 53, "%"},
        {"accent", "Accent", 0, 100, 50, "%"},
        {"tune", "Tuning", -12, 12, 0, "st"},
        {"slide", "Slide Time", 0, 100, 20, "%"},
        {"drive", "Drive", 0, 100, 0, "%"},
        {"odrive", "Overdrive", 0, 100, 0, "%"},
        {"muffle", "Muffler", 0, 100, 0, "%"},
        {"fullbs", "Full Bass", 0, 1, 0, "", 2, "off|on"},
    };

    void onPrepare() override { voice_ = {}; voice_.setAccentAttackMs(accentMs_); voice_.prepare(sr_); voice_.reset(); held_ = -1; }
    void applyParams() override
    {
        acid::VoiceTargets t;
        t.wave = (int)values_[kWave];
        t.cutoff = values_[kCutoff] * 0.01f; t.reso = values_[kReso] * 0.01f; t.envMod = values_[kEnvMod] * 0.01f;
        t.decay = values_[kDecay] * 0.01f; t.accent = values_[kAccent] * 0.01f; t.slide = values_[kSlide] * 0.01f;
        t.drive = values_[kDrive] * 0.01f; t.tuneSemis = values_[kTune];
        t.overdrive = values_[kOverdrive] * 0.01f; t.muffler = values_[kMuffler] * 0.01f; t.fullBass = values_[kFullBass] >= 0.5f;
        voice_.setTargets(t);
    }
    void onEvent(const Event& e) override
    {
        // a slide with nothing held (Mutate's Add slide, after the note before has let go): glide in without a new
        // attack, as OCKM-03's plugin does
        if (e.type == Event::NoteOn) { if (e.slide && held_ < 0) voice_.slideIn(e.note, e.accent); else voice_.noteOn(e.note, e.accent, e.slide); held_ = e.note; }
        else if (e.type == Event::NoteOff) { if (e.note == held_) { voice_.noteOff(); held_ = -1; } }
        else { voice_.noteOff(); held_ = -1; }
    }
    void render(float* out, int n) override { voice_.render(out, n); }

    acid::AcidVoice voice_;
    int held_ = -1;
    float accentMs_ = 0.5f;
};

} // namespace ockm
