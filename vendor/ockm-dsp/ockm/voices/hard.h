// ockm/voices/hard.h - the hard stab: OCKM GENERATOR v1's chord engine 6 (voices/ockm-chord-hard.pd), rebuilt.
// Four voices, each three wide saws (1, 0.986, 1.014 of the note) and a square, a short pitch blip as it starts,
// a 30 Hz DC cut, then Pd's bob~ ladder (resonant) swept shut by a fast envelope, a tanh drive, and a three-stage
// amplitude envelope (up in 2 ms, down to half in 35, then out over the length). Techno and tech house.
// Knobs 0..1 as v1's k1-k4: cutoff, resonance, drive, length. Cutoff, resonance and drive act at once; length,
// and how far the filter opens (from the hit's strength), at the next note, as in the Pd patch.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../core/pd.h"
#include <cmath>

namespace ockm::hard {

struct Knobs { float cutoff = 0.45f, resonance = 0.6f, drive = 0.6f, length = 0.3f; };

class Voice
{
public:
    void prepare(float sr) { sr_ = sr; dc_.set(30.0f, sr); reset(); }
    void reset() { amp_.reset(); fenv_.reset(); pitch_.reset(); bob_.reset(); dc_.reset(); for (auto& p : osc_) p.phase = 0.0; }
    void set(const Knobs& k) { k_ = k; }

    void hit(float note, float strength)
    {
        if (note < 1) return;
        freq_ = pdMtof(note);
        depth_ = 3.0f + 11.0f * strength * strength;
        const float len = 50.0f + 1400.0f * k_.length * k_.length;
        { const float t[2] = {1.0f, 0.0f}; const int l[2] = {0, ms(15)}; pitch_.chain(t, l, 2); }
        { const float t[2] = {1.0f, 0.0f}; const int l[2] = {ms(1), ms(len * 0.6f)}; fenv_.chain(t, l, 2); }
        { const float t[3] = {strength, strength * 0.5f, 0.0f}; const int l[3] = {ms(2), ms(35), ms(len)}; amp_.chain(t, l, 3); }
    }
    void off() { amp_.to(0.0f, ms(30)); }
    bool busy() const { return amp_.y > 1e-7f || amp_.left > 0 || amp_.pending; }

    void process(float* out, int n)
    {
        const float base = 90.0f * std::pow(2.0f, 5.5f * k_.cutoff);
        const float res = 0.3f + 3.5f * std::pow(k_.resonance, 0.7f);
        const float makeup = 1.0f + 1.4f * k_.resonance;
        const float dr = 1.0f + 29.0f * std::pow(k_.drive, 1.3f);
        const float norm = 1.0f / std::tanh(dr) / (1.0f + 0.06f * (dr - 1.0f));
        for (int i = 0; i < n; ++i)
        {
            const float pe = pitch_.tick();
            const float f = freq_ * (1.0f + 0.19f * pe * pe);
            const float p0 = osc_[0].tick(f, sr_), p1 = osc_[1].tick(f * 0.986f, sr_), p2 = osc_[2].tick(f * 1.014f, sr_), p3 = osc_[3].tick(f, sr_);
            const float x = (p0 + p1 + p2) * 0.66f - 1.0f + 0.7f * (p3 > 0.5f ? 1.0f : 0.0f) - 0.35f;
            const float fe = fenv_.tick();
            float cut = base * (1.0f + depth_ * fe * fe);
            cut = cut > 15000.0f ? 15000.0f : cut;
            const float v = bob_.tick(dc_.tick(x), cut, res, sr_) * makeup;
            const float y = std::tanh(dr * v + 0.25f * (dr - 1.0f) * v * v) * norm;
            out[i] += y * amp_.tick();
        }
    }

private:
    int ms(float m) const { return (int)std::lround(m * sr_ / 1000.0f); }
    float sr_ = 48000.0f;
    Knobs k_;
    PdPhasor osc_[4];
    float freq_ = 0.0f, depth_ = 3.0f;
    PdRamps amp_, fenv_, pitch_;
    PdHip dc_;
    PdBob bob_;
};

// The engine: four voices, summed, Pd's 20 Hz DC cut, times 0.42 (as the patch).
class Hard
{
public:
    static constexpr int kVoices = 4;
    void prepare(float sr) { for (auto& v : v_) v.prepare(sr); dc_.set(20.0f, sr); dc_.reset(); }
    void set(const Knobs& k) { for (auto& v : v_) v.set(k); }
    void hit(int voice, float note, float strength) { if (voice >= 0 && voice < kVoices) v_[voice].hit(note, strength); }
    void off() { for (auto& v : v_) v.off(); }
    void process(float* out, int n)
    {
        float buf[64];
        while (n > 0)
        {
            const int m = n < 64 ? n : 64;
            for (int i = 0; i < m; ++i) buf[i] = 0.0f;
            for (auto& v : v_) v.process(buf, m);
            for (int i = 0; i < m; ++i) out[i] += dc_.tick(buf[i]) * 0.42f;
            out += m; n -= m;
        }
    }
private:
    Voice v_[kVoices];
    PdHip dc_;
};

} // namespace ockm::hard
