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
    // Markers stay on one source. A step's slice plays that region; trim, reverse and pitch apply to it.
    Engine chopped;Sample regions;regions.pcm.resize(4000*2);
    for(int f=0;f<4000;f++)regions.pcm[f*2]=regions.pcm[f*2+1]=f<500?.2f:f<1000?.9f:.4f;
    regions.edit.chops={1000};buildSampleSlices(regions);assert(regions.slices.size()==2&&regions.slices[0].start==0&&regions.slices[0].end==1000&&!regions.slices[0].reverse);
    chopped.samples[0]=regions;
    auto playSlice=[&](int note,int effect,int value,bool reverse){Sample shaped=regions;shaped.edit.reverse=reverse;if(reverse)shaped.edit.chops={1000};buildSampleSlices(shaped);chopped.samples[0]=shaped;chopped.push({Command::Panic});std::vector<float> idle(32*2);chopped.render(idle.data(),32);chopped.push({Command::Edit,0,0,note,127,0,effect,value});chopped.push({Command::Play});std::vector<float> audio(1600*2);chopped.render(audio.data(),1600);chopped.push({Command::Stop});chopped.render(idle.data(),32);return audio;};
    auto forward=playSlice(60,Slice,1,false),backward=playSlice(60,Slice,1,true),second=playSlice(60,Slice,2,false),pitched=playSlice(72,Slice,1,false);
    assert(forward[200*2]>.05f&&forward[200*2]<.12f);assert(backward[200*2]>.25f);assert(second[200*2]>.12f&&second[200*2]<.2f);
    assert(forward[600*2]>.2f&&pitched[600*2]==0); // an octave up finishes the 1000-frame slice in 500 frames
    regions.edit.chops.clear();regions.slices.clear();chopped.samples[0]=regions;auto whole=playSlice(60,Slice,1,false);assert(whole[1200*2]>.12f&&whole[1200*2]<.2f); // no chops: SLC still plays the whole sample
    regions.edit.start=1000;regions.edit.chops={2000};regions.edit.end=3000;buildSampleSlices(regions);assert(regions.slices.size()==2&&regions.slices[0].start==1000&&regions.slices[0].end==2000);
    chopped.samples[0]=regions;auto trimmed=playSlice(60,Slice,1,false);assert(trimmed[200*2]>.12f&&trimmed[200*2]<.2f);
    regions.edit.normalize=true;buildSampleSlices(regions);assert(regions.slices[0].gain>.8f);chopped.samples[0]=regions;auto normalised=playSlice(60,Slice,1,false);assert(normalised[200*2]>trimmed[200*2]);
    std::cout<<"PASS: exact stereo trim/reverse/fades, linked -1 dB normalization, silence/tiny samples, idempotent edits/reset, source immutability, bounds and edited audio playback/offset, even chops, per-slice reverse/pitch/trim/normalise and unchopped slice fallback\n";
}
