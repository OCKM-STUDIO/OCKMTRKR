// ockm/voices/bss_bass.h - OCKM BSS's sound: a warm, round, soft bass voice.
// Rounded-sine core + sub + PolyBLEP saw -> drive -> 24 dB ladder -> growl lift -> tone -> amp.
// Swarm (0 off, as the plugin has it): six more saws, detuned either side of the note. Their sum joins the mix
// (thicker); their left-right difference is a side signal through a second ladder, its lows cut and its top darkened, so the swarm is wide in the low-mids
// and the bass stays one centred note. render() is mono (the side left out); renderStereo() gives both. At Swarm 0
// none of it runs: the voice is the plugin's, sample for sample (tests/test_bss_swarm.cpp).
// Cutoff and Decay "zones" cover kick-to-growl (see OCKM BSS's SPEC.md, section 3a).
// Knows nothing about MIDI: noteOn / noteOff / setKnobs / render.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
// From OCKM BSS 1.2 (MPC-Plugins). Moved here unchanged, built on ockm/core.
#pragma once
#include "dsp/biquad.h"   // MPC SDK MIT dsp helpers: see NOTICE.md
#include "../core/util.h"
#include "../core/ramp.h"
#include "../core/blep.h"
#include "../core/ladder.h"
#include <cmath>
#include <cstring>

namespace ockm {
namespace bss {

using namespace mpc::dsp;
using ockm::mulForMs;
using ockm::polyBlep;
using ockm::roundSine;

// Mappings from normalised knob travel (0..1) to the real quantity.
inline float cutoffHz(float n)  { return 40.0f * std::pow(100.0f, n); }    // 40 Hz .. 4 kHz
inline float decayMs(float n)   { return 60.0f * std::pow(50.0f, n); }     // 60 ms .. 3 s
inline float glideMs(float n)   { return n <= 0.0f ? 0.0f : 10.0f * std::pow(50.0f, n); }   // 0 (off), 10 .. 500 ms
inline float attackMs(float n)  { return std::pow(1000.0f, n); }           // 1 ms .. 1 s
inline float releaseMs(float n) { return 5.0f * std::pow(600.0f, n); }     // 5 ms .. 3 s
inline float detuneCents(float n) { return 20.0f * n; }
inline float toneHz(float n)    { return 400.0f * std::pow(40.0f, n); }    // 400 Hz .. 16 kHz

constexpr float kEnvOctaves   = 6.0f;    // Env Amount 100 %: the envelope opens 6 octaves
constexpr float kVelOctaves   = 3.0f;    // Vel>Filter 100 %: velocity 1 is 3 octaves darker
constexpr float kKeyTrack     = 0.5f;    // filter follows 0.5 octave per octave played, from C1
constexpr float kThumpSemis   = 24.0f;   // pitch drop at Decay 0: two octaves
constexpr float kThumpMs      = 12.0f;   // pitch drop time constant (gone in about 40 ms)
constexpr float kGrowlSaw     = 0.7f;    // growl zone at Cutoff 100 %: +70 % saw,
constexpr float kGrowlHeat    = 4.0f;    //   the filter driven up to 5x harder (saturates
                                         //   before the filter: thick low-mids, no fizz)
constexpr float kGrowlBody    = 1.0f;    //   and a low-mid lift (+6 dB around kBodyHz): fuller
constexpr float kBodyHz       = 220.0f;
constexpr float kTopKneeHz    = 2500.0f; // the filter (knob + envelope + key) eases off above here
constexpr float kTopMaxHz     = 6000.0f; //   and never opens past this
constexpr int   kTick         = 8;       // control-rate interval in samples
constexpr float kOutGain      = 2.2f;    // voice make-up gain (+7 dB): presets peak around -5 dBFS

using Ramp = ockm::Ramp<kTick>;
using Ladder = ockm::ZdfLadder;

// Test hook: the harness turns the zones off to prove they only act where promised.
inline bool gZonesEnabled = true;

// Zone shapes (SPEC 3a). Each returns 0 outside its range.
inline float thumpAmount(float decay) { return gZonesEnabled ? clamp(1.0f - decay * 4.0f, 0.0f, 1.0f) : 0.0f; }
inline float holdAmount(float decay)  { return gZonesEnabled ? clamp((decay - 0.75f) * 4.0f, 0.0f, 1.0f) : 0.0f; }
inline float growlAmount(float cut)   { return gZonesEnabled ? clamp((cut - 0.6f) * 2.5f, 0.0f, 1.0f) : 0.0f; }

// ---------------------------------------------------------------------------
// BassVoice: the sound. Knows nothing about MIDI.
// ---------------------------------------------------------------------------
struct Knobs                       // knob values, normalised 0..1
{
    float cutoff = 0.42f, decay = 0.4f, reso = 0.25f, envAmt = 0.5f;
    float sub = 0.5f, saw = 0.3f, detune = 0.1f, glide = 0.0f;
    float attack = 0.0f, sustain = 0.25f, release = 0.1f, drive = 0.0f, velFilt = 0.3f, tone = 0.3f;
    float swarm = 0.0f;
};

constexpr int kSwarmSaws = 6;
// each extra saw's detune (cents at Swarm 100 %) and side (+1 left, -1 right); the starting phases are fixed and spread,
// so a note starts the same every time without the saws all lined up
constexpr float kSwarmCents[kSwarmSaws] = {-31.0f, -18.0f, -7.0f, 8.0f, 19.0f, 33.0f};
constexpr float kSwarmSide[kSwarmSaws] = {1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f};
constexpr float kSwarmPhase[kSwarmSaws] = {0.13f, 0.41f, 0.77f, 0.29f, 0.58f, 0.91f};
constexpr float kSwarmSideLowHz = 150.0f;   // below this the side is cut: the low end stays mono
constexpr float kSwarmSideHighHz = 2500.0f; // above this the side is darkened: wide, top end left centred (a wide top sounded torn)
constexpr float kSwarmSideGain = 0.55f;     // the side under the middle (about -5 dB from where it was first set)

class BassVoice
{
public:
    void prepare(double sampleRate)
    {
        sr_ = (float)sampleRate;
        smooth_ = 1.0f - std::exp(-(float)kTick / (0.015f * sr_));       // 15 ms knob smoothing
        fenvAttack_ = 1.0f - std::exp(-(float)kTick / (0.00068f * sr_)); // ~1 ms filter env attack
        thumpMul_ = std::exp(-(float)kTick / (kThumpMs * 0.001f * sr_));
        bodyBand_.setCoeffs(BiquadCoeffs::bandpass(sampleRate, kBodyHz, 0.7f));
        sideHp1_.setCoeffs(BiquadCoeffs::highpass(sampleRate, kSwarmSideLowHz)); sideHp2_.setCoeffs(BiquadCoeffs::highpass(sampleRate, kSwarmSideLowHz));
        sideTopA_ = 1.0f - std::exp(-2.0f * kPi * kSwarmSideHighHz / sr_);
        reset();
    }

    void reset()
    {
        filter_.reset(); tone1_ = 0.0f; bodyBand_.reset();
        gate_ = false; stage_ = kIdle; amp_ = 0.0f;
        fenv_ = 0.0f; fenvRising_ = false; drop_ = 0.0f;
        pitch_ = pitchTarget_ = 36.0f;
        phase_ = sawPhase_ = 0.0f; subFlip_ = 0.0f;
        ctr_ = 0; first_ = true;
        sideFilter_.reset(); sideTone_ = 0.0f; sideTop_ = 0.0f; sideHp1_.reset(); sideHp2_.reset();
        for (int k = 0; k < kSwarmSaws; ++k) { swPhase_[k] = kSwarmPhase[k]; swRatio_[k] = 1.0f; }
    }

    // Once per block: the knob targets (smoothed here at control rate).
    void setKnobs(const Knobs& k)
    {
        t_ = k;
        if (first_) { s_ = k; first_ = false; }
        const float gms = glideMs(k.glide);
        glideCoef_ = gms <= 0.0f ? 1.0f : 1.0f - mulForMs(gms, sr_, (float)kTick);
        attackCoef_ = 1.0f - std::exp(-1.47f / std::fmax(1.0f, attackMs(k.attack) * 0.001f * sr_));
        releaseMul_ = mulForMs(releaseMs(k.release), sr_);
    }

    bool glideOn() const { return t_.glide > 0.0f; }
    bool active() const { return stage_ != kIdle; }

    // A fresh note: jump to the pitch, re-pluck both envelopes, thump if Decay is short.
    void trigger(int note, int vel)
    {
        pitch_ = pitchTarget_ = (float)note;
        setVelocity(vel);
        if (amp_ < 0.02f)                                                     // from (near) silence:
        {
            phase_ = 0.0f; sawPhase_ = 0.0f; subFlip_ = 0.0f;                 // clean, repeatable start
            for (int k = 0; k < kSwarmSaws; ++k) swPhase_[k] = kSwarmPhase[k];
            s_ = t_;                                                          // knobs moved while silent apply at once
            snap_ = true;                                                     // no pitch/cutoff ramp from the last note
        }
        drop_ = kThumpSemis * thumpAmount(s_.decay);
        gate_ = true; stage_ = kAttack;
        fenvRising_ = true;
        ctr_ = 0;                                                             // tick now: no stale coefficients
    }

    // Overlapping note with Glide on: glide there, keep the envelopes running.
    // The amp level keeps the first note's velocity (no jump mid-note); the filter follows the new one.
    void glideTo(int note, int vel) { pitchTarget_ = (float)note; vel01_ = clamp((float)(vel - 1) / 126.0f, 0.0f, 1.0f); }

    void release() { gate_ = false; if (stage_ != kIdle) stage_ = kRelease; }

    void render(float* out, int n) { renderStereo(out, nullptr, n); }
    // mid into out, and (with side) the swarm's side into side: left = mid + side, right = mid - side
    void renderStereo(float* out, float* side, int n)
    {
        if (stage_ == kIdle) return;
        for (int i = 0; i < n; ++i)
        {
            if (ctr_-- <= 0) { tick(); ctr_ = kTick - 1; }

            // Envelope (per sample, so attacks and releases stay click-free).
            switch (stage_)
            {
                case kAttack:
                    amp_ += attackCoef_ * (1.3f - amp_);
                    if (amp_ >= 1.0f) { amp_ = 1.0f; stage_ = kDecaySus; }
                    break;
                case kDecaySus:
                    amp_ = sus_ + (amp_ - sus_) * ampMul_;
                    break;
                case kRelease:
                    amp_ *= releaseMul_;
                    if (amp_ < 1.0e-4f) { amp_ = 0.0f; stage_ = kIdle; filter_.reset(); tone1_ = 0.0f; bodyBand_.reset(); sideFilter_.reset(); sideTone_ = 0.0f; sideTop_ = 0.0f; sideHp1_.reset(); sideHp2_.reset(); return; }   // -80 dB: done
                    break;
                default: break;
            }

            // Oscillators.
            const float inc = inc_.next();
            phase_ += inc;
            if (phase_ >= 1.0f) { phase_ -= 1.0f; subFlip_ = subFlip_ > 0.0f ? 0.0f : 0.5f; }
            const float sawInc = inc * detuneRatio_;
            sawPhase_ += sawInc;
            if (sawPhase_ >= 1.0f) sawPhase_ -= 1.0f;
            const float core = roundSine(phase_);
            const float sub = roundSine(0.5f * phase_ + subFlip_);
            const float saw = 2.0f * sawPhase_ - 1.0f - polyBlep(sawPhase_, sawInc);
            float mix = core + subLvl_.next() * sub + sawLvl_.next() * saw;
            float sideIn = 0.0f;
            if (swOn_)   // the swarm: its sum thickens the mix, its difference is the side
            {
                const float g = swLvl_.next();
                float sum = 0.0f;
                for (int k = 0; k < kSwarmSaws; ++k)
                {
                    const float si = inc * swRatio_[k];
                    swPhase_[k] += si;
                    if (swPhase_[k] >= 1.0f) swPhase_[k] -= 1.0f;
                    const float sv = 2.0f * swPhase_[k] - 1.0f - polyBlep(swPhase_[k], si);
                    sum += sv; sideIn += kSwarmSide[k] * sv;
                }
                mix += g * sum;
                sideIn *= g;
            }

            // Drive (before the filter, so the filter smooths what it adds), filter, lift, tone, amp.
            const float dMix = driveMix_.next(), dPre = drivePre_.next(), dNorm = driveNorm_.next();
            if (dMix > 0.0f) mix += dMix * (fastTanh(mix * dPre) * dNorm - mix);
            Gs_ += 0.35f * (G_.next() - Gs_);                                 // rounds the ramp's corners
            float y = filter_.process(mix, Gs_, k_.next(), comp_.next()) * heatOut_.next();
            y += body_.next() * bodyBand_.process(y);                         // low-mid lift (growl)
            const float ta = toneA_.next();
            tone1_ += ta * (y - tone1_);                                     // Tone: 6 dB/oct darkening
            y = tone1_;
            out[i] += y * amp_ * velGain_ * kOutGain;
            if (swOn_)
            {
                // the side: the same filter settings (no drive or lift), the same tone, its lows cut
                float sy = sideFilter_.process(sideIn, Gs_, k_.v, comp_.v) * heatOut_.v;
                sideTone_ += ta * (sy - sideTone_);
                const float hi = sideHp2_.process(sideHp1_.process(sideTone_));   // 24 dB/oct under kSwarmSideLowHz
                sideTop_ += sideTopA_ * (hi - sideTop_);                             // 6 dB/oct over kSwarmSideHighHz
                if (side) side[i] += sideTop_ * kSwarmSideGain * amp_ * velGain_ * kOutGain;
            }
        }
    }

private:
    enum Stage { kIdle, kAttack, kDecaySus, kRelease };

    void setVelocity(int vel)
    {
        const float v = clamp((float)(vel - 1) / 126.0f, 0.0f, 1.0f);
        vel01_ = v;
        velGain_ = 0.5f + 0.5f * v;                                          // velocity 1 = -6 dB
    }

    // Control rate: smoothing, zones, coefficients. Sets per-sample ramps for the next kTick samples.
    void tick()
    {
        s_.cutoff  += smooth_ * (t_.cutoff - s_.cutoff);
        s_.decay   += smooth_ * (t_.decay - s_.decay);
        s_.reso    += smooth_ * (t_.reso - s_.reso);
        s_.envAmt  += smooth_ * (t_.envAmt - s_.envAmt);
        s_.sub     += smooth_ * (t_.sub - s_.sub);
        s_.saw     += smooth_ * (t_.saw - s_.saw);
        s_.detune  += smooth_ * (t_.detune - s_.detune);
        s_.swarm   += smooth_ * (t_.swarm - s_.swarm);
        s_.sustain += smooth_ * (t_.sustain - s_.sustain);
        s_.drive   += smooth_ * (t_.drive - s_.drive);
        s_.velFilt += smooth_ * (t_.velFilt - s_.velFilt);
        s_.tone    += smooth_ * (t_.tone - s_.tone);

        // Zones (SPEC 3a): offsets on top of the knobs, never overwrites.
        const float thump = thumpAmount(s_.decay), hold = holdAmount(s_.decay), growl = growlAmount(s_.cutoff);
        float sus = s_.sustain * (1.0f - thump);
        sus += (1.0f - sus) * hold;
        sus_ = sus;
        const float sawLvl = clamp(s_.saw + kGrowlSaw * growl, 0.0f, 1.0f);
        const float drive = s_.drive;
        const float reso = s_.reso;
        const float heat = 1.0f + kGrowlHeat * growl;

        // Envelopes at control rate.
        const float dms = decayMs(s_.decay);
        ampMul_ = mulForMs(1.5f * dms, sr_);
        if (fenvRising_) { fenv_ += fenvAttack_ * (1.3f - fenv_); if (fenv_ >= 1.0f) { fenv_ = 1.0f; fenvRising_ = false; } }
        else fenv_ *= mulForMs(dms, sr_, (float)kTick);
        if (fenv_ < 1.0e-6f) fenv_ = 0.0f;

        // Pitch: glide and the thump's pitch drop.
        pitch_ += glideCoef_ * (pitchTarget_ - pitch_);
        drop_ *= thumpMul_;
        if (drop_ < 1.0e-3f) drop_ = 0.0f;
        const float incNext = clamp(440.0f * std::exp2((pitch_ + drop_ - 69.0f) * (1.0f / 12.0f)) / sr_, 0.0f, 0.45f);
        inc_.to(incNext, snap_);
        detuneRatio_ = std::exp2(detuneCents(s_.detune) * (1.0f / 1200.0f));
        swOn_ = t_.swarm > 0.0f || s_.swarm > 1.0e-4f;
        if (swOn_)
        {
            for (int k = 0; k < kSwarmSaws; ++k) swRatio_[k] = std::exp2(kSwarmCents[k] * (0.25f + 0.75f * s_.swarm) * (1.0f / 1200.0f));
            swLvl_.to(0.3f * s_.swarm, snap_);    // (six saws at 0.3: together a little louder than the main saw at full)
        }
        else if (s_.swarm != 0.0f) s_.swarm = 0.0f;

        // Filter cutoff in octaves above 40 Hz.
        const float keyOct = clamp(kKeyTrack * (pitch_ - 36.0f) * (1.0f / 12.0f), -3.0f, 4.0f);
        const float velOct = -kVelOctaves * s_.velFilt * (1.0f - vel01_);
        float oct = std::log2(100.0f) * s_.cutoff + kEnvOctaves * s_.envAmt * fenv_ + keyOct + velOct;
        static const float kKneeOct = std::log2(kTopKneeHz / 40.0f), kRoomOct = std::log2(kTopMaxHz / kTopKneeHz);
        if (oct > kKneeOct) oct = kKneeOct + kRoomOct * std::tanh((oct - kKneeOct) / kRoomOct);   // soft top
        const float fc = clamp(40.0f * std::exp2(oct), 20.0f, 0.45f * sr_);
        const float g = std::tan(kPi * fc / sr_);
        const float Gnext = g / (1.0f + g);
        const bool snap = snap_;
        snap_ = false;
        G_.to(Gnext, snap);
        if (snap) Gs_ = Gnext;
        const float k = 3.9f * reso;
        k_.to(k, snap);

        // Mix (level-compensated, folded into the sub and saw levels and the core via comp) and drive.
        const float sawL = 0.8f * sawLvl;
        const float norm = 1.0f / (1.0f + 0.6f * s_.sub + 0.5f * sawL);
        subLvl_.to(s_.sub, snap);
        sawLvl_.to(sawL, snap);
        comp_.to(0.75f * std::pow(1.0f + k, 0.6f) * norm * heat, snap);
        body_.to(kGrowlBody * growl, snap);
        toneA_.to(1.0f - std::exp(-2.0f * kPi * toneHz(s_.tone) / sr_), snap);
        heatOut_.to(std::pow(heat, -0.65f), snap);                        // level-match the hotter filter
        const float pre = 1.0f + 12.0f * drive * drive;
        drivePre_.to(pre, snap);
        driveMix_.to(clamp(2.0f * drive, 0.0f, 1.0f), snap);
        driveNorm_.to(0.8f / fastTanh(0.8f * pre), snap);
    }

    Ladder filter_;
    Knobs t_, s_;
    float sr_ = 44100.0f, smooth_ = 0.1f, fenvAttack_ = 0.5f, thumpMul_ = 0.9f;
    bool gate_ = false, first_ = true, snap_ = true, fenvRising_ = false;
    Stage stage_ = kIdle;
    float amp_ = 0.0f, sus_ = 0.25f, ampMul_ = 0.999f, attackCoef_ = 1.0f, releaseMul_ = 0.99f;
    float fenv_ = 0.0f, drop_ = 0.0f, glideCoef_ = 1.0f;
    float pitch_ = 36.0f, pitchTarget_ = 36.0f, vel01_ = 1.0f, velGain_ = 1.0f;
    float phase_ = 0.0f, sawPhase_ = 0.0f, subFlip_ = 0.0f, detuneRatio_ = 1.0f;
    Ramp inc_, G_, k_, comp_, heatOut_, body_, toneA_, subLvl_, sawLvl_, drivePre_, driveMix_, driveNorm_;
    // the swarm (none of it runs at Swarm 0)
    bool swOn_ = false;
    float swPhase_[kSwarmSaws] = {}, swRatio_[kSwarmSaws] = {};
    Ramp swLvl_;
    Ladder sideFilter_;
    float sideTone_ = 0.0f, sideTop_ = 0.0f, sideTopA_ = 0.3f;
    Biquad sideHp1_, sideHp2_;
    float tone1_ = 0.0f;
    Biquad bodyBand_;
    float Gs_ = 0.0f;
    int ctr_ = 0;
};

} // namespace bss
} // namespace ockm
