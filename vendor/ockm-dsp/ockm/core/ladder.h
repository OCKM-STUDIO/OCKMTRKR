// ockm/core/ladder.h - 24 dB/oct ladder low-pass.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "util.h"

namespace ockm {

// Four zero-delay-feedback one-pole stages in a feedback loop. The loop is solved with a
// linear estimate of the last stage, and the loop input is saturated, which keeps the
// full-resonance peak round and bounded at any setting.
// G is the stage coefficient g/(1+g) (g = tan(pi fc / sr)); k the feedback (0..3.9);
// comp the input make-up, usually 1 + k * something, to keep the bass up as k rises.
class ZdfLadder
{
public:
    void reset() { s1_ = s2_ = s3_ = s4_ = 0.0f; }

    float process(float x, float G, float k, float comp)
    {
        const float G2 = G * G, G4 = G2 * G2;
        const float sigma = G2 * G * s1_ + G2 * s2_ + G * s3_ + s4_;
        const float xin = x * comp;
        const float y4est = (G4 * xin + (1.0f - G) * sigma) / (1.0f + k * G4);
        const float u = fastTanh(xin - k * y4est);
        const float y1 = stage(u, s1_, G);
        const float y2 = stage(y1, s2_, G);
        const float y3 = stage(y2, s3_, G);
        return stage(y3, s4_, G);
    }

private:
    static float stage(float x, float& s, float G)
    {
        const float v = (x - s) * G;
        const float y = v + s;
        s = y + v;
        return y;
    }
    float s1_ = 0.0f, s2_ = 0.0f, s3_ = 0.0f, s4_ = 0.0f;
};

} // namespace ockm
