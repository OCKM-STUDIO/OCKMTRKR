#include "synth/RingsSynth.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include "rings/dsp/part.h"
static_assert(tracker::RingsModels==rings::RESONATOR_MODEL_LAST);

namespace tracker {
static std::atomic<int> modalModes{60};
void setRingsModalModes(int modes){modalModes.store(std::clamp(modes,4,60));}
int ringsModalModes(){return modalModes.load();}
struct RingsVoice::Impl {
    rings::Part part;
    std::array<uint16_t,32768> reverb{};   // Rings' reverb (string-and-reverb model) runs in this
    std::array<float,rings::kMaxBlockSize> in{},out{},aux{};
    size_t position=rings::kMaxBlockSize;
    bool strike=false;
    int model=-1;
    // A fresh Part for each note, so a reused slot carries no ringing at the old pitch.
    // Measured on the Mac: about 0.003 ms a note, small beside rendering the voice.
    void reset(){
        part.Init(reverb.data());
        part.set_polyphony(1);
        part.set_max_modal_resolution(modalModes.load(std::memory_order_relaxed));
        model=-1;
        position=rings::kMaxBlockSize;
    }
};
RingsVoice::RingsVoice()=default;
RingsVoice::~RingsVoice()=default;
void RingsVoice::start(int model){
    (void)model;
    if(!impl)impl=std::make_unique<Impl>();
    impl->reset();
    impl->strike=true;
}
float RingsVoice::next(int note,int model,int structure,int brightness,int damping,int position){
    if(!impl){impl=std::make_unique<Impl>();impl->reset();}
    if(impl->position>=rings::kMaxBlockSize){
        int m=std::clamp(model,0,RingsModels-1);
        if(m!=impl->model){impl->part.set_model(rings::ResonatorModel(m));impl->model=m;}
        rings::Patch patch{};
        patch.structure=std::clamp(structure,0,100)/100.f;
        patch.brightness=std::clamp(brightness,0,100)/100.f;
        patch.damping=std::clamp(damping,0,100)/100.f;
        patch.position=std::clamp(position,0,100)/100.f;
        rings::PerformanceState state{};
        state.strum=impl->strike;impl->strike=false;
        state.internal_exciter=true;   // no audio input: Rings strikes or plucks itself
        state.internal_strum=false;state.internal_note=false;
        state.tonic=0.f;state.note=float(std::clamp(note,0,127));state.fm=0.f;state.chord=0;
        impl->part.Process(state,patch,impl->in.data(),impl->out.data(),impl->aux.data(),impl->in.size());
        impl->position=0;
    }
    // Polyphony 1 sends the two pickups (or odd and even partials) to out and aux; TRKR's voice is mono.
    // Rings struck by its own exciter sits 10-15 dB below Braids and Plaits, so it's raised about
    // 10 dB, with a soft knee above 0.7 so the loudest sounds can't pass 1.
    size_t i=impl->position++;
    float y=1.5f*(impl->out[i]+impl->aux[i]);
    const float a=std::fabs(y);
    if(a>.7f)y=std::copysign(.7f+.3f*std::tanh((a-.7f)/.3f),y);
    return y;
}
}
