#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace tracker {
// Each instrument's effects, applied to every note it plays: filter, then drive, then EQ.
// level: dB, -24..+12. drive: 0..100 (0 is off), driveType a DriveType. EQ gains in dB,
// -12..+12; eqFreq 0..100 is the middle band's centre, 200 Hz to 8 kHz. reverb: its send.
struct InstrumentFX {
    int filter=0, cutoff=70, send=0, level=0;
    int drive=0, driveType=0, reverb=0;
    int eqLow=0, eqMid=0, eqFreq=50, eqHigh=0;
};
enum DriveType { DriveSoft, DriveHard, DriveFold, DriveCrush, DriveTypes };
constexpr int MaxEqGain=12;
inline const char* driveTypeName(int t){static const char* n[]={"SOFT","HARD","FOLD","CRUSH"};return n[std::clamp(t,0,DriveTypes-1)];}
inline const char* driveTypeKey(int t){static const char* n[]={"soft","hard","fold","crush"};return n[std::clamp(t,0,DriveTypes-1)];}
inline double eqMidHz(int value){return 200.*std::pow(40.,std::clamp(value,0,100)/100.);}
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
// Drive, per note. Soft is tape-like (tanh), hard clips, fold wraps loud peaks back down
// (a wavefolder), crush lowers the bit depth and the sample rate. Soft, hard and fold keep a
// half-scale signal at about the same level as the drive goes up, so it gets dirtier, not louder.
struct DriveState { float held[2]{}; int count=0; };
// Cheap curves for the handheld: tanh as a Padé fit (exact at 0, flat from ±3), and a sine
// folded into ±π then a parabola with one refinement (within 0.1%).
inline float fastTanh(float x){if(x>3.f)return 1.f;if(x<-3.f)return -1.f;const float x2=x*x;return x*(27.f+x2)/(27.f+9.f*x2);}
inline float fastSin(float x){
    constexpr float pi=3.14159265f,twoPi=6.28318531f;
    x-=twoPi*std::floor((x+pi)/twoPi);
    float y=1.27323954f*x-.405284735f*x*std::abs(x);
    return .225f*(y*std::abs(y)-y)+y;
}
struct DriveShape {
    int type=DriveSoft; float pre=1,post=1,levels=65536; int hold=1; bool on=false;
    void prepare(int drive,int kind){
        on=drive>0;type=std::clamp(kind,0,DriveTypes-1);const float d=std::clamp(drive,0,100)/100.f;
        pre=1+d*d*30;
        auto shape=[&](float x){return type==DriveSoft?fastTanh(x):type==DriveHard?std::clamp(x,-1.f,1.f):fastSin(x);};
        post=type==DriveCrush?1.f:type==DriveFold?.6f:.5f/std::max(.05f,std::abs(shape(pre*.5f)));   // a fold's peaks wander, so a fixed trim
        levels=std::pow(2.f,16-d*13);hold=1+int(d*d*23);   // 16 bits down to 3; 48 kHz down to 2 kHz
    }
    void process(float& l,float& r,DriveState& s)const{
        if(!on)return;
        if(type==DriveCrush){
            if(s.count--<=0){s.count=hold-1;s.held[0]=std::round(l*levels)/levels;s.held[1]=std::round(r*levels)/levels;}
            l=s.held[0];r=s.held[1];return;
        }
        if(type==DriveSoft){l=fastTanh(l*pre)*post;r=fastTanh(r*pre)*post;}
        else if(type==DriveHard){l=std::clamp(l*pre,-1.f,1.f)*post;r=std::clamp(r*pre,-1.f,1.f)*post;}
        else{l=fastSin(l*pre)*post;r=fastSin(r*pre)*post;}
    }
};
// The three-band EQ: a low shelf at 120 Hz, a bell at eqFreq (an octave and a half wide) and
// a high shelf at 8 kHz, as biquads (RBJ cookbook). Coefficients per instrument, state per note.
struct Biquad { float b0=1,b1=0,b2=0,a1=0,a2=0; };
struct EqShape {
    Biquad band[3]; bool on=false,active[3]{};
    void prepare(int low,int mid,int freq,int high){
        on=low||mid||high;active[0]=low;active[1]=mid;active[2]=high;   // a band at 0 dB is skipped
        constexpr double pi=3.141592653589793,rate=48000;
        auto shelf=[&](double hz,double dB,bool isHigh){
            const double A=std::pow(10.,dB/40.),w=2*pi*hz/rate,c=std::cos(w),al=std::sin(w)/2*std::sqrt(2.),sq=2*std::sqrt(A)*al;
            double b0,b1,b2,a0,a1,a2;
            if(isHigh){b0=A*((A+1)+(A-1)*c+sq);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)+(A-1)*c-sq);a0=(A+1)-(A-1)*c+sq;a1=2*((A-1)-(A+1)*c);a2=(A+1)-(A-1)*c-sq;}
            else{b0=A*((A+1)-(A-1)*c+sq);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-sq);a0=(A+1)+(A-1)*c+sq;a1=-2*((A-1)+(A+1)*c);a2=(A+1)+(A-1)*c-sq;}
            return Biquad{float(b0/a0),float(b1/a0),float(b2/a0),float(a1/a0),float(a2/a0)};
        };
        auto bell=[&](double hz,double dB){
            const double A=std::pow(10.,dB/40.),w=2*pi*hz/rate,al=std::sin(w)/(2*.9),c=std::cos(w),a0=1+al/A;
            return Biquad{float((1+al*A)/a0),float(-2*c/a0),float((1-al*A)/a0),float(-2*c/a0),float((1-al/A)/a0)};
        };
        band[0]=shelf(120,std::clamp(low,-MaxEqGain,MaxEqGain),false);
        band[1]=bell(eqMidHz(freq),std::clamp(mid,-MaxEqGain,MaxEqGain));
        band[2]=shelf(8000,std::clamp(high,-MaxEqGain,MaxEqGain),true);
    }
};
struct EqState { float z[3][2][2]{}; };
inline void processEq(const EqShape& eq,EqState& s,float& l,float& r){
    if(!eq.on)return;
    float* ch[2]={&l,&r};
    for(int b=0;b<3;b++){if(!eq.active[b])continue;const Biquad& q=eq.band[b];
        for(int c=0;c<2;c++){float x=*ch[c],y=q.b0*x+s.z[b][c][0];s.z[b][c][0]=q.b1*x-q.a1*y+s.z[b][c][1];s.z[b][c][1]=q.b2*x-q.a2*y;*ch[c]=y;}}
}
// Live effects (the handheld's LIVE screen): the chosen tracks, after their faders, go through
// this bus while an effect is held, and come back unchanged when it's let go. The pattern is
// never touched. Low-pass sweeps a low-pass down while held, high-pass sweeps a high-pass up;
// Repeat loops the last 1/16 note; Tape stop slows the tracks to a halt; Reverb throw (in the
// engine) throws them into the reverb.
enum LiveEffect { LiveFilter=1, LiveRepeat=2, LiveTapeStop=4, LiveReverb=8, LiveHighPass=16, LiveAll=31 };
class LiveBus {
    static constexpr int Capacity=96000;   // two seconds
    std::vector<float> left=std::vector<float>(Capacity),right=std::vector<float>(Capacity);
    int write=0,held=0,repeatStart=0,repeatLength=6000;
    double repeatPhase=0,tapeRead=0,tapeRate=1;
    float wet=0,filterMix=0,sweep=1;   // wet: how much of the effect's output is heard (crossfades in and out)
    float low1[2]{},low2[2]{};
    float highMix=0,rise=0,hl1[2]{},hl2[2]{};   // the high-pass sweep: rise 0 is open, 1 is about 3.6 kHz
    float read(const std::vector<float>& b,double at)const{
        int i=int(std::floor(at));const float f=float(at-i);
        const float x=b[size_t((i%Capacity+Capacity)%Capacity)],y=b[size_t(((i+1)%Capacity+Capacity)%Capacity)];
        return x+(y-x)*f;
    }
public:
    // `effects` are LiveEffect bits held now; `bpm` sets the repeat length (a 1/16 note).
    void set(int effects,int bpm){
        const int was=held;held=effects;
        repeatLength=std::clamp(int(48000.*60./std::clamp(bpm,40,240)/4.),480,Capacity/2);
        if((held&LiveRepeat)&&!(was&LiveRepeat)){repeatStart=write-repeatLength;repeatPhase=0;}
        if((held&LiveTapeStop)&&!(was&LiveTapeStop)){tapeRead=write-1;tapeRate=1;}
    }
    int effects()const{return held;}
    void clear(){std::fill(left.begin(),left.end(),0.f);std::fill(right.begin(),right.end(),0.f);held=0;wet=0;filterMix=0;sweep=1;low1[0]=low1[1]=low2[0]=low2[1]=0;highMix=0;rise=0;hl1[0]=hl1[1]=hl2[0]=hl2[1]=0;}
    // One frame of the chosen tracks in; what to play for them out.
    void process(float& l,float& r){
        left[size_t(write)]=l;right[size_t(write)]=r;
        const bool timed=held&(LiveRepeat|LiveTapeStop);
        wet+=((timed?1.f:0.f)-wet)*.01f;   // about 2 ms in and out, so no clicks
        if(wet>.0001f){
            float el=l,er=r;
            if(held&LiveTapeStop){
                tapeRate=std::max(0.,tapeRate-1./(48000*.7));   // to a halt in 0.7 s
                tapeRead+=tapeRate;el=read(left,tapeRead)*float(std::min(1.,tapeRate*4));er=read(right,tapeRead)*float(std::min(1.,tapeRate*4));
            }else if(held&LiveRepeat){
                const double at=repeatStart+repeatPhase;
                // A short fade at each end of the loop.
                const double edge=std::min(repeatPhase,repeatLength-1-repeatPhase);const float g=float(std::min(1.,edge/96.));
                el=read(left,at)*g;er=read(right,at)*g;
                repeatPhase+=1;if(repeatPhase>=repeatLength)repeatPhase=0;
            }
            l=l+(el-l)*wet;r=r+(er-r)*wet;
        }
        write=(write+1)%Capacity;
        // The filter sweep: down to about 150 Hz over 1.5 s while held, back open in 0.2 s.
        if(held&LiveFilter)sweep=std::max(0.f,sweep-1.f/(48000*1.5f));else sweep=std::min(1.f,sweep+1.f/(48000*.2f));
        const float filterTarget=(held&LiveFilter)||sweep<1?1.f:0.f;
        filterMix=std::clamp(filterMix+(filterTarget>filterMix?.002f:-.002f),0.f,1.f);
        if(filterMix>0){
            const float a=filterCoefficient(int(sweep*85));
            float v[2]={l,r};
            for(int c=0;c<2;c++){low1[c]+=a*(v[c]-low1[c]);low2[c]+=a*(low1[c]-low2[c]);v[c]=v[c]+(low2[c]-v[c])*filterMix;}
            l=v[0];r=v[1];
        }else{low1[0]=low2[0]=l;low1[1]=low2[1]=r;}
        // The high-pass sweep: up over 1.5 s while held, back down in 0.2 s.
        if(held&LiveHighPass)rise=std::min(1.f,rise+1.f/(48000*1.5f));else rise=std::max(0.f,rise-1.f/(48000*.2f));
        const float highTarget=(held&LiveHighPass)||rise>0?1.f:0.f;
        highMix=std::clamp(highMix+(highTarget>highMix?.002f:-.002f),0.f,1.f);
        if(highMix>0){
            const float a=filterCoefficient(int(rise*75));
            float v[2]={l,r};
            for(int c=0;c<2;c++){hl1[c]+=a*(v[c]-hl1[c]);const float h=v[c]-hl1[c];hl2[c]+=a*(h-hl2[c]);v[c]=v[c]+((h-hl2[c])-v[c])*highMix;}
            l=v[0];r=v[1];
        }else{hl1[0]=hl1[1]=hl2[0]=hl2[1]=0;}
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
