#include "engine/Engine.hpp"
#include <cassert>
#include <cstdio>
#include <chrono>
using namespace tracker;
static std::vector<float> renderFrames(Engine& e,int count){std::vector<float> b(count*2);e.render(b.data(),count);for(float v:b)assert(std::isfinite(v)&&std::abs(v)<=1);return b;}
static double energy(const std::vector<float>& b){double sum=0;for(float x:b)sum+=x*x;return sum/b.size();}
static void patch(Engine& e,SynthPatch p,int i=0){Command c{Command::SynthParameters,i};c.patch=p;assert(e.push(c));}
static double frequency(const std::vector<float>& b){int first=-1,last=0,crossings=0;for(int i=4801;i<int(b.size()/2);i++)if(b[2*i]>=0&&b[2*i-2]<0){if(first<0)first=i;last=i;crossings++;}return (crossings-1)*Rate/(last-first);}
int main(){
    Engine e;e.samples[0].synth=true;assert(!e.samples[0].empty());assert(energy(renderFrames(e,100))==0);
    SynthPatch p;p.model=3;p.timbre=0;p.colour=0;p.attack=0;p.sustain=100;p.release=20;patch(e,p);
    e.push({Command::On,0,69,127,0});auto a=renderFrames(e,48000);assert(energy(a)>.001);double hz=frequency(a);printf("A4: %.3f Hz\n",hz);assert(std::abs(hz-440)<2);
    e.push({Command::Panic});e.push({Command::On,0,81,127,0});auto octave=renderFrames(e,48000);assert(std::abs(frequency(octave)-880)<4);
    e.push({Command::Off,0,81});renderFrames(e,4800);assert(energy(renderFrames(e,1000))==0);
    e.push({Command::Sustain,1});e.push({Command::On,0,60,100,0});renderFrames(e,1000);e.push({Command::Off,0,60});assert(energy(renderFrames(e,4800))>.001);e.push({Command::Sustain,0});renderFrames(e,4800);assert(energy(renderFrames(e,1000))==0);
    e.push({Command::Audition,0,60,100,0});assert(energy(renderFrames(e,1000))>.001);renderFrames(e,48000);assert(energy(renderFrames(e,1000))==0);
    // Every public model, parameter extremes and MIDI pitch limits: finite audio,
    // valid memory access and at least one audible mid-range configuration.
    for(int model=0;model<SynthModels;model++){
        double sound=0;
        for(int setting:{0,50,100})for(int note:{0,60,127}){
            p.model=model;p.timbre=setting;p.colour=setting;patch(e,p);e.push({Command::Panic});e.push({Command::On,0,note,100,0});
            double en=energy(renderFrames(e,6000));if(note==60)sound+=en;
        }
        printf("Model %02d: %g\n",model,sound);assert(sound>1e-9);
    }
    // Compare identical oscillators: blank-row TIM changes only the selected lane,
    // keeps the envelope running, and resets to defaults on the next note.
    Engine baseline,automated;
    p={};p.model=1;p.timbre=10;p.colour=20;p.attack=0;p.sustain=100;
    for(auto* x:{&baseline,&automated}){
        x->samples[0].synth=true;patch(*x,p);
        x->push({Command::Edit,0,0,60,100,0,Pan,0});x->push({Command::Edit,0,15,67,100,0,Pan,100});
        x->push({Command::Edit,2,0,60,100,0,Pan,0});x->push({Command::Edit,3,0,-2,100,-1});x->push({Command::Play});
    }
    automated.push({Command::Edit,1,0,-1,100,-1,Timbre,90});
    auto b0=renderFrames(baseline,6000),b1=renderFrames(automated,6000);assert(b0==b1);
    b0=renderFrames(baseline,6000);b1=renderFrames(automated,6000);double diff=0;
    for(int i=0;i<6000;i++){diff+=std::abs(b0[2*i]-b1[2*i]);assert(b0[2*i+1]==b1[2*i+1]);}assert(diff>10);
    b0=renderFrames(baseline,6000);b1=renderFrames(automated,6000);for(int i=1000;i<6000;i++)assert(b0[2*i]==b1[2*i]);
    renderFrames(automated,6000);b1=renderFrames(automated,6000);for(int i=0;i<6000;i++)assert(b1[2*i]==0);
    automated.push({Command::Stop});assert(energy(renderFrames(automated,1000))==0);
    // Zero sustain percussion envelopes end even without a note-off.
    p={};p.sustain=0;p.attack=0;p.decay=0;patch(e,p);e.push({Command::Panic});e.push({Command::On,0,60,127,0});renderFrames(e,1000);assert(energy(renderFrames(e,1000))==0);
    // Changing models/parameters while held stays finite; all voices can be stolen.
    p.sustain=100;patch(e,p);for(int i=0;i<80;i++)e.push({Command::On,i%Tracks,48+i%36,50,0});renderFrames(e,256);
    for(int m=0;m<SynthModels;m++){p.model=m;patch(e,p);renderFrames(e,256);}
    e.push({Command::Panic});assert(energy(renderFrames(e,1000))==0);
    // Plaits ids follow its own engine list. A second oscillator makes zero-crossing pitch checks misleading.
    SynthPatch plaits;plaits.engine=PlaitsEngine;plaits.timbre=50;plaits.colour=50;plaits.attack=0;plaits.sustain=100;plaits.release=40;
    for(int model=0;model<PlaitsModels;model++){
        double sound=0;plaits.model=model;
        for(int harmonics:{0,50,100}){plaits.harmonics=harmonics;patch(e,plaits);e.push({Command::Panic});e.push({Command::On,0,60,110,0});sound=std::max(sound,energy(renderFrames(e,24000)));}
        printf("Plaits %02d: %g\n",model,sound);assert(sound>1e-4);
    }
    p={};p.engine=BraidsEngine;p.model=3;p.timbre=0;p.colour=0;p.attack=0;p.sustain=100;p.release=20;
    patch(e,p);e.push({Command::Panic});e.push({Command::On,0,69,127,0});
    auto back=renderFrames(e,48000);double backHz=frequency(back);printf("Braids A4 after Plaits: %.3f Hz\n",backHz);assert(std::abs(backHz-440)<2);
    puts("PASS: Braids models, pitch/octave, release/sustain/audition, blank-row automation, lane isolation, default reset, OFF, percussion envelope, live model changes, stealing, Plaits models and Braids pitch after Plaits");
}
