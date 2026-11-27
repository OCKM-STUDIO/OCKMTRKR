// ockm/voices/rhodes.h - the Rhodes: OCKM GENERATOR v1's chord engine 4 (voices/ockm-chord-rhodes.pd and its left
// hand, ockm-chord-rhodes-lh.pd), rebuilt. Each voice: a warm FM body (its index falls over 300 ms) through a bark
// that bites harder the harder it's hit, a tine at 14 times the note ringing on the attack, a 4.5 Hz tremolo, and a
// three-stage envelope (up in 3 ms, down to 0.6 over the first part of the length, then out). Deep house.
// Six voices: 0-3 the right hand, 4-5 the left (two-handed playing).
// Knobs 0..1 as v1's k1-k4: tone, bark, tremolo, length. Tremolo acts at once; tone, bark and length at the next
// note, as in the Pd patch.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../core/pd.h"
#include <cmath>

namespace ockm::rhodes {

struct Knobs { float tone = 0.5f, bark = 0.4f, tremolo = 0.3f, length = 0.5f; };

class Voice
{
public:
    void prepare(float sr) { sr_ = sr; body_.set(15.0f, sr); reset(); }
    void reset() { amp_.reset(); index_.reset(); tine_.reset(); body_.reset(); mod_.phase = car_.phase = tin_.phase = trem_.phase = 0.0; }
    void set(const Knobs& k) { k_ = k; }
    void hit(float note, float s)
    {
        if (note < 1) return;
        f_ = pdMtof(note);
        drive_ = 1.0f + 3.0f * k_.bark * s;
        { const float t[2] = {s * (0.03f + 0.45f * k_.tone), 0.0f}; const int l[2] = {ms(1), ms(70)}; tine_.chain(t, l, 2); }
        { const float t[2] = {0.2f + 2.6f * k_.tone + 2.5f * k_.bark * s, 0.08f + 0.9f * k_.tone}; const int l[2] = {0, ms(300)}; index_.chain(t, l, 2); }
        const float r = std::pow(35.0f, k_.length);
        const float first = std::fmin(400.0f, 60.0f * r);
        { const float t[3] = {s, s * 0.6f, 0.0f}; const int l[3] = {ms(3), ms(first), ms(150.0f * r)}; amp_.chain(t, l, 3); }
    }
    void off() { amp_.to(0.0f, ms(30)); }
    void process(float* out, int n)
    {
        const float depth = 0.75f * std::pow(k_.tremolo, 0.7f);
        const float d = std::fmax(drive_, 1.0f), nd = 1.0f / std::tanh(d);
        for (int i = 0; i < n; ++i)
        {
            const float m = mod_.tick(f_, sr_);
            const float fm = f_ + f_ * (m * index_.tick());
            const float v = car_.tick(fm, sr_);
            const float body = body_.tick(std::tanh(v * d + 0.3f * (d - 1.0f) * v * v) * nd);
            const float tine = tin_.tick(f_ * 14.0f, sr_) * tine_.tick();
            const float tr = 1.0f + depth * trem_.tick(4.5f, sr_);
            out[i] += (body + tine) * tr * amp_.tick();
        }
    }
private:
    int ms(float x) const { return (int)std::lround(x * sr_ / 1000.0f); }
    float sr_ = 48000.0f, f_ = 0.0f, drive_ = 1.0f;
    Knobs k_;
    PdOsc mod_, car_, tin_, trem_;
    PdRamps amp_, index_, tine_;
    PdHip body_;
};

// The engine: six voices, summed, Pd's 20 Hz DC cut, times 0.13 (as each hand's patch).
class Rhodes
{
public:
    static constexpr int kVoices = 6;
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
            for (int i = 0; i < m; ++i) out[i] += dc_.tick(buf[i]) * 0.13f;
            out += m; n -= m;
        }
    }
private:
    Voice v_[kVoices];
    PdHip dc_;
};

} // namespace ockm::rhodes
