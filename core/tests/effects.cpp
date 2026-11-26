#include "engine/Engine.hpp"
#include <cassert>
#include <iostream>
using namespace tracker;
static double rms(const std::vector<float>& b,int start,int end,int channel=0){double sum=0;for(int i=start;i<end;i++){float f=b[i*2+channel];assert(std::isfinite(f)&&std::abs(f)<=1);sum+=f*f;}return std::sqrt(sum/(end-start));}
static Sample sine(double hz){Sample s;s.pcm.resize(48000*2);for(int i=0;i<48000;i++)s.pcm[i*2]=s.pcm[i*2+1]=.3*std::sin(2*3.141592653589793*hz*i/Rate);return s;}
static double filtered(int mode,double hz,int stepFX=0){Engine e;e.samples[0]=sine(hz);e.push({Command::InstrumentEffects,0,mode,50,0});if(stepFX){e.push({Command::Edit,0,0,60,127,0,stepFX,50});e.push({Command::Play});}else e.push({Command::On,0,60,127,0});std::vector<float> b(12000*2);e.render(b.data(),12000);return rms(b,2000,10000);}
int main(){
    double low=filtered(0,100),high=filtered(0,8000);
    assert(filtered(1,100)>low*.85&&filtered(1,8000)<high*.03);
    assert(filtered(2,100)<low*.04&&filtered(2,8000)>high*.7);
    // Row overrides take priority over the opposite instrument filter, including live defaults.
    assert(filtered(2,100,LowPass)>low*.85);assert(filtered(1,8000,HighPass)>high*.7);
    // Echo at one eighth note, 120 BPM = 12000 frames; stereo cross-feedback repeats on the right.
    Engine e;e.samples[0].pcm.assign(480*2,0);for(int i=0;i<480;i++)e.samples[0].pcm[i*2]=.4;
    e.push({Command::InstrumentEffects,0,0,70,100});e.push({Command::DelayEffects,1,50,100});e.push({Command::On,0,60,127,0});
    std::vector<float> b(40000*2);e.render(b.data(),40000);
    assert(rms(b,100,400)>.1);assert(rms(b,1000,11000)==0);assert(rms(b,12100,12400)>.1);
    assert(rms(b,24100,24400,1)>.04&&rms(b,24100,24400,0)==0);assert(rms(b,36100,36400)<rms(b,12100,12400));
    e.push({Command::Stop});e.render(b.data(),40000);assert(rms(b,0,40000)==0&&rms(b,0,40000,1)==0);
    // Per-step send works even when the instrument sends nothing, with a different tempo/division.
    e.push({Command::InstrumentEffects,0,0,70,0});e.push({Command::Tempo,60});e.push({Command::DelayEffects,0,0,100});e.push({Command::Edit,0,0,60,127,0,DelaySend,100});e.push({Command::Play});e.render(b.data(),40000);assert(rms(b,12100,12400)>.1);
    e.push({Command::Panic});e.render(b.data(),40000);assert(rms(b,0,40000)==0);
    // A zero row send overrides a nonzero instrument send.
    e.push({Command::Stop});e.push({Command::InstrumentEffects,0,0,70,100});e.push({Command::Edit,0,0,60,127,0,DelaySend,0});e.push({Command::Play});e.render(b.data(),40000);assert(rms(b,12100,12400)==0);
    // Extremes, parameter sweeps, long echoes: bounded finite output and reset clears tails.
    e.push({Command::Stop});e.samples[0]=sine(300);e.push({Command::DelayEffects,0,85,100});e.push({Command::On,0,60,127,0});
    for(int i=0;i<30;i++){e.push({Command::InstrumentEffects,0,i%3,(i*17)%101,100});e.push({Command::Tempo,40+(i*19)%201});e.render(b.data(),40000);rms(b,0,40000);rms(b,0,40000,1);}
    e.resetVoices();e.render(b.data(),40000);assert(rms(b,0,40000)==0&&rms(b,0,40000,1)==0);
    // Blank rows filter only the sustained sequencer lane. A new note restores its defaults.
    Engine sweep;sweep.samples[0]=sine(8000);for(size_t i=0;i<sweep.samples[0].pcm.size()/2;i++)sweep.samples[0].pcm[i*2+1]=0;
    sweep.samples[1]=sine(8000);for(size_t i=0;i<sweep.samples[1].pcm.size()/2;i++)sweep.samples[1].pcm[i*2]=0;
    sweep.push({Command::Edit,0,0,60,127,0});sweep.push({Command::Edit,0,15,60,127,1});
    sweep.push({Command::Edit,1,0,-1,100,-1,LowPass,20});sweep.push({Command::Edit,2,0,60,127,0});
    sweep.push({Command::Edit,3,0,-1,100,-1,HighPass,100});sweep.push({Command::Play});
    std::vector<float> row(6000*2);sweep.render(row.data(),6000);double dry=rms(row,4000,5500);assert(dry>.05);
    sweep.render(row.data(),6000);assert(rms(row,4000,5500)<dry*.01&&rms(row,4000,5500,1)>dry*.95);
    sweep.render(row.data(),6000);assert(rms(row,4000,5500)>dry*.95);
    sweep.render(row.data(),6000);assert(rms(row,4000,5500)<dry*.03&&rms(row,4000,5500,1)>dry*.95);
    // Blank PAN rows preserve playback position (source grows each row), without restarting envelopes.
    Engine pan;pan.samples[0].pcm.resize(24000*2);for(int i=0;i<24000;i++)pan.samples[0].pcm[i*2]=pan.samples[0].pcm[i*2+1]=.2f*(1+i/6000);
    pan.push({Command::Edit,0,0,60,127,0});pan.push({Command::Edit,1,0,-1,100,-1,Pan,0});pan.push({Command::Edit,2,0,-1,100,-1,Pan,100});pan.push({Command::Play});
    pan.render(row.data(),6000);pan.render(row.data(),6000);assert(std::abs(row[10000]-std::tanh(.4f*.45f))<.001&&std::abs(row[10001])<.001);
    pan.render(row.data(),6000);assert(std::abs(row[10001]-std::tanh(.6f*.45f))<.001&&std::abs(row[10000])<.001);
    pan.push({Command::Stop});pan.push({Command::Play,1});pan.render(row.data(),6000);assert(rms(row,0,6000)==0); // automation alone never makes a voice
    pan.push({Command::Stop});pan.push({Command::Play});pan.render(row.data(),6000);assert(std::abs(row[10000]-row[10001])<.0001);
    // Blank DLY starts sending an existing voice; the echo arrives after that sample has finished.
    Engine send;send.samples[0].pcm.assign(12000*2,.3f);send.push({Command::DelayEffects,1,0,100});
    send.push({Command::Edit,0,0,60,127,0});send.push({Command::Edit,1,0,-1,100,-1,DelaySend,100});send.push({Command::Play});
    send.render(b.data(),30000);assert(rms(b,13000,17000)==0&&rms(b,20000,22000)>.08);
    {   // Drive: dirtier without getting much louder; each type changes the wave; 0 is untouched.
        auto play=[](int drive,int type,std::vector<float>& out){Engine e;e.samples[0]=sine(200);e.push({Command::InstrumentDrive,0,drive,type,0});e.push({Command::On,0,60,127,0});out.assign(12000*2,0);e.render(out.data(),12000);};
        std::vector<float> clean,dirty;play(0,DriveSoft,clean);
        for(int type=0;type<DriveTypes;type++){
            play(80,type,dirty);double diff=0;for(int i=2000;i<10000;i++)diff+=std::abs(dirty[i*2]-clean[i*2]);
            assert(diff/8000>.01);assert(rms(dirty,2000,10000)<rms(clean,2000,10000)*2.5&&rms(dirty,2000,10000)>rms(clean,2000,10000)*.4);
        }
        std::vector<float> zero;play(0,DriveFold,zero);assert(zero==clean);
        // EQ: +12 dB low shelf lifts 60 Hz about four times and leaves 5 kHz; a mid cut at 1 kHz.
        auto eq=[](double hz,int low,int mid,int freq,int high){Engine e;e.samples[0]=sine(hz);e.push({Command::InstrumentEQ,0,low,mid,freq,high});e.push({Command::On,0,60,127,0});std::vector<float> b(24000*2);e.render(b.data(),24000);return rms(b,8000,20000);};
        assert(eq(60,12,0,50,0)>eq(60,0,0,50,0)*3);assert(std::abs(eq(5000,12,0,50,0)/eq(5000,0,0,50,0)-1)<.1);
        int k=0;while(eqMidHz(k)<1000)k++;
        assert(eq(1000,0,-12,k,0)<eq(1000,0,0,k,0)*.35);assert(eq(12000,0,0,50,12)>eq(12000,0,0,50,0)*3);
        // Reverb: a short click with a send leaves a tail after it; without a send there's none; R
        // on a step sends that note; Stop clears the tail.
        auto tail=[](int send,int stepR){Engine e;e.samples[0].pcm.assign(480*2,.4f);e.push({Command::InstrumentDrive,0,0,0,send});e.push({Command::ReverbEffects,70,60,100});
            if(stepR>=0){e.push({Command::Edit,0,0,60,127,0,ReverbSend,stepR});e.push({Command::Play});}else e.push({Command::On,0,60,127,0});
            std::vector<float> b(24000*2);e.render(b.data(),24000);return std::make_pair(rms(b,6000,12000),rms(b,6000,12000,1));};
        assert(tail(100,-1).first>.002&&tail(100,-1).second>.002);assert(tail(0,-1).first==0);
        assert(tail(0,100).first>.002);assert(tail(100,0).first==0);
        Engine e;e.samples[0].pcm.assign(480*2,.4f);e.push({Command::InstrumentDrive,0,0,0,100});e.push({Command::On,0,60,127,0});
        std::vector<float> b(24000*2);e.render(b.data(),24000);e.push({Command::Stop});e.render(b.data(),24000);assert(rms(b,0,24000)==0);
        std::cout<<"PASS: drive types (bounded level), EQ shelves and bell, reverb send, R step effect, Stop clears the reverb\n";
    }
    std::cout<<"PASS: low/high-pass frequency response, row filter overrides, timed echoes, stereo feedback decay, tempo sync, row delay sends, zero-send override, Stop/Panic/reset clearing tails, bounded parameter sweeps, blank-row filter/pan/delay automation, lane isolation, no retrigger, new-note defaults\n";
}
