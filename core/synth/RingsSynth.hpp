#pragma once
#include <memory>
namespace tracker {
constexpr int RingsModels=6;
constexpr int RingsEngine=2;
// One Rings voice: a Mutable Instruments Rings Part at polyphony 1, struck by its
// own exciter on each note. TRKR gives each note its own voice, so the track's
// pan, filter and envelope apply as for Braids and Plaits. The Part and its
// reverb buffer are created on the first note, so unused slots stay cheap.
// Models are Rings' own order: modal, sympathetic strings, string, then the
// bonus FM voice, quantised sympathetic strings and string with reverb.
class RingsVoice {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    RingsVoice();
    ~RingsVoice();
    RingsVoice(const RingsVoice&)=delete;
    RingsVoice& operator=(const RingsVoice&)=delete;
    void start(int model);
    // structure, brightness, damping and position are 0..100.
    float next(int note,int model,int structure,int brightness,int damping,int position);
};
// The most modes a Modal resonator note may use (Rings gives one note 60). Lower is
// cheaper and loses the highest partials; the handheld sets it, the Mac keeps 60.
// Takes effect from the next note.
void setRingsModalModes(int modes);
int ringsModalModes();
}
