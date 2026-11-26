#pragma once
#include "synth/RingsSynth.hpp"
namespace tracker {
// Rings' models in its own order. Descriptions follow vendor/rings/rings/dsp/part.cc:
// how each model uses Structure, Brightness, Damping and Position.
inline constexpr const char* ringsModelNames[]={
    "Modal resonator","Sympathetic strings","String","FM voice","Sympathetic, in key","String and reverb"
};
static_assert(sizeof ringsModelNames/sizeof ringsModelNames[0]==RingsModels);
struct RingsModelInfo {const char* character;const char* structure;const char* brightness;const char* damping;const char* position;};
inline constexpr RingsModelInfo ringsModelInfo[]={
 {"Struck bars, plates and bells: up to 64 tuned modes, struck on each note.",
  "Structure - the material: from a bar's even partials towards a bell's stretched, inharmonic ones.",
  "Brightness - opens the strike and keeps more high partials ringing.",
  "Damping - how long it rings; low rings longest.",
  "Position - where it's struck, which changes the partials that sound."},
 {"A string with others tuned to a chord, ringing along in sympathy.",
  "Structure - the chord the sympathetic strings are tuned to.",
  "Brightness - opens the pluck and keeps more high partials.",
  "Damping - how long the strings ring.",
  "Position - where the strings are plucked."},
 {"A plucked string, each note a new pluck.",
  "Structure - stretches or squeezes the partials; at about 25 it's a pure string.",
  "Brightness - opens the pluck and keeps more high partials.",
  "Damping - how long the string rings.",
  "Position - where it's plucked: near the end is thin, the middle is round."},
 {"Rings' bonus mode: two-operator FM, struck on each note.",
  "Structure - the ratio between the carrier and the modulator.",
  "Brightness - how much modulation, from pure to bright and metallic.",
  "Damping - how long it rings.",
  "Position - feedback, roughening the tone."},
 {"Rings' bonus mode: sympathetic strings tuned to chords in a key.",
  "Structure - chooses the chord the sympathetic strings play.",
  "Brightness - opens the pluck and keeps more high partials.",
  "Damping - how long the strings ring.",
  "Position - where the strings are plucked."},
 {"Rings' bonus mode: a string into its own reverb, with a slow wobble.",
  "Structure - stretches or squeezes the partials, as String.",
  "Brightness - opens the pluck and keeps more high partials.",
  "Damping - how long it rings, always on the long side here.",
  "Position - where it's plucked; the middle wobbles most."},
};
static_assert(sizeof ringsModelInfo/sizeof ringsModelInfo[0]==RingsModels);
}
