#pragma once
// A sample's pitch, so ROOT can be the note it really is (an A3 sample has ROOT A-3, and
// writing A-3 plays it as recorded). YIN (de Cheveigné and Kawahara, 2002) on several
// windows across the sound; an answer only when most of them agree. Drums and noise
// have no steady pitch and come back as -1.
#include <algorithm>
#include <cmath>
#include <vector>

namespace tracker {

// The pitch as a MIDI note with cents (57.0 is A3, 57.3 is A3 +30 cents), or -1 if the sound
// has no clear pitch. Stereo interleaved, 48 kHz. Finds 40 Hz to 1.5 kHz.
inline double detectPitch(const std::vector<float>& stereo) {
    constexpr int window = 2048, minLag = 32, maxLag = 1200;   // 1.5 kHz down to 40 Hz
    const int frames = int(stereo.size() / 2);
    if (frames < window + maxLag + 2400) return -1;
    std::vector<float> mono(static_cast<size_t>(frames));
    for (int i = 0; i < frames; i++) mono[size_t(i)] = .5f * (stereo[size_t(i) * 2] + stereo[size_t(i) * 2 + 1]);

    // Windows from just after the attack (50 ms) to near the end, skipping quiet ones.
    const int first = 2400, last = frames - window - maxLag;
    const int count = std::clamp((last - first) / 4800 + 1, 1, 9);
    double loudest = 0;
    std::vector<double> energy(static_cast<size_t>(count));
    for (int w = 0; w < count; w++) {
        const int at = first + (count > 1 ? (last - first) * w / (count - 1) : 0);
        double e = 0; for (int i = 0; i < window; i++) e += double(mono[size_t(at + i)]) * mono[size_t(at + i)];
        energy[size_t(w)] = e; loudest = std::max(loudest, e);
    }
    std::vector<double> notes;
    std::vector<double> d(static_cast<size_t>(maxLag + 1));
    int heard = 0;
    for (int w = 0; w < count; w++) {
        if (energy[size_t(w)] < loudest * .05 || energy[size_t(w)] < 1e-6) continue;   // too quiet to judge
        heard++;
        const int at = first + (count > 1 ? (last - first) * w / (count - 1) : 0);
        const float* x = mono.data() + at;
        // Cumulative mean normalised difference.
        d[0] = 1; double running = 0;
        for (int lag = 1; lag <= maxLag; lag++) {
            double sum = 0;
            for (int i = 0; i < window; i++) { const double diff = double(x[i]) - x[i + lag]; sum += diff * diff; }
            running += sum;
            d[size_t(lag)] = running > 0 ? sum * lag / running : 1;
        }
        // The first dip under the threshold, followed to its bottom.
        int lag = -1;
        for (int t = minLag; t < maxLag; t++)
            if (d[size_t(t)] < .12) { while (t + 1 < maxLag && d[size_t(t + 1)] < d[size_t(t)]) t++; lag = t; break; }
        if (lag < 0) continue;
        // Between samples: a parabola through the dip.
        const double a = d[size_t(lag - 1)], b = d[size_t(lag)], c = d[size_t(lag + 1)];
        const double shift = (a - 2 * b + c) != 0 ? .5 * (a - c) / (a - 2 * b + c) : 0;
        const double hz = 48000.0 / (lag + std::clamp(shift, -1., 1.));
        notes.push_back(69 + 12 * std::log2(hz / 440));
    }
    if (heard == 0 || notes.size() * 3 < size_t(heard) * 2) return -1;   // fewer than two in three windows had a pitch
    std::sort(notes.begin(), notes.end());
    const double median = notes[notes.size() / 2];
    int agree = 0; double sum = 0;
    for (double n : notes) if (std::fabs(n - median) < .5) { agree++; sum += n; }
    if (agree * 3 < heard * 2) return -1;   // and they must agree within half a semitone
    return sum / agree;
}

} // namespace tracker
