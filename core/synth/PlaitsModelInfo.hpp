#pragma once
#include "synth/BraidsModelInfo.hpp"
namespace tracker {
enum PlaitsCategory { PlaitsAll, PlaitsFavourites, PlaitsAnalog, PlaitsFM, PlaitsDigital, PlaitsVoices, PlaitsStrings, PlaitsDrums, PlaitsNoise, PlaitsCategoryCount };
inline constexpr const char* plaitsCategoryNames[]={"All models","Favourites","Analog","FM","Digital","Voices","Strings","Drums","Noise"};
inline constexpr const char* plaitsModelNames[]={
    "Analog VCF","Phase distortion","FM 6-op · bank 1","FM 6-op · bank 2","FM 6-op · bank 3","Wave terrain","String machine","Chiptune",
    "Virtual analog","Waveshaping","Two-operator FM","Granular formant","Harmonic oscillator","Wavetable","Chords","Vowel and speech",
    "Swarm","Clocked noise","Particle noise","Inharmonic string","Modal resonator","Analog bass drum","Analog snare","Analog hi-hat"
};
struct PlaitsModelInfo {int category;const char* character;const char* harmonics;const char* timbre;const char* morph;};
// Stable positions are the pinned firmware's engine registration order. They are not Braids model ids.
inline constexpr PlaitsModelInfo plaitsModelInfo[]={
 {PlaitsAnalog,"A shaped oscillator into a ladder-style filter.","Filter balance — mixes the filter stages and their drive.","Cutoff — opens the filter.","Wave shape — moves through the oscillator shapes and the sub mix."},
 {PlaitsDigital,"Phase distortion, from mild bend to a folded, sync-like edge.","Spectrum — chooses the distortion family.","Amount — deepens the phase bend.","Pulse width — narrows the source wave."},
 {PlaitsFM,"Six-operator FM, first factory patch bank.","Patch — picks a sound in this bank.","Brightness — opens the modulators.","Envelope — shapes the factory envelope."},
 {PlaitsFM,"Six-operator FM, second factory patch bank.","Patch — picks a sound in this bank.","Brightness — opens the modulators.","Envelope — shapes the factory envelope."},
 {PlaitsFM,"Six-operator FM, third factory patch bank.","Patch — picks a sound in this bank.","Brightness — opens the modulators.","Envelope — shapes the factory envelope."},
 {PlaitsDigital,"A point orbiting a terrain of waveforms.","Terrain — selects the surface.","Orbit size — widens the path across the terrain.","Offset — slides the orbit across the surface."},
 {PlaitsStrings,"A stacked string-machine chord.","Chord — chooses the intervals.","Cutoff — brightens the ensemble.","Wave mix — moves the waveform and the chorus."},
 {PlaitsDigital,"A lo-fi computer voice: arpeggios, chords and narrow pulses.","Chord — chooses the notes.","Pattern — chooses the arpeggio when that shape is active.","Shape — moves from pulse and noise into chords and arpeggios."},
 {PlaitsAnalog,"Two classic oscillators with detune and sync.","Detune — pulls the second oscillator away from the note.","Primary shape — moves the first oscillator's wave.","Second shape — moves the detuned oscillator's wave."},
 {PlaitsAnalog,"A slope through a waveshaper and a wavefolder.","Slope — changes the source before it is shaped.","Shaper — adds the waveshaper's edge.","Folder — folds the wave back on itself."},
 {PlaitsFM,"Two-operator FM.","Ratio — tunes the modulator against the note.","Amount — deepens the modulation.","Feedback — roughens the carrier."},
 {PlaitsVoices,"Windowed sine grains with a formant character.","Formant — moves the vocal resonance.","Grain shape — changes the window.","Formant shift — slides the resonance against the note."},
 {PlaitsVoices,"Additive partials, organ-like or bell-like.","Centre — moves the strongest partial.","Width — spreads energy around that partial.","Second peak — adds another emphasis."},
 {PlaitsDigital,"A bank of stored wavetables.","Bank — selects the table.","Row — scans one axis of the table.","Column — scans the other axis."},
 {PlaitsVoices,"Four voices stacked into a chord.","Chord — chooses the intervals.","Wave — changes the tone of the voices.","Inversion — rearranges the chord voicing."},
 {PlaitsVoices,"Vowels, and a small set of spoken syllables.","Phoneme — moves through vowels and words.","Formant — shifts the vocal size.","Speed — changes how quickly speech plays."},
 {PlaitsStrings,"A swarm of saws and sines.","Spread — detunes the swarm.","Saw / sine — balances the two families.","High-pass — thins the low end."},
 {PlaitsNoise,"Clocked noise through a multimode filter. The note tunes the clock.","Clock — changes how fast the noise is sampled.","Filter — moves from low-pass toward high-pass.","Cutoff — opens the filter."},
 {PlaitsNoise,"Random resonant pings.","Density — adds more particles.","Filter — tunes the resonance.","Scatter — spreads the pitches."},
 {PlaitsStrings,"A stiff string. A new note plucks it again.","Inharmonicity — stretches the partials.","Brightness — keeps more high frequencies.","Decay — lets the string ring longer."},
 {PlaitsStrings,"A modal bar or bell. A new note strikes it again.","Inharmonicity — stretches the partials.","Brightness — opens the strike.","Damping — shortens the ring."},
 {PlaitsDrums,"An 808-style and a synthetic bass drum. The note tunes it.","Attack — changes the click and the pitch sweep.","Decay — lengthens the body.","Tone — drives the drum harder."},
 {PlaitsDrums,"An 808-style and a synthetic snare.","Mix — balances the two snare models.","Tone — tunes the body.","Snappy — adds noise."},
 {PlaitsDrums,"An 808-style hi-hat with a second, more metallic noise source.","Mix — balances the two noise sources.","Tone — brightens the hat.","Decay — opens it from closed toward open."}
};
static_assert(std::size(plaitsModelNames)==PlaitsModels);
static_assert(std::size(plaitsModelInfo)==PlaitsModels);
static_assert(std::size(plaitsCategoryNames)==PlaitsCategoryCount);
inline bool plaitsCategoryMatches(int category,int model,bool favourite){return model>=0&&model<PlaitsModels&&(category==PlaitsAll||(category==PlaitsFavourites?favourite:plaitsModelInfo[model].category==category));}
}
