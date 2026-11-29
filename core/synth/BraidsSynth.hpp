#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <new>
#include <string>
#include "braids/macro_oscillator.h"
#include "synth/PlaitsSynth.hpp"
#include "synth/RingsSynth.hpp"
#include "synth/BassSynth.hpp"

namespace tracker {
// Stable model numbers are the upstream Braids enum, excluding its hidden Easter egg.
constexpr int SynthModels=braids::MACRO_OSC_SHAPE_QUESTION_MARK;
inline constexpr const char* synthModelNames[]={
    "CSAW · shaped saw", "MORPH · variable waveform", "Saw / square", "Sine / triangle", "BUZZ · harmonic buzz",
    "Square + sub", "Saw + sub", "Square sync", "Saw sync", "Triple saw", "Triple square", "Triple triangle", "Triple sine", "Triple ring modulation", "Saw swarm", "Saw comb", "TOY · lo-fi",
    "Digital low-pass", "Digital peak", "Digital band-pass", "Digital high-pass", "VOSIM", "Vowel", "Vowel FOF", "Harmonics",
    "FM", "Feedback FM", "Chaotic FM", "Plucked string", "Bowed string", "Blown reed", "Flute", "Struck bell", "Struck drum", "Kick", "Cymbal", "Snare",
    "Wavetables", "Wave map", "Wave line", "Paraphonic wavetable", "Filtered noise", "Twin peaks noise", "Clocked noise", "Granular cloud", "Particle noise", "Digital modulation"
};
static_assert(std::size(synthModelNames)==SynthModels);
struct SynthPatch {
    // Braids: timbre, colour. Plaits: harmonics, timbre, morph (in colour).
    // Rings: structure (in harmonics), brightness (timbre), damping (colour), position.
    int model=1,timbre=40,colour=50,attack=2,decay=25,sustain=75,release=20,engine=BraidsEngine,harmonics=50,position=50;
    // BSS, 03 and FM Kit: their controls, in the order of engineControls (the rest unused).
    std::array<int,EngineControlCount> controls{};
};
inline bool knownEngine(int e){return e==BraidsEngine||e==PlaitsEngine||e==RingsEngine||usesControls(e);}
// An instrument's type in project files, and back ("sample" or anything else: -1).
inline const char* synthTypeKey(int e){return e==PlaitsEngine?"plaits":e==RingsEngine?"rings":e==BssEngine?"bss":e==AcidEngine?"acid":e==FmKitEngine?"fmkit":e==RhodesEngine?"rhodes":e==OrganEngine?"organ":e==PianoEngine?"piano":e==StabEngine?"stab":e==HardEngine?"hard":e==MonoEngine?"mono":e==MidiEngine?"midi":"braids";}
inline int synthEngineOf(const std::string& type){for(int e:{BraidsEngine,PlaitsEngine,RingsEngine,BssEngine,AcidEngine,FmKitEngine,RhodesEngine,OrganEngine,PianoEngine,StabEngine,HardEngine,MonoEngine,MidiEngine})if(type==synthTypeKey(e))return e;return -1;}
// What the screens call each engine.
inline const char* synthEngineName(int e){return e==PlaitsEngine?"Plaits":e==RingsEngine?"Rings":e==BssEngine?"BSS":e==AcidEngine?"03":e==FmKitEngine?"FM Kit":e==RhodesEngine?"Rhodes":e==OrganEngine?"Organ":e==PianoEngine?"Piano":e==StabEngine?"Stab":e==HardEngine?"Hard stab":e==MonoEngine?"Mono":e==MidiEngine?"MIDI out":"Braids";}
inline SynthPatch clampPatch(SynthPatch p){
    p.engine=knownEngine(p.engine)?p.engine:BraidsEngine;
    p.model=usesControls(p.engine)?0:std::clamp(p.model,0,(p.engine==PlaitsEngine?PlaitsModels:p.engine==RingsEngine?RingsModels:SynthModels)-1);p.position=std::clamp(p.position,0,100);
    for(int i=0;i<EngineControlCount;i++){if(i<engineControlCount(p.engine)){const auto& c=engineControls(p.engine)[i];p.controls[size_t(i)]=std::clamp(p.controls[size_t(i)],c.min,c.max);}else p.controls[size_t(i)]=0;}
    p.timbre=std::clamp(p.timbre,0,100);p.colour=std::clamp(p.colour,0,100);p.harmonics=std::clamp(p.harmonics,0,100);
    p.attack=std::clamp(p.attack,0,100);p.decay=std::clamp(p.decay,0,100);
    p.sustain=std::clamp(p.sustain,0,100);p.release=std::clamp(p.release,0,100);return p;
}
// What a new synth of each engine starts as. Rings holds at full and releases
// slowly, so the resonator's own ring isn't cut short.
inline SynthPatch newSynthPatch(int engine){
    SynthPatch p;p.engine=knownEngine(engine)?engine:BraidsEngine;
    if(usesControls(p.engine)){p.model=0;for(int i=0;i<engineControlCount(p.engine);i++)p.controls[size_t(i)]=engineControls(p.engine)[i].def;}
    if(p.engine==PlaitsEngine){p.model=0;p.timbre=50;}
    if(p.engine==RingsEngine){p.model=0;p.harmonics=40;p.timbre=50;p.colour=55;p.position=30;p.attack=0;p.decay=50;p.sustain=100;p.release=75;}
    return p;
}
inline float envelopeSeconds(int value){return .002f*std::pow(2500.f,value/100.f);}

// Braids expects zero-initialized static storage, 24-frame blocks and a 96 kHz
// clock. Each voice gets the same initialization and a 63-tap 2:1 decimator.
// Storage and FIR coefficients are allocated/prepared before the audio starts.
class BraidsVoice {
    alignas(braids::MacroOscillator) std::array<std::byte,sizeof(braids::MacroOscillator)> storage{};
    braids::MacroOscillator* oscillator=nullptr;
    std::array<float,63> taps{},history{};
    std::array<int16_t,24> block{};
    std::array<uint8_t,24> sync{};
    int position=24,head=0,model=-1;
    void initialize(int shape){
        if(oscillator)oscillator->~MacroOscillator();
        storage.fill(std::byte{0});oscillator=new(storage.data())braids::MacroOscillator;
        oscillator->Init();oscillator->set_shape(static_cast<braids::MacroOscillatorShape>(shape));oscillator->Strike();
        model=shape;position=24;history.fill(0);head=0;
    }
    float filter(float sample){
        history[head]=sample;float out=0;int h=head;
        for(int j=0;j<63;j++){out+=taps[j]*history[h];if(--h<0)h=62;}
        head=(head+1)%63;return out;
    }
public:
    BraidsVoice(){
        float sum=0;constexpr double pi=3.141592653589793;
        for(int i=0;i<63;i++){double x=i-31;double sinc=x==0?.44:std::sin(2*pi*.22*x)/(pi*x);taps[i]=sinc*(.42-.5*std::cos(2*pi*i/62)+.08*std::cos(4*pi*i/62));sum+=taps[i];}
        for(auto& t:taps)t/=sum;
    }
    ~BraidsVoice(){if(oscillator)oscillator->~MacroOscillator();}
    BraidsVoice(const BraidsVoice&)=delete;BraidsVoice& operator=(const BraidsVoice&)=delete;
    void start(int shape){initialize(std::clamp(shape,0,SynthModels-1));}
    float next(int note,int shape,int timbre,int colour){
        if(model!=shape)initialize(shape);
        if(position==24){
            oscillator->set_pitch(std::clamp(note,0,127)*128);
            oscillator->set_parameters(std::clamp(timbre,0,100)*32767/100,std::clamp(colour,0,100)*32767/100);
            oscillator->Render(sync.data(),block.data(),block.size());position=0;
        }
        filter(block[position++]/32768.f);return filter(block[position++]/32768.f);
    }
};
}
