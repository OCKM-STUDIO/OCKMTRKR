#include "../src/Engine.hpp"
#include "../src/MidiParser.hpp"
#include <cassert>
#include <iostream>
#include <tuple>
using namespace tracker;
float peak(const std::vector<float>& b){float p=0;for(float x:b){assert(std::isfinite(x));assert(std::abs(x)<=1);p=std::max(p,std::abs(x));}return p;}
int main(){
 Engine e; e.samples[0]=demo(0);std::vector<float> b(4800*2);
 e.render(b.data(),4800);assert(peak(b)==0);
 e.push({Command::On,0,60,100});e.render(b.data(),4800);assert(peak(b)>.1);
 e.push({Command::Off,0,60});e.render(b.data(),4800);e.render(b.data(),4800);assert(peak(b)==0);
 e.push({Command::Sustain,1});e.push({Command::On,0,60,100});e.render(b.data(),4800);e.push({Command::Off,0,60});e.render(b.data(),4800);assert(peak(b)>.05);e.push({Command::Sustain,0});e.render(b.data(),4800);e.render(b.data(),4800);assert(peak(b)==0);
 e.samples[0].oneShot=true;e.push({Command::On,0,60,100});e.render(b.data(),4800);e.push({Command::Off,0,60});e.render(b.data(),4800);assert(peak(b)>.05);e.push({Command::Panic});e.render(b.data(),4800);assert(peak(b)==0);
 // An octave up must traverse the source twice as fast.
 e.samples[0].pcm.assign(4800*2,.5);e.push({Command::On,0,72,100});e.render(b.data(),4800);assert(peak(b)>.05);for(size_t i=2500*2;i<b.size();i++)assert(b[i]==0);
 e.push({Command::Edit,0,0,60,100,0});e.push({Command::Edit,1,0,64,80,0});e.push({Command::Play});e.render(b.data(),4800);assert(e.row==0&&e.lastNote==60);e.render(b.data(),4800);assert(e.row==1&&e.lastNote==64);e.push({Command::Stop});e.render(b.data(),4800);assert(!e.playing&&peak(b)==0);
 // Full ring must fail safe and silence instead of leaving notes stuck.
 for(int i=0;i<20000;i++)e.push({Command::On,0,60,127});e.render(b.data(),4800);assert(!e.playing&&peak(b)==0);
 e.samples[0].pcm={.5,.5};e.push({Command::On,0,127,127});e.render(b.data(),4800);assert(peak(b)<.01);
 // Same track switches instruments; the 16th track overlaps independently.
 Engine lanes;for(int i:{0,1,47})lanes.samples[i].pcm.resize(48000*4*2);
 for(size_t f=0;f<48000*4;f++){lanes.samples[0].pcm[f*2]=.2f;lanes.samples[47].pcm[f*2]=-.4f;lanes.samples[1].pcm[f*2+1]=.3f;}
 lanes.push({Command::Edit,0,0,60,127,0});lanes.push({Command::Edit,1,0,60,127,47});lanes.push({Command::Edit,2,0,-2,100,-1});lanes.push({Command::Edit,0,15,60,127,1});lanes.push({Command::Play});
 std::vector<float> rowAudio(6000*2);lanes.render(rowAudio.data(),6000);assert(rowAudio[10000]>.08&&rowAudio[10001]>.12);
 lanes.render(rowAudio.data(),6000);assert(rowAudio[10000]<-.16&&rowAudio[10001]>.12);
 lanes.render(rowAudio.data(),6000);assert(rowAudio[10000]==0&&rowAudio[10001]>.12);
 lanes.render(rowAudio.data(),6000);assert(rowAudio[10000]==0&&rowAudio[10001]>.12); // blank rows hold the other lane
 lanes.push({Command::Stop});lanes.render(rowAudio.data(),6000);assert(peak(rowAudio)==0);
 // Live audition uses the selected bank instrument independently of lane number.
 lanes.push({Command::On,15,60,127,47});lanes.render(rowAudio.data(),6000);assert(rowAudio[10000]<-.16&&rowAudio[10001]==0);
 // Per-note effects: stereo balance, source offset and probability endpoints.
 Engine fx;fx.samples[0].pcm.assign(48000*2,.4f);
 fx.push({Command::Edit,0,0,60,127,0,Pan,0});fx.push({Command::Play});fx.render(rowAudio.data(),6000);
 assert(rowAudio[10000]>.1f&&rowAudio[10001]==0);
 fx.push({Command::Edit,0,0,60,127,0,Pan,100});fx.push({Command::Play});fx.render(rowAudio.data(),6000);
 assert(rowAudio[10000]==0&&rowAudio[10001]>.1f);
 fx.push({Command::Edit,0,0,60,127,0,Chance,0});fx.push({Command::Play});fx.render(rowAudio.data(),6000);assert(peak(rowAudio)==0);
 fx.push({Command::Edit,0,0,60,127,0,Chance,100});fx.push({Command::Play});fx.render(rowAudio.data(),6000);assert(peak(rowAudio)>.1f);
 std::fill(fx.samples[0].pcm.begin(),fx.samples[0].pcm.begin()+48000,0.f);
 fx.push({Command::Edit,0,0,60,127,0,Offset,50});fx.push({Command::Play});fx.render(rowAudio.data(),6000);assert(peak(rowAudio)>.1f);
 fx.push({Command::Edit,0,0,60,127,0,Offset,0});fx.push({Command::Play});fx.render(rowAudio.data(),6000);assert(peak(rowAudio)==0);
 fx.push({Command::Edit,31,15,60,127,0,Offset,75});fx.push({Command::Play,31});fx.render(rowAudio.data(),6000);assert(fx.row==31&&peak(rowAudio)>.1f);
 // Swing delays alternate sixteenth rows while preserving each pair's duration.
 Engine groove;groove.push({Command::Swing,60});groove.push({Command::Play});
 std::vector<float> swung(24000*2);groove.render(swung.data(),7200);assert(groove.row==0);
 groove.render(swung.data(),1);assert(groove.row==1);groove.render(swung.data(),4799);assert(groove.row==1);
 groove.render(swung.data(),1);assert(groove.row==2);
 groove.push({Command::Play,31});groove.render(swung.data(),4800);assert(groove.row==31);groove.render(swung.data(),1);assert(groove.row==0);
 groove.push({Command::Swing,50});groove.push({Command::Play});groove.render(swung.data(),6000);assert(groove.row==0);groove.render(swung.data(),1);assert(groove.row==1);
 MidiParser parser;std::vector<std::tuple<int,int,int>> messages;auto emit=[&](int s,int a,int b){messages.emplace_back(s,a,b);};
 for(uint8_t x:std::vector<uint8_t>{0x90,60,0xf8,100,61,0,0x80,60,0,0xf0,0x7d,1,2,0xf7,0x91,64,127})parser.feed(x,emit);
 assert(messages.size()==5);assert(messages[0]==std::make_tuple(0xf8,0,0));assert(messages[1]==std::make_tuple(0x90,60,100));assert(messages[2]==std::make_tuple(0x90,61,0));assert(messages[4]==std::make_tuple(0x91,64,127));
 std::cout<<"PASS: sampler audio, release, sustain, one-shot, pitch, sequencer timing, 16 tracks, per-step instruments, lane isolation, OFF steps, pan, offset, probability, play from cursor, stop, overflow, tiny sample, MIDI running status and realtime interleaving\n";
}
