// ockm/instruments/v1_mono.h - OCKM GENERATOR v1's bass and lead engines (voices/v1_mono.h) as ockm::Instruments.
//   bass: "fm-bass", "reese" (shown as "wide"), "donk", "raw-bass", "pulse-bass"
//   lead: "dx", "sync", "mini" (shown as "analogue"), "supersaw", "raw-lead"
// Mono, as v1's cores: a NoteOn plays (sliding from the note before if Event::slide); unless it's tied
// (Event::tie: held into the next note) it lets go by itself 75 ms in, so a NoteOff only ends a tied note. AllOff
// lets go too.
// Knobs as v1's four, with v1's names, and a level. Presets: v1's sounds for each, their level matches as the level
// (a sound that used the part's drive in v1 starts at 0 dB: the drive is the part's now).
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../instrument.h"
#include "../voices/v1_mono.h"
#include <cmath>

namespace ockm {

template <class Engine, bool Lead>
class V1MonoInstrument : public Instrument
{
public:
    int numParams() const override { return 5; }
    const char* parts() const override { return Lead ? "lead" : "bass"; }
    int numPages() const override { return 2; }
protected:
    Engine engine_;
    v1mono::Core core_{Lead};
    PdHip dc_;
    float gain_ = 1.0f;
    int held_ = -1;
    bool tied_ = false;
    void onPrepare() override { engine_ = {}; engine_.prepare(sr_); core_ = v1mono::Core(Lead); core_.prepare(sr_); dc_.set(20.0f, sr_); dc_.reset(); held_ = -1; }
    void applyParams() override
    {
        for (int i = 0; i < 4; ++i) engine_.k[i] = values_[i] * 0.01f;
        core_.setDecayMs(Engine::decayMs(engine_.k));
        gain_ = std::pow(10.0f, values_[4] / 20.0f);
    }
    void onEvent(const Event& e) override
    {
        if (e.type == Event::NoteOn) { core_.note((float)e.note, e.accent, e.slide && held_ >= 0, e.tie); held_ = e.note; tied_ = e.tie; }
        else if (e.type == Event::NoteOff) { if (e.note == held_ && tied_) core_.off(); if (e.note == held_) held_ = -1; }
        else { core_.off(); held_ = -1; }
    }
    void render(float* out, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            float p, env, vol;
            core_.tick(p, env, vol);
            out[i] += dc_.tick(engine_.tick(p, env, vol, sr_)) * gain_;
        }
    }
};

#define OCKM_V1_MONO(Class, Engine, Lead, Id, Shown, K1, K2, K3, D1, D2, D3, D4, NPRESETS, ...)             \
    class Class : public V1MonoInstrument<v1mono::Engine, Lead>                                               \
    {                                                                                                          \
    public:                                                                                                    \
        Class() { resetParams(); }                                                                             \
        const char* id() const override { return Id; }                                                        \
        const char* name() const override { return Shown; }                                                   \
        const Param& param(int i) const override { return kParams[i]; }                                       \
        const Page& page(int i) const override { return kPages[i]; }                                          \
        int numPresets() const override { return NPRESETS; }                                                  \
        const Preset& preset(int i) const override { return kPresets[i]; }                                    \
    private:                                                                                                   \
        static constexpr Param kParams[5] = {{K1, K1, 0, 100, D1, "%"}, {K2, K2, 0, 100, D2, "%"},           \
                                             {K3, K3, 0, 100, D3, "%"}, {"decay", "decay", 0, 100, D4, "%"},  \
                                             {"level", "Level", -24, 12, 0, "dB"}};                            \
        static constexpr Page kPages[2] = {{"main", {K1, K2, K3, "decay"}}, {"more", {"level"}}};            \
        __VA_ARGS__                                                                                            \
    };

// a preset's values: k1-k4 (0..1, as v1's sounds) and the level in dB
#define OCKM_V1_P(name, K1, K2, K3, a, b, c, d, db) static constexpr PresetValue name[] = {{K1, a * 100}, {K2, b * 100}, {K3, c * 100}, {"decay", d * 100}, {"level", db}};

OCKM_V1_MONO(FmBassInstrument, FmBass, false, "fm-bass", "fm", "brightness", "ratio", "env", 40, 35, 45, 40, 3,
    OCKM_V1_P(kP0, "brightness", "ratio", "env", 0.4f, 0.35f, 0.45f, 0.4f, 0.0f)
    OCKM_V1_P(kP1, "brightness", "ratio", "env", 0.3f, 0.6f, 0.3f, 0.6f, -0.34f)
    OCKM_V1_P(kP2, "brightness", "ratio", "env", 0.6f, 0.8f, 0.6f, 0.35f, -1.23f)
    static constexpr Preset kPresets[3] = {{"fm bass", kP0, 5}, {"fm bounce", kP1, 5}, {"fm metal", kP2, 5}};)
OCKM_V1_MONO(ReeseInstrument, Reese, false, "reese", "wide", "cutoff", "detune", "env amount", 45, 50, 35, 50, 3,
    OCKM_V1_P(kP0, "cutoff", "detune", "env amount", 0.45f, 0.5f, 0.35f, 0.5f, 0.0f)
    OCKM_V1_P(kP1, "cutoff", "detune", "env amount", 0.3f, 0.7f, 0.25f, 0.6f, -0.26f)
    OCKM_V1_P(kP2, "cutoff", "detune", "env amount", 0.55f, 0.6f, 0.5f, 0.45f, 0.0f)
    static constexpr Preset kPresets[3] = {{"reese", kP0, 5}, {"dark reese", kP1, 5}, {"open reese", kP2, 5}};)
OCKM_V1_MONO(DonkInstrument, Donk, false, "donk", "donk", "brightness", "bounce", "hollow", 50, 50, 35, 45, 3,
    OCKM_V1_P(kP0, "brightness", "bounce", "hollow", 0.5f, 0.5f, 0.35f, 0.45f, 0.0f)
    OCKM_V1_P(kP1, "brightness", "bounce", "hollow", 0.4f, 0.7f, 0.7f, 0.5f, -1.34f)
    OCKM_V1_P(kP2, "brightness", "bounce", "hollow", 0.65f, 0.2f, 0.2f, 0.4f, 0.51f)
    static constexpr Preset kPresets[3] = {{"donk", kP0, 5}, {"wooden donk", kP1, 5}, {"organ donk", kP2, 5}};)
OCKM_V1_MONO(RawBassInstrument, RawBass, false, "raw-bass", "raw", "cutoff", "resonance", "wave", 30, 75, 60, 35, 3,
    OCKM_V1_P(kP0, "cutoff", "resonance", "wave", 0.3f, 0.75f, 0.6f, 0.35f, 0.0f)
    OCKM_V1_P(kP1, "cutoff", "resonance", "wave", 0.4f, 0.4f, 0.1f, 0.45f, 3.35f)
    OCKM_V1_P(kP2, "cutoff", "resonance", "wave", 0.35f, 0.9f, 0.9f, 0.3f, -3.03f)
    static constexpr Preset kPresets[3] = {{"raw", kP0, 5}, {"raw triangle", kP1, 5}, {"raw scream", kP2, 5}};)
OCKM_V1_MONO(PulseBassInstrument, PulseBass, false, "pulse-bass", "pulse", "cutoff", "width", "PWM", 35, 35, 30, 45, 3,
    OCKM_V1_P(kP0, "cutoff", "width", "PWM", 0.35f, 0.35f, 0.3f, 0.45f, 0.0f)
    OCKM_V1_P(kP1, "cutoff", "width", "PWM", 0.45f, 0.75f, 0.2f, 0.4f, 0.84f)
    OCKM_V1_P(kP2, "cutoff", "width", "PWM", 0.4f, 0.5f, 0.8f, 0.5f, -0.3f)
    static constexpr Preset kPresets[3] = {{"pulse", kP0, 5}, {"thin pulse", kP1, 5}, {"pwm pulse", kP2, 5}};)

OCKM_V1_MONO(DxLeadInstrument, DxLead, true, "dx", "dx", "brightness", "character", "detune", 45, 10, 25, 50, 4,
    OCKM_V1_P(kP0, "brightness", "character", "detune", 0.45f, 0.1f, 0.25f, 0.5f, 0.0f)
    OCKM_V1_P(kP1, "brightness", "character", "detune", 0.5f, 0.37f, 0.2f, 0.45f, -1.43f)
    OCKM_V1_P(kP2, "brightness", "character", "detune", 0.2f, 0.62f, 0.2f, 0.7f, 0.37f)
    OCKM_V1_P(kP3, "brightness", "character", "detune", 0.12f, 0.88f, 0.2f, 0.7f, 3.14f)
    static constexpr Preset kPresets[4] = {{"dx tine", kP0, 5}, {"dx reed", kP1, 5}, {"dx bell", kP2, 5}, {"dx glass", kP3, 5}};)
OCKM_V1_MONO(SyncLeadInstrument, SyncLead, true, "sync", "sync", "sync", "tone", "sweep", 40, 55, 50, 45, 3,
    OCKM_V1_P(kP0, "sync", "tone", "sweep", 0.4f, 0.55f, 0.5f, 0.45f, 0.0f)
    OCKM_V1_P(kP1, "sync", "tone", "sweep", 0.7f, 0.6f, 0.7f, 0.4f, 0.21f)
    OCKM_V1_P(kP2, "sync", "tone", "sweep", 0.25f, 0.4f, 0.3f, 0.5f, 0.6f)
    static constexpr Preset kPresets[3] = {{"sync", kP0, 5}, {"sync scream", kP1, 5}, {"soft sync", kP2, 5}};)
OCKM_V1_MONO(MiniLeadInstrument, MiniLead, true, "mini", "analogue", "cutoff", "emphasis", "contour", 55, 30, 40, 45, 3,
    OCKM_V1_P(kP0, "cutoff", "emphasis", "contour", 0.55f, 0.3f, 0.4f, 0.45f, 0.0f)
    OCKM_V1_P(kP1, "cutoff", "emphasis", "contour", 0.7f, 0.4f, 0.5f, 0.4f, 0.91f)
    OCKM_V1_P(kP2, "cutoff", "emphasis", "contour", 0.4f, 0.15f, 0.25f, 0.6f, -0.92f)
    static constexpr Preset kPresets[3] = {{"analogue lead", kP0, 5}, {"bright analogue", kP1, 5}, {"soft analogue", kP2, 5}};)
OCKM_V1_MONO(SupersawLeadInstrument, SupersawLead, true, "supersaw", "supersaw", "spread", "cutoff", "drift", 55, 55, 30, 50, 3,
    OCKM_V1_P(kP0, "spread", "cutoff", "drift", 0.55f, 0.55f, 0.3f, 0.5f, 0.0f)
    OCKM_V1_P(kP1, "spread", "cutoff", "drift", 0.25f, 0.6f, 0.2f, 0.45f, 0.33f)
    OCKM_V1_P(kP2, "spread", "cutoff", "drift", 0.85f, 0.5f, 0.5f, 0.6f, -0.71f)
    static constexpr Preset kPresets[3] = {{"supersaw", kP0, 5}, {"thin saws", kP1, 5}, {"hoover", kP2, 5}};)
OCKM_V1_MONO(RawLeadInstrument, RawLead, true, "raw-lead", "raw", "cutoff", "resonance", "wave", 55, 82, 70, 35, 2,
    OCKM_V1_P(kP0, "cutoff", "resonance", "wave", 0.55f, 0.82f, 0.7f, 0.35f, 0.0f)
    OCKM_V1_P(kP1, "cutoff", "resonance", "wave", 0.4f, 0.5f, 0.2f, 0.4f, 3.8f)
    static constexpr Preset kPresets[2] = {{"raw lead", kP0, 5}, {"raw riff", kP1, 5}};)

#undef OCKM_V1_P
#undef OCKM_V1_MONO

} // namespace ockm
