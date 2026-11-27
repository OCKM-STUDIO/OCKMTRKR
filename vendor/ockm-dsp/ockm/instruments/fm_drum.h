// ockm/instruments/fm_drum.h - one OCKM FM Kit drum as an ockm::Instrument (engine "fm-drum").
// A groovebox drum slot plays one sound, so the type (kick .. perc) is a parameter. Defaults
// for each type are the plugin's Init Kit. A note plays the drum at its velocity; the note
// number is ignored (tune is the Tune knob).
// The plugin's kit-wide knobs are here per drum: Variation (every hit a little different) and
// Vel>Morph (velocity moves Morph), with Drive. Its eight kits are the presets: preset k is kit
// k's settings for the drum this instrument is set to, so applyPreset(k) on each slot's drum
// loads the kit (Instrument::applyPreset keeps the type).
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../instrument.h"
#include "../voices/fm_drums.h"

namespace ockm {

class FmDrumInstrument : public Instrument
{
public:
    explicit FmDrumInstrument(int type = 0) { resetParams(); setType(type); }
    const char* id() const override { return "fm-drum"; }
    const char* name() const override { return "FM drum"; }
    int numParams() const override { return kN; }
    const Param& param(int i) const override { return kParams[i]; }
    const char* parts() const override { return "drum"; }
    int numPages() const override { return 2; }
    const Page& page(int i) const override { return kPages[i]; }
    int numPresets() const override { return kKits; }
    const Preset& preset(int i) const override
    {
        // the kit's settings for this drum (control thread, as applyPreset is)
        i = i < 0 ? 0 : i >= kKits ? kKits - 1 : i;
        const int t = (int)values_[kType];
        static constexpr const char* ids[8] = {"tune", "decay", "tone", "level", "morph", "variation", "velmorph", "drive"};
        for (int k = 0; k < 5; ++k) presetValues_[k] = {ids[k], kKit[i][t][k]};
        for (int k = 0; k < 3; ++k) presetValues_[5 + k] = {ids[5 + k], kKitFeel[i][k]};
        preset_ = {kKitNames[i], presetValues_, 8};
        return preset_;
    }

    // Picks the drum and loads that drum's Init Kit settings.
    void setType(int type)
    {
        type = type < 0 ? 0 : type > 7 ? 7 : type;
        values_[kType] = (float)type;
        for (int k = 0; k < 5; ++k) values_[kTune + k] = kKit[0][type][k];
        dirty_ = true;
    }

private:
    static constexpr Page kPages[2] = {
        {"main", {"tune", "decay", "tone", "level", "morph", "drive"}},
        {"feel", {"variation", "velmorph"}},
    };
    enum { kType, kTune, kDecay, kTone, kLevel, kMorph, kDrive, kVariation, kVelMorph, kN };
    static constexpr Param kParams[kN] = {
        {"type", "Drum", 0, 7, 0, "", 8, "kick|snare|clap|closed hat|open hat|low tom|high tom|perc"},       // kick, snare, clap, closed hat, open hat, low tom, high tom, perc
        {"tune", "Tune", -24, 24, 0, "st"},
        {"decay", "Decay", 0, 100, 50, "%"},
        {"tone", "Tone", 0, 100, 30, "%"},
        {"level", "Level", 0, 100, 80, "%"},
        {"morph", "Morph", 0, 100, 50, "%"},
        {"drive", "Drive", 0, 100, 0, "%"},
        {"variation", "Variation", 0, 100, 0, "%"},
        {"velmorph", "Vel>Morph", 0, 100, 0, "%"},
    };
    // OCKM FM Kit's kits: {Tune, Decay, Tone, Level, Morph} per drum (kick, snare, clap, closed hat, open hat, low
    // tom, high tom, perc), and each kit's {Variation, Vel>Morph, Drive}. Kit 0 is the Init Kit: the defaults.
    static constexpr int kKits = 8;
    static constexpr const char* kKitNames[kKits] = {"Init Kit", "Deep House Kit", "Warehouse Techno", "Minimal Clicks",
                                                     "Industrial Clang", "Rumble Techno", "Lo-Fi House", "Acid Partner Kit"};
    static constexpr float kKit[kKits][8][5] = {
        {{0, 50, 30, 80, 50}, {0, 45, 35, 80, 50}, {0, 45, 50, 80, 50}, {0, 30, 60, 70, 50},
         {0, 50, 60, 65, 50}, {0, 50, 25, 75, 50}, {0, 50, 25, 75, 50}, {0, 30, 45, 70, 50}},
        {{-2, 55, 20, 85, 35}, {-2, 40, 20, 70, 40}, {-1, 60, 35, 75, 60}, {-3, 25, 40, 60, 30},
         {-3, 45, 40, 55, 30}, {-2, 55, 15, 70, 40}, {-2, 55, 15, 70, 40}, {-5, 25, 25, 65, 45}},
        {{-4, 75, 35, 90, 70}, {0, 35, 50, 70, 70}, {0, 40, 60, 75, 55}, {2, 20, 80, 70, 75},
         {0, 60, 85, 65, 80}, {-3, 35, 30, 70, 60}, {-1, 30, 30, 70, 60}, {5, 10, 60, 65, 20}},
        {{0, 20, 60, 85, 55}, {3, 15, 40, 70, 20}, {2, 15, 40, 70, 0}, {5, 8, 50, 65, 20},
         {5, 25, 50, 55, 25}, {2, 20, 40, 65, 85}, {4, 15, 40, 65, 85}, {12, 5, 50, 70, 0}},
        {{-5, 60, 75, 90, 95}, {-3, 50, 90, 75, 100}, {-2, 50, 85, 75, 80}, {0, 30, 100, 70, 100},
         {-2, 70, 100, 65, 100}, {-6, 50, 70, 70, 100}, {-4, 50, 70, 70, 100}, {0, 45, 90, 70, 75}},
        {{-6, 90, 25, 90, 30}, {0, 40, 40, 65, 50}, {0, 50, 50, 70, 50}, {4, 15, 60, 65, 60},
         {3, 35, 60, 55, 60}, {-14, 85, 30, 70, 10}, {-5, 50, 30, 65, 45}, {0, 25, 45, 60, 25}},
        {{-3, 50, 15, 85, 25}, {-4, 55, 25, 80, 35}, {-3, 70, 20, 75, 70}, {-7, 30, 20, 60, 15},
         {-7, 50, 20, 55, 15}, {-5, 55, 15, 70, 30}, {-5, 55, 15, 70, 30}, {-7, 30, 20, 60, 50}},
        {{0, 35, 40, 85, 60}, {2, 30, 45, 70, 55}, {1, 35, 55, 80, 45}, {3, 20, 70, 70, 55},
         {2, 65, 70, 65, 60}, {0, 40, 30, 70, 50}, {2, 35, 30, 70, 50}, {7, 40, 60, 65, 90}}};
    static constexpr float kKitFeel[kKits][3] = {{0, 0, 0}, {25, 30, 10}, {15, 40, 45}, {10, 50, 0}, {20, 30, 80}, {15, 25, 35}, {40, 20, 25}, {15, 35, 30}};
    mutable PresetValue presetValues_[8];
    mutable Preset preset_{"", nullptr, 0};

    void onPrepare() override { prepared_ = -1; applyParams(); }   // Voice::prepare reseeds and clears it
    void applyParams() override
    {
        const int t = (int)values_[kType];
        if (t != prepared_) { voice_.prepare((fmkit::Drum)t, sr_, 0x9E3779B9u * (uint32_t)(t + 1)); varRng_.reseed(0x0C4B7A11u + (uint32_t)t); prepared_ = t; }
    }
    void onEvent(const Event& e) override
    {
        if (e.type == Event::NoteOn)
        {
            const int t = (int)values_[kType];
            const float vel = e.accent ? 1.0f : e.velocity;
            float tune = values_[kTune], decay = values_[kDecay] * 0.01f, tone = values_[kTone] * 0.01f;
            float level = values_[kLevel] * 0.01f, morph = values_[kMorph] * 0.01f;
            auto clampf = [](float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; };
            // Vel>Morph, as the plugin: velocity 95 leaves Morph alone; harder hits push it up, softer pull it
            // down, by up to 40% at full amount
            morph += values_[kVelMorph] * 0.01f * clampf((vel - 0.75f) * 1.6f, -0.4f, 0.4f);
            // Variation, as the plugin: every hit a little different (at 100%: +-35 cents, Tone +-25%, Decay
            // +-12%, Level +-1.3 dB, Morph +-12%). At 0% no random numbers are drawn at all
            const float var = values_[kVariation] * 0.01f;
            if (var > 0.0f)
            {
                tune  += var * 0.35f * varRng_.nextBipolar();
                tone  *= 1.0f + var * 0.25f * varRng_.nextBipolar();
                decay += var * 0.12f * varRng_.nextBipolar();
                level *= 1.0f + var * 0.15f * varRng_.nextBipolar();
                morph += var * 0.12f * varRng_.nextBipolar();
            }
            voice_.trigger(tune, clampf(decay, 0.0f, 1.0f), clampf(tone, 0.0f, 1.2f), level, clampf(morph, 0.0f, 1.0f), vel,
                           values_[kDrive] * 0.01f * fmkit::kDriveAmt[t]);
        }
        else if (e.type == Event::AllOff) voice_.kill();
    }
    void render(float* out, int n) override
    {
        if (!voice_.busy()) return;
        for (int i = 0; i < n; ++i) out[i] += voice_.process();
    }

    fmkit::Voice voice_;
    mpc::dsp::Xorshift32 varRng_;   // Variation's random numbers (separate from the drum's own noise)
    int prepared_ = -1;
};

} // namespace ockm
