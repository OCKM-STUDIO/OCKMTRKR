#pragma once
// Track effects: two slots on every track, after its instruments' own filter, drive and EQ and
// before the track's level and pan. Each slot is one effect with three settings (0..100, or a
// short list for a TYPE or a TIME). The sends to the shared delay and reverb are taken before
// them, so a chorused pad goes into the reverb plain.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include "engine/AudioEffects.hpp"

namespace tracker {

enum TrackFxType { TFOff, TFChorus, TFFlanger, TFPhaser, TFTremolo, TFAutoPan, TFDelay, TFDrive, TFFilter, TrackFxTypes };
constexpr int TrackFxSlots = 2;
struct TrackFxSlot {
    int type = TFOff, a = 50, b = 50, c = 50;
    bool operator==(const TrackFxSlot& o) const { return type == o.type && a == o.a && b == o.b && c == o.c; }   // C++17: written out
};

inline const char* trackFxName(int t) {
    static const char* n[] = {"OFF", "CHORUS", "FLANGER", "PHASER", "TREMOLO", "AUTO-PAN", "DELAY", "DRIVE", "FILTER"};
    return n[std::clamp(t, 0, TrackFxTypes - 1)];
}
inline const char* trackFxKey(int t) {   // as saved in a project
    static const char* n[] = {"off", "chorus", "flanger", "phaser", "tremolo", "autopan", "delay", "drive", "filter"};
    return n[std::clamp(t, 0, TrackFxTypes - 1)];
}
inline int trackFxFromKey(const std::string& key) {
    for (int t = 0; t < TrackFxTypes; t++) if (key == trackFxKey(t)) return t;
    return -1;
}
// What each of a type's three settings is called.
inline const char* trackFxParam(int type, int k) {
    static const char* names[TrackFxTypes][3] = {
        {"", "", ""}, {"RATE", "DEPTH", "MIX"}, {"RATE", "DEPTH", "FEEDBACK"}, {"RATE", "DEPTH", "FEEDBACK"},
        {"RATE", "DEPTH", "SHAPE"}, {"RATE", "DEPTH", "SHAPE"}, {"TIME", "FEEDBACK", "MIX"}, {"AMOUNT", "TYPE", "MIX"},
        {"TYPE", "CUTOFF", "RESONANCE"}};
    return names[std::clamp(type, 0, TrackFxTypes - 1)][std::clamp(k, 0, 2)];
}
// Most settings run 0..100; a few are short lists.
constexpr int TrackFxDivisions = 8;   // tempo-synced: tremolo, auto-pan and delay times
inline int trackFxMax(int type, int k) {
    if ((type == TFTremolo || type == TFAutoPan || type == TFDelay) && k == 0) return TrackFxDivisions - 1;
    if (type == TFDrive && k == 1) return DriveTypes - 1;
    if (type == TFFilter && k == 0) return 2;
    return 100;
}
// A synced time in beats: 1/32 up to a bar.
inline double trackFxBeats(int i) {
    static const double beats[TrackFxDivisions] = {.125, .25, .375, .5, .75, 1, 2, 4};
    return beats[std::clamp(i, 0, TrackFxDivisions - 1)];
}
inline const char* trackFxDivisionName(int i) {
    static const char* n[TrackFxDivisions] = {"1/32", "1/16", "1/16 DOT", "1/8", "1/8 DOT", "1/4", "1/2", "1 BAR"};
    return n[std::clamp(i, 0, TrackFxDivisions - 1)];
}
// A free-running rate (chorus, flanger, phaser): 0.05 Hz to 10 Hz.
inline double trackFxHz(int v) { return .05 * std::pow(200., std::clamp(v, 0, 100) / 100.); }
inline std::string trackFxValue(int type, int k, int v) {
    char b[24];
    if ((type == TFTremolo || type == TFAutoPan || type == TFDelay) && k == 0) return trackFxDivisionName(v);
    if ((type == TFChorus || type == TFFlanger || type == TFPhaser) && k == 0) { snprintf(b, sizeof b, "%.2g Hz", trackFxHz(v)); return b; }
    if (type == TFDrive && k == 1) return driveTypeName(v);
    if (type == TFFilter && k == 0) { static const char* m[] = {"LOW-PASS", "BAND-PASS", "HIGH-PASS"}; return m[std::clamp(v, 0, 2)]; }
    if (type == TFFilter && k == 1) { snprintf(b, sizeof b, "%.0f Hz", cutoffHz(v)); return b; }
    return std::to_string(v);
}
// What a new effect starts at.
// A track's two slots, and sending them to the engine.
using TrackFx = std::array<TrackFxSlot, TrackFxSlots>;
inline TrackFxSlot trackFxDefaults(int type) {
    switch (type) {
    case TFChorus: return {type, 35, 50, 50};
    case TFFlanger: return {type, 25, 60, 50};
    case TFPhaser: return {type, 30, 70, 40};
    case TFTremolo: return {type, 2, 60, 0};
    case TFAutoPan: return {type, 5, 70, 0};
    case TFDelay: return {type, 4, 40, 35};
    case TFDrive: return {type, 40, DriveSoft, 100};
    case TFFilter: return {type, 0, 60, 20};
    default: return {};
    }
}

// One slot as it runs: its settings worked out once, and its state.
class TrackFxUnit {
public:
    static constexpr int BufferFrames = 1 << 16;   // 1.37 s at 48 kHz: the longest delay, and chorus/flanger
    TrackFxUnit() = default;
    TrackFxUnit(const TrackFxUnit&) = delete;
    TrackFxUnit& operator=(const TrackFxUnit&) = delete;
    ~TrackFxUnit() { std::free(buffer); }
    // Made on the main thread before audio starts: calloc'd, so untouched pages cost no memory.
    void allocate() { if (!buffer) buffer = static_cast<float*>(std::calloc(size_t(BufferFrames) * 2, sizeof(float))); }
    bool on() const { return slot.type != TFOff; }
    int type() const { return slot.type; }

    void configure(const TrackFxSlot& s, double bpm) {
        const bool changed = s.type != slot.type;
        slot = s;
        slot.type = std::clamp(s.type, 0, TrackFxTypes - 1);
        for (int k = 0; k < 3; k++) {
            int& v = k == 0 ? slot.a : k == 1 ? slot.b : slot.c;
            v = std::clamp(v, 0, trackFxMax(slot.type, k));
        }
        retime(bpm);
        if (slot.type == TFDrive) drive.prepare(slot.a, slot.b);
        if (slot.type == TFFilter) {
            const double pi = 3.141592653589793, fc = std::min(cutoffHz(slot.b), 20000.);
            g = float(std::tan(pi * fc / 48000.));
            k2 = float(2. - 1.96 * slot.c / 100.);   // resonance: damping 2 (none) down to 0.04
        }
        if (changed) reset();
    }
    void retime(double bpm) {
        const int t = slot.type;
        if (t == TFTremolo || t == TFAutoPan) lfoStep = float(bpm / 60. / trackFxBeats(slot.a) / 48000.);
        else if (t == TFChorus || t == TFFlanger || t == TFPhaser) lfoStep = float(trackFxHz(slot.a) / 48000.);
        if (t == TFDelay) delayFrames = std::clamp(int(trackFxBeats(slot.a) * 60. / bpm * 48000.), 1, BufferFrames - 2);
    }
    // Clears tails and filter memory (Stop, Panic, a new type).
    void reset() {
        if (buffer && dirty) std::memset(buffer, 0, sizeof(float) * size_t(BufferFrames) * 2);
        dirty = false;
        write = 0; phase = 0; fbL = fbR = 0;
        std::memset(ap, 0, sizeof ap); std::memset(svf, 0, sizeof svf);
        driveState = {};
    }
    void process(float& l, float& r) {
        switch (slot.type) {
        case TFChorus: modDelay(l, r, 15.f, 8.f * slot.b / 100.f, 0, slot.c / 100.f); break;
        case TFFlanger: modDelay(l, r, .5f, 4.5f * slot.b / 100.f, .9f * slot.c / 100.f, .5f); break;
        case TFPhaser: phaser(l, r); break;
        case TFTremolo: { const float g2 = 1 - slot.b / 100.f * (1 - lfoShape()); l *= g2; r *= g2; advance(); break; }
        case TFAutoPan: {
            const float p = (lfoShape() * 2 - 1) * slot.b / 100.f;   // -1 left .. +1 right
            l *= std::min(1.f, 1 - p); r *= std::min(1.f, 1 + p); advance(); break;
        }
        case TFDelay: echo(l, r); break;
        case TFDrive: {
            const float dl = l, dr = r, m = slot.c / 100.f;
            drive.process(l, r, driveState);
            l = dl + (l - dl) * m; r = dr + (r - dr) * m; break;
        }
        case TFFilter: filter(l, r); break;
        default: break;
        }
    }

private:
    TrackFxSlot slot;
    float* buffer = nullptr;
    bool dirty = false;
    int write = 0, delayFrames = 1;
    float phase = 0, lfoStep = 0, fbL = 0, fbR = 0;
    float ap[2][4]{};            // the phaser's four allpass stages, each side
    float svf[2][2]{};           // the filter's two integrators, each side
    float g = .1f, k2 = 2;
    DriveShape drive; DriveState driveState;

    void advance() { phase += lfoStep; if (phase >= 1) phase -= 1; }
    // 0..1: a sine, turning into a square as SHAPE goes up.
    float lfoShape() const {
        const float s = .5f + .5f * fastSin(6.2831853f * phase - 3.1415927f);
        const float sq = phase < .5f ? 1.f : 0.f, k = slot.c / 100.f;
        return s + (sq - s) * k;
    }
    float tap(int ch, float delay) const {   // a fractional read, `delay` frames back
        float pos = float(write) - delay;
        while (pos < 0) pos += BufferFrames;
        const int i = int(pos) & (BufferFrames - 1), j = (i + 1) & (BufferFrames - 1);   // rounding can land on BufferFrames itself
        const float f = pos - float(i);
        return buffer[size_t(i) * 2 + size_t(ch)] * (1 - f) + buffer[size_t(j) * 2 + size_t(ch)] * f;
    }
    void put(float l, float r) { buffer[size_t(write) * 2] = l; buffer[size_t(write) * 2 + 1] = r; write = (write + 1) & (BufferFrames - 1); dirty = true; }
    // Chorus and flanger: a short delay swept by the LFO, the right side a quarter-cycle on.
    void modDelay(float& l, float& r, float baseMs, float depthMs, float feedback, float mix) {
        if (!buffer) return;
        const float sl = .5f + .5f * fastSin(6.2831853f * phase - 3.1415927f);
        float pr = phase + .25f; if (pr >= 1) pr -= 1;
        const float sr = .5f + .5f * fastSin(6.2831853f * pr - 3.1415927f);
        advance();
        const float wl = tap(0, (baseMs + depthMs * sl) * 48.f), wr = tap(1, (baseMs + depthMs * sr) * 48.f);
        put(l + wl * feedback, r + wr * feedback);
        l = l * (1 - mix) + wl * mix; r = r * (1 - mix) + wr * mix;
    }
    void phaser(float& l, float& r) {
        const float s = .5f + .5f * fastSin(6.2831853f * phase - 3.1415927f);
        advance();
        // The notches sweep between 200 Hz and 200 Hz x 2^(depth x 4.3), up to about 4 kHz.
        const float hz = 200.f * std::exp2(s * slot.b / 100.f * 4.3f), t = std::tan(3.1415927f * hz / 48000.f), a = (t - 1) / (t + 1);
        const float fb = .7f * slot.c / 100.f;
        float x[2] = {l + fbL * fb, r + fbR * fb};
        for (int ch = 0; ch < 2; ch++)
            for (int st = 0; st < 4; st++) { const float y = a * x[ch] + ap[ch][st]; ap[ch][st] = x[ch] - a * y; x[ch] = y; }
        fbL = x[0]; fbR = x[1];
        l = .5f * (l + x[0]); r = .5f * (r + x[1]);
    }
    void echo(float& l, float& r) {
        if (!buffer) return;
        const float wl = tap(0, float(delayFrames)), wr = tap(1, float(delayFrames)), fb = .85f * slot.b / 100.f, mix = slot.c / 100.f;
        put(l + wl * fb, r + wr * fb);
        l += wl * mix; r += wr * mix;
    }
    void filter(float& l, float& r) {   // a state-variable filter (TPT form): low, band or high
        const float a1 = 1 / (1 + g * (g + k2));
        float* io[2] = {&l, &r};
        for (int ch = 0; ch < 2; ch++) {
            float& s1 = svf[ch][0]; float& s2 = svf[ch][1];
            const float x = *io[ch], hp = (x - (g + k2) * s1 - s2) * a1, bp = g * hp + s1, lp = g * bp + s2;
            s1 = g * hp + bp; s2 = g * bp + lp;
            *io[ch] = slot.a == 0 ? lp : slot.a == 1 ? bp * k2 : hp;
        }
    }
};

} // namespace tracker
