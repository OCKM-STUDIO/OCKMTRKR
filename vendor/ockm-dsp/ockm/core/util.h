// ockm/core/util.h - small time and level helpers shared by every OCKM instrument.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
#pragma once
#include "dsp/math.h"   // the MPC SDK's MIT dsp helpers (clamp, fastTanh): see NOTICE.md
#include <cmath>

namespace ockm {

using mpc::dsp::clamp;
using mpc::dsp::fastTanh;

// Multiplier per step for an envelope that falls to about 2 % (4 time constants) in `ms`.
// `steps` is how many samples one call covers (a control tick).
inline float mulForMs(float ms, float sr, float steps = 1.0f)
{
    return std::exp(-4.0f * steps / std::fmax(1.0f, ms * 0.001f * sr));
}

// Output safety ceiling: transparent up to `knee`, then a soft tanh shoulder `room` high.
// Every OCKM instrument ends with one (knee 0.7 = -3 dBFS). room 0.29 peaks just under 0 dBFS.
inline float softCeiling(float x, float knee = 0.7f, float room = 0.29f)
{
    const float a = std::fabs(x);
    if (a <= knee) return x;
    const float y = knee + room * fastTanh((a - knee) / room);
    return x < 0.0f ? -y : y;
}

} // namespace ockm
