// ockm/voices/fm_drums.h - OCKM FM Kit's sound: eight one-shot FM drums (kick, snare, clap,
// closed and open hat, low and high tom, perc). 2-3 operators with feedback, noise, clap bursts.
// Knows nothing about MIDI: Voice::prepare / trigger(...) / process.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
// From OCKM FM Kit 1.2.1 (MPC-Plugins). Moved here unchanged.
#pragma once
#include "dsp/math.h"     // MPC SDK MIT dsp helpers: see NOTICE.md
#include "dsp/noise.h"
#include <cmath>

namespace ockm {
namespace fmkit {

using namespace mpc::dsp;

enum Drum { kKick = 0, kSnare, kClap, kClosedHat, kOpenHat, kLowTom, kHighTom, kPerc, kNumDrums };
enum Knob { kTune = 0, kDecay, kTone, kLevel, kChar, kKnobsPerDrum };

// ----- one shared sine table (2048 points + a guard point), built once ----------------------
constexpr int kTableSize = 2048;
struct SineTable
{
    float v[kTableSize + 1];
    SineTable() { for (int i = 0; i <= kTableSize; ++i) v[i] = (float)std::sin(6.283185307179586 * i / kTableSize); }
};
inline const SineTable& sineTable() { static const SineTable t; return t; }

// Sine of a phase given in cycles (any value; wrapped here). Linear interpolation.
inline float sine(const float* tab, float phase)
{
    phase -= std::floor(phase);
    const float x = phase * (float)kTableSize;
    int i = (int)x;
    if (i >= kTableSize) i = kTableSize - 1;
    const float f = x - (float)i;
    return tab[i] + f * (tab[i + 1] - tab[i]);
}

// Coefficient for an exponential decay that falls 60 dB in `ms`.
inline float decayCoef(float ms, float sr) { return std::exp(-6.9078f / (0.001f * std::fmax(ms, 0.1f) * sr)); }
// 0..1 knob -> lo..hi on a log scale (so the bottom of the knob isn't cramped).
inline float expMap(float t, float lo, float hi) { return lo * std::pow(hi / lo, clamp(t, 0.0f, 1.0f)); }
// Morph: blend from `a` (0%) through `b` (50%) to `c` (100%).
inline float m3(float a, float b, float c, float x) { return x < 0.5f ? lerp(a, b, 2.0f * x) : lerp(b, c, 2.0f * x - 1.0f); }
inline float hpCoef(float hz, float sr) { return 1.0f - std::exp(-6.2831853f * hz / sr); }

// Per-drum Decay ranges (ms to -60 dB) and pans.
static const float kDecayLo[kNumDrums] = {80, 60, 80, 15, 150, 100, 80, 20};
static const float kDecayHi[kNumDrums] = {1500, 500, 900, 300, 2000, 1200, 1000, 800};
static const float kPan[kNumDrums]     = {0.0f, 0.0f, 0.15f, -0.25f, 0.25f, -0.35f, 0.35f, 0.4f};
// How much of the Drive knob each drum takes: the kick most, the hats least (they turn harsh fast).
static const float kDriveAmt[kNumDrums] = {1.0f, 0.8f, 0.7f, 0.5f, 0.5f, 0.8f, 0.8f, 0.6f};

// Smooth saturation (a tanh look-alike): straight near zero, bends over, flat at +-1 beyond +-3.
inline float sat(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

constexpr float kOff = 3.0e-4f;   // -70 dB: a drum below this is finished and costs nothing

// ----- one drum voice -------------------------------------------------------------------------
struct Voice
{
    Drum type = kKick;
    float sr = 44100.0f;
    const float* tab = nullptr;
    bool active = false;
    float gainL = 0.7f, gainR = 0.7f;   // fixed pan

    float gain = 0.0f;                 // level x velocity
    float amp = 0.0f, ampK = 0.0f;     // main amplitude envelope
    float pEnv = 0.0f, pK = 0.0f;      // pitch envelope
    float mEnv = 0.0f, mK = 0.0f;      // modulator (brightness) envelope
    float nEnv = 0.0f, nK = 0.0f;      // noise / clap-tail envelope
    float inc = 0.0f;                  // carrier base increment (cycles per sample)
    float sweep = 0.0f;                // pitch envelope depth (multiplier - 1)
    float ratio2 = 1.0f, ratio3 = 1.0f;
    float idxBase = 0.0f, idxEnv = 0.0f, idx3 = 0.0f;
    float noiseAmt = 0.0f, dev = 0.0f, body = 1.0f;
    float fbC = 0.0f, fbM = 0.0f;      // feedback (carrier / top modulator wobbling itself), in cycles
    float c1 = 0, c2 = 0, o1 = 0, o2 = 0;   // last two outputs of the carrier and of the top modulator
    float ph1 = 0, ph2 = 0, ph3 = 0;
    float hpA = 0.0f, lp1 = 0.0f, lp2 = 0.0f;   // one-pole high-pass states
    float lpA = 1.0f, lp3 = 0.0f;               // snare: low-pass on the wires (top of the band)
    float sEnv = 0.0f, sK = 0.0f, snapAmt = 0.0f;   // snare: extra burst of noise at the start (the crack)
    int burstsLeft = 0, burstTimer = 0, burstGap = 0;
    float tail = 0.0f, tailK = 0.0f;   // declick: the previous sound fading out over ~1.5 ms
    float lastOut = 0.0f;
    float drvG = 0.0f, drvN = 1.0f, drvMix = 0.0f;   // Drive: input gain, output scale, wet amount (0 = off)
    Xorshift32 rng;

    void prepare(Drum t, float sampleRate, uint32_t seed)
    {
        type = t; sr = sampleRate; tab = sineTable().v;
        rng.reseed(seed);
        equalPowerPan(kPan[t], gainL, gainR);
        tailK = decayCoef(1.5f, sr) ;
        kill(); tail = 0.0f; lastOut = 0.0f;
    }
    // Stop the sound; whatever was playing fades out over ~1.5 ms instead of jumping to zero.
    void kill() { if (active) tail = lastOut; active = false; amp = nEnv = 0.0f; burstsLeft = 0; }
    bool busy() const { return active || std::fabs(tail) > 1.0e-5f; }

    void trigger(float tune, float decay, float tone, float level, float mo, float vel, float drive)
    {
        tail = active ? lastOut : tail;    // retrigger without a click
        active = true;
        const float r = semitonesToRatio(tune);
        const float bright = 0.8f + 0.2f * vel;   // harder hits are a little brighter
        tone *= bright;
        gain = level * (0.32f + 0.68f * vel);
        amp = 1.0f; pEnv = 1.0f; mEnv = 1.0f; nEnv = 0.0f;
        ph1 = ph2 = ph3 = 0.0f; lp1 = lp2 = lp3 = 0.0f; sEnv = 0.0f;
        ampK = decayCoef(expMap(decay, kDecayLo[type], kDecayHi[type]), sr);
        sweep = 0.0f; ratio2 = 1.0f; idxBase = idxEnv = idx3 = 0.0f; noiseAmt = 0.0f; body = 1.0f;
        fbC = fbM = 0.0f; c1 = c2 = o1 = o2 = 0.0f;
        // Drive (0..1, already scaled for this drum): blends in a saturated copy that is boosted by up to
        // 10x (+20 dB) and then scaled back so a full-scale signal stays at full scale. Quiet parts (the
        // body and tail) come up a lot, loud peaks get rounded off: fatter, grittier and louder on
        // average, while peaks move only a few dB. The safety limiter still guards the output.
        drvMix = clamp(2.0f * drive, 0.0f, 1.0f);
        drvG = 1.0f + 9.0f * drive * drive;
        drvN = 1.0f / sat(drvG);
        const float x = clamp(mo, 0.0f, 1.0f);   // Morph 0..1; each drum blends three characters (0 / 50 / 100%)
        switch (type)
        {
            case kKick:      // round sub -> punchy classic -> hard FM boom with a zap
                inc = 48.0f * r / sr;
                sweep = m3(0.3f, 4.0f, 10.0f, x);
                pK = decayCoef(m3(80.0f, 160.0f, 45.0f, x), sr);
                ratio2 = m3(1.0f, 1.0f, 1.5f, x);
                idxBase = tone * m3(0.0f, 0.25f, 0.8f, x); idxEnv = tone * m3(0.6f, 3.0f, 5.0f, x);
                mK = decayCoef(m3(20.0f, 60.0f, 150.0f, x), sr);
                fbC = m3(0.0f, 0.0f, 0.2f, x);
                break;
            case kSnare:     // tight tuned snare -> classic snare -> noisy crack with a metallic ring
                // A snare is a short, pitch-dropping drum "body" plus the rattle of the wires (band-passed
                // noise), which is louder and lasts longer than the body. Decay sets both.
                inc = 180.0f * r / sr;
                sweep = m3(0.6f, 0.8f, 0.5f, x); pK = decayCoef(m3(40.0f, 30.0f, 20.0f, x), sr);
                ratio2 = m3(1.5f, 1.6f, 2.76f, x);
                idxBase = tone * m3(0.2f, 0.4f, 1.2f, x); idxEnv = tone * m3(1.0f, 2.0f, 4.0f, x);
                mK = decayCoef(m3(60.0f, 80.0f, 200.0f, x), sr);
                fbM = m3(0.0f, 0.0f, 0.15f, x);
                ampK = decayCoef(expMap(decay, 40.0f, 250.0f) * m3(1.3f, 1.0f, 0.8f, x), sr);   // body
                body = m3(1.0f, 0.8f, 0.5f, x);
                noiseAmt = m3(1.6f, 2.0f, 2.8f, x); nEnv = 1.0f;                                  // wires
                nK = decayCoef(expMap(decay, 80.0f, 500.0f) * m3(0.8f, 1.0f, 1.3f, x), sr);
                hpA = hpCoef(m3(600.0f, 1200.0f, 2500.0f, x), sr);
                lpA = hpCoef(m3(5000.0f, 9000.0f, 14000.0f, x), sr);
                sEnv = 1.0f; sK = decayCoef(12.0f, sr); snapAmt = m3(0.5f, 1.0f, 1.5f, x);     // crack
                break;
            case kClap:      // one tight snap -> classic three-clap -> wide, lower five-clap
            {
                inc = 1200.0f * m3(1.4f, 1.0f, 0.7f, x) * r / sr;
                dev = inc * (0.6f + 3.4f * tone);                         // Tone: band width
                const int claps = 1 + (int)std::lround(4.0f * x);         // 1..5
                burstGap = (int)(0.001f * m3(5.0f, 11.0f, 22.0f, x) * sr);
                burstTimer = burstGap; burstsLeft = claps - 1;
                mK = decayCoef(m3(30.0f, 30.0f, 45.0f, x), sr);           // each clap
                nK = ampK;                                                 // the tail uses Decay
                noiseAmt = m3(0.3f, 0.8f, 1.0f, x);                        // tail level
                if (burstsLeft == 0) nEnv = 1.0f;
                amp = 0.0f;
                break;
            }
            case kClosedHat:
            case kOpenHat:   // soft glassy shimmer -> classic metal -> trashy, noisy cymbal
                inc = 2400.0f * r / sr;
                ratio2 = m3(2.0f, 2.56f, 3.53f, x);
                ratio3 = ratio2 * m3(1.5f, 1.73f, 2.31f, x);
                idxBase = m3(0.15f, 1.0f, 1.6f, x) * (1.0f + 4.0f * tone);   // 0%: few partials, a tonal ring
                idx3 = m3(0.0f, 1.0f, 1.8f, x) * 3.0f * tone;
                fbM = m3(0.0f, 0.02f, 0.3f, x);                               // 100%: top operator turns to noise
                hpA = hpCoef(m3(4000.0f, 5000.0f, 2500.0f, x), sr);
                ampK = decayCoef(expMap(decay, kDecayLo[type], kDecayHi[type]) * m3(0.8f, 1.0f, 1.6f, x), sr);   // trashy rings on
                break;
            case kLowTom:
            case kHighTom:   // soft round tom -> synth tom with a big bend -> metallic conga / ping
                inc = (type == kLowTom ? 95.0f : 160.0f) * r / sr;
                sweep = m3(0.3f, 2.5f, 0.6f, x); pK = decayCoef(m3(240.0f, 300.0f, 80.0f, x), sr);
                ratio2 = m3(1.0f, 1.0f, 3.5f, x);
                idxBase = tone * m3(0.1f, 0.2f, 0.6f, x); idxEnv = tone * m3(1.0f, 2.0f, 4.0f, x);
                mK = decayCoef(m3(60.0f, 80.0f, 40.0f, x), sr);
                break;
            case kPerc:
            default:         // rim / clave click -> woodblock / cowbell -> long bell / chime
                inc = 800.0f * m3(1.6f, 1.0f, 1.1f, x) * r / sr;
                ratio2 = m3(2.9f, 1.48f, 3.5f, x);
                idxBase = tone * m3(0.6f, 0.5f, 0.2f, x); idxEnv = tone * m3(4.0f, 3.0f, 0.8f, x);
                mK = decayCoef(m3(5.0f, 60.0f, 500.0f, x), sr);
                fbC = m3(0.0f, 0.12f, 0.0f, x);
                ampK = decayCoef(expMap(decay, kDecayLo[type], kDecayHi[type]) * m3(0.4f, 1.0f, 2.5f, x), sr);
                break;
        }
    }

    // One sample (already scaled by level/velocity), including any declick tail.
    inline float process()
    {
        float y = 0.0f;
        if (active)
        {
            switch (type)
            {
                case kKick:
                case kLowTom:
                case kHighTom:
                case kPerc:
                case kSnare:
                {
                    const float i1 = inc * (1.0f + sweep * pEnv);
                    const float o = sine(tab, ph2 + fbM * (o1 + o2));          // modulator (with optional feedback)
                    o2 = o1; o1 = o * 0.5f;
                    const float m = o * (idxBase + idxEnv * mEnv);
                    const float c = sine(tab, ph1 + m + fbC * (c1 + c2));     // carrier (with optional feedback)
                    c2 = c1; c1 = c * 0.5f;
                    y = c * amp;
                    ph1 += i1; ph2 += i1 * ratio2;
                    if (ph1 >= 1.0f) ph1 -= 1.0f;
                    if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                    if (type == kSnare)
                    {
                        const float n = rng.nextBipolar();
                        lp1 += hpA * (n - lp1);                      // high-pass: take away the low rumble
                        lp3 += lpA * ((n - lp1) - lp3);              // low-pass: take the fizz off the top
                        y = y * body + lp3 * noiseAmt * (nEnv + snapAmt * sEnv) * 0.75f;
                        y *= 0.55f;                                  // noise peaks high: sit level with the kick
                        nEnv *= nK; sEnv *= sK;
                    }
                    else if (type == kKick) y *= 1.4f;    // the kick leads the mix
                    pEnv *= pK; mEnv *= mK; amp *= ampK;
                    if (amp < kOff && nEnv < kOff) active = false;
                    break;
                }
                case kClap:
                {
                    // Frequency wobbled by noise: instantaneous pitch = carrier +- dev.
                    ph1 += inc + dev * rng.nextBipolar();
                    ph1 -= std::floor(ph1);
                    const float s = sine(tab, ph1);
                    y = s * (mEnv + noiseAmt * nEnv) * 0.55f;
                    mEnv *= mK; nEnv *= nK;
                    if (burstsLeft > 0 && --burstTimer <= 0)
                    {
                        mEnv = 1.0f; burstTimer = burstGap;
                        if (--burstsLeft == 0) nEnv = 1.0f;   // the tail starts with the last clap
                    }
                    if (burstsLeft == 0 && mEnv < kOff && nEnv < kOff) active = false;
                    break;
                }
                case kClosedHat:
                case kOpenHat:
                default:
                {
                    const float o = sine(tab, ph3 + fbM * (o1 + o2));          // top operator, feeding back on itself
                    o2 = o1; o1 = o * 0.5f;
                    const float m2 = sine(tab, ph2 + o * idx3) * idxBase;
                    const float c = sine(tab, ph1 + m2);
                    ph1 += inc; ph2 += inc * ratio2; ph3 += inc * ratio3;
                    if (ph1 >= 1.0f) ph1 -= std::floor(ph1);
                    if (ph2 >= 1.0f) ph2 -= std::floor(ph2);
                    if (ph3 >= 1.0f) ph3 -= std::floor(ph3);
                    lp1 += hpA * (c - lp1); const float h1 = c - lp1;     // two gentle high-passes
                    lp2 += hpA * (h1 - lp2); const float h2 = h1 - lp2;
                    y = h2 * amp * 1.3f;
                    amp *= ampK;
                    if (amp < kOff) active = false;
                    break;
                }
            }
            if (drvMix > 0.0f) y += drvMix * (sat(y * drvG) * drvN - y);
            y *= 0.5f * gain;   // one drum peaks near -6 dBFS before panning
        }
        y += tail;
        tail *= tailK;
        if (std::fabs(tail) < 1.0e-6f) tail = 0.0f;
        lastOut = y;
        return y;
    }
};

// Safety limiter: untouched below 0.75 (-2.5 dBFS), then bends smoothly towards 1.0 and never gets there.
inline float limit(float x)
{
    const float T = 0.75f;
    const float a = std::fabs(x);
    if (a <= T) return x;
    const float e = (a - T) / (1.0f - T);
    const float y = T + (1.0f - T) * e / (1.0f + e);
    return x < 0.0f ? -y : y;
}

} // namespace fmkit
} // namespace ockm
