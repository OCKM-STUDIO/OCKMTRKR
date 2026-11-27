// ockm/voices/acid.h - OCKM-03's sound: a lean monophonic acid bass voice.
// One PolyBLEP oscillator (saw/square) -> diode-ladder filter (2x oversampled, tanh rungs)
// with an accent sweep tied to Resonance -> amp -> grit. Knows nothing about MIDI:
// noteOn / slideIn / noteOff / setTargets / render.
// The diode-ladder behaviour follows public circuit notes from the GPL-3 "DW-303" project;
// no code was copied (see OCKM-03's README and this repo's NOTICE.md).
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
// From OCKM-03 v1.6 (MPC-Plugins). Moved here unchanged.
#pragma once
#include "dsp/biquad.h"      // MPC SDK MIT dsp helpers: see NOTICE.md
#include "dsp/onepole.h"
#include "dsp/math.h"
#include "dsp/oscillator.h"
#include <cmath>
#include <cstdint>

namespace ockm {
namespace acid {

using namespace mpc::dsp;

// Mappings from normalised knob travel (0..1) to the real quantity.
inline float cutoffHz(float n)   { return 20.0f * std::pow(400.0f, n); }      // 20 Hz .. 8 kHz (0 = nearly silent)
inline float decayMs(float n)    { return 50.0f * std::pow(50.0f, n); }       // 50 ms .. 2.5 s
inline float slideMs(float n)    { return 10.0f * std::pow(30.0f, n); }       // 10 .. 300 ms
inline float coeffForMs(float ms, float sr) { return 1.0f - std::exp(-1.0f / std::fmax(1.0f, ms * 0.001f * sr)); }
inline float decayPerSample(float ms, float sr) { return std::exp(-1.0f / std::fmax(1.0f, ms * 0.001f * sr)); }

// ---------------------------------------------------------------------------
// Filter (v1.4): diode ladder, modelled on the classic acid bass circuit.
//
//   x -> tanh input pair -> 4 coupled capacitor stages -> x5 output stage -> 78 Hz coupling HP -> y
//          ^                                                                                      |
//          +---- k * (y through a 13 Hz coupling HP) <---------------------------------------------+
//
// Unlike a transistor ladder (where the four stages are buffered from each other), each stage loads its neighbours (a diode ladder), and the bottom stage's
// capacitor is smaller (18/33 of the others). The two coupling high-passes sit inside the
// resonance loop, as in the circuit: they thin the low end and soften resonance when the filter
// is nearly closed. All six states are solved together each sample (zero-delay feedback,
// trapezoidal), so there is no unit delay in the loop; only the input tanh is nonlinear.
// The 6x6 system matrix is inverted at control rate. Runs at 2x the host rate.
// The displayed cutoff is where resonance peaks: the stage conductance is fc / 1.855.
// ---------------------------------------------------------------------------
class DiodeLadder
{
public:
    static constexpr int N = 6;                          // v0..v3 ladder, 4 = output HP, 5 = feedback HP
    static constexpr float kPeakRatio = 1.39f;           // resonant peak / stage conductance (v1.6)
    static constexpr float kOscK = 17.2f;                // loop gain that would self-oscillate (v1.6)
    static constexpr float kMaxK = 0.9f * kOscK;         // Resonance 100: rings hard, never whistles
    static constexpr float kOutGain = 1.0f;              // top stage: unity DC gain (before coupling)

    void reset() { for (float& v : s_) v = 0.0f; prevIn_ = 0.0f; }

    // fc in Hz, res 0..1, osRate = 2 * host rate, drive = input gain (Overdrive, 1..66.6),
    // fullBass = output coupling at 16 Hz instead of 78 Hz. Call at control rate.
    void set(float fc, float res, float osRate, float drive = 1.0f, bool fullBass = false)
    {
        fc = clamp(fc, 20.0f, 0.45f * osRate * 0.5f);
        const float g  = std::tan(kPi * (fc / kPeakRatio) / osRate);      // h * conductance (prewarped)
        const float wo = kPi * (fullBass ? 16.0f : 78.0f) / osRate, wf = kPi * 13.0f / osRate;  // h * coupling corners
        const float c0 = 33.0f / 18.0f;                                    // bottom stage: smaller capacitor
        k_ = kMaxK * res;
        // Level make-up: high resonance thins the passband (as in the original); recover about
        // half of it before the tanh (more squelch) and the rest after the filter.
        pre_  = (1.0f + 0.35f * res) * drive;
        post_ = kPostBase * (1.0f + kPostRes * res);
        // Overdrive level compensation: an overdriven input swamps the resonance's level loss, so
        // the output would rise by about 9 dB (Resonance 0) to 20 dB (Resonance 100). Take most of it back.
        if (drive > 1.0f)
            post_ *= std::pow(10.0f, -(8.7f + 11.5f * std::sqrt(res)) * (1.0f - 1.0f / drive) * (1.0f / 20.0f));
        hg_ = g;
        // Stage-saturation correction: full strength except at the very top of the range, where
        // a single correction step would overshoot.
        corr_ = std::fmin(1.0f, 0.5f / (g * c0));

        // hM: the continuous system v' = M v + b u, scaled by h = T/2.
        float m[N][N] = {};
        m[0][0] = -g * c0; m[0][1] = g * c0;                    // v1.6: the input pair feeds a current
        m[1][0] = g; m[1][1] = -2.0f * g; m[1][2] = g;
        m[2][1] = g; m[2][2] = -2.0f * g; m[2][3] = g;
        m[3][2] = g; m[3][3] = -2.0f * g;
        const float cy[N] = {0, 0, 0, kOutGain, -1.0f, 0};                 // y = 5 v3 - h
        const float cr[N] = {0, 0, 0, kOutGain, -1.0f, -1.0f};             // r = y - f
        for (int j = 0; j < N; ++j) { m[4][j] = wo * cy[j]; m[5][j] = wf * cr[j]; }
        // A = I - hM; invert by Gauss-Jordan (diagonally dominant enough: no pivoting needed).
        float a[N][2 * N];
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j) { a[i][j] = (i == j ? 1.0f : 0.0f) - m[i][j]; a[i][N + j] = (i == j) ? 1.0f : 0.0f; }
        for (int c = 0; c < N; ++c)
        {
            const float inv = 1.0f / a[c][c];
            for (int j = 0; j < 2 * N; ++j) a[c][j] *= inv;
            for (int r = 0; r < N; ++r)
            {
                if (r == c || a[r][c] == 0.0f) continue;
                const float f = a[r][c];
                for (int j = 0; j < 2 * N; ++j) a[r][j] -= f * a[c][j];
            }
        }
        for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) n_[i][j] = a[i][N + j];
        // d = N * (h b), with h b = (g * c0) e0.
        for (int i = 0; i < N; ++i) d_[i] = n_[i][0] * g * c0;
        crd_ = 0.0f;
        for (int j = 0; j < N; ++j) { crd_ += cr[j] * d_[j]; q_[j] = 0.0f; }
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) q_[j] += cr[i] * n_[i][j];   // q = cr * N
        denom_ = 1.0f / (1.0f + k_ * crd_);
        // Flush tiny states here (control rate) so a decaying tail never reaches denormals.
        for (float& v : s_) if (std::fabs(v) < 1.0e-20f) v = 0.0f;
    }

    float process(float in)
    {
        const float mid = 0.5f * (prevIn_ + in);
        prevIn_ = in;
        const float a = tick(mid);
        const float b = tick(in);
        return 0.5f * (a + b) * post_;
    }

private:
    float tick(float x)
    {
        x *= pre_;
        // Linear estimate of the feedback signal, then the saturated input with that feedback.
        float qs = 0.0f;
        for (int j = 0; j < N; ++j) qs += q_[j] * s_[j];
        const float rEst = (qs + crd_ * x) * denom_;
        const float u = fastTanh(x - k_ * rEst);
        float v[N];
        for (int i = 0; i < N; ++i)
        {
            float p = d_[i] * u;
            for (int j = 0; j < N; ++j) p += n_[i][j] * s_[j];
            v[i] = p;
        }
        // v1.6: inner-stage saturation. Each rung passes g*tanh(dv) instead of g*dv (and the top
        // termination g*tanh(v3)); one correction step from the linear prediction.
        const float e0 = v[0] - v[1], e1 = v[1] - v[2], e2 = v[2] - v[3], e3 = v[3];
        const float d0 = fastTanh(e0) - e0, d1 = fastTanh(e1) - e1, d2 = fastTanh(e2) - e2, d3 = fastTanh(e3) - e3;
        const float hc = hg_ * corr_;
        v[0] += hc * kC0 * (-d0);
        v[1] += hc * (d0 - d1);
        v[2] += hc * (d1 - d2);
        v[3] += hc * (d2 - d3);
        for (int i = 0; i < N; ++i) s_[i] = 2.0f * v[i] - s_[i];
        return kOutGain * v[3] - v[4];
    }

    float s_[N] = {}, n_[N][N] = {}, d_[N] = {}, q_[N] = {};
    float k_ = 0.0f, crd_ = 0.0f, denom_ = 1.0f, pre_ = 1.0f, post_ = 1.0f, prevIn_ = 0.0f, hg_ = 0.0f, corr_ = 1.0f;
    static constexpr float kC0 = 33.0f / 18.0f;           // bottom capacitor is 18/33 of the others
public:
    static constexpr float kPostBase = 2.0f, kPostRes = 1.2f;   // level make-up (matched to v1.5 loudness)
};

// ---------------------------------------------------------------------------
// AcidVoice: the sound. Knows nothing about MIDI.
// ---------------------------------------------------------------------------
struct VoiceTargets            // knob values, normalised 0..1
{
    int   wave = 0;
    float cutoff = 0.3f, reso = 0.6f, envMod = 0.5f, decay = 0.35f, accent = 0.5f;
    float slide = 0.2f, drive = 0.0f, tuneSemis = 0.0f;
    float overdrive = 0.0f, muffler = 0.0f; bool fullBass = false;   // v1.6
};

class AcidVoice
{
public:
    void prepare(double sampleRate)
    {
        sr_ = (float)sampleRate;
        osc_.setSampleRate(sampleRate);
        attackNormal_ = coeffForMs(3.0f, sr_);                   // v1.6: soft attack on normal notes
        attackAccent_ = coeffForMs(accentMs_, sr_);              // accents start sharply (0.5 ms, as the plugin)
        releaseCoef_ = coeffForMs(8.0f, sr_);
        ampDecay_ = decayPerSample(3000.0f, sr_);
        capDrain_ = decayPerSample(100.0f, sr_);                 // accent sweep capacitor drains over ~100 ms
        capDrain16_ = std::pow(capDrain_, 16.0f);
        rampCoef_ = coeffForMs(10.0f, sr_);
        reset();
    }

    // How fast an accented note starts, in ms (the plugin's 0.5: sharp enough to click a little on a square; the OCKM-03
    // app softens it). Keeps across prepare.
    void setAccentAttackMs(float ms) { accentMs_ = ms < 0.1f ? 0.1f : ms; if (sr_ > 0.0f) attackAccent_ = coeffForMs(accentMs_, sr_); }

    void reset()
    {
        filter_.reset();
        gate_ = false; gateLevel_ = 0.0f; amp_ = 0.0f; fenv_ = 0.0f;
        sweepCap_ = 0.0f; accented_ = false;
        pitch_ = pitchTarget_ = 36.0f;
        ctrl_ = 0;
        first_ = true;
    }

    // Called once per block with the knob values.
    void setTargets(const VoiceTargets& t)
    {
        t_ = t;
        osc_.setWave(t.wave == 0 ? Wave::Saw : Wave::Square);
        osc_.setPulseWidth(0.46f);                               // slightly narrow: hollow, reedy square
        dcFix_ = t.wave == 0 ? 0.0f : -(2.0f * 0.46f - 1.0f);    // square averages 2*pw-1; cancel it
        decayNormal_ = decayPerSample(decayMs(t.decay), sr_);
        // Accented notes decay shorter (snappier), but still follow Decay: 50 ms .. about 0.9 s.
        const float dms = decayMs(t.decay);
        decayAccent_ = decayPerSample(std::fmin(dms, 0.3f * dms + 120.0f), sr_);
        slideCoef_ = coeffForMs(slideMs(t.slide), sr_);
        if (first_) { cut_ = t.cutoff; res_ = t.reso; env_ = t.envMod; acc_ = t.accent; drv_ = t.drive; od_ = t.overdrive; mf_ = t.muffler; first_ = false; }
    }

    // pitch = MIDI note, accent = this note is accented, slide = glide without retrigger.
    void noteOn(int pitch, bool accent, bool slide)
    {
        pitchTarget_ = (float)pitch;
        accented_ = accent;
        if (slide && gate_) return;                              // legato: glide, keep envelopes
        pitch_ = pitchTarget_;                                   // fresh note: jump, retrigger
        gate_ = true;
        gateLevel_ = 1.0f;
        fenv_ = 1.0f;
        ctrl_ = 0;
    }

    // v1.2 Mutate "slide in": glide from the previous pitch WITHOUT re-plucking the filter,
    // even if the previous note has already been released (the amp re-opens).
    void slideIn(int pitch, bool accent)
    {
        if (gate_) { noteOn(pitch, accent, true); return; }      // still held: a normal slide
        pitchTarget_ = (float)pitch;
        accented_ = accent;
        gate_ = true;
        gateLevel_ = 1.0f;                                       // amp re-opens; fenv_ keeps going
    }

    void noteOff() { gate_ = false; }

    // Adds the voice into out[0..n).
    void render(float* out, int n)
    {
        if (!gate_ && amp_ == 0.0f)
        {
            // Silent: skip the DSP, but let the accent sweep capacitor keep draining.
            sweepCap_ *= std::pow(capDrain_, (float)n);
            if (sweepCap_ < 1.0e-4f) sweepCap_ = 0.0f;
            return;
        }
        const float fdec = accented_ ? decayAccent_ : decayNormal_;
        const float osRate = 2.0f * sr_;
        for (int i = 0; i < n; ++i)
        {
            if ((ctrl_++ & 15) == 0)
            {
                // Control rate (every 16 samples): smooth the knobs, then pitch and cutoff.
                const float r = rampCoef_ * 16.0f > 1.0f ? 1.0f : rampCoef_ * 16.0f;
                cut_ += r * (t_.cutoff - cut_); res_ += r * (t_.reso - res_);
                env_ += r * (t_.envMod - env_); acc_ += r * (t_.accent - acc_);
                drv_ += r * (t_.drive - drv_);
                od_ += r * (t_.overdrive - od_); mf_ += r * (t_.muffler - mf_);

                osc_.setFrequency(midiToHz(pitch_ + t_.tuneSemis));
                // Accent voltage: follows the envelope while the note is accented (v1.4).
                const float accV = accented_ ? acc_ * fenv_ : 0.0f;
                // Accent sweep: the voltage charges a capacitor through a diode (charge only;
                // 32 ms at Resonance 0 .. 50 ms at 100), which drains over about 100 ms. Resonance
                // blends from the direct voltage (a quick blip) to the capacitor (a late swell that
                // builds over a run of accents). The capacitor can never exceed the direct voltage,
                // so a stream of accents (an arp) cannot pin the filter open.
                if (accV > sweepCap_) sweepCap_ += (1.0f - std::exp(-16.0f / ((0.032f + 0.018f * res_) * sr_))) * (accV - sweepCap_);
                else                  sweepCap_ *= capDrain16_;
                const float sweep = accV + res_ * (sweepCap_ - accV);
                // Env Mod (v1.4): the envelope rests below the cutoff reference, so more Env Mod
                // also lowers the resting cutoff (down 30 % of the sweep, up 70 %).
                const float octaves = env_ * kEnvOctaves * (fenv_ - kEnvRest) + kAccentOctaves * sweep;
                // Key tracking: the cutoff follows half the pitch distance from C1 (MIDI 36), so
                // higher and octave-jumped notes stay as bright as the rest.
                const float keyOct = kKeyTrack * (pitch_ + t_.tuneSemis - 36.0f) * (1.0f / 12.0f);
                filter_.set(cutoffHz(cut_) * std::pow(2.0f, clamp(octaves, -3.0f, 9.0f) + clamp(keyOct, -3.0f, 4.0f)), res_, osRate,
                            1.0f + 65.6f * od_ * od_, t_.fullBass);           // v1.6 Overdrive: x1 .. x66.6 into the filter
                // Muffler (v1.6): soft clip after the amp; the threshold falls 0.5 -> 0.1, fully mixed by 25 %.
                mfMix_ = clamp(4.0f * mf_, 0.0f, 1.0f);
                mfThr_ = 0.5f - 0.4f * mf_; mfInv_ = 1.0f / mfThr_;
                mfGain_ = 1.0f + 1.2f * mf_;
                // Progressive drive: gain into the clipper grows with the square of the knob,
                // so the whole travel is usable (it used to be fully saturated by 25 %).
                drivePre_ = 1.0f + 11.0f * drv_ * drv_;
                driveMix_ = clamp(drv_ * 2.0f, 0.0f, 1.0f);
                driveNorm_ = 0.5f / fastTanh(0.5f * drivePre_);
                // Accent punch (v1.4): extra level above a threshold, dying away with the accent
                // voltage, so it is a hit at the start (up to +8 dB), not a louder note.
                ampBoost_ = 1.0f + 1.6f * std::fmax(accV - 0.1f, 0.0f) * (1.0f / 0.9f);
            }

            pitch_ += slideCoef_ * (pitchTarget_ - pitch_);      // exponential glide in semitones
            fenv_ *= fdec;

            float target;
            if (gate_) { gateLevel_ *= ampDecay_; target = gateLevel_ * ampBoost_; amp_ += (accented_ ? attackAccent_ : attackNormal_) * (target - amp_); }
            else
            {
                amp_ -= releaseCoef_ * amp_;
                if (amp_ < 1.0e-5f) { amp_ = 0.0f; filter_.reset(); n = i + 1; }   // tail done: end cleanly
            }
            if (fenv_ < 1.0e-6f) fenv_ = 0.0f;

            // dcFix_ cancels the narrow square's DC offset, which would otherwise leak through a closed filter.
            float x = filter_.process((osc_.process() + dcFix_) * 0.8f) * amp_;
            if (mfMix_ > 0.0f) x = (x + mfMix_ * (mfThr_ * fastTanh(x * mfInv_) - x)) * mfGain_;
            float y = x;
            if (driveMix_ > 0.0f)
                y = x + driveMix_ * (fastTanh(x * drivePre_) * driveNorm_ - x);
            out[i] += y;
        }
    }

private:
    static constexpr float kEnvOctaves = 5.5f;   // Env Mod at 100 %: the envelope sweeps 5.5 octaves
    static constexpr float kEnvRest = 0.3f;      // envelope rest level below the cutoff reference (v1.4)
    static constexpr float kAccentOctaves = 3.0f; // accent sweep at Accent 100 (v1.4)
    static constexpr float kKeyTrack = 0.5f;     // filter key tracking: 0.5 octave per octave played
    PolyBlepOsc osc_;
    DiodeLadder filter_;
    VoiceTargets t_;
    float sr_ = 44100.0f;
    bool gate_ = false, accented_ = false, first_ = true;
    float gateLevel_ = 0.0f, amp_ = 0.0f, fenv_ = 0.0f, sweepCap_ = 0.0f;
    float pitch_ = 36.0f, pitchTarget_ = 36.0f;
    float attackNormal_ = 1.0f, attackAccent_ = 1.0f, releaseCoef_ = 1.0f, ampDecay_ = 1.0f, rampCoef_ = 1.0f;
    float decayNormal_ = 0.999f, decayAccent_ = 0.999f, slideCoef_ = 1.0f, capDrain_ = 0.999f, capDrain16_ = 0.99f;
    float cut_ = 0.3f, res_ = 0.6f, env_ = 0.5f, acc_ = 0.5f, drv_ = 0.0f;
    float drivePre_ = 1.0f, driveMix_ = 0.0f, driveNorm_ = 1.0f, ampBoost_ = 1.0f, dcFix_ = 0.0f;
    float od_ = 0.0f, mf_ = 0.0f, mfMix_ = 0.0f, mfThr_ = 0.5f, mfInv_ = 2.0f, mfGain_ = 1.0f;   // v1.6
    int ctrl_ = 0;
    float accentMs_ = 0.5f;
};

} // namespace acid
} // namespace ockm
