// ockm/voices/piano.h - the house piano: OCKM GENERATOR v1's chord engine 3 (voices/ockm-chord-piano.pd and its
// left hand, ockm-chord-piano-lh.pd), rebuilt. A struck string: ten slightly stretched partials, each with its own
// envelope (squared: up in 2 ms, down to 0.7 over the snap, then out, the higher partials sooner); a second string
// a little sharp on the first four, beating; a hammer knock (noise through a 2.5 kHz band-pass); all through a
// 9 kHz low-pass. Classic house and Italo piano. Six voices: 0-3 the right hand, 4-5 the left.
// Knobs 0..1 as v1's k1-k4: brightness (how fast the partials fall away up the series, more for a harder hit),
// octave (the even partials up), snap, length. All four take effect at the next note, as in the Pd patch.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../core/pd.h"
#include <cmath>

namespace ockm::piano {

struct Knobs { float brightness = 0.5f, octave = 0.3f, snap = 0.4f, length = 0.4f; };

class Voice
{
public:
    static constexpr int kPartials = 10;
    void prepare(float sr, int seed)
    {
        sr_ = sr; knock_.set(2500.0f, 1.0f, sr); noise_.val = seed;
        reset();
    }
    void reset()
    {
        amp_.reset(); knockEnv_.reset(); knock_.reset(); out_.reset();
        for (auto& e : env_) e.reset();
        for (auto& o : osc_) o.phase = 0.0;
        for (auto& o : osc2_) o.phase = 0.0;
    }
    void set(const Knobs& k) { k_ = k; }
    void hit(float note, float s)
    {
        if (note < 1) return;
        f_ = pdMtof(note);
        const float snap = 600.0f * std::pow(0.033f, k_.snap);
        const float len = 150.0f * std::pow(30.0f, k_.length);
        for (int p = 1; p <= kPartials; ++p)
        {
            const float boost = (p % 2 == 0) ? 1.0f + 4.0f * k_.octave : 1.0f;
            const float a = std::sqrt(s * std::pow((float)p, -(2.6f - 2.4f * k_.brightness * (0.5f + 0.5f * s))) * boost);
            const float t[3] = {a, 0.7f * a, 0.0f};
            const int l[3] = {ms(2), ms(snap), ms(len / (1.0f + 0.55f * (p - 1)))};
            env_[p - 1].chain(t, l, 3);
        }
        { const float t[2] = {s * 0.45f, 0.0f}; const int l[2] = {ms(1), ms(18)}; knockEnv_.chain(t, l, 2); }
        amp_.to(1.0f, ms(2));
    }
    void off() { amp_.to(0.0f, ms(30)); }
    void process(float* out, int n)
    {
        static constexpr float kMain[kPartials] = {1.00020f, 2.00160f, 3.00540f, 4.01278f, 5.02494f, 6.04305f, 7.06827f, 8.10175f, 9.14464f, 10.19804f};
        static constexpr float kSecond[4] = {1.00190f, 2.00500f, 3.01050f, 4.01960f};
        for (int i = 0; i < n; ++i)
        {
            float x = 0.0f;
            for (int p = 0; p < kPartials; ++p)
            {
                const float e = env_[p].tick();
                const float e2 = e * e;
                x += osc_[p].tick(f_ * kMain[p], sr_) * e2;
                if (p < 4) x += osc2_[p].tick(f_ * kSecond[p], sr_) * e2 * 0.8f;
            }
            x += knock_.tick(noise_.tick()) * knockEnv_.tick();
            out[i] += out_.tick(x, 9000.0f, sr_) * 0.42f * amp_.tick();
        }
    }
private:
    int ms(float x) const { return (int)std::lround(x * sr_ / 1000.0f); }
    float sr_ = 48000.0f, f_ = 0.0f;
    Knobs k_;
    PdOsc osc_[kPartials], osc2_[4];
    PdRamps env_[kPartials], knockEnv_, amp_;
    PdNoise noise_;
    PdBp knock_;
    PdLop out_;
};

// The engine: six voices, summed, Pd's 20 Hz DC cut, times 0.4 (as each hand's patch).
class Piano
{
public:
    static constexpr int kVoices = 6;
    void prepare(float sr) { int seed = 307; for (auto& v : v_) { seed *= 1319; v.prepare(sr, seed); } dc_.set(20.0f, sr); dc_.reset(); }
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
            for (int i = 0; i < m; ++i) out[i] += dc_.tick(buf[i]) * 0.4f;
            out += m; n -= m;
        }
    }
private:
    Voice v_[kVoices];
    PdHip dc_;
};

} // namespace ockm::piano
