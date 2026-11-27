// ockm/voices/organ.h - the organ: OCKM GENERATOR v1's chord engine 1 (voices/ockm-chord-organ.pd and its left hand,
// ockm-chord-organ-lh.pd), rebuilt. Each voice: sine drawbars on the note, its octave and its twelfth, a sub an
// octave down, and a percussive click on the twelfth (down over 150 ms); the level opens in 5 ms, holds for the
// length, then closes in 40. House organ stabs. Six voices: 0-3 the right hand, 4-5 the left (two-handed playing).
// Knobs 0..1 as v1's k1-k4: drawbars, click, sub, length. The first three act at once, length at the next note.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../core/pd.h"
#include <cmath>

namespace ockm::organ {

struct Knobs { float drawbars = 0.5f, click = 0.4f, sub = 0.3f, length = 0.4f; };

class Voice
{
public:
    void prepare(float sr) { sr_ = sr; reset(); }
    void reset() { amp_.reset(); click_.reset(); for (auto& o : osc_) o.phase = 0.0; }
    void set(const Knobs& k) { k_ = k; }
    void hit(float note, float strength)
    {
        if (note < 1) return;
        freq_ = pdMtof(note);
        const float len = 60.0f + k_.length * 1200.0f;
        { const float t[3] = {strength, strength, 0.0f}; const int l[3] = {ms(5), ms(len) - ms(5), ms(40)}; amp_.chain(t, l, 3); }
        { const float t[2] = {1.0f, 0.0f}; const int l[2] = {0, ms(150)}; click_.chain(t, l, 2); }
    }
    void off() { amp_.to(0.0f, ms(30)); }
    void process(float* out, int n)
    {
        const float b2 = 0.15f + 1.2f * k_.drawbars, b3 = 0.08f + 0.9f * k_.drawbars, sub = k_.sub * 0.7f, cl = 1.5f * k_.click;
        for (int i = 0; i < n; ++i)
        {
            const float o1 = osc_[0].tick(freq_, sr_), o2 = osc_[1].tick(freq_ * 2, sr_), o3 = osc_[2].tick(freq_ * 3, sr_), o0 = osc_[3].tick(freq_ * 0.5f, sr_);
            const float x = o1 + o2 * b2 + o3 * b3 + o0 * sub + o3 * click_.tick() * cl;
            out[i] += x * amp_.tick();
        }
    }
private:
    int ms(float m) const { return (int)std::lround(m * sr_ / 1000.0f); }
    float sr_ = 48000.0f, freq_ = 0.0f;
    Knobs k_;
    PdOsc osc_[4];
    PdRamps amp_, click_;
};

// The engine: six voices, summed, Pd's 20 Hz DC cut, times 0.135 (as each hand's patch).
class Organ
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
            for (int i = 0; i < m; ++i) out[i] += dc_.tick(buf[i]) * 0.135f;
            out += m; n -= m;
        }
    }
private:
    Voice v_[kVoices];
    PdHip dc_;
};

} // namespace ockm::organ
