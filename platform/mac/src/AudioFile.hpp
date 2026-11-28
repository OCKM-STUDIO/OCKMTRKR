#pragma once
#import <Foundation/Foundation.h>
#import <AudioToolbox/AudioToolbox.h>
#include "engine/Engine.hpp"
using namespace tracker;
static bool loadSample(NSURL* url,Sample& sample,NSString** error){
    ExtAudioFileRef file=nullptr;OSStatus status=ExtAudioFileOpenURL((__bridge CFURLRef)url,&file);
    if(status){*error=@"That file could not be opened as audio.";return false;}
    AudioStreamBasicDescription source{};UInt32 size=sizeof(source);status=ExtAudioFileGetProperty(file,kExtAudioFileProperty_FileDataFormat,&size,&source);
    SInt64 length=0;size=sizeof(length);if(!status)status=ExtAudioFileGetProperty(file,kExtAudioFileProperty_FileLengthFrames,&size,&length);
    if(status||source.mSampleRate<=0||length<=0||length/source.mSampleRate>60){ExtAudioFileDispose(file);*error=@"Choose an audio sample between 1 frame and 60 seconds long.";return false;}
    AudioStreamBasicDescription fmt{Rate,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,8,1,8,2,32,0};
    status=ExtAudioFileSetProperty(file,kExtAudioFileProperty_ClientDataFormat,sizeof(fmt),&fmt);
    std::vector<float> pcm;std::array<float,8192> chunk{};
    while(!status){UInt32 frames=4096;AudioBufferList buffers{1,{{2,UInt32(chunk.size()*sizeof(float)),chunk.data()}}};status=ExtAudioFileRead(file,&frames,&buffers);if(status||!frames)break;pcm.insert(pcm.end(),chunk.begin(),chunk.begin()+frames*2);if(pcm.size()>size_t(Rate*60*2+8192)){status=-1;break;}}
    ExtAudioFileDispose(file);if(status||pcm.empty()){*error=@"Audio decoding failed. Try a WAV, AIFF, or FLAC file.";return false;}
    for(auto& x:pcm)if(!std::isfinite(x))x=0;
    sample.pcm=std::move(pcm);return true;
}
// An export as FLAC: lossless, 24-bit, 48 kHz stereo, written by Core Audio's own encoder.
static bool writeFlac(NSURL* url,const std::vector<float>& stereo){
    AudioStreamBasicDescription flac{};flac.mSampleRate=Rate;flac.mFormatID=kAudioFormatFLAC;flac.mFormatFlags=kAppleLosslessFormatFlag_24BitSourceData;flac.mChannelsPerFrame=2;
    ExtAudioFileRef file=nullptr;
    if(ExtAudioFileCreateWithURL((__bridge CFURLRef)url,kAudioFileFLACType,&flac,nullptr,kAudioFileFlags_EraseFile,&file))return false;
    AudioStreamBasicDescription fmt{Rate,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,8,1,8,2,32,0};
    OSStatus status=ExtAudioFileSetProperty(file,kExtAudioFileProperty_ClientDataFormat,sizeof(fmt),&fmt);
    if(!status&&!stereo.empty()){   // in one go
        const UInt32 frames=UInt32(stereo.size()/2);
        AudioBufferList buffers{1,{{2,frames*8,const_cast<float*>(stereo.data())}}};status=ExtAudioFileWrite(file,frames,&buffers);
    }
    return !ExtAudioFileDispose(file)&&!status;
}
