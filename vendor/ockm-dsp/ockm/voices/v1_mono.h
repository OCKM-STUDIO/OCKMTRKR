// ockm/voices/v1_mono.h - OCKM GENERATOR v1's own bass and lead engines, rebuilt from their Pd patches
// (voices/ockm-mono-*.pd, ockm-lead-*.pd and the cores they share, ockm-mono-core.pd and ockm-lead-core.pd).
//
// Core: a note becomes a pitch (MIDI, gliding into slides: 60 ms on the bass, 90 on the lead), a filter envelope (1,
// then down over the decay; twice as high on an accent; not retriggered by a slide) and a volume (up in 3 ms to 0.6,
// or 1 on an accent; out in 20 ms at the note's end). The lead's core also brings in a 5.5 Hz vibrato on held notes
// (after 350 ms, over 500), lets the filter envelope go at the note's end, and its volume never falls below the
// filter envelope's own (level * env^1.5).
//
// Engines (k1-k4 0..1 as v1's knobs; k4 is always the decay, 60 * 33^k4 ms, the donk's 120 * 12^k4):
//   bass  FmBass (brightness, ratio, env), Reese (cutoff, detune, env amount), Donk (brightness, bounce, hollow),
//         RawBass (cutoff, resonance, wave), PulseBass (cutoff, width, PWM)
//   lead  DxLead (brightness, character, detune), SyncLead (sync, tone, sweep), MiniLead (cutoff, emphasis, contour),
//         SupersawLead (spread, cutoff, drift), RawLead (cutoff, resonance, wave)
// Oscillators as v1's: Pd's naive phasor~ and osc~, its own PolyBLEP saw, square and pulse (voices/ockm-bl*.pd), and
// Pd's bob~ ladder (core/pd.h). Each engine's output then goes through the part's 20 Hz DC cut, as v1's.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "../core/pd.h"
#include <cmath>

namespace ockm::v1mono {

inline float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

// v1's PolyBLEP correction (voices/ockm-bl*.pd), at phase t with dt = f / sr
inline float blep(float t, float dt)
{
    if (t < dt) { const float x = t / dt; return x * 2 - x * x - 1; }
    if (t > 1 - dt) { const float x = (t - 1) / dt; return x * x + 2 * x + 1; }
    return 0;
}
// band-limited saw, square and pulse on Pd's naive phasor
struct BlSaw
{
    PdPhasor ph;
    float tick(float f, float sr) { const float dt = f / sr; const float p = ph.tick(f, sr); return 2 * p - 1 - blep(p, dt); }
};
struct BlSquare
{
    PdPhasor ph;
    float tick(float f, float sr)
    {
        const float dt = f / sr; const float p = ph.tick(f, sr);
        float q = p + 0.5f; q -= std::floor(q);
        return (p < 0.5f ? 1.0f : -1.0f) + blep(p, dt) - blep(q, dt);
    }
};
struct BlPulse
{
    PdPhasor ph;
    float tick(float f, float w, float sr)
    {
        w = w < 0.03f ? 0.03f : w > 0.97f ? 0.97f : w;
        const float dt = f / sr; const float p = ph.tick(f, sr);
        float q = p + 1 - w; q -= (float)(int)q;
        return (p < w ? 1.0f : -1.0f) + blep(p, dt) - blep(q, dt) - (2 * w - 1);
    }
};

// ------------------------------------------------------------------ the cores
class Core
{
public:
    explicit Core(bool lead = false) : lead_(lead) {}
    void prepare(float sr) { sr_ = sr; pitch_.reset(); vol_.reset(); fenv_.reset(); vib_.reset(); vibOsc_.phase = 0; }
    void setDecayMs(float ms) { decay_ = ms; }

    // a note: accent, slide (glide from the note before, no new envelope), held (a sequencer's note: no auto release)
    void note(float n, bool accent, bool slide, bool held)
    {
        level_ = accent ? 1.0f : 0.6f;
        envMul_ = accent ? 2.0f : 1.0f;
        if (slide) pitch_.to(n, ms(lead_ ? 90.0f : 60.0f));
        else
        {
            pitch_.to(n, 0);
            if (lead_) { const float t[3] = {0.0f, 0.0f, 1.0f}; const int l[3] = {0, ms(350), ms(500)}; vib_.chain(t, l, 3); }
        }
        if (held) vol_.to(level_, ms(3));
        else { const float t[3] = {level_, level_, 0.0f}; const int l[3] = {ms(3), ms(75) - ms(3), ms(20)}; vol_.chain(t, l, 3); }
        if (!slide) { const float t[2] = {1.0f, 0.0f}; const int l[2] = {0, ms(decay_)}; fenv_.chain(t, l, 2); }
    }
    void off()
    {
        vol_.to(0.0f, ms(20));
        if (lead_) fenv_.to(0.0f, ms(20));
    }
    // one sample: pitch (MIDI), the filter envelope (x2 on an accent) and the volume
    void tick(float& pitch, float& env, float& vol)
    {
        pitch = pitch_.tick();
        const float e = fenv_.tick();
        env = e * envMul_;
        vol = vol_.tick();
        if (lead_)
        {
            // the vibrato: 0 at the note, then (after 350 ms) up to its depth over 500 ms
            pitch += vib_.tick() * vibOsc_.tick(5.5f, sr_) * 0.2f;
            const float fe = clamp01(e);
            vol = std::fmax(vol, level_ * std::pow(fe, 1.5f));
        }
    }
private:
    int ms(float x) const { return (int)std::lround(x * sr_ / 1000.0f); }
    bool lead_;
    float sr_ = 48000.0f, decay_ = 200.0f, level_ = 0.6f, envMul_ = 1.0f;
    PdRamps pitch_, vol_, fenv_, vib_;
    PdOsc vibOsc_;
};

// ------------------------------------------------------------------ bass engines
struct FmBass   // one sine bending another: punchy, metallic
{
    float k[4] = {0.4f, 0.35f, 0.45f, 0.4f};
    PdOsc mod, car;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float) { mod.phase = car.phase = 0; }
    float tick(float pitch, float env, float vol, float sr)
    {
        const float f = pdMtof(pitch);
        const float mf = f * std::pow(2.0f, (float)(int)(k[1] * 6.99f) / 2 - 1);
        const float idx = env * (8 * k[2]) + 3 * k[0];
        const float c = car.tick(f + mod.tick(mf, sr) * idx * mf, sr);
        return c * vol * 0.9f;
    }
};

struct Reese    // three detuned saws beating: dark and wide
{
    float k[4] = {0.45f, 0.5f, 0.35f, 0.5f};
    PdPhasor a, b, c; PdOsc sub; PdBob bob;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float) { a.phase = b.phase = c.phase = sub.phase = 0; bob.reset(); }
    float tick(float pitch, float env, float vol, float sr)
    {
        const float f = pdMtof(pitch);
        const float d = 0.002f + 0.045f * std::pow(k[1], 1.2f);
        const float x = (a.tick(f, sr) + b.tick(f * (1 + d), sr) + c.tick(f * (1 - d), sr)) * 0.667f - 1;
        float cut = env * (k[2] * 2500) + 40 * std::pow(2.0f, 8 * k[0]);
        cut = cut < 30 ? 30 : cut > 12000 ? 12000 : cut;
        const float y = bob.tick(x, cut, 0.6f, sr) + sub.tick(f, sr) * 0.35f;
        return y * vol * 1.9f;
    }
};

struct Donk     // a hollow tone that bounces down onto each note and rings out (bassline house, garage, M1 organ)
{
    float k[4] = {0.5f, 0.5f, 0.35f, 0.45f};
    PdOsc o1, o2, o3; BlSquare sq; PdLop lop;
    static float decayMs(const float* k) { return 120.0f * std::pow(12.0f, k[3]); }
    void prepare(float) { o1.phase = o2.phase = o3.phase = sq.ph.phase = 0; lop.reset(); }
    float tick(float pitch, float env, float, float sr)   // rings out on its own: no volume
    {
        const float e = clamp01(env);
        const float f = pdMtof(pitch + std::pow(e, 8.0f) * 24 * std::pow(k[1], 0.8f));
        const float br = std::pow(k[0], 0.5f);
        const float x = o1.tick(f, sr) + br * (0.5f * o2.tick(f * 2, sr) + 0.3f * o3.tick(f * 3, sr)) + k[2] * 0.7f * lop.tick(sq.tick(f, sr), 1200.0f, sr);
        return std::tanh(1.4f * x) / std::tanh(1.4f) * std::pow(e, 1.3f) * 0.8f;
    }
};

// MS-20 style: triangle or saw into a screaming resonant filter, driven (the lead's is the same, brighter)
template <int kHip, int kLop, int kOut>   // DC cut Hz, final low-pass Hz, output x100
struct RawVoice
{
    float k[4] = {0.3f, 0.75f, 0.6f, 0.35f};
    PdPhasor tri; BlSaw saw; PdHip hip; PdBob bob; PdLop l1, l2;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float sr) { tri.phase = saw.ph.phase = 0; hip.set((float)kHip, sr); hip.reset(); bob.reset(); l1.reset(); l2.reset(); }
    float tick(float pitch, float env, float vol, float sr)
    {
        const float f = pdMtof(pitch);
        const float p = tri.tick(f, sr);
        const float x = (1 - k[2]) * (4 * std::fabs(p - 0.5f) - 1) + k[2] * saw.tick(f, sr);
        float cut = (env * 5 + 1) * (50 * std::pow(2.0f, 7.5f * k[0]));
        cut = cut < 30 ? 30 : cut > 12000 ? 12000 : cut;
        const float v = bob.tick(std::tanh(1.6f * hip.tick(x)), cut, 0.3f + 4.0f * std::sqrt(k[1]), sr) * (1 + 1.2f * k[1]);
        const float y = std::tanh(2.8f * v) / std::tanh(2.8f);
        return l2.tick(l1.tick(y, (float)kLop, sr), (float)kLop, sr) * vol * (kOut * 0.01f);
    }
};
using RawBass = RawVoice<25, 3200, 115>;

struct PulseBass    // a pulse with PWM and a square sub through a 24 dB filter: the classic 101 bass
{
    float k[4] = {0.35f, 0.35f, 0.3f, 0.45f};
    PdOsc lfo; BlPulse pulse; BlSquare sub; PdHip hip; PdBob bob; PdRamps width, depth;
    bool started = false;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float sr) { lfo.phase = 0; pulse.ph.phase = sub.ph.phase = 0; hip.set(15.0f, sr); hip.reset(); bob.reset(); started = false; sr_ = sr; }
    float tick(float pitch, float env, float vol, float sr)
    {
        const float w = 0.5f - 0.42f * k[1], dp = 0.38f * k[2];
        if (!started) { width.to(w, 0); depth.to(dp, 0); started = true; lastW = w; lastD = dp; }
        if (w != lastW) { width.to(w, (int)std::lround(20 * sr / 1000)); lastW = w; }   // the patch's [line~]s: 20 ms
        if (dp != lastD) { depth.to(dp, (int)std::lround(20 * sr / 1000)); lastD = dp; }
        const float f = pdMtof(pitch);
        const float pw = width.tick() + lfo.tick(0.7f, sr) * depth.tick();
        const float x = hip.tick(pulse.tick(f, pw, sr) - sub.tick(f * 0.5f, sr) * 0.4f);
        float cut = (env * 6 + 1) * (50 * std::pow(2.0f, 8 * k[0]));
        cut = cut < 30 ? 30 : cut > 12000 ? 12000 : cut;
        const float y = bob.tick(x, cut, 1.36f, sr) * 1.5f;
        const float tail = clamp01((k[3] - 0.6f) * 4);
        const float amp = std::fmax(vol, tail * std::pow(clamp01(env), 1.5f));
        return y * amp * 0.75f;
    }
private:
    float lastW = -1, lastD = -1, sr_ = 48000.0f;
};

// ------------------------------------------------------------------ lead engines
struct DxLead       // two-operator FM: electric piano, reed, bell or glass; a stack of three with detune
{
    float k[4] = {0.45f, 0.1f, 0.25f, 0.5f};
    PdOsc mod, c1, c2, c3; PdHip hip;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float sr) { mod.phase = c1.phase = c2.phase = c3.phase = 0; hip.set(20.0f, sr); hip.reset(); }
    float tick(float pitch, float env, float vol, float sr)
    {
        const float f = pdMtof(pitch);
        const float e2 = env < 0 ? 0 : env > 2 ? 2 : env, e1 = e2 > 1 ? 1 : e2;
        const float ratio = k[1] < 0.25f ? 1 : k[1] < 0.5f ? 2 : k[1] < 0.75f ? 3.5f : 7;
        const float mf = f * ratio;
        const float dev = mod.tick(mf, sr) * (e2 * (0.3f + 4 * k[0])) * mf;
        const float up = 1 + 0.035f * std::pow(k[2], 1.2f), wide = std::pow(k[2], 0.6f);
        const float x = (c1.tick(f + dev, sr) + wide * (c2.tick(f * up + dev, sr) + c3.tick(f / up + dev, sr))) / std::sqrt(1 + 2 * wide * wide);
        return hip.tick(x) * e1 * vol * 0.65f;
    }
};

struct SyncLead     // a hard-synced saw sweeping with the envelope: tech house and electro
{
    float k[4] = {0.4f, 0.55f, 0.5f, 0.45f};
    PdPhasor ph; PdLop l1, l2;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float) { ph.phase = 0; l1.reset(); l2.reset(); }
    float tick(float pitch, float env, float vol, float sr)
    {
        const float f = pdMtof(pitch);
        const float ratio = env * (10 * k[2]) + 1 + 8 * std::pow(k[0], 1.2f);
        const float x = std::fmod(ph.tick(f, sr) * ratio, 1.0f) * 2 - 1;
        const float cut = 1200 * std::pow(2.0f, 3.6f * k[1]);
        return l2.tick(l1.tick(x, cut, sr), cut, sr) * (1 + 1.4f * (1 - k[1])) * vol * 0.55f;
    }
};

struct MiniLead     // three oscillators driven into a ladder: big and warm (v1's "mini", shown as analogue)
{
    float k[4] = {0.55f, 0.3f, 0.4f, 0.45f};
    BlSaw s1, s2; BlSquare sq; PdBob bob;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float) { s1.ph.phase = s2.ph.phase = sq.ph.phase = 0; bob.reset(); }
    float tick(float pitch, float env, float vol, float sr)
    {
        const float f = pdMtof(pitch);
        const float pre = std::tanh((s1.tick(f, sr) + s2.tick(f * 1.0035f, sr) + sq.tick(f * 0.5f, sr) * 0.6f) * 0.7f);
        const float e = env > 0 ? env : 0;
        float cut = (e * e * e * (16 * k[2]) + 1) * (60 * std::pow(2.0f, 7.2f * k[0]));
        cut = cut < 30 ? 30 : cut > 9000 ? 9000 : cut;
        const float y = bob.tick(pre, cut, 0.2f + 3.8f * std::pow(k[1], 0.7f), sr) * (1 + 1.2f * k[1]);
        const float open = clamp01((k[0] - 0.85f) / 0.15f);   // all the way up, the raw oscillators come through
        return (y * (1 - open) + pre * 0.5f * open) * vol * 0.95f;
    }
};

struct SupersawLead // seven detuned saws: one saw to a trance stack, a hoover with a long decay
{
    float k[4] = {0.55f, 0.55f, 0.3f, 0.5f};
    BlSaw centre, side[6]; PdOsc drift[6]; PdBob bob; PdLop lop;
    static float decayMs(const float* k) { return 60.0f * std::pow(33.0f, k[3]); }
    void prepare(float) { centre.ph.phase = 0; for (int i = 0; i < 6; ++i) { side[i].ph.phase = 0; drift[i].phase = 0; } bob.reset(); lop.reset(); }
    float tick(float pitch, float env, float vol, float sr)
    {
        static constexpr float kSpread[6] = {-0.05f, -0.031f, -0.015f, 0.015f, 0.031f, 0.05f};
        static constexpr float kRate[6] = {0.07f, 0.12f, 0.17f, 0.27f, 0.32f, 0.37f};
        const float f = pdMtof(pitch);
        const float spr = std::pow(k[0], 0.8f);
        float x = centre.tick(f, sr);
        for (int i = 0; i < 6; ++i)
        {
            const float dr = drift[i].tick(kRate[i], sr) * k[2];
            x += side[i].tick(f * (1 + spr * kSpread[i] + dr * 0.015f), sr) * k[0];
        }
        x *= 1.0f / std::sqrt(1 + 6 * k[0] * k[0]);
        float cut = 150 * std::pow(2.0f, 6 * k[1]) * (1 + 3 * env);
        cut = cut < 60 ? 60 : cut > 14000 ? 14000 : cut;
        return lop.tick(bob.tick(x, cut, 0.5f, sr), 12000.0f, sr) * vol * 0.6f;
    }
};

using RawLead = RawVoice<80, 9000, 80>;

} // namespace ockm::v1mono
