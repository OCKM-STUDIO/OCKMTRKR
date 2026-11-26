#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace tracker {
struct InstrumentFX { int filter=0, cutoff=70, send=0, level=0; };   // level: dB, -24..+12, on every note
struct DelaySettings { int division=1, feedback=35, mix=40; };
inline double cutoffHz(int value){return 30.*std::pow(600.,std::clamp(value,0,100)/100.);}
inline float filterCoefficient(int value){return float(1.-std::exp(-2.*3.141592653589793*cutoffHz(value)/48000.));}
inline double delayBeats(int division){constexpr double beats[]={.25,.5,.75,1.,2.};return beats[std::clamp(division,0,4)];}
// Two cascaded one-pole filters per channel. Smooth both cutoff and bypass/type changes.
struct VoiceFilter {
    float coefficient=1, lowMix=0,highMix=0;
    float low1[2]{},low2[2]{},high1[2]{},high2[2]{};
    void prepare(int mode,float a){coefficient=a;lowMix=mode==1;highMix=mode==2;}
    void process(float& l,float& r,int mode,float target){
        coefficient+=(target-coefficient)*.002f;lowMix+=((mode==1?1.f:0.f)-lowMix)*.002f;highMix+=((mode==2?1.f:0.f)-highMix)*.002f;
        float values[]={l,r};
        for(int c=0;c<2;c++){
            float x=values[c];low1[c]+=coefficient*(x-low1[c]);low2[c]+=coefficient*(low1[c]-low2[c]);
            high1[c]+=coefficient*(x-high1[c]);float h=x-high1[c];high2[c]+=coefficient*(h-high2[c]);
            values[c]=x*(1-lowMix-highMix)+low2[c]*lowMix+(h-high2[c])*highMix;
        }
        l=values[0];r=values[1];
    }
};
// Allocated once before audio starts. Read taps crossfade when tempo/division changes.
class StereoDelay {
    static constexpr int Capacity=192004;
    std::vector<float> left=std::vector<float>(Capacity),right=std::vector<float>(Capacity);
    int position=0,oldFrames=12000,newFrames=12000,transition=0;
    float feedback=.35f,mix=.4f,targetFeedback=.35f,targetMix=.4f;
    float tap(const std::vector<float>& buffer,int frames)const{return buffer[(position-frames+Capacity)%Capacity];}
public:
    void configure(DelaySettings settings,int bpm){
        int frames=std::clamp(int(std::lround(48000.*60./std::clamp(bpm,40,240)*delayBeats(settings.division))),1,Capacity-1);
        if(frames!=newFrames){oldFrames=newFrames;newFrames=frames;transition=480;}
        targetFeedback=std::clamp(settings.feedback,0,85)/100.f;targetMix=std::clamp(settings.mix,0,100)/100.f;
    }
    void clear(){std::fill(left.begin(),left.end(),0);std::fill(right.begin(),right.end(),0);position=0;oldFrames=newFrames;transition=0;feedback=targetFeedback;mix=targetMix;}
    void process(float sendL,float sendR,float& wetL,float& wetR){
        feedback+=(targetFeedback-feedback)*.002f;mix+=(targetMix-mix)*.002f;
        float a=transition?1-transition/480.f:1.f;
        float l=tap(left,oldFrames)*(1-a)+tap(left,newFrames)*a,r=tap(right,oldFrames)*(1-a)+tap(right,newFrames)*a;
        if(transition&&!--transition)oldFrames=newFrames;
        // Cross-channel feedback creates alternating stereo echoes; saturation bounds the loop.
        left[position]=std::tanh(sendL+r*feedback);right[position]=std::tanh(sendR+l*feedback);
        position=(position+1)%Capacity;wetL=l*mix;wetR=r*mix;
    }
};
}
