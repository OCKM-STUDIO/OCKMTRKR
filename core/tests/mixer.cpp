#include "engine/Engine.hpp"
#include <cassert>
#include <cstdio>
using namespace tracker;
static std::vector<float> render(Engine& e,int n=4800){std::vector<float> b(n*2);e.render(b.data(),n);for(float x:b)assert(std::isfinite(x)&&std::abs(x)<=1);return b;}
static double energy(const std::vector<float>& b){double sum=0;for(float x:b)sum+=x*x;return sum/b.size();}
static void mix(Engine& e,int t,int level=100,int pan=50,bool mute=false,bool solo=false){e.push({Command::TrackMixer,t,level,pan,int(mute),int(solo)});}
int main(){
    Engine e;e.samples[0].pcm.assign(48000*16,.2f);
    mix(e,0,100,0);mix(e,15,100,100);e.push({Command::On,0,60,127,0});e.push({Command::On,15,60,127,0});
    auto b=render(e);float normal=std::tanh(.2f*.45f);assert(std::abs(b.back()-normal)<.0001&&std::abs(b[b.size()-2]-normal)<.0001);
    // Same instrument, independent track level and pan; live voices use the mixer.
    mix(e,0,50,0);b=render(e);assert(std::abs(b[b.size()-2]-std::tanh(.1f*.45f))<.0001);assert(std::abs(b.back()-normal)<.0001);
    // Mute fades instead of discontinuously dropping the first sample.
    mix(e,0,50,0,true);b=render(e);assert(b[0]>.01&&b[b.size()-2]==0&&b.back()>.08);
    assert(e.trackPeaks[15]>.19);render(e);assert(e.trackPeaks[0]==0);
    mix(e,0,50,0,true,true);render(e);assert(energy(render(e))==0); // mute overrides solo
    mix(e,15,100,100,false,true);b=render(e);assert(b[b.size()-2]==0&&b.back()>.08);
    mix(e,0,100,0,false,true);b=render(e);assert(b[b.size()-2]>.08&&b.back()>.08); // additive solo
    mix(e,0,100,0);b=render(e);assert(b[b.size()-2]==0&&b.back()>.08); // one remaining solo
    mix(e,15,100,100);b=render(e);assert(b[b.size()-2]>.08&&b.back()>.08); // clear restores
    mix(e,15,0,100);b=render(e);assert(b.back()==0);e.push({Command::Panic});assert(energy(render(e))==0);assert(e.trackPeaks[0]==0);
    // Mixer pan follows per-step PAN rather than replacing it. Sequencer lane 16 works.
    Engine sequence;sequence.samples[0].pcm.assign(48000*4,.2f);sequence.push({Command::Edit,0,15,60,127,0,Pan,0});mix(sequence,15,100,100);sequence.push({Command::Play});render(sequence);assert(energy(render(sequence))==0);
    mix(sequence,15,100,50);b=render(sequence);assert(b[b.size()-2]>.08&&b.back()==0);
    // Held synth resumes after unmute; it is not stopped or retriggered by mute.
    Engine synth;synth.samples[0].synth=true;mix(synth,2,100,50,true);render(synth);synth.push({Command::On,2,60,100,0});assert(energy(render(synth))==0);
    mix(synth,2);assert(energy(render(synth))>.001);synth.push({Command::Off,0,60});render(synth);assert(energy(render(synth))==0);
    // Sends follow the fader/mute. Audio already in the shared delay still decays.
    Engine echo;echo.samples[0].pcm.assign(48000*8,.2f);echo.push({Command::DelayEffects,0,0,100});echo.push({Command::InstrumentEffects,0,0,70,100});echo.push({Command::On,0,60,127,0});render(echo,7000);
    mix(echo,0,100,50,true);assert(energy(render(echo,4000))>.001);render(echo,12000);assert(energy(render(echo))==0);
    // Unity is unchanged; +6/+12 dB boost reaches the actual audio and meters.
    Engine boost;boost.samples[0].pcm.assign(48000*8,.1f);boost.push({Command::On,3,60,127,0});auto unity=render(boost);
    mix(boost,3,200);auto twice=render(boost);mix(boost,3,400);auto four=render(boost);
    assert(std::abs(std::atanh(twice.back())/std::atanh(unity.back())-2)<.001);
    assert(std::abs(std::atanh(four.back())/std::atanh(unity.back())-4)<.001);assert(boost.trackPeaks[3]>.399f&&boost.trackPeaks[0]==0);
    mix(boost,3,999);auto clamped=render(boost);assert(std::abs(clamped.back()-four.back())<.0001);
    mix(boost,3,400,50,true);render(boost);assert(energy(render(boost))==0);
    // Defensive command bounds must not access a nonexistent track.
    mix(e,-1);mix(e,16);mix(e,0,-99,999);render(e);
    puts("PASS: unity/+6/+12 dB boost, track level/pan, smoothing, mute, additive solo, mute priority, shared instrument isolation, live notes/synths, sequence PAN composition, post-fader delay sends/tails, meters and command bounds");
}
