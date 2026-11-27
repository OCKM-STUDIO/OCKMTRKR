#include "synth/PlaitsSynth.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include "plaits/dsp/voice.h"
static_assert(tracker::PlaitsModels==plaits::kMaxEngines);

namespace tracker {
struct PlaitsVoice::Impl {
    plaits::Voice voice;
    std::array<char,16384> buffer{};
    std::array<plaits::Voice::Frame,plaits::kBlockSize> frames{};
    int position=plaits::kBlockSize;
    bool releaseGate=false;
    bool ready=false;
    void prepare(){
        stmlib::BufferAllocator allocator(buffer.data(),buffer.size());
        voice.Init(&allocator);ready=true;position=plaits::kBlockSize;
    }
};
PlaitsVoice::PlaitsVoice()=default;
PlaitsVoice::~PlaitsVoice()=default;
// Every note starts from a freshly initialised Plaits, as a new module would: a voice slot
// reused from an earlier note otherwise keeps that note's state (the 6-op FM engine's own
// envelopes, the trigger's delay line), and some notes of a chord came out nearly silent.
void PlaitsVoice::start(int model){(void)model;if(!impl)impl=std::make_unique<Impl>();impl->prepare();impl->releaseGate=true;}
float PlaitsVoice::next(int note,int model,int harmonics,int timbre,int morph){
    if(!impl)impl=std::make_unique<Impl>();
    if(!impl->ready)impl->prepare();
    if(impl->position>=plaits::kBlockSize){
        plaits::Patch patch{};
        patch.note=std::clamp(note,0,127);
        patch.harmonics=std::clamp(harmonics,0,100)/100.f;
        patch.timbre=std::clamp(timbre,0,100)/100.f;
        patch.morph=std::clamp(morph,0,100)/100.f;
        patch.engine=std::clamp(model,0,PlaitsModels-1);
        patch.decay=.5f;patch.lpg_colour=.5f;
        plaits::Modulations mod{};
        // Drop the gate for one block so the next block is a new rising edge, then hold it.
        // Plaits drums, strings and FM use that edge; the tracker's own ADSR shapes the amplitude.
        mod.level=1.f;mod.level_patched=true;mod.trigger_patched=true;
        mod.timbre_patched=true;mod.morph_patched=true;
        mod.trigger=impl->releaseGate?0.f:1.f;impl->releaseGate=false;
        impl->voice.Render(patch,mod,impl->frames.data(),impl->frames.size());
        impl->position=0;
    }
    return impl->frames[impl->position++].out/32768.f;
}
}
