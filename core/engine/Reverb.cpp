#include "engine/Reverb.hpp"
#include <cstdint>
#include <cstring>
#include <vector>
#include "rings/dsp/fx/reverb.h"
namespace tracker {
struct SharedReverb::Impl {
    std::vector<uint16_t> buffer=std::vector<uint16_t>(32768);
    rings::Reverb reverb;
    float mix=.35f,targetMix=.35f;
    ReverbSettings settings;
};
// Rings' reverb leaves its loop filters' state unset and Clear() keeps it, so a reset zeroes the
// whole object (plain data: the buffer pointer, the LFOs and a few floats) and starts it again.
static void restart(rings::Reverb& r,uint16_t* buffer,ReverbSettings s){
    std::memset(static_cast<void*>(&r),0,sizeof r);
    r.Init(buffer);
    r.set_amount(1.f);r.set_input_gain(.2f);r.set_diffusion(.625f);
    r.set_time(.35f+.62f*std::clamp(s.size,0,100)/100.f);
    r.set_lp(.25f+.7f*std::clamp(s.tone,0,100)/100.f);
}
SharedReverb::SharedReverb():impl(new Impl){
    restart(impl->reverb,impl->buffer.data(),impl->settings);
    configure({});
    impl->mix=impl->targetMix;
}
SharedReverb::~SharedReverb()=default;
void SharedReverb::configure(ReverbSettings s){
    impl->settings=s;
    // Size: decay from a small room to a long hall. Tone: dark to bright.
    impl->reverb.set_time(.35f+.62f*std::clamp(s.size,0,100)/100.f);
    impl->reverb.set_lp(.25f+.7f*std::clamp(s.tone,0,100)/100.f);
    impl->targetMix=std::clamp(s.mix,0,100)/100.f*2.f;   // the wet signal is quiet: 100% is +6 dB
}
void SharedReverb::clear(){restart(impl->reverb,impl->buffer.data(),impl->settings);}
void SharedReverb::process(float sendL,float sendR,float& wetL,float& wetR,float floor){
    impl->mix+=(impl->targetMix-impl->mix)*.002f;
    float l=sendL,r=sendR;
    impl->reverb.Process(&l,&r,1);
    const float mix=std::max(impl->mix,floor);
    wetL=l*mix;wetR=r*mix;
}
}
