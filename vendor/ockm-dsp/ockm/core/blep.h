// ockm/core/blep.h - band-limited oscillator shapes.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once

namespace ockm {

// PolyBLEP correction for a saw step at phase wrap. t = phase 0..1, dt = phase step per sample.
inline float polyBlep(float t, float dt)
{
    if (t < dt) { const float x = t / dt; return x + x - x * x - 1.0f; }
    if (t > 1.0f - dt) { const float x = (t - 1.0f) / dt; return x * x + x + x + 1.0f; }
    return 0.0f;
}

// Band-limited saw at phase p, -1..1.
inline float blepSaw(float p, float dt) { return 2.0f * p - 1.0f - polyBlep(p, dt); }

// Rounded sine from two parabolas: phase 0..1, output -1..1, starts at 0 going up.
inline float roundSine(float p)
{
    return p < 0.5f ? 16.0f * p * (0.5f - p) : -16.0f * (p - 0.5f) * (1.0f - p);
}

} // namespace ockm
