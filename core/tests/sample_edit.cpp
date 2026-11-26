#include "engine/Engine.hpp"
#include <cassert>
#include <iostream>
using namespace tracker;
static bool near(float a,float b){return std::abs(a-b)<.00001f;}
int main(){
    Sample original;original.root=48;original.oneShot=true;original.pcm={.1f,-.2f,.2f,-.4f,.3f,-.6f,.4f,-.8f,.5f,-1.f};const auto unchanged=original.pcm;
    Sample edited;assert(prepareSampleEdit(original,{1,4,0,0,false,false},edited));assert(edited.pcm==std::vector<float>({.2f,-.4f,.3f,-.6f,.4f,-.8f}));assert(original.pcm==unchanged&&*edited.original==unchanged&&edited.root==48&&edited.oneShot);
    Sample reverse;assert(prepareSampleEdit(edited,{1,4,0,0,true,false},reverse));assert(reverse.pcm==std::vector<float>({.4f,-.8f,.3f,-.6f,.2f,-.4f}));assert(reverse.original==edited.original); // edits always read the original, never accumulate
    Sample reset;assert(prepareSampleEdit(reverse,{},reset));assert(reset.pcm==unchanged);
    Sample faded;assert(prepareSampleEdit(original,{0,-1,2,2,false,false},faded));assert(faded.pcm[0]==0&&faded.pcm[1]==0&&near(faded.pcm[2],.1f)&&near(faded.pcm[4],.3f)&&near(faded.pcm[6],.2f)&&faded.pcm[8]==0);
    Sample normalized;assert(prepareSampleEdit(original,{1,4,0,0,true,true},normalized));assert(near(normalized.pcm[1],-.891250938f));for(size_t i=0;i<normalized.pcm.size();i+=2)assert(near(normalized.pcm[i]*-2,normalized.pcm[i+1]));
    assert(prepareSampleEdit(original,{0,-1,2,2,true,true},normalized));assert(normalized.pcm[0]==0&&normalized.pcm[8]==0);float peak=0;for(float x:normalized.pcm)peak=std::max(peak,std::abs(x));assert(near(peak,.891250938f));
    Sample twice;assert(prepareSampleEdit(normalized,normalized.edit,twice));assert(twice.pcm==normalized.pcm&&twice.original==normalized.original);
    Sample silence;silence.pcm.assign(100,0);assert(prepareSampleEdit(silence,{0,-1,0,0,false,true},twice));for(float x:twice.pcm)assert(x==0&&std::isfinite(x));
    Sample tiny;tiny.pcm={.4f,-.8f};assert(prepareSampleEdit(tiny,{0,-1,0,0,true,true},twice));assert(twice.pcm.size()==2&&near(twice.pcm[1],-.891250938f));
    for(SampleEdit bad:std::vector<SampleEdit>{{-1,-1,0,0},{2,2,0,0},{0,6,0,0},{0,-2,0,0},{0,5,5,0},{0,5,0,5},{0,5,-1,0}}){auto before=twice.pcm;assert(!prepareSampleEdit(original,bad,twice));assert(twice.pcm==before);}
    Sample empty;assert(!prepareSampleEdit(empty,{},twice));empty.synth=true;assert(!prepareSampleEdit(empty,{},twice));
    // The engine plays the trimmed/reversed buffer; its offset remains relative to the edited audio.
    Engine engine;Sample source;source.pcm.resize(2400*2);for(int f=0;f<2400;f++)source.pcm[f*2]=source.pcm[f*2+1]=f<1200?.2f:.8f;
    assert(prepareSampleEdit(source,{600,1800,0,0,true,false},engine.samples[0]));engine.push({Command::Edit,0,0,60,127,0,Offset,50});engine.push({Command::Play});std::vector<float> audio(2000*2);engine.render(audio.data(),2000);assert(audio[300*2]>.07&&audio[300*2]<.1);for(size_t i=600*2;i<audio.size();i++)assert(audio[i]==0);
    SampleEdit marked{0,-1,0,0,false,false};assert(setEvenChops(marked,4000,8)&&marked.chops.size()==7&&marked.chops.front()==500&&marked.chops.back()==3500);
    assert(!setEvenChops(marked,4,8));SampleEdit outside{0,4,0,0,false,false};outside.chops={0,2,2,4};assert(!validSampleEdit(outside,4));
    assert(original.pcm==unchanged);
    // Markers stay on one source. With slices on keys, C-4 plays slice 1, C#4 slice 2; trim, reverse,
    // TUNE and the K effect apply to the slice; a slice the sample doesn't have is silent.
    Engine chopped;Sample regions;regions.pcm.resize(4000*2);
    for(int f=0;f<4000;f++)regions.pcm[f*2]=regions.pcm[f*2+1]=f<500?.2f:f<1000?.9f:.4f;
    regions.edit.chops={1000};buildSampleSlices(regions);assert(regions.slices.size()==2&&regions.slices[0].start==0&&regions.slices[0].end==1000&&!regions.slices[0].reverse);
    regions.sliceKeys=true;chopped.samples[0]=regions;
    auto playSlice=[&](int note,int effect,int value,bool reverse,int tune=0){Sample shaped=regions;shaped.edit.reverse=reverse;shaped.tune=tune;if(reverse)shaped.edit.chops={1000};buildSampleSlices(shaped);chopped.samples[0]=shaped;chopped.push({Command::Panic});std::vector<float> idle(32*2);chopped.render(idle.data(),32);chopped.push({Command::Edit,0,0,note,127,0,effect,value});chopped.push({Command::Play});std::vector<float> audio(1600*2);chopped.render(audio.data(),1600);chopped.push({Command::Stop});chopped.render(idle.data(),32);return audio;};
    auto silent=[](const std::vector<float>& a){for(float x:a)if(x!=0)return false;return true;};
    auto forward=playSlice(SliceBaseNote,NoEffect,0,false),backward=playSlice(SliceBaseNote,NoEffect,0,true),second=playSlice(SliceBaseNote+1,NoEffect,0,false);
    auto keyUp=playSlice(SliceBaseNote,Pitch,PitchCentre+12,false),tunedUp=playSlice(SliceBaseNote,NoEffect,0,false,12);
    assert(forward[200*2]>.05f&&forward[200*2]<.12f);assert(backward[200*2]>.25f);assert(second[200*2]>.12f&&second[200*2]<.2f);
    assert(forward[600*2]>.2f&&keyUp[600*2]==0&&tunedUp[600*2]==0); // K+12 or TUNE +12 finish the 1000-frame slice in 500 frames
    assert(silent(playSlice(SliceBaseNote+2,NoEffect,0,false))&&silent(playSlice(SliceBaseNote-1,NoEffect,0,false))); // no slice 3; below C-4
    regions.edit.chops.clear();regions.slices.clear();chopped.samples[0]=regions;auto whole=playSlice(SliceBaseNote,NoEffect,0,false);assert(whole[1200*2]>.12f&&whole[1200*2]<.2f); // no chops: #01 is the whole sample
    assert(silent(playSlice(SliceBaseNote+1,NoEffect,0,false)));
    regions.edit.start=1000;regions.edit.chops={2000};regions.edit.end=3000;buildSampleSlices(regions);assert(regions.slices.size()==2&&regions.slices[0].start==1000&&regions.slices[0].end==2000);
    chopped.samples[0]=regions;auto trimmed=playSlice(SliceBaseNote,NoEffect,0,false);assert(trimmed[200*2]>.12f&&trimmed[200*2]<.2f);
    regions.edit.normalize=true;buildSampleSlices(regions);assert(regions.slices[0].gain>.8f);chopped.samples[0]=regions;auto normalised=playSlice(SliceBaseNote,NoEffect,0,false);assert(normalised[200*2]>trimmed[200*2]);
    // Without slices on keys, notes transpose from ROOT, and TUNE adds to it: C-5 = C-4 tuned up 12.
    {Sample pitched;pitched.pcm.resize(4000*2);for(int f=0;f<4000;f++)pitched.pcm[f*2]=pitched.pcm[f*2+1]=f<1000?.5f:0.f;
     auto play=[&](int note,int tune){Sample s=pitched;s.tune=tune;chopped.samples[0]=s;chopped.push({Command::Panic});std::vector<float> idle(32*2);chopped.render(idle.data(),32);chopped.push({Command::Edit,0,0,note,127,0,NoEffect,0});chopped.push({Command::Play});std::vector<float> audio(1600*2);chopped.render(audio.data(),1600);chopped.push({Command::Stop});chopped.render(idle.data(),32);return audio;};
     auto c4=play(60,0),c5=play(72,0),tuned=play(60,12);assert(c4[700*2]>.2f&&c5[700*2]==0&&tuned[700*2]==0&&c5[300*2]>.2f);}
    // Transients: hits are found roughly where they are; a soft hit landing while a loud one
    // still rings is found only at high sensitivity; markers snap to zero crossings.
    {std::vector<float> beat(48000*2*2,0.f);
     auto hit=[&](int at,float gain){for(int f=0;f<6000;f++){float v=gain*std::exp(-f/1500.f)*std::sin(f*.07f);beat[size_t(at+f)*2]=beat[size_t(at+f)*2+1]=v;}};
     for(int f=0;f<96000;f++){float n=.001f*std::sin(f*.31f);beat[size_t(f)*2]+=n;beat[size_t(f)*2+1]+=n;}
     hit(0,.9f);hit(24000,.9f);hit(48000,.9f);
     for(int f=0;f<6000;f++){float v=.12f*std::exp(-f/1500.f)*std::sin(f*.05f);beat[size_t(54000+f)*2]+=v;beat[size_t(54000+f)*2+1]+=v;}   // soft, under the ring
     hit(72000,.9f);
     auto all=findTransients(beat,0,-1,90),loud=findTransients(beat,0,-1,10);
     assert(all.size()==4&&loud.size()==3);   // the first hit is at the very start, so it isn't a chop
     assert(std::abs(all[0]-24000)<100&&std::abs(all[1]-48000)<100&&std::abs(all[2]-54000)<100&&std::abs(all[3]-72000)<100);   // within 2 ms
     for(int m:all){float a=beat[size_t(m-1)*2]+beat[size_t(m-1)*2+1],b=beat[size_t(m)*2]+beat[size_t(m)*2+1];assert((a<=0)!=(b<=0)||a==b);}
     for(int m:all)assert(m<=24000+100||m>=48000-100);   // at or before each attack, never well after
     assert(findTransients(beat,0,-1,90,2).size()==2);
     assert(snapToZero(beat,24010)!=24010||beat[24010*2]==0);}
    std::cout<<"PASS: exact stereo trim/reverse/fades, linked -1 dB normalization, silence/tiny samples, idempotent edits/reset, source immutability, bounds and edited audio playback/offset, even chops, slices on keys (C-4 = slice 1, missing slices silent), per-slice reverse/trim/normalise, TUNE and K, and #01 as the whole unchopped sample\n";
}
