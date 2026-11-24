#pragma once
#include "synth/BraidsSynth.hpp"
namespace tracker {
enum SynthCategory { AllModels, FavouriteModels, ClassicSynths, FMMetallic, DigitalWaves, VoiceFormants, StringsWinds, DrumPercussion, NoiseTextures, SynthCategories };
inline constexpr const char* synthCategoryNames[]={"All models","Favourites","Classic synths","FM & metallic","Wavetables & digital","Voices & formants","Plucked strings & wind","Drums & percussion","Noise & textures"};
struct SynthModelInfo {int category;const char* character;const char* timbre;const char* colour;};
// Descriptions refer to the pinned DSP in vendor/braids, not similarly named Plaits models.
// Checked against macro_oscillator.cc / digital_oscillator.cc and the Braids manual.
// Stable array positions are the saved Braids model IDs; filtering must never renumber them.
inline constexpr SynthModelInfo synthModelInfo[]={
 {ClassicSynths,"A saw with a movable notch for hollow, phase-like tones.","Notch width — changes the small notch within each saw cycle.","Notch depth and polarity — changes how strongly the notch colours the saw."},
 {ClassicSynths,"A flexible starting point for basses and leads.","Wave shape — moves through triangle, saw, square and narrow pulse.","Tone character — combines filtering and wave shaping for a different edge."},
 {ClassicSynths,"Blend a shaped saw with a variable-width square.","Shape — changes saw phase and square pulse width together.","Wave balance — blends from saw to square."},
 {ClassicSynths,"Sine and triangle waves with folding for richer overtones.","Fold amount — folds the waves harder to add harmonics.","Wave balance — blends between the folded sine and triangle."},
 {ClassicSynths,"A pair of harmonic-rich buzzing oscillators.","Harmonic content — changes the buzz from smooth to a dense pulse-like tone.","Detune — separates the pitches of the two buzzing oscillators."},
 {ClassicSynths,"Square wave with a low square-wave companion.","Pulse width — changes the main square wave's shape.","Sub mix — centre is dry; left adds two octaves below, right one octave below."},
 {ClassicSynths,"Shaped saw with a low square-wave companion.","Saw shape — changes the main saw's phase relationship.","Sub mix — centre is dry; left adds two octaves below, right one octave below."},
 {ClassicSynths,"Two square oscillators locked together for sync sweeps.","Sync pitch — raises the second oscillator relative to the played note.","Oscillator balance — blends the master with the synced square."},
 {ClassicSynths,"Two saw oscillators locked together for sharp sync sweeps.","Sync pitch — raises the second oscillator relative to the played note.","Oscillator balance — blends the master with the synced saw."},
 {ClassicSynths,"Three saws for detuning or built-in intervals.","Second voice pitch — tunes oscillator 2, with musical interval plateaus.","Third voice pitch — tunes oscillator 3 independently."},
 {ClassicSynths,"Three squares for thick intervals and chord-like sounds.","Second voice pitch — tunes oscillator 2, with musical interval plateaus.","Third voice pitch — tunes oscillator 3 independently."},
 {ClassicSynths,"Three triangles for softer layered pitches.","Second voice pitch — tunes oscillator 2, with musical interval plateaus.","Third voice pitch — tunes oscillator 3 independently."},
 {ClassicSynths,"Three sines for clean layered pitches.","Second voice pitch — tunes oscillator 2, with musical interval plateaus.","Third voice pitch — tunes oscillator 3 independently."},
 {FMMetallic,"Three multiplied sine waves for metallic sidebands.","Second sine pitch — changes one ring-modulating oscillator's interval.","Third sine pitch — changes the other ring-modulating oscillator's interval."},
 {ClassicSynths,"Seven saws for a wide, animated swarm.","Spread — detunes the saws further apart.","Low-cut — raises the high-pass cutoff, thinning the swarm."},
 {ClassicSynths,"A saw through a tuned delay for hollow, resonant colours.","Comb tuning — shifts the resonant delay relative to the played note.","Feedback — centre is dry; either side increases opposite feedback polarities."},
 {DigitalWaves,"Rough digital toy sounds and deliberate glitches.","Clock character — changes the simulated toy's clock rate.","Glitch pattern — changes the simulated digital data-line faults."},
 {DigitalWaves,"A digitally shaped low-pass-style waveform.","Cutoff — changes the brightness of the simulated filter response.","Source shape — moves between saw, square and triangle characters."},
 {DigitalWaves,"A digitally shaped waveform with a pronounced spectral peak.","Peak position — moves the emphasis through the sound's spectrum.","Source shape — moves between saw, square and triangle characters."},
 {DigitalWaves,"A digitally shaped band-pass-style waveform.","Band position — moves the simulated filter band.","Source shape — moves between saw, square and triangle characters."},
 {DigitalWaves,"A digitally shaped high-pass-style waveform.","Cutoff — shifts the simulated filter response towards thinner tones.","Source shape — moves between saw, square and triangle characters."},
 {VoiceFormants,"A synthetic voice-like tone built from two resonances.","First formant — moves the first voice-like resonance.","Second formant — moves the other voice-like resonance."},
 {VoiceFormants,"Vowel-like tones with an early computer-voice character.","Vowel — moves through different mouth shapes.","Formant shift — moves the vocal resonances independently of the played note."},
 {VoiceFormants,"A second vowel model with a different vocal texture.","Vowel — moves through different mouth shapes.","Formant shift — moves the vocal resonances independently of the played note."},
 {DigitalWaves,"Additive harmonics for organ-like and shifting spectral tones.","Harmonic focus — moves the strongest region through the harmonic series.","Harmonic spread — reshapes the distribution and adds a second emphasis."},
 {FMMetallic,"Two-operator FM for clean bells, basses and bright edges.","Modulation amount — adds more FM sidebands as it rises.","Modulator interval — changes the modulator's pitch relative to the note."},
 {FMMetallic,"FM with feedback for a harder, rougher edge.","Modulation amount — pushes the feedback FM sound towards greater complexity.","Modulator interval — changes the modulator's pitch relative to the note."},
 {FMMetallic,"Unstable FM interactions for restless tones and drones.","Modulation amount — changes the strength of the chaotic interaction.","Modulator interval — changes the base pitch relationship of the FM pair."},
 {StringsWinds,"A plucked string excited by each new note.","Damping — changes the string's decay and loss of high frequencies.","Pluck position — changes where the virtual string is excited."},
 {StringsWinds,"A continuously bowed virtual string.","Bow friction — changes the interaction between bow and string.","Bow position — changes where the bow touches the virtual string."},
 {StringsWinds,"A reed-like wind model.","Breath pressure — changes the strength of the virtual air supply.","Instrument geometry — changes the wind model's resonant character."},
 {StringsWinds,"A flute-like wind model.","Breath pressure — changes the strength of the virtual air supply.","Instrument geometry — changes the wind model's resonant character."},
 {DrumPercussion,"A struck bell with independently decaying partials.","Ring time — higher values let the bell ring longer; the top can sustain.","Inharmonicity — spreads partials away from their original frequency relationships."},
 {DrumPercussion,"A struck metallic drum; each note excites it again.","Ring time — higher values extend the drum's internal decay.","Brightness — opens the tone and adds a noisier component at higher settings."},
 {DrumPercussion,"An 808-style resonant bass drum. Notes set its tuning.","Decay — increases how long the kick's body rings.","Tone — opens the low-pass response for a brighter attack and body."},
 {DrumPercussion,"Metallic cymbal material; use the envelope to shape its length.","Filter brightness — moves the filters shaping the metallic and noise components.","Noise balance — blends from metallic square waves towards noise."},
 {DrumPercussion,"An 808-style snare with a tonal body and noise burst.","Body tone — changes the balance of the two drum resonances.","Snappiness — increases the noise contribution; higher settings also affect decay."},
 {DigitalWaves,"Scan through one of several banks of stored waveforms.","Wave position — moves smoothly through the selected wavetable.","Table choice — selects a different bank; changing banks can jump in tone."},
 {DigitalWaves,"Explore a two-dimensional map of related waveforms.","Horizontal position — moves across the waveform map.","Vertical position — moves up and down the waveform map."},
 {DigitalWaves,"Travel along a long sequence of stored waves.","Wave position — scans through the complete waveform sequence.","Interpolation / grit — changes smoothing; higher settings reduce playback resolution."},
 {DigitalWaves,"Four wavetable voices with built-in chord structures.","Wave position — morphs through a small group of waveforms.","Chord / detune — chooses voice intervals; the low end gives detuned unison."},
 {NoiseTextures,"Filtered white noise; the played note sets filter pitch.","Resonance — strengthens the filter's ringing emphasis.","Filter blend — moves from low-pass through band-pass to high-pass."},
 {NoiseTextures,"Noise through two pitched resonances.","Resonance — makes the two peaks narrower and more pronounced.","Peak spacing — changes the distance between the resonances."},
 {NoiseTextures,"Stepped random tones; the played note sets the sampling clock.","Repetition — changes how often the random sequence cycles.","Resolution — changes the number of available amplitude steps."},
 {NoiseTextures,"Overlapping sine grains for shifting clouds.","Grain timing — changes grain length and overlap.","Pitch scatter — spreads the grains around the played pitch."},
 {NoiseTextures,"Small random resonant pings for crackles and textures.","Particle density — changes the activity and overlap of the pings.","Pitch scatter — varies the ping frequencies around the played pitch."},
 {DigitalWaves,"Audio-rate digital communication signals for unusual textures.","Data rate — changes how quickly the carrier's modulation changes.","Data value — changes the digital pattern carried by the signal."}
};
static_assert(std::size(synthModelInfo)==SynthModels);
static_assert(std::size(synthCategoryNames)==SynthCategories);
constexpr bool validSynthCatalogue(){for(auto info:synthModelInfo)if(info.category<ClassicSynths||info.category>=SynthCategories||!info.character||!info.timbre||!info.colour)return false;return true;}
static_assert(validSynthCatalogue());
inline bool synthCategoryMatches(int category,int model,bool favourite){return model>=0&&model<SynthModels&&(category==AllModels||(category==FavouriteModels?favourite:synthModelInfo[model].category==category));}
}
