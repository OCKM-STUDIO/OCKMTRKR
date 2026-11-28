#pragma once
#include <array>
#include "engine/TrackEffects.hpp"
#include "synth/BraidsSynth.hpp"
#include "synth/PlaitsSynth.hpp"

namespace tracker {

// A load-based voice limit. Each voice costs what its sound takes to render on
// the target device, in % of one core. When a new note would push the total
// over `total`, the engine frees room first: fading voices, then the oldest.
// total == 0 means no budget: only the engine's 64 voices limit polyphony (the Mac).
struct VoiceBudget {
    float total = 0;
    float sample = 0;
    float driveEq = 0;   // added to a voice whose instrument has drive or EQ on
    std::array<float, SynthModels> braids{};
    std::array<float, PlaitsModels> plaits{};
    std::array<float, RingsModels> rings{};
    std::array<float, TrackFxTypes> trackFx{};   // a track effect slot in use, whatever plays
    float bss = 0, acid = 0;   // a track's BSS or 03 bass (one voice each, at most, per track)
    float fmDrum = 0;          // an FM Kit hit
    std::array<float, 5> keys{};   // a note of Rhodes, organ, piano, stab, hard stab
    std::array<float, 10> mono{};  // a track's OCKM Mono, by engine (one voice a track, at most)
    bool limited() const { return total > 0; }
};

// Anbernic RG40XXV (Allwinner H700, Cortex-A53 at 1.6 GHz) running Knulli Scarab,
// measured with `voice_bench` on 24 November 2026: 256-frame buffers, one core.
// The port must run at the `performance` CPU governor for these to hold.
// The engine's fixed cost with no voices was 9.1% (11.5% once the shared reverb came, 26
// November); the budget keeps the average load under 70%, leaving the rest for spikes.
// The most modes a Rings Modal note uses on the RG40XXV (Rings gives one note 60, two
// notes 28 each). Set with setRingsModalModes() wherever rg40xxvBudget() is used.
constexpr int rg40xxvRingsModes = 28;

inline VoiceBudget rg40xxvBudget() {
    VoiceBudget b;
    b.total = 58;   // 60 before the reverb, which added 2.4% to the engine's fixed cost
    b.sample = 1.1f;   // 57 voices fit under 70% at 64.8% average
    b.braids = {2.60f, 2.92f, 2.81f, 3.24f, 2.71f, 2.79f, 2.78f, 2.70f, 2.66f, 2.87f,
                3.10f, 2.89f, 2.84f, 2.59f, 2.79f, 2.62f, 2.52f, 2.67f, 2.72f, 2.63f,
                2.67f, 2.68f, 2.57f, 2.88f, 2.97f, 2.61f, 2.59f, 2.56f, 2.77f, 2.52f,
                2.60f, 2.64f, 3.31f, 3.09f, 2.72f, 2.88f, 2.80f, 2.60f, 2.78f, 2.70f,
                2.78f, 2.60f, 2.44f, 2.33f, 2.78f, 2.44f, 2.48f};
    b.plaits = {3.32f, 3.35f, 2.61f, 2.57f, 2.58f, 3.34f, 3.05f, 1.66f, 2.91f, 2.50f,
                3.28f, 3.66f, 5.02f, 2.71f, 3.26f, 1.75f, 3.55f, 3.08f, 4.02f, 3.52f,
                3.13f, 3.03f, 3.51f, 3.07f};
    // Rings, measured the same way on 26 November 2026. Modal resonator is limited to
    // rg40xxvRingsModes: 6.64% at 28 modes (about 9 voices), against 12.17% at Rings'
    // full 60 (about 4).
    b.rings = {6.64f, 8.08f, 3.30f, 2.75f, 8.09f, 4.67f};
    // Drive and EQ, measured with `voice_bench --effects` on 26 November 2026: soft drive and
    // all three EQ bands add 0.98% per voice (2.03% before the cheaper curves and band
    // skipping). The engine's fixed cost with the reverb is 11.4%.
    b.driveEq = 1.0f;
    // Track effects, per slot in use, measured with `voice_bench --track-fx` on 27 November
    // 2026 (16 sample voices on 16 tracks, one slot each): chorus, flanger, phaser, tremolo,
    // auto-pan, delay, drive, filter. A slot costs about half a voice of Plaits or more.
    b.trackFx = {0, 1.33f, 1.23f, 1.68f, 0.61f, 0.64f, 0.81f, 0.57f, 0.52f};
    // BSS and 03, a track (one voice each at most), measured with `voice_bench --bass` on 27
    // November 2026. BSS is costed with Swarm at full (3.01 without it).
    b.bss = 4.49f;
    b.acid = 6.77f;
    // An FM Kit hit, measured with `voice_bench --drums` on 28 November 2026: the dearest drum
    // (snare 2.01; kick, toms and perc about 1.8; clap 1.69).
    b.fmDrum = 2.01f;
    // A keys note, each (Rhodes, organ, piano, stab, hard stab), measured with
    // `voice_bench --keys` on 28 November 2026. Hard stab's seven layers cost five Rhodes notes.
    b.keys = {2.87f, 2.02f, 4.67f, 1.86f, 10.02f};
    // OCKM Mono, a track, by engine, measured with `voice_bench --mono` on 28 November 2026:
    // fm bass, wide bass, donk, raw bass, pulse bass, dx lead, sync lead, analogue lead,
    // supersaw, raw lead. The filtered engines cost about as much as two 03s.
    b.mono = {2.20f, 9.97f, 4.32f, 11.09f, 10.52f, 3.76f, 3.30f, 11.48f, 12.63f, 11.56f};
    return b;
}

} // namespace tracker
