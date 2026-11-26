#pragma once
// The shared reverb: Mutable Instruments Rings' reverb (MIT, vendor/rings), a Griesinger/
// Dattorro plate. Every instrument sends to it (REVERB SEND, and the R step effect); its size,
// tone and level are the project's. Compiled with Rings in engine/Reverb.cpp.
#include <algorithm>
#include <memory>
namespace tracker {
struct ReverbSettings { int size=60, tone=60, mix=35; };   // 0..100 each
class SharedReverb {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    SharedReverb();
    ~SharedReverb();
    SharedReverb(const SharedReverb&)=delete;
    SharedReverb& operator=(const SharedReverb&)=delete;
    void configure(ReverbSettings settings);
    void clear();
    // The send in, the reverb out (wet only, scaled by the level). `floor` is the least return
    // level to use (0..2), so a live throw is heard even when the project's reverb is low.
    void process(float sendL,float sendR,float& wetL,float& wetR,float floor=0);
};
}
