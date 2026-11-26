#pragma once
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace tracker {
constexpr int MaxSlices=64, MaxChops=MaxSlices-1;
// With slices on keys, C-4 plays slice 1, C#4 slice 2 and so on; the note doesn't change the pitch.
constexpr int SliceBaseNote=60;
// TUNE and FINE: the whole sample's pitch, in semitones and cents.
constexpr int MaxTune=24, MaxFine=50;
// Frame positions in the decoded 48 kHz stereo source. End is exclusive; -1 means full length.
// Chops are interior markers on that source, inside the trimmed region. They do not create instruments.
struct SampleEdit {
    int start=0,end=-1,fadeIn=0,fadeOut=0;
    bool reverse=false,normalize=false;
    std::vector<int> chops;
    bool operator==(const SampleEdit& b) const {return start==b.start&&end==b.end&&fadeIn==b.fadeIn&&fadeOut==b.fadeOut&&reverse==b.reverse&&normalize==b.normalize&&chops==b.chops;}
    bool operator!=(const SampleEdit& b) const {return !(*this==b);}
};
// Playback description of one slice after trim, reverse, fades and normalisation. Built off the audio thread.
struct SliceRegion { int start=0,end=0,fadeIn=0,fadeOut=0; float gain=1; bool reverse=false; };
struct Sample {
    std::vector<float> pcm;
    int root=60;bool oneShot=false,synth=false;
    bool sliceKeys=false;   // notes choose slices (C-4 = slice 1) instead of transposing
    int tune=0,fine=0;      // semitones, cents
    // How many slices notes can choose: the chops' regions, or the whole sample as slice 1.
    int sliceCount() const {return slices.empty()?1:int(slices.size());}
    // Immutable decoded source is retained only when an edit is applied. Never written to disk.
    std::shared_ptr<const std::vector<float>> original;
    SampleEdit edit;
    std::vector<SliceRegion> slices;
    bool empty() const {return !synth&&pcm.empty();}
};
inline const std::vector<float>& sampleSource(const Sample& sample){return sample.original?*sample.original:sample.pcm;}
inline bool validSampleEdit(const SampleEdit& e,int frames){
    int end=e.end==-1?frames:e.end;
    if(!(frames>0&&e.start>=0&&e.start<end&&end<=frames&&e.end>=-1&&e.fadeIn>=0&&e.fadeOut>=0&&e.fadeIn<end-e.start&&e.fadeOut<end-e.start))return false;
    if((int)e.chops.size()>MaxChops)return false;
    int previous=e.start;for(int marker:e.chops){if(marker<=previous||marker>=end)return false;previous=marker;}
    return true;
}
inline void constrainChops(SampleEdit& edit,int frames){
    int end=edit.end<0?frames:edit.end;std::vector<int> kept;kept.reserve(edit.chops.size());
    for(int marker:edit.chops)if(marker>edit.start&&marker<end&&(kept.empty()||marker>kept.back()))kept.push_back(marker);
    if((int)kept.size()>MaxChops)kept.resize(MaxChops);
    edit.chops.swap(kept);
}
inline bool setEvenChops(SampleEdit& edit,int frames,int count){
    if(count<2||count>MaxSlices)return false;
    int end=edit.end<0?frames:edit.end,length=end-edit.start;
    if(length<count)return false;
    std::vector<int> markers;markers.reserve(size_t(count-1));
    for(int i=1;i<count;i++){
        int marker=edit.start+int((long long)i*length/count);
        if(!markers.empty()&&marker<=markers.back())marker=markers.back()+1;
        if(marker<=edit.start||marker>=end)return false;
        markers.push_back(marker);
    }
    edit.chops=std::move(markers);return true;
}
inline bool renderSampleEdit(const std::vector<float>& source,SampleEdit edit,std::vector<float>& output){
    if(source.size()%2||!validSampleEdit(edit,int(source.size()/2)))return false;
    int end=edit.end==-1?int(source.size()/2):edit.end,length=end-edit.start;
    std::vector<float> result(size_t(length)*2);float peak=0;
    // Trim -> reverse -> fades in playback direction -> one linked stereo normalization gain.
    for(int f=0;f<length;f++){
        int index=edit.reverse?end-1-f:edit.start+f;
        float gain=1;if(edit.fadeIn)gain*=std::min(1.f,float(f)/edit.fadeIn);if(edit.fadeOut)gain*=std::min(1.f,float(length-1-f)/edit.fadeOut);
        for(int channel=0;channel<2;channel++){float value=source[size_t(index)*2+channel];value=std::isfinite(value)?value*gain:0;result[size_t(f)*2+channel]=value;peak=std::max(peak,std::abs(value));}
    }
    constexpr float target=.891250938f; // -1 dBFS peak, not a compressor or loudness match.
    if(edit.normalize&&peak>0){double gain=double(target)/peak;for(float& value:result)value=float(value*gain);}
    output=std::move(result);return true;
}
inline void buildSampleSlices(Sample& sample){
    sample.slices.clear();
    if(sample.synth||sample.edit.chops.empty())return;
    const auto& source=sampleSource(sample);int frames=int(source.size()/2);
    if(source.size()%2||!validSampleEdit(sample.edit,frames))return;
    int regionEnd=sample.edit.end<0?frames:sample.edit.end;
    std::vector<int> bounds;bounds.reserve(sample.edit.chops.size()+2);bounds.push_back(sample.edit.start);
    bounds.insert(bounds.end(),sample.edit.chops.begin(),sample.edit.chops.end());bounds.push_back(regionEnd);
    constexpr float target=.891250938f;
    for(size_t i=0;i+1<bounds.size();i++){
        int a=bounds[i],b=bounds[i+1],length=b-a;if(length<=0)continue;
        int fadeIn=std::min(sample.edit.fadeIn,length-1),fadeOut=std::min(sample.edit.fadeOut,length-1);float gain=1;
        if(sample.edit.normalize){
            float peak=0;
            for(int f=0;f<length;f++){
                int index=sample.edit.reverse?b-1-f:a+f;float g=1;
                if(fadeIn)g*=std::min(1.f,float(f)/fadeIn);if(fadeOut)g*=std::min(1.f,float(length-1-f)/fadeOut);
                for(int channel=0;channel<2;channel++){float value=source[size_t(index)*2+channel];if(std::isfinite(value))peak=std::max(peak,std::abs(value*g));}
            }
            if(peak>0)gain=target/peak;
        }
        sample.slices.push_back({a,b,fadeIn,fadeOut,gain,sample.edit.reverse});
    }
}
// The nearest zero crossing (left + right changing sign) within `radius` frames, so a
// chop doesn't click; the frame itself if there isn't one.
inline int snapToZero(const std::vector<float>& source,int frame,int radius=96){
    const int frames=int(source.size()/2);
    if(frames<2)return frame;
    frame=std::clamp(frame,0,frames-1);
    auto mono=[&](int f){return source[size_t(f)*2]+source[size_t(f)*2+1];};
    for(int d=0;d<=radius;d++)
        for(int f:{frame-d,frame+d})
            if(f>0&&f<frames&&((mono(f-1)<=0&&mono(f)>0)||(mono(f-1)>=0&&mono(f)<0)))return f;
    return frame;
}
// Where the level jumps, for chopping by transients: chop markers between `start` and
// `end`. The level is measured on a high-passed copy (the first difference) in 1024-frame
// windows every 256, so a kick's low boom doesn't ripple into false hits. Sensitivity
// 0..100: higher finds smaller jumps. Markers are at least 80 ms apart, the strongest kept
// if there are more than `most`, each snapped to a zero crossing.
inline std::vector<int> findTransients(const std::vector<float>& source,int start,int end,int sensitivity,int most=MaxChops){
    constexpr int hop=256,window=1024;
    const int frames=int(source.size()/2);
    end=std::clamp(end<0?frames:end,0,frames);start=std::clamp(start,0,end);
    const int hops=(end-start-window)/hop;
    if(hops<6)return {};
    std::vector<float> level(static_cast<size_t>(hops));
    float previous=.5f*(source[size_t(start)*2]+source[size_t(start)*2+1]);
    std::vector<float> difference(static_cast<size_t>(end-start));
    for(int f=start;f<end;f++){float m=.5f*(source[size_t(f)*2]+source[size_t(f)*2+1]);difference[size_t(f-start)]=m-previous;previous=m;}
    for(int k=0;k<hops;k++){
        double e=0;
        for(int f=k*hop;f<k*hop+window;f++)e+=double(difference[size_t(f)])*difference[size_t(f)];
        level[size_t(k)]=float(10*std::log10(e/window+1e-12));
    }
    const float threshold=12.f-9.f*std::clamp(sensitivity,0,100)/100.f;   // dB rise: 12 (only big hits) to 3
    const int gap=int(.080*48000/hop)+1;
    struct Hit{int frame;float rise;};
    std::vector<Hit> hits;
    int last=-gap;
    for(int k=4;k<hops;k++){
        // Rise against the quietest of the last four windows, so a slow swell doesn't count.
        float before=level[size_t(k-4)];for(int j=k-4;j<k;j++)before=std::min(before,level[size_t(j)]);
        const float rise=level[size_t(k)]-before;
        if(rise<threshold||level[size_t(k)]<-60.f||k-last<gap)continue;
        int best=k;for(int j=k+1;j<std::min(hops,k+3);j++)if(level[size_t(j)]>level[size_t(best)])best=j;   // where the rise peaks
        // The exact attack: the first frame reaching 30% of the jump's peak, then the zero
        // crossing just before it, so the slice keeps its attack.
        const int from=std::max(0,(k-1)*hop),to=std::min(int(difference.size()),best*hop+window);
        float peak=0;for(int f=from;f<to;f++)peak=std::max(peak,std::fabs(difference[size_t(f)]));
        int onset=from;while(onset<to&&std::fabs(difference[size_t(onset)])<.3f*peak)onset++;
        int frame=start+onset;
        auto mono=[&](int f){return source[size_t(f)*2]+source[size_t(f)*2+1];};
        for(int f=frame;f>std::max(start+1,frame-96);f--)if((mono(f-1)<=0)!=(mono(f)<=0)){frame=f;break;}
        last=best;
        if(frame<=start+hop||frame>=end-hop)continue;   // not right at either end
        hits.push_back({frame,level[size_t(best)]-before});
    }
    if(int(hits.size())>most){
        std::sort(hits.begin(),hits.end(),[](const Hit& a,const Hit& b){return a.rise>b.rise;});
        hits.resize(size_t(most));
    }
    std::vector<int> markers;for(const Hit& h:hits)markers.push_back(h.frame);
    std::sort(markers.begin(),markers.end());
    markers.erase(std::unique(markers.begin(),markers.end()),markers.end());
    return markers;
}
inline bool prepareSampleEdit(const Sample& input,SampleEdit edit,Sample& output){
    if(input.synth)return false;
    std::vector<float> rendered;if(!renderSampleEdit(sampleSource(input),edit,rendered))return false;
    Sample result;result.root=input.root;result.oneShot=input.oneShot;result.sliceKeys=input.sliceKeys;result.tune=input.tune;result.fine=input.fine;result.edit=edit;
    result.original=input.original?input.original:std::make_shared<const std::vector<float>>(input.pcm);
    result.pcm=std::move(rendered);buildSampleSlices(result);output=std::move(result);return true;
}
}
