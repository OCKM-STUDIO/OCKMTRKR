// ockm/core/pd.h - Pure Data's own filters, exactly, for instruments rebuilt from OCKM GENERATOR v1.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include <cmath>
#include <cstdint>

namespace ockm {

// vline~ exactly, as it works its ramps out: each sample's value from the ramp's start and how far in it is, in double.
// (PdRamps adds a float step each sample, which drifts by a sample or two over a long ramp: fine for an envelope, heard
// when a ramp sets a delay or a pitch.) Up to four ramps chained.
struct PdVline
{
    double y = 0;
    void chain(const float* t, const int* l, int count)
    {
        count = count > 4 ? 4 : count;
        for (int i = 0; i < count; ++i) { tg_[i] = t[i]; len_[i] = l[i]; }
        n_ = count; at_ = 0; k_ = 0; left_ = 0;
        next();
    }
    void to(double t, int n) { tg_[0] = t; len_[0] = n; n_ = 1; at_ = 0; k_ = 0; left_ = 0; next(); }
    float tick()
    {
        if (left_ <= 0 && at_ < n_) next();
        if (left_ > 0)
        {
            ++k_;
            y = from_ + (target_ - from_) * ((double)k_ / (double)len_[at_ - 1]);
            if (--left_ == 0) y = target_;
        }
        return (float)y;
    }
    void reset() { y = 0; n_ = at_ = 0; left_ = 0; }
private:
    void next()
    {
        while (at_ < n_)
        {
            target_ = tg_[at_]; const int n = len_[at_]; ++at_;
            if (n <= 0) { y = target_; continue; }
            from_ = y; k_ = 0; left_ = n;
            break;
        }
    }
    double tg_[4] = {}, target_ = 0, from_ = 0;
    int len_[4] = {}, n_ = 0, at_ = 0, k_ = 0, left_ = 0;
};

// hip~: Pd's one-pole high-pass (coef 1 - 2 pi f / sr, gain (1 + coef) / 2).
struct PdHip
{
    float coef = 1.0f, last = 0.0f;
    void set(float hz, float sr)
    {
        if (hz < 0) hz = 0;
        coef = 1.0f - hz * (2.0f * 3.14159f) / sr;
        coef = coef < 0 ? 0 : coef > 1 ? 1 : coef;
    }
    float tick(float x)
    {
        if (coef >= 1.0f) return x;
        const float n = x + coef * last;
        const float y = 0.5f * (1.0f + coef) * (n - last);
        last = n;
        return y;
    }
    void reset() { last = 0.0f; }
};

// lop~: Pd's one-pole low-pass (coef 2 pi f / sr, at most 1), its cutoff per sample.
struct PdLop
{
    float last = 0.0f;
    float tick(float x, float hz, float sr)
    {
        float c = hz * (2.0f * 3.14159f) / sr;
        c = c < 0 ? 0 : c > 1 ? 1 : c;
        last = c * x + (1.0f - c) * last;
        return last;
    }
    void reset() { last = 0.0f; }
};

// phasor~: Pd's naive ramp 0..1 (it aliases, as the originals did)
struct PdPhasor
{
    double phase = 0.0;
    float tick(float hz, float sr)
    {
        const float y = (float)phase;
        phase += (double)hz / sr;
        phase -= std::floor(phase);
        return y;
    }
};

// osc~: Pd's cosine oscillator, from its 2048-point table with linear interpolation (from phase 0: it starts at 1)
struct PdOsc
{
    double phase = 0.0;
    static const float* table()
    {
        // built once, the first time any thread asks (a function's static: safe with two engines on two threads)
        struct Table
        {
            float t[2049];
            Table()
            {
                for (int i = 0; i <= 2048; ++i) t[i] = (float)std::cos(6.283185307179586 * i / 2048.0);
                t[0] = t[2048] = 1; t[512] = t[1536] = 0; t[1024] = -1;
            }
        };
        static const Table table;
        return table.t;
    }
    float tick(float hz, float sr)
    {
        static const float* t = table();
        const double x = phase * 2048.0;
        const int i = (int)x;
        const float fr = (float)(x - i);
        const float y = t[i] + fr * (t[i + 1] - t[i]);
        phase += (double)hz / sr;
        phase -= std::floor(phase);
        return y;
    }
};

// vcf~: Pd's voltage-controlled band-pass (its classic form: a complex one-pole, the centre frequency per sample from
// the cosine table, Q at the block). tick() gives the band-pass (vcf~'s left outlet).
struct PdVcf
{
    float re = 0, im = 0;
    void reset() { re = im = 0; }
    float tick(float x, float centreHz, float q, float sr)
    {
        static const float* tab = PdOsc::table();
        const float qinv = q > 0 ? 1.0f / q : 0.0f;
        const float ampcorrect = 2.0f - 2.0f / (q + 2.0f);
        float cf = centreHz * 6.28318530718f / sr;
        if (cf < 0) cf = 0;
        const float cfindx = cf * (2048.0f / 6.28318f);
        float r = qinv > 0 ? 1.0f - cf * qinv : 0.0f;
        if (r < 0) r = 0;
        const float oneminusr = 1.0f - r;
        const double whole = std::floor((double)cfindx);
        const int idx = ((int)whole) & 2047;
        const float frac = (float)((double)cfindx - whole);
        const float coefr = r * (tab[idx] + frac * (tab[idx + 1] - tab[idx]));
        const int idx2 = (idx - 512) & 2047;
        const float coefi = r * (tab[idx2] + frac * (tab[idx2 + 1] - tab[idx2]));
        const float re2 = re;
        re = ampcorrect * oneminusr * x + coefr * re2 - coefi * im;
        im = coefi * re2 + coefr * im;
        return re;
    }
};

// noise~: Pd's white noise (its own generator; seed it as you like)
struct PdNoise
{
    int32_t val = 307 * 1319;
    float tick()
    {
        const float y = (float)((val & 0x7fffffff) - 0x40000000) * (float)(1.0 / 0x40000000);
        val = (int32_t)((uint32_t)val * 435898247u + 382842987u);
        return y;
    }
};

// bp~: Pd's two-pole band-pass (its own approximate cosine for the coefficient)
struct PdBp
{
    float c1 = 0, c2 = 0, gain = 0, last = 0, prev = 0;
    void set(float f, float q, float sr)
    {
        if (f < 0.001f) f = 10;
        if (q < 0) q = 0;
        const float omega = f * (2.0f * 3.14159f) / sr;
        float om = q < 0.001f ? 1.0f : omega / q;
        if (om > 1.0f) om = 1.0f;
        const float r = 1.0f - om;
        float qc = 0;
        if (omega >= -(0.5f * 3.14159f) && omega <= 0.5f * 3.14159f) { const float g = omega * omega; qc = ((g * g * g * (-1.0f / 720.0f) + g * g * (1.0f / 24.0f)) - g * 0.5f) + 1; }
        c1 = 2.0f * qc * r; c2 = -r * r; gain = 2 * om * (om + r * omega);
    }
    float tick(float x)
    {
        const float o = x + c1 * last + c2 * prev;
        prev = last; last = o;
        return gain * o;
    }
    void reset() { last = prev = 0; }
};

// mtof: Pd's MIDI note to Hz
inline float pdMtof(float n) { return n <= -1500 ? 0.0f : 8.17579891564f * std::exp(0.0577622650f * (n > 1499 ? 1499 : n)); }

// vline~ as the originals used it: a chain of up to eight ramps, each to a level over a time, one after another,
// starting from wherever it is now. Times in samples (0: a jump).
struct PdRamps
{
    float y = 0.0f;
    int left = 0;
    bool pending = false;     // more segments to come after this one
    void go(float a, int na, float b, int nb) { const float t[2] = {a, b}; const int l[2] = {na, nb}; chain(t, l, 2); }
    void to(float a, int n) { chain(&a, &n, 1); }
    void chain(const float* t, const int* l, int count)
    {
        count = count > 8 ? 8 : count;
        for (int i = 0; i < count; ++i) { tg_[i] = t[i]; len_[i] = l[i]; }
        n_ = count; at_ = 0;
        next();
    }
    float tick()
    {
        if (left > 0) { y += step_; if (--left == 0) { y = target_; } }
        else if (at_ < n_) { next(); if (left > 0) { y += step_; if (--left == 0) y = target_; } }
        pending = at_ < n_;
        return y;
    }
    void reset() { y = 0; left = 0; n_ = at_ = 0; pending = false; }
private:
    void next()
    {
        while (at_ < n_)
        {
            target_ = tg_[at_]; const int n = len_[at_]; ++at_;
            if (n <= 0) { y = target_; continue; }
            step_ = (target_ - y) / (float)n; left = n;
            break;
        }
        pending = at_ < n_;
    }
    float tg_[8] = {}, target_ = 0.0f, step_ = 0.0f;
    int len_[8] = {}, n_ = 0, at_ = 0;
};

// bob~: a Moog-style four-pole ladder as a differential equation (each stage a transistor pair's clipping, the
// cubic x - x^3/3 clipped at +-1), solved by fourth-order Runge-Kutta, oversampled twice, in double precision;
// the output is the last stage. After Miller Puckette's bob~ (Pd's extra/, BSD: see NOTICE.md); written here from
// its equations. Saturation 3, as Pd starts it.
struct PdBob
{
    double s[4] = {0, 0, 0, 0};
    double sat = 3.0;
    void reset() { for (double& v : s) v = 0; }
    float tick(float in, float cutoff, float resonance, float sr)
    {
        const double res = resonance < 0 ? 0 : resonance;
        const double h = 1.0 / (2.0 * sr);
        for (int j = 0; j < 2; ++j) rk4(in, cutoff, res, h);
        return (float)s[3];
    }
private:
    double clip(double v) const
    {
        float x = (float)(v / sat);   // as Pd: the clipped value is a float
        x = x > 1 ? 1 : x < -1 ? -1 : x;
        return sat * (x - (1.0 / 3.0) * x * x * x);
    }
    void deriv(double* d, const double* st, double in, double cutoff, double res) const
    {
        const double k = (double)(float)(2 * 3.14159) * cutoff;
        const double c0 = clip(st[0]), c1 = clip(st[1]), c2 = clip(st[2]);
        d[0] = k * (clip(in - res * st[3]) - c0);
        d[1] = k * (c0 - c1);
        d[2] = k * (c1 - c2);
        d[3] = k * (c2 - clip(st[3]));
    }
    void rk4(double in, double cutoff, double res, double h)
    {
        double d1[4], d2[4], d3[4], d4[4], t[4];
        deriv(d1, s, in, cutoff, res);
        for (int i = 0; i < 4; ++i) t[i] = s[i] + 0.5 * h * d1[i];
        deriv(d2, t, in, cutoff, res);
        for (int i = 0; i < 4; ++i) t[i] = s[i] + 0.5 * h * d2[i];
        deriv(d3, t, in, cutoff, res);
        for (int i = 0; i < 4; ++i) t[i] = s[i] + h * d3[i];
        deriv(d4, t, in, cutoff, res);
        for (int i = 0; i < 4; ++i) s[i] += (1.0 / 6.0) * h * (d1[i] + 2 * d2[i] + 2 * d3[i] + d4[i]);
    }
};

// biquad~: Pd's direct form II biquad, coefficients in Pd's order (fb1 fb2 ff1 ff2 ff3):
// w = x + fb1 w1 + fb2 w2, y = ff1 w + ff2 w1 + ff3 w2. Unstable feedback is zeroed, as Pd does.
struct PdBiquad
{
    float fb1 = 0, fb2 = 0, ff1 = 1, ff2 = 0, ff3 = 0, w1 = 0, w2 = 0;
    void set(float a1, float a2, float b0, float b1, float b2)
    {
        const float disc = a1 * a1 + 4 * a2;
        const bool stable = disc < 0 ? a2 >= -1.0f : (a1 <= 2.0f && a1 >= -2.0f && 1.0f - a1 - a2 >= 0 && 1.0f + a1 - a2 >= 0);
        if (!stable) a1 = a2 = 0.0f;
        fb1 = a1; fb2 = a2; ff1 = b0; ff2 = b1; ff3 = b2;
    }
    float tick(float x)
    {
        const float w = x + fb1 * w1 + fb2 * w2;
        const float y = ff1 * w + ff2 * w1 + ff3 * w2;
        w2 = w1; w1 = w;
        return y;
    }
    void reset() { w1 = w2 = 0; }
};

// line~: a ramp to a target over a time, per sample, from wherever it is (a new target starts a new ramp).
struct PdLine
{
    float y = 0.0f, target = 0.0f, step = 0.0f;
    int left = 0;
    void to(float t, int n)
    {
        target = t;
        if (n <= 0) { y = t; left = 0; return; }
        step = (t - y) / (float)n; left = n;
    }
    void jump(float t) { y = target = t; left = 0; }
    float tick() { if (left > 0) { y += step; if (--left == 0) y = target; } return y; }
    bool moving() const { return left > 0; }
};

// delread4~'s 4-point interpolation, `frac` of the way from b (the sample a whole number of samples ago) to c (the one
// before it); a is the sample after b, d the one before c
inline float pdInterp4(float a, float b, float c, float d, float frac)
{
    const float cminusb = c - b;
    return b + frac * (cminusb - 0.1666667f * (1.0f - frac) * ((d - a - 3.0f * cminusb) * frac + (d + 2.0f * a - 3.0f * b)));
}

} // namespace ockm
