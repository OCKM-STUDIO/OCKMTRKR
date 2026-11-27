// ockm/core/ramp.h - a value set once per control tick and ramped linearly across it.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once

namespace ockm {

// Set a target every Tick samples with to(); read next() every sample. No zipper steps.
template <int Tick>
struct Ramp
{
    float v = 0.0f, d = 0.0f;
    void to(float target, bool snap) { if (snap) { v = target; d = 0.0f; } else d = (target - v) * (1.0f / Tick); }
    float next() { return v += d; }
};

} // namespace ockm
