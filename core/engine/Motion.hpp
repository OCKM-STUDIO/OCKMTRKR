#pragma once
// Motion: a row of values for up to four of an instrument's controls, one a step, that runs
// with the pattern's steps whatever the notes are doing. The project keeps a list of them
// (M01..M32), each made for an engine, so a motion made for an 03 moves any 03. A pattern's
// track picks the motion it runs from step 1 (locked to the pattern: step 5 of the pattern is
// step 5 of the motion, a shorter motion loops), and the M step effect switches to another
// from that step, starting it from its own first step. A blank step changes nothing; a lane
// with glide slides into each new value over its step. Motion moves notes already sounding.
#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#include "synth/BraidsSynth.hpp"

namespace tracker {

constexpr int Motions = 32, MotionSteps = 64, MotionLanes = 4;
constexpr int MotionBlank = -1000;      // a step that changes nothing
constexpr int MotionSamples = -1;       // a motion's engine when it's made for samples

// What a lane moves. 0..EngineControlCount-1: one of the engine's own controls (BSS, 03,
// Mono, FM Kit, keys). The rest work on any instrument, or (timbre to position) on Braids,
// Plaits and Rings, whose sound isn't a control table.
enum MotionTarget {
    MotionTimbre = 32, MotionColour, MotionHarmonics, MotionPosition,
    MotionLowPass = 40, MotionHighPass, MotionPan, MotionDelay, MotionReverb, MotionVolume,
};

struct MotionLane {
    int target = -1;          // -1: the lane is unused
    bool glide = false;
    std::array<int, MotionSteps> values;
    MotionLane() { values.fill(MotionBlank); }
    bool operator==(const MotionLane& o) const { return target == o.target && glide == o.glide && values == o.values; }
    bool operator!=(const MotionLane& o) const { return !(*this == o); }
};
struct Motion {
    bool used = false;
    int engine = AcidEngine;  // a synth engine, or MotionSamples
    int length = 16;          // 1..MotionSteps
    std::array<MotionLane, MotionLanes> lanes{};
    bool operator==(const Motion& o) const { return used == o.used && engine == o.engine && length == o.length && lanes == o.lanes; }
    bool operator!=(const Motion& o) const { return !(*this == o); }
};

namespace motion_detail {
struct Shared { int id; const char* key; const char* name; };
inline constexpr Shared synthTargets[] = {
    {MotionTimbre, "timbre", "Timbre"}, {MotionColour, "colour", "Colour"}, {MotionHarmonics, "harmonics", "Harmonics"}, {MotionPosition, "position", "Position"}};
inline constexpr Shared anyTargets[] = {
    {MotionLowPass, "lpf", "Low-pass"}, {MotionHighPass, "hpf", "High-pass"}, {MotionPan, "pan", "Pan"}, {MotionDelay, "delay", "Delay send"}, {MotionReverb, "reverb", "Reverb send"}, {MotionVolume, "volume", "Volume"}};
// Braids has timbre and colour; Plaits adds harmonics; Rings adds position too.
inline int synthTargetCount(int engine) { return engine == RingsEngine ? 4 : engine == PlaitsEngine ? 3 : engine == BraidsEngine ? 2 : 0; }
}

// The targets an engine's motions can use, in the order the editors list them.
inline int motionTargetCount(int engine) {
    const int own = engine >= 0 && usesControls(engine) ? engineControlCount(engine) : engine >= 0 ? motion_detail::synthTargetCount(engine) : 0;
    return own + 6;
}
inline int motionTargetAt(int engine, int i) {
    if (engine >= 0 && usesControls(engine)) { if (i < engineControlCount(engine)) return i; i -= engineControlCount(engine); }
    else if (engine >= 0) { const int n = motion_detail::synthTargetCount(engine); if (i < n) return motion_detail::synthTargets[i].id; i -= n; }
    return i >= 0 && i < 6 ? motion_detail::anyTargets[i].id : -1;
}
inline bool motionTargetValid(int engine, int target) {
    for (int i = 0; i < motionTargetCount(engine); i++) if (motionTargetAt(engine, i) == target) return true;
    return false;
}
inline int motionTargetMin(int engine, int target) { return target >= 0 && target < EngineControlCount && engine >= 0 && target < engineControlCount(engine) ? engineControls(engine)[target].min : 0; }
inline int motionTargetMax(int engine, int target) { return target >= 0 && target < EngineControlCount && engine >= 0 && target < engineControlCount(engine) ? engineControls(engine)[target].max : 100; }
inline const char* motionTargetName(int engine, int target) {
    if (target >= 0 && target < EngineControlCount) return engine >= 0 && target < engineControlCount(engine) ? engineControls(engine)[target].name : "?";
    for (const auto& s : motion_detail::synthTargets) if (s.id == target) return s.name;
    for (const auto& s : motion_detail::anyTargets) if (s.id == target) return s.name;
    return "-";
}
// Saved by name: the engine control's id ("cutoff"), or the shared name ("lpf").
inline std::string motionTargetKey(int engine, int target) {
    if (target >= 0 && target < EngineControlCount) return engine >= 0 && target < engineControlCount(engine) ? engineControls(engine)[target].id : "";
    for (const auto& s : motion_detail::synthTargets) if (s.id == target) return s.key;
    for (const auto& s : motion_detail::anyTargets) if (s.id == target) return s.key;
    return "";
}
inline int motionTargetFromKey(int engine, const std::string& key) {
    for (int i = 0; i < motionTargetCount(engine); i++) { const int t = motionTargetAt(engine, i); if (motionTargetKey(engine, t) == key) return t; }
    return -1;
}
inline const char* motionEngineKey(int engine) { return engine == MotionSamples ? "sample" : synthTypeKey(engine); }
inline int motionEngineFromKey(const std::string& key) { return key == "sample" ? MotionSamples : synthEngineOf(key); }
// A fresh motion for an engine: the first lane on its main sound control (the 03's and BSS's
// cutoff, a Braids or Plaits timbre), else the low-pass filter.
inline Motion newMotion(int engine) {
    Motion m;
    m.used = true; m.engine = engine;
    m.lanes[0].target = engine == AcidEngine ? 1 : engine == BssEngine ? 0 : engine >= 0 && usesControls(engine) ? engineTimbreControl(engine)
        : engine >= 0 ? int(MotionTimbre) : int(MotionLowPass);
    return m;
}

} // namespace tracker
