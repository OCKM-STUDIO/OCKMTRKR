#pragma once
// Built-in synth presets, shared by the Mac app and the handheld. Each sets the
// whole sound (model, controls and envelope); filter and delay send stay with
// the instrument. `note` is where the preset sounds best when auditioned.
// Your own presets are saved separately and never replace these.
#include "synth/PlaitsModelInfo.hpp"
#include "synth/RingsModelInfo.hpp"
#include <initializer_list>
#include <utility>

namespace tracker {

enum PresetGroup { PresetBass, PresetLead, PresetPad, PresetKeys, PresetPluck, PresetBell, PresetVoice, PresetDrums, PresetFX, PresetGroups };
inline constexpr const char* presetGroupNames[] = {"Bass", "Lead", "Pad", "Keys", "Pluck", "Bell", "Voice", "Drums", "FX"};

struct BuiltInPreset { const char* name; int group; int note; SynthPatch patch; };

namespace preset_detail {
// Plaits: model, harmonics, timbre, morph, then attack, decay, sustain, release.
constexpr SynthPatch plaits(int model, int harmonics, int timbre, int morph, int a, int d, int s, int r) {
    SynthPatch p; p.engine = PlaitsEngine; p.model = model; p.harmonics = harmonics; p.timbre = timbre; p.colour = morph;
    p.attack = a; p.decay = d; p.sustain = s; p.release = r; return p;
}
// Braids: model, timbre, colour, then attack, decay, sustain, release.
constexpr SynthPatch braids(int model, int timbre, int colour, int a, int d, int s, int r) {
    SynthPatch p; p.engine = BraidsEngine; p.model = model; p.harmonics = 50; p.timbre = timbre; p.colour = colour;
    p.attack = a; p.decay = d; p.sustain = s; p.release = r; return p;
}
// Rings: model, structure, brightness, damping, position, then attack, decay, sustain, release.
constexpr SynthPatch rings(int model, int structure, int brightness, int damping, int position, int a, int d, int s, int r) {
    SynthPatch p; p.engine = RingsEngine; p.model = model; p.harmonics = structure; p.timbre = brightness; p.colour = damping; p.position = position;
    p.attack = a; p.decay = d; p.sustain = s; p.release = r; return p;
}
// BSS, 03 and FM Kit: the engine's defaults, then the values named (by control id).
constexpr SynthPatch bass(int engine, std::initializer_list<std::pair<const char*, int>> values) {
    SynthPatch p; p.engine = engine; p.model = 0;
    for (int i = 0; i < engineControlCount(engine); i++) p.controls[size_t(i)] = engineControls(engine)[i].def;
    for (const auto& v : values) { const int i = engineFind(engine, v.first); if (i >= 0) p.controls[size_t(i)] = v.second; }
    return p;
}
// 03: the app's screen order: wave, cutoff, resonance, env mod, decay, accent, slide, grit.
constexpr SynthPatch acid(int wave, int cutoff, int reso, int envmod, int decay, int accent, int slide, int grit) {
    return bass(AcidEngine, {{"wave", wave}, {"cutoff", cutoff}, {"reso", reso}, {"envmod", envmod}, {"decay", decay}, {"accent", accent}, {"slide", slide}, {"grit", grit}});
}
// FM Kit: kit k's drum d, as the plugin loads it.
constexpr SynthPatch fm(int k, int d) {
    SynthPatch p = bass(FmKitEngine, {});
    p.controls[0] = d;
    for (int i = 0; i < 5; i++) p.controls[size_t(1 + i)] = fmKits[k][d][i];   // tune, decay, tone, level, morph: the controls' order
    p.controls[7] = fmKitFeel[k][0]; p.controls[8] = fmKitFeel[k][1]; p.controls[6] = fmKitFeel[k][2];
    return p;
}
// Keys: the engine's four knobs and level.
constexpr SynthPatch keys(int engine, int a, int b, int c, int d, int level) {
    SynthPatch p = bass(engine, {}); p.controls[0] = a; p.controls[1] = b; p.controls[2] = c; p.controls[3] = d; p.controls[4] = level; return p;
}
// OCKM Mono: the engine, its three knobs and decay (v1's 0..1 values, as percentages), level dB.
constexpr SynthPatch mono(int type, int a, int b, int c, int d, int level) {
    SynthPatch p = bass(MonoEngine, {}); p.controls[0] = type; p.controls[1] = a; p.controls[2] = b; p.controls[3] = c; p.controls[4] = d; p.controls[5] = level; return p;
}
} // namespace preset_detail

// Envelope values: 0 = 2 ms, 30 = 21 ms, 50 = 0.1 s, 70 = 0.48 s, 80 = 1 s, 90 = 2.3 s, 100 = 5 s.
// Drums keep sustain at 100 so the model's own decay shapes them.
//
// Plaits: the sounds marked * come from OCKM Plaits (the Raspberry Pi synth), where
// they were tuned by ear. Its Shape becomes this envelope: "envelope" holds at full
// and releases over Decay (10 ms + 3990 ms x Decay squared, converted to the value
// here); "gate" is a pluck that dies over the same time; "drone" holds. What a
// TRKR patch has no place for (mono, glide, unison, octave, effects, its level
// match) is left out. The rest fill groups it didn't cover.
inline constexpr BuiltInPreset plaitsPresets[] = {
    {"Talking Bass",    PresetBass,  36, preset_detail::plaits(15, 30, 40, 50,  0, 50, 100, 62)},   // *
    {"Sub Fold",        PresetBass,  36, preset_detail::plaits( 9, 20, 35, 30,  0, 50, 100, 57)},   // *
    {"Filter Bass",     PresetBass,  36, preset_detail::plaits( 0, 40, 35, 30,  0, 50, 100, 62)},   // *
    {"Sub Pulse",       PresetBass,  36, preset_detail::plaits( 8, 20, 20, 30,  0, 60,  70, 35)},
    {"FM Bass",         PresetBass,  36, preset_detail::plaits(10, 25, 45, 30,  0, 50,  40, 35)},
    {"Formant Lead",    PresetLead,  60, preset_detail::plaits(11, 45, 50, 40,  0, 50, 100, 67)},   // *
    {"Wide Lead",       PresetLead,  60, preset_detail::plaits( 8, 30, 60, 70,  0, 50, 100, 67)},   // *
    {"Chip Arp",        PresetLead,  60, preset_detail::plaits( 7, 40, 60, 50,  0, 74,   0, 74)},   // *
    {"Sync Lead",       PresetLead,  60, preset_detail::plaits( 8, 70, 60, 70,  5, 60,  80, 45)},
    {"Phase Lead",      PresetLead,  60, preset_detail::plaits( 1, 40, 60, 50,  5, 55,  75, 45)},
    {"Warm Pad",        PresetPad,   48, preset_detail::plaits( 6, 40, 45, 50,  0, 50, 100, 90)},   // *
    {"Swarm Pad",       PresetPad,   48, preset_detail::plaits(16, 30, 50, 60,  0, 50, 100, 88)},   // *
    {"Wavetable Pad",   PresetPad,   48, preset_detail::plaits(13, 40, 50, 55, 65, 75,  80, 75)},
    {"Terrain Drift",   PresetPad,   48, preset_detail::plaits( 5, 50, 40, 60, 70, 80,  80, 80)},
    {"Glass Keys",      PresetKeys,  60, preset_detail::plaits(12, 35, 55, 40,  0, 50, 100, 77)},   // *
    {"Glass E-Piano",   PresetKeys,  60, preset_detail::plaits( 3,  1, 50, 50,  0, 50, 100, 67)},   // *
    {"Tine Piano",      PresetKeys,  60, preset_detail::plaits( 3,  5, 48, 52,  0, 50, 100, 68)},   // *
    {"Warm Tines",      PresetKeys,  60, preset_detail::plaits( 3,  8, 42, 55,  0, 50, 100, 73)},   // *
    {"Suitcase",        PresetKeys,  60, preset_detail::plaits( 3, 14, 46, 52,  0, 50, 100, 71)},   // *
    {"Tape Chords",     PresetKeys,  60, preset_detail::plaits(14, 30, 50, 40,  0, 50, 100, 80)},   // *
    {"Wood Tine",       PresetKeys,  60, preset_detail::plaits(19, 30, 45, 55,  0, 84,   0, 84)},   // *
    {"Organ",           PresetKeys,  60, preset_detail::plaits(12, 50, 40, 60,  5, 50, 100, 35)},
    {"Dark Pluck",      PresetPluck, 55, preset_detail::plaits( 8, 20, 30, 25,  0, 71,   0, 71)},   // *
    {"Nylon Pluck",     PresetPluck, 55, preset_detail::plaits(19, 30, 50, 50,  0, 75,   0, 60)},
    {"Marimba",         PresetPluck, 60, preset_detail::plaits(20, 40, 40, 50,  0, 72,   0, 60)},
    {"Harp",            PresetPluck, 60, preset_detail::plaits(19, 10, 70, 60,  0, 80,   0, 70)},
    {"Bell Tower",      PresetBell,  72, preset_detail::plaits(20, 55, 60, 70,  0, 91,   0, 91)},   // *
    {"FM Bell",         PresetBell,  72, preset_detail::plaits(10, 70, 55, 40,  0, 82,   0, 80)},
    {"Metal Bar",       PresetBell,  67, preset_detail::plaits(19, 80, 60, 40,  0, 80,   0, 75)},
    {"Talker",          PresetVoice, 55, preset_detail::plaits(15, 30, 50, 40, 10, 60,  80, 50)},
    {"Choir Grains",    PresetVoice, 55, preset_detail::plaits(11, 45, 50, 40, 60, 75,  80, 75)},
    {"Deep Kick",       PresetDrums, 36, preset_detail::plaits(21, 40, 30, 50,  0, 50, 100, 84)},   // *
    {"Punch Kick",      PresetDrums, 38, preset_detail::plaits(21, 70, 40, 50,  0, 90, 100, 50)},
    {"Snare",           PresetDrums, 50, preset_detail::plaits(22, 50, 50, 60,  0, 90, 100, 50)},
    {"Metal Hat",       PresetDrums, 60, preset_detail::plaits(23, 60, 70, 30,  0, 50, 100, 84)},   // *
    {"Closed Hat",      PresetDrums, 60, preset_detail::plaits(23, 40, 60, 20,  0, 90, 100, 40)},
    {"Rain",            PresetFX,    72, preset_detail::plaits(18, 50, 40, 60,  0, 50, 100, 90)},   // *
    {"Crackle",         PresetFX,    60, preset_detail::plaits(18, 50, 50, 60,  0, 80,  80, 70)},
    {"Clocked Noise",   PresetFX,    60, preset_detail::plaits(17, 30, 60, 50,  0, 60,  70, 50)},
};

inline constexpr BuiltInPreset braidsPresets[] = {
    {"Saw Bass",        PresetBass,  36, preset_detail::braids( 6, 40, 70,  0, 55,  60, 30)},
    {"Square Sub",      PresetBass,  36, preset_detail::braids( 5, 50, 75,  0, 55,  65, 30)},
    {"Morph Bass",      PresetBass,  36, preset_detail::braids( 1, 60, 40,  0, 50,  40, 30)},
    {"FM Bass",         PresetBass,  36, preset_detail::braids(25, 30, 20,  0, 50,  40, 30)},
    {"Comb Bass",       PresetBass,  36, preset_detail::braids(15, 40, 50,  0, 55,  50, 35)},
    {"CSAW Lead",       PresetLead,  60, preset_detail::braids( 0, 40, 60,  5, 60,  80, 45)},
    {"Saw Sync",        PresetLead,  60, preset_detail::braids( 8, 60, 50,  5, 60,  80, 45)},
    {"Square Sync",     PresetLead,  60, preset_detail::braids( 7, 45, 50,  5, 60,  80, 45)},
    {"Buzz Lead",       PresetLead,  60, preset_detail::braids( 4, 50, 40,  5, 60,  80, 45)},
    {"Feedback FM",     PresetLead,  60, preset_detail::braids(26, 40, 40,  5, 60,  75, 45)},
    {"Saw Swarm",       PresetPad,   48, preset_detail::braids(14, 50, 30, 65, 75,  85, 75)},
    {"Triple Saw",      PresetPad,   48, preset_detail::braids( 9, 70, 55, 60, 75,  85, 75)},
    {"Paraphonic",      PresetPad,   48, preset_detail::braids(40, 50, 50, 60, 75,  85, 75)},
    {"Wave Map Pad",    PresetPad,   48, preset_detail::braids(38, 40, 60, 65, 75,  85, 80)},
    {"Bowed",           PresetPad,   48, preset_detail::braids(29, 50, 50, 50, 70,  90, 70)},
    {"Organ",           PresetKeys,  60, preset_detail::braids(24, 40, 50,  2, 50, 100, 30)},
    {"Sine Keys",       PresetKeys,  60, preset_detail::braids( 3, 30, 30,  2, 65,  45, 50)},
    {"Wavetable Keys",  PresetKeys,  60, preset_detail::braids(37, 50, 40,  2, 65,  50, 50)},
    {"Pluck",           PresetPluck, 55, preset_detail::braids(28, 50, 50,  0, 75,   0, 60)},
    {"Short Pluck",     PresetPluck, 55, preset_detail::braids(28, 20, 70,  0, 55,   0, 40)},
    {"Digital Pluck",   PresetPluck, 55, preset_detail::braids(17, 60, 50,  0, 50,   0, 40)},
    {"Struck Bell",     PresetBell,  72, preset_detail::braids(32, 60, 50,  0, 85,   0, 85)},
    {"Ring Mod Bell",   PresetBell,  67, preset_detail::braids(13, 60, 40,  0, 80,   0, 75)},
    {"FM Bell",         PresetBell,  72, preset_detail::braids(25, 60, 75,  0, 80,   0, 80)},
    {"Vowel",           PresetVoice, 55, preset_detail::braids(22, 50, 50,  5, 60,  70, 50)},
    {"VOSIM",           PresetVoice, 55, preset_detail::braids(21, 50, 50,  5, 60,  70, 50)},
    {"Kick",            PresetDrums, 36, preset_detail::braids(34, 50, 40,  0, 90, 100, 60)},
    {"Snare",           PresetDrums, 50, preset_detail::braids(36, 50, 60,  0, 90, 100, 50)},
    {"Cymbal",          PresetDrums, 72, preset_detail::braids(35, 60, 50,  0, 70,   0, 50)},
    {"Metal Drum",      PresetDrums, 48, preset_detail::braids(33, 50, 50,  0, 90, 100, 60)},
    {"Toy",             PresetFX,    60, preset_detail::braids(16, 50, 50,  0, 60,  70, 40)},
    {"Clocked Noise",   PresetFX,    60, preset_detail::braids(43, 40, 60,  0, 60,  70, 50)},
    {"Particles",       PresetFX,    72, preset_detail::braids(45, 50, 50, 20, 80,  90, 80)},
    {"Granular Cloud",  PresetFX,    60, preset_detail::braids(44, 50, 60, 60, 80,  90, 85)},
    {"Chaos",           PresetFX,    48, preset_detail::braids(27, 50, 50, 30, 75,  85, 70)},
    {"Wind",            PresetFX,    72, preset_detail::braids(41, 40, 50, 70, 80,  90, 85)},
};

// Rings: the resonator's Damping sets how long it rings, so the envelope mostly holds at
// full and releases slowly. Models: 0 modal, 1 sympathetic strings, 2 string, 3 FM,
// 4 sympathetic in key, 5 string and reverb.
inline constexpr BuiltInPreset ringsPresets[] = {
    {"Plucked Bass",    PresetBass,  36, preset_detail::rings(2, 25, 35, 55, 30,  0, 50, 100, 70)},
    {"Wood Bass",       PresetBass,  36, preset_detail::rings(0, 15, 30, 50, 45,  0, 50, 100, 65)},
    {"Sitar Drone",     PresetPad,   48, preset_detail::rings(1, 30, 60, 85, 15,  0, 50, 100, 88)},
    {"Ringing Strings", PresetPad,   48, preset_detail::rings(1, 70, 45, 90, 50,  0, 50, 100, 90)},
    {"Harp Chord",      PresetPad,   55, preset_detail::rings(4, 40, 55, 80, 40,  0, 50, 100, 85)},
    {"Cathedral",       PresetPad,   55, preset_detail::rings(5, 25, 45, 70, 50,  0, 50, 100, 90)},
    {"Marimba",         PresetKeys,  60, preset_detail::rings(0, 10, 35, 55, 50,  0, 50, 100, 70)},
    {"Vibes",           PresetKeys,  60, preset_detail::rings(0, 20, 50, 75, 35,  0, 50, 100, 80)},
    {"FM Tine",         PresetKeys,  60, preset_detail::rings(3, 30, 40, 65, 20,  0, 50, 100, 75)},
    {"Nylon String",    PresetPluck, 55, preset_detail::rings(2, 25, 40, 60, 30,  0, 50, 100, 75)},
    {"Steel String",    PresetPluck, 55, preset_detail::rings(2, 25, 75, 75, 15,  0, 50, 100, 80)},
    {"Koto",            PresetPluck, 60, preset_detail::rings(2, 40, 65, 65, 10,  0, 50, 100, 75)},
    {"Muted Pluck",     PresetPluck, 55, preset_detail::rings(2, 25, 25, 30, 50,  0, 50, 100, 55)},
    {"Kalimba",         PresetPluck, 72, preset_detail::rings(0, 20, 45, 55, 70,  0, 50, 100, 70)},
    {"Glass Bell",      PresetBell,  72, preset_detail::rings(0, 30, 70, 80, 30,  0, 50, 100, 85)},
    {"Tubular Bell",    PresetBell,  67, preset_detail::rings(0, 60, 55, 85, 25,  0, 50, 100, 90)},
    {"Gamelan",         PresetBell,  67, preset_detail::rings(0, 75, 60, 75, 60,  0, 50, 100, 85)},
    {"Wood Block",      PresetDrums, 72, preset_detail::rings(0,  5, 55, 35, 30,  0, 50, 100, 60)},
    {"Metal Hit",       PresetDrums, 60, preset_detail::rings(0, 85, 80, 50, 70,  0, 50, 100, 70)},
    {"FM Metal",        PresetFX,    48, preset_detail::rings(3, 80, 85, 70, 70,  0, 50, 100, 80)},
    {"Shimmer",         PresetFX,    72, preset_detail::rings(5, 60, 80, 85, 70,  0, 50, 100, 90)},
};

// BSS: OCKM BSS's soft bass. The plugin's nine (ockm-dsp's BssInstrument), then the app's ten
// (ockm-bss, bss_app.cpp), as tuned there.
inline constexpr BuiltInPreset bssPresets[] = {
    {"Init Soft Bass",    PresetBass, 36, preset_detail::bass(BssEngine, {})},
    {"Kick Thud",         PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 10}, {"decay", 3}, {"sub", 70}})},
    {"Deep Round Sub",    PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 18}, {"decay", 55}, {"saw", 10}, {"sub", 70}})},
    {"Warm House Pluck",  PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 48}, {"decay", 20}})},
    {"Rubber Glide",      PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 36}, {"decay", 60}, {"glide", 35}, {"reso", 40}})},
    {"Buzzy Techno",      PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 78}, {"decay", 50}, {"drive", 20}})},
    {"Muffled Dub",       PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 14}, {"decay", 85}, {"release", 35}, {"detune", 30}})},
    {"Full Growl",        PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 100}, {"decay", 92}, {"reso", 35}, {"detune", 25}})},
    {"Open Sweep",        PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 24}, {"decay", 30}, {"reso", 55}})},
    {"Pure Sub",          PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 8}, {"decay", 85}, {"sub", 90}, {"saw", 0}, {"sustain", 80}, {"release", 20}, {"tone", 20}, {"envamt", 10}})},
    {"Dark Rumble",       PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 12}, {"decay", 90}, {"sub", 85}, {"saw", 10}, {"sustain", 70}, {"release", 45}, {"tone", 15}})},
    {"Deep House Finger", PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 30}, {"decay", 30}, {"reso", 15}, {"envamt", 45}, {"sub", 55}, {"saw", 35}, {"sustain", 10}, {"tone", 35}})},
    {"Bright Pluck",      PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 70}, {"decay", 18}, {"reso", 30}, {"envamt", 80}, {"saw", 60}, {"sub", 40}, {"tone", 70}, {"velfilt", 60}})},
    {"Soft Synth Bass",   PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 40}, {"decay", 60}, {"reso", 35}, {"envamt", 35}, {"sub", 50}, {"saw", 80}, {"detune", 15}, {"sustain", 65}, {"release", 15}, {"drive", 15}, {"tone", 45}})},
    {"Round Synth Bass",  PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 32}, {"decay", 70}, {"reso", 20}, {"envamt", 30}, {"sub", 70}, {"saw", 55}, {"sustain", 75}, {"release", 18}, {"tone", 35}})},
    {"Wide Soft Saw",     PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 50}, {"decay", 55}, {"reso", 20}, {"saw", 70}, {"swarm", 70}, {"sub", 60}, {"sustain", 50}, {"tone", 55}})},
    {"Velvet Swarm",      PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 30}, {"decay", 80}, {"sub", 70}, {"saw", 30}, {"swarm", 50}, {"sustain", 60}, {"tone", 30}})},
    {"Punchy Techno",     PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 58}, {"decay", 22}, {"reso", 45}, {"envamt", 70}, {"saw", 50}, {"drive", 45}, {"sub", 55}})},
    {"Glide Line",        PresetBass, 36, preset_detail::bass(BssEngine, {{"cutoff", 55}, {"decay", 60}, {"glide", 45}, {"reso", 50}, {"saw", 60}, {"sustain", 60}, {"envamt", 40}})},
};
// 03: OCKM-03's seventeen sounds (ockm-03, o3_app.cpp), without the app's echo (TRKR has its own).
inline constexpr BuiltInPreset acidPresets[] = {
    {"Init Acid",       PresetBass, 36, preset_detail::acid(0, 38, 60, 50, 53, 50, 20, 0)},
    {"Classic Squelch", PresetBass, 36, preset_detail::acid(0, 52, 80, 60, 55, 60, 20, 0)},
    {"Rubber Sub",      PresetBass, 36, preset_detail::acid(1, 36, 40, 30, 68, 50, 50, 0)},
    {"Acid Scream",     PresetLead, 48, preset_detail::acid(0, 56, 90, 70, 48, 80, 20, 28)},
    {"Grit Squelch",    PresetBass, 36, preset_detail::acid(0, 46, 78, 65, 45, 70, 20, 60)},
    {"Mid Squelch",     PresetBass, 36, preset_detail::acid(0, 45, 72, 55, 50, 55, 20, 8)},
    {"Square Bounce",   PresetBass, 36, preset_detail::acid(1, 40, 65, 50, 30, 60, 15, 5)},
    {"Long Squelch",    PresetBass, 36, preset_detail::acid(0, 42, 78, 62, 80, 55, 45, 10)},
    {"Deep Rubber",     PresetBass, 36, preset_detail::acid(0, 24, 70, 40, 70, 40, 40, 5)},
    {"Night Bus",       PresetBass, 36, preset_detail::acid(1, 22, 50, 35, 60, 40, 30, 0)},
    {"Soft Wow",        PresetBass, 36, preset_detail::acid(0, 30, 85, 45, 65, 30, 30, 0)},
    {"Glass Whistle",   PresetLead, 48, preset_detail::acid(0, 62, 96, 75, 40, 85, 20, 15)},
    {"High Wire",       PresetLead, 48, preset_detail::acid(0, 72, 88, 80, 30, 90, 15, 25)},
    {"Kettle",          PresetLead, 48, preset_detail::acid(0, 50, 92, 85, 55, 100, 25, 35)},
    {"Snarl",           PresetBass, 36, preset_detail::acid(1, 44, 75, 65, 40, 70, 20, 70)},
    {"Chewed",          PresetBass, 36, preset_detail::acid(0, 40, 70, 60, 50, 60, 20, 90)},
    {"Hot Box",         PresetBass, 36, preset_detail::acid(0, 48, 80, 70, 45, 75, 20, 55)},
};

// FM Kit: OCKM FM Kit's eight kits, a preset for each drum, heard on C-4 (as tuned).
inline constexpr BuiltInPreset fmPresets[] = {
    {"Init Kick", PresetDrums, 60, preset_detail::fm(0, 0)},
    {"Init Snare", PresetDrums, 60, preset_detail::fm(0, 1)},
    {"Init Clap", PresetDrums, 60, preset_detail::fm(0, 2)},
    {"Init Closed Hat", PresetDrums, 60, preset_detail::fm(0, 3)},
    {"Init Open Hat", PresetDrums, 60, preset_detail::fm(0, 4)},
    {"Init Low Tom", PresetDrums, 60, preset_detail::fm(0, 5)},
    {"Init High Tom", PresetDrums, 60, preset_detail::fm(0, 6)},
    {"Init Perc", PresetDrums, 60, preset_detail::fm(0, 7)},
    {"Deep House Kick", PresetDrums, 60, preset_detail::fm(1, 0)},
    {"Deep House Snare", PresetDrums, 60, preset_detail::fm(1, 1)},
    {"Deep House Clap", PresetDrums, 60, preset_detail::fm(1, 2)},
    {"Deep House Closed Hat", PresetDrums, 60, preset_detail::fm(1, 3)},
    {"Deep House Open Hat", PresetDrums, 60, preset_detail::fm(1, 4)},
    {"Deep House Low Tom", PresetDrums, 60, preset_detail::fm(1, 5)},
    {"Deep House High Tom", PresetDrums, 60, preset_detail::fm(1, 6)},
    {"Deep House Perc", PresetDrums, 60, preset_detail::fm(1, 7)},
    {"Warehouse Kick", PresetDrums, 60, preset_detail::fm(2, 0)},
    {"Warehouse Snare", PresetDrums, 60, preset_detail::fm(2, 1)},
    {"Warehouse Clap", PresetDrums, 60, preset_detail::fm(2, 2)},
    {"Warehouse Closed Hat", PresetDrums, 60, preset_detail::fm(2, 3)},
    {"Warehouse Open Hat", PresetDrums, 60, preset_detail::fm(2, 4)},
    {"Warehouse Low Tom", PresetDrums, 60, preset_detail::fm(2, 5)},
    {"Warehouse High Tom", PresetDrums, 60, preset_detail::fm(2, 6)},
    {"Warehouse Perc", PresetDrums, 60, preset_detail::fm(2, 7)},
    {"Minimal Kick", PresetDrums, 60, preset_detail::fm(3, 0)},
    {"Minimal Snare", PresetDrums, 60, preset_detail::fm(3, 1)},
    {"Minimal Clap", PresetDrums, 60, preset_detail::fm(3, 2)},
    {"Minimal Closed Hat", PresetDrums, 60, preset_detail::fm(3, 3)},
    {"Minimal Open Hat", PresetDrums, 60, preset_detail::fm(3, 4)},
    {"Minimal Low Tom", PresetDrums, 60, preset_detail::fm(3, 5)},
    {"Minimal High Tom", PresetDrums, 60, preset_detail::fm(3, 6)},
    {"Minimal Perc", PresetDrums, 60, preset_detail::fm(3, 7)},
    {"Industrial Kick", PresetDrums, 60, preset_detail::fm(4, 0)},
    {"Industrial Snare", PresetDrums, 60, preset_detail::fm(4, 1)},
    {"Industrial Clap", PresetDrums, 60, preset_detail::fm(4, 2)},
    {"Industrial Closed Hat", PresetDrums, 60, preset_detail::fm(4, 3)},
    {"Industrial Open Hat", PresetDrums, 60, preset_detail::fm(4, 4)},
    {"Industrial Low Tom", PresetDrums, 60, preset_detail::fm(4, 5)},
    {"Industrial High Tom", PresetDrums, 60, preset_detail::fm(4, 6)},
    {"Industrial Perc", PresetDrums, 60, preset_detail::fm(4, 7)},
    {"Rumble Kick", PresetDrums, 60, preset_detail::fm(5, 0)},
    {"Rumble Snare", PresetDrums, 60, preset_detail::fm(5, 1)},
    {"Rumble Clap", PresetDrums, 60, preset_detail::fm(5, 2)},
    {"Rumble Closed Hat", PresetDrums, 60, preset_detail::fm(5, 3)},
    {"Rumble Open Hat", PresetDrums, 60, preset_detail::fm(5, 4)},
    {"Rumble Low Tom", PresetDrums, 60, preset_detail::fm(5, 5)},
    {"Rumble High Tom", PresetDrums, 60, preset_detail::fm(5, 6)},
    {"Rumble Perc", PresetDrums, 60, preset_detail::fm(5, 7)},
    {"Lo-Fi House Kick", PresetDrums, 60, preset_detail::fm(6, 0)},
    {"Lo-Fi House Snare", PresetDrums, 60, preset_detail::fm(6, 1)},
    {"Lo-Fi House Clap", PresetDrums, 60, preset_detail::fm(6, 2)},
    {"Lo-Fi House Closed Hat", PresetDrums, 60, preset_detail::fm(6, 3)},
    {"Lo-Fi House Open Hat", PresetDrums, 60, preset_detail::fm(6, 4)},
    {"Lo-Fi House Low Tom", PresetDrums, 60, preset_detail::fm(6, 5)},
    {"Lo-Fi House High Tom", PresetDrums, 60, preset_detail::fm(6, 6)},
    {"Lo-Fi House Perc", PresetDrums, 60, preset_detail::fm(6, 7)},
    {"Acid Partner Kick", PresetDrums, 60, preset_detail::fm(7, 0)},
    {"Acid Partner Snare", PresetDrums, 60, preset_detail::fm(7, 1)},
    {"Acid Partner Clap", PresetDrums, 60, preset_detail::fm(7, 2)},
    {"Acid Partner Closed Hat", PresetDrums, 60, preset_detail::fm(7, 3)},
    {"Acid Partner Open Hat", PresetDrums, 60, preset_detail::fm(7, 4)},
    {"Acid Partner Low Tom", PresetDrums, 60, preset_detail::fm(7, 5)},
    {"Acid Partner High Tom", PresetDrums, 60, preset_detail::fm(7, 6)},
    {"Acid Partner Perc", PresetDrums, 60, preset_detail::fm(7, 7)},
};

// The keys: OCKM GENERATOR v1's sounds (ockm-dsp's instruments), their level matches rounded to
// the dB, heard on C-4.
inline constexpr BuiltInPreset rhodesPresets[] = {
    {"Deep Rhodes",     PresetKeys, 60, preset_detail::keys(RhodesEngine, 50, 40, 30, 50, 0)},
    {"Barking Rhodes",  PresetKeys, 60, preset_detail::keys(RhodesEngine, 60, 80, 10, 45, -2)},
    {"Trem Rhodes",     PresetKeys, 60, preset_detail::keys(RhodesEngine, 40, 20, 70, 70, -2)},
};
inline constexpr BuiltInPreset organPresets[] = {
    {"House Organ",     PresetKeys, 60, preset_detail::keys(OrganEngine, 50, 40, 30, 40, 0)},
    {"Full Organ",      PresetKeys, 60, preset_detail::keys(OrganEngine, 80, 20, 60, 50, -3)},
    {"Click Organ",     PresetKeys, 60, preset_detail::keys(OrganEngine, 30, 80, 10, 25, 1)},
};
inline constexpr BuiltInPreset pianoPresets[] = {
    {"House Piano",     PresetKeys, 60, preset_detail::keys(PianoEngine, 50, 30, 40, 40, 0)},
    {"Soft Piano",      PresetKeys, 60, preset_detail::keys(PianoEngine, 30, 20, 20, 60, 0)},
    {"Bright Piano",    PresetKeys, 60, preset_detail::keys(PianoEngine, 75, 60, 60, 35, -2)},
};
inline constexpr BuiltInPreset stabPresets[] = {
    {"Dub Stab",        PresetPluck, 60, preset_detail::keys(StabEngine, 45, 50, 0, 32, 0)},
    {"Dark Stab",       PresetPluck, 60, preset_detail::keys(StabEngine, 25, 40, 0, 22, 2)},
    {"Slow Pad",        PresetPad,   60, preset_detail::keys(StabEngine, 40, 60, 70, 80, -5)},
    {"Bright Stab",     PresetPluck, 60, preset_detail::keys(StabEngine, 75, 30, 5, 35, -2)},
};
inline constexpr BuiltInPreset hardPresets[] = {
    {"Hard Stab",       PresetPluck, 60, preset_detail::keys(HardEngine, 45, 60, 60, 30, 0)},
    {"Screamer",        PresetPluck, 60, preset_detail::keys(HardEngine, 70, 50, 80, 25, 2)},
    {"Rounded Stab",    PresetPluck, 60, preset_detail::keys(HardEngine, 30, 30, 30, 35, -2)},
};

// OCKM Mono: OCKM GENERATOR v1's sounds for each engine, their level matches rounded to the dB.
inline constexpr BuiltInPreset monoPresets[] = {
    {"FM Bass",         PresetBass, 36, preset_detail::mono(0, 40, 35, 45, 40, 0)},
    {"FM Bounce",       PresetBass, 36, preset_detail::mono(0, 30, 60, 30, 60, 0)},
    {"FM Metal",        PresetBass, 36, preset_detail::mono(0, 60, 80, 60, 35, -1)},
    {"Reese",           PresetBass, 36, preset_detail::mono(1, 45, 50, 35, 50, 0)},
    {"Dark Reese",      PresetBass, 36, preset_detail::mono(1, 30, 70, 25, 60, 0)},
    {"Open Reese",      PresetBass, 36, preset_detail::mono(1, 55, 60, 50, 45, 0)},
    {"Donk",            PresetBass, 36, preset_detail::mono(2, 50, 50, 35, 45, 0)},
    {"Wooden Donk",     PresetBass, 36, preset_detail::mono(2, 40, 70, 70, 50, -1)},
    {"Organ Donk",      PresetBass, 36, preset_detail::mono(2, 65, 20, 20, 40, 1)},
    {"Raw Bass",        PresetBass, 36, preset_detail::mono(3, 30, 75, 60, 35, 0)},
    {"Raw Triangle",    PresetBass, 36, preset_detail::mono(3, 40, 40, 10, 45, 3)},
    {"Raw Scream",      PresetBass, 36, preset_detail::mono(3, 35, 90, 90, 30, -3)},
    {"Pulse Bass",      PresetBass, 36, preset_detail::mono(4, 35, 35, 30, 45, 0)},
    {"Thin Pulse",      PresetBass, 36, preset_detail::mono(4, 45, 75, 20, 40, 1)},
    {"PWM Pulse",       PresetBass, 36, preset_detail::mono(4, 40, 50, 80, 50, 0)},
    {"DX Tine",         PresetLead, 48, preset_detail::mono(5, 45, 10, 25, 50, 0)},
    {"DX Reed",         PresetLead, 48, preset_detail::mono(5, 50, 37, 20, 45, -1)},
    {"DX Bell",         PresetLead, 48, preset_detail::mono(5, 20, 62, 20, 70, 0)},
    {"DX Glass",        PresetLead, 48, preset_detail::mono(5, 12, 88, 20, 70, 3)},
    {"Sync Lead",       PresetLead, 48, preset_detail::mono(6, 40, 55, 50, 45, 0)},
    {"Sync Scream",     PresetLead, 48, preset_detail::mono(6, 70, 60, 70, 40, 0)},
    {"Soft Sync",       PresetLead, 48, preset_detail::mono(6, 25, 40, 30, 50, 1)},
    {"Analogue Lead",   PresetLead, 48, preset_detail::mono(7, 55, 30, 40, 45, 0)},
    {"Bright Analogue", PresetLead, 48, preset_detail::mono(7, 70, 40, 50, 40, 1)},
    {"Soft Analogue",   PresetLead, 48, preset_detail::mono(7, 40, 15, 25, 60, -1)},
    {"Supersaw",        PresetLead, 48, preset_detail::mono(8, 55, 55, 30, 50, 0)},
    {"Thin Saws",       PresetLead, 48, preset_detail::mono(8, 25, 60, 20, 45, 0)},
    {"Hoover",          PresetLead, 48, preset_detail::mono(8, 85, 50, 50, 60, -1)},
    {"Raw Lead",        PresetLead, 48, preset_detail::mono(9, 55, 82, 70, 35, 0)},
    {"Raw Riff",        PresetLead, 48, preset_detail::mono(9, 40, 50, 20, 40, 4)},
};

inline constexpr int plaitsPresetCount = int(sizeof plaitsPresets / sizeof plaitsPresets[0]);
inline constexpr int braidsPresetCount = int(sizeof braidsPresets / sizeof braidsPresets[0]);
inline constexpr int ringsPresetCount = int(sizeof ringsPresets / sizeof ringsPresets[0]);
inline constexpr int bssPresetCount = int(sizeof bssPresets / sizeof bssPresets[0]);
inline constexpr int acidPresetCount = int(sizeof acidPresets / sizeof acidPresets[0]);
// MIDI out: where its notes go, picked like a sound. The Out and Channel controls reach the rest.
inline constexpr BuiltInPreset midiPresets[] = {
    {"Out 1, channel 1", PresetLead, 60, preset_detail::bass(MidiEngine, {{"out", 0}, {"channel", 1}})},
    {"Out 1, channel 2", PresetLead, 60, preset_detail::bass(MidiEngine, {{"out", 0}, {"channel", 2}})},
    {"Out 1, channel 3", PresetLead, 60, preset_detail::bass(MidiEngine, {{"out", 0}, {"channel", 3}})},
    {"Out 1, channel 10", PresetDrums, 36, preset_detail::bass(MidiEngine, {{"out", 0}, {"channel", 10}})},
    {"Out 2, channel 1", PresetLead, 60, preset_detail::bass(MidiEngine, {{"out", 1}, {"channel", 1}})},
    {"Out 2, channel 2", PresetLead, 60, preset_detail::bass(MidiEngine, {{"out", 1}, {"channel", 2}})},
    {"Out 2, channel 3", PresetLead, 60, preset_detail::bass(MidiEngine, {{"out", 1}, {"channel", 3}})},
    {"Out 2, channel 10", PresetDrums, 36, preset_detail::bass(MidiEngine, {{"out", 1}, {"channel", 10}})},
};
inline constexpr int fmPresetCount = int(sizeof fmPresets / sizeof fmPresets[0]);
template <class T, int N> constexpr int countOf(const T (&)[N]) { return N; }
inline const BuiltInPreset* builtInPresets(int engine) {
    return engine == PlaitsEngine ? plaitsPresets : engine == RingsEngine ? ringsPresets : engine == BssEngine ? bssPresets : engine == AcidEngine ? acidPresets : engine == FmKitEngine ? fmPresets
        : engine == RhodesEngine ? rhodesPresets : engine == OrganEngine ? organPresets : engine == PianoEngine ? pianoPresets
        : engine == StabEngine ? stabPresets : engine == HardEngine ? hardPresets : engine == MonoEngine ? monoPresets : engine == MidiEngine ? midiPresets : braidsPresets;
}
inline int builtInPresetCount(int engine) {
    return engine == PlaitsEngine ? plaitsPresetCount : engine == RingsEngine ? ringsPresetCount : engine == BssEngine ? bssPresetCount : engine == AcidEngine ? acidPresetCount : engine == FmKitEngine ? fmPresetCount
        : engine == RhodesEngine ? countOf(rhodesPresets) : engine == OrganEngine ? countOf(organPresets) : engine == PianoEngine ? countOf(pianoPresets)
        : engine == StabEngine ? countOf(stabPresets) : engine == HardEngine ? countOf(hardPresets) : engine == MonoEngine ? countOf(monoPresets) : engine == MidiEngine ? countOf(midiPresets) : braidsPresetCount;
}

// Whether a patch is exactly a preset's sound (to show "edited" once it isn't).
inline bool samePatch(const SynthPatch& a, const SynthPatch& b) {
    if (usesControls(a.engine) || usesControls(b.engine)) return a.engine == b.engine && a.controls == b.controls;
    return a.engine == b.engine && a.model == b.model && a.timbre == b.timbre && a.colour == b.colour
        && (a.engine == BraidsEngine || a.harmonics == b.harmonics)
        && (a.engine != RingsEngine || a.position == b.position)
        && a.attack == b.attack && a.decay == b.decay && a.sustain == b.sustain && a.release == b.release;
}

} // namespace tracker
