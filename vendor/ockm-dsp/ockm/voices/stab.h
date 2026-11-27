// ockm/voices/stab.h - the chord stab: OCKM GENERATOR v1's chord engine 0 (voices/ockm-chord-stab.pd), rebuilt.
// Four voices, each four free-running saws (Pd's phasor~, so they alias as the original did) detuned around the note,
// through two one-pole low-passes whose cutoff an envelope sweeps up from the brightness; an attack / decay amplitude
// envelope. Attack 0 is the dub techno stab; up, a pad. A voice given note 0 keeps what it was playing, as in Pd.
// Knobs 0..1 as v1's k1-k4: brightness, detune, attack, length. Detune, attack and length take effect at the next
// note; brightness and the detune's level make-up at once (as the Pd patch's hot and cold inlets did).
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../core/pd.h"
#include <cmath>

namespace ockm::stab {

struct Knobs { float brightness = 0.45f, detune = 0.5f, attack = 0.0f, length = 0.32f; };

class Voice
{
public:
    void prepare(float sr) { sr_ = sr; reset(); }
    void reset() { amp_.reset(); filt_.reset(); lop1_.reset(); lop2_.reset(); for (auto& p : osc_) p.phase = 0.0; }
    void set(const Knobs& k) { k_ = k; }

    // a hit: note (MIDI, under 1 ignored) and strength (0..1)
    void hit(float note, float strength)
    {
        if (note < 1) return;
        const float f = pdMtof(note);
        const float x = k_.detune;
        const float d = 0.008f * x + 0.035f * x * x * x;
        freq_[0] = f * (1 - d); freq_[1] = f * (1 - 0.4f * d); freq_[2] = f * (1 + 0.4f * d); freq_[3] = f * (1 + d);
        const float att = 2.0f + 1200.0f * std::pow(k_.attack, 2.2f);
        const float dec = 40.0f + 3000.0f * k_.length * k_.length;
        const int na = ms(att), nd = ms(dec);
        amp_.go(strength, na, 0.0f, nd);
        filt_.go(0.3f + 0.7f * strength * strength, na, 0.0f, nd);
    }
    void off() { amp_.to(0.0f, ms(30)); }   // the next chord, or stop: 30 ms out
    bool busy() const { return amp_.y > 1e-7f || amp_.left > 0 || amp_.pending; }

    // adds n samples into out
    void process(float* out, int n)
    {
        const float gain = 1.0f + 0.7f * std::pow(k_.detune, 2.5f);
        const float tone = 150.0f * std::pow(2.0f, 6.0f * k_.brightness);
        for (int i = 0; i < n; ++i)
        {
            const float saw = (osc_[0].tick(freq_[0], sr_) + osc_[1].tick(freq_[1], sr_) + osc_[2].tick(freq_[2], sr_) + osc_[3].tick(freq_[3], sr_)) * 0.5f - 1.0f;
            float cut = filt_.tick() * 2200.0f + tone;   // the patch's [+~ 600] has the brightness in its right inlet: it replaces the 600
            cut = cut < 40 ? 40 : cut > 15000 ? 15000 : cut;
            const float y = lop2_.tick(lop1_.tick(saw * gain, cut, sr_), cut, sr_);
            out[i] += y * amp_.tick();
        }
    }

private:
    int ms(float m) const { return (int)std::lround(m * sr_ / 1000.0f); }
    float sr_ = 48000.0f;
    Knobs k_;
    PdPhasor osc_[4];
    float freq_[4] = {0, 0, 0, 0};
    PdRamps amp_, filt_;
    PdLop lop1_, lop2_;
};

// The engine: four voices, summed, Pd's 20 Hz DC cut, times 0.37 (as the patch).
class Stab
{
public:
    static constexpr int kVoices = 4;
    void prepare(float sr) { for (auto& v : v_) v.prepare(sr); dc_.set(20.0f, sr); dc_.reset(); }
    void set(const Knobs& k) { for (auto& v : v_) v.set(k); }
    void hit(int voice, float note, float strength) { if (voice >= 0 && voice < kVoices) v_[voice].hit(note, strength); }
    void off() { for (auto& v : v_) v.off(); }
    bool busy() const { for (auto& v : v_) if (v.busy()) return true; return false; }
    void process(float* out, int n)
    {
        float buf[64];
        while (n > 0)
        {
            const int m = n < 64 ? n : 64;
            for (int i = 0; i < m; ++i) buf[i] = 0.0f;
            for (auto& v : v_) v.process(buf, m);
            for (int i = 0; i < m; ++i) out[i] += dc_.tick(buf[i]) * 0.37f;
            out += m; n -= m;
        }
    }
private:
    Voice v_[kVoices];
    PdHip dc_;
};

} // namespace ockm::stab
