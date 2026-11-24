#pragma once
#include <memory>
namespace tracker {
constexpr int PlaitsModels=24;
constexpr int BraidsEngine=0;
constexpr int PlaitsEngine=1;
// One Plaits voice. The Mutable Instruments Voice and its shared buffer are
// created on the first note so unused slots stay cheap. Model numbers are the
// firmware's engine registration order, not Braids model ids.
class PlaitsVoice {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    PlaitsVoice();
    ~PlaitsVoice();
    PlaitsVoice(const PlaitsVoice&)=delete;
    PlaitsVoice& operator=(const PlaitsVoice&)=delete;
    void start(int model);
    float next(int note,int model,int harmonics,int timbre,int morph);
};
}
