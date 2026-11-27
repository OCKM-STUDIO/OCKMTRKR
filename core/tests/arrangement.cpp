#include "engine/Engine.hpp"
#include <cassert>
#include <iostream>
using namespace tracker;
static void edit(Engine& e,int pattern,int row,int column,Cell cell){Command c{Command::Edit,row,0,cell.note,cell.velocity,cell.instrument,cell.effect,cell.value};c.pattern=pattern;c.column=column;assert(e.push(c));}
int main(){
    Engine e;e.samples[0].pcm.assign(48000*12*2,0);e.samples[1].pcm.assign(48000*12*2,0);
    for(size_t i=0;i<e.samples[0].pcm.size()/2;i++){e.samples[0].pcm[i*2]=.3;e.samples[1].pcm[i*2+1]=.4;}
    std::vector<float> audio(6000*2);
    edit(e,0,0,0,{60,127,0});edit(e,0,0,1,{64,127,1});edit(e,0,1,0,{-2,100,-1});edit(e,0,2,1,{-1,100,-1,Pan,0});
    e.push({Command::Play});e.render(audio.data(),6000);assert(audio[10000]>.1&&audio[10001]>.15); // two columns overlap
    e.render(audio.data(),6000);assert(audio[10000]==0&&audio[10001]>.15); // OFF releases only column 1
    e.render(audio.data(),6000);assert(audio[10000]==0&&std::abs(audio[10001])<.0001); // column 2's blank-row automation
    edit(e,1,0,0,{72,127,0});e.push({Command::SongEntry,0,1});e.push({Command::SongEntry,1,0});e.push({Command::SongEntry,2,1});e.push({Command::SongLength,3});e.push({Command::PlaySong});
    e.render(audio.data(),6000);assert(e.playingPattern==1&&e.songPosition==0&&e.row==0&&e.lastNote==72);
    for(int i=1;i<32;i++)e.render(audio.data(),6000);assert(e.playingPattern==1&&e.row==31);
    e.render(audio.data(),6000);assert(e.playingPattern==0&&e.songPosition==1&&e.row==0&&e.lastNote==64);
    for(int i=1;i<=32;i++)e.render(audio.data(),6000);assert(e.playingPattern==1&&e.songPosition==2&&e.row==0);
    for(int i=1;i<=32;i++)e.render(audio.data(),6000);assert(e.playingPattern==1&&e.songPosition==0&&e.row==0);
    // Pattern playback ignores song order; a copied pattern is independent.
    e.push({Command::CopyPattern,1,2});edit(e,1,0,0,{55,127,0});e.push({Command::Play,0,2});e.render(audio.data(),6000);assert(e.lastNote==72&&e.songPosition==-1);
    for(int i=1;i<=32;i++)e.render(audio.data(),6000);assert(e.playingPattern==2&&e.row==0);
    // Loading a full bank while stopped avoids overflowing the command queue.
    std::vector<PatternData> bank(MaxPatterns);bank[31][31][15][3]={80,100,0};e.installPatterns(bank);assert(!e.playing&&!e.overflow);e.push({Command::Play,31,31});e.render(audio.data(),1);assert(e.lastNote==80);
    e.push({Command::Stop});e.render(audio.data(),6000);for(float f:audio)assert(f==0);
    {   // JAM: each track plays its own pattern (clip) on one clock; launches wait for the quantise.
        Engine j;j.samples[0].pcm.assign(48000*20*2,.2f);std::vector<float> step(6000*2);
        auto note=[&](int pattern,int row,int track,int n){Command c{Command::Edit,row,track,n,100,0};c.pattern=pattern;c.column=0;j.push(c);};
        for(int p=0;p<6;p++)for(int t=0;t<4;t++)note(p,0,t,48+p);   // every clip starts with a long note
        j.push({Command::PatternLength,1,16});j.push({Command::PatternLength,2,12});j.push({Command::PatternLength,3,8});
        auto tick=[&](int n){for(int k=0;k<n;k++)j.render(step.data(),6000);};
        // From silence: track 0 launches pattern 2 (01-based 02) on the bar; the clock starts at once.
        j.push({Command::JamLaunch,0,1,16});tick(1);
        assert(j.jamActive&&j.playing&&j.jamClip[0]==1&&j.jamClip[1]==-1&&j.jamPosition[0]==1&&j.notesOn(0)==1&&j.notesOn(1)==0);
        // Track 1 launched at step 5 waits for the next bar (step 16), then starts at its first row.
        tick(4);j.push({Command::JamLaunch,1,2,16});tick(1);assert(j.jamClip[1]==-1&&j.jamCued[1]==2);
        tick(10);assert(j.jamClip[1]==-1);tick(1);assert(j.jamClip[1]==2&&j.jamPosition[1]==1&&j.jamCued[1]==-2&&j.notesOn(1)==1);
        // Each clip loops at its own length: pattern 2 has 12 rows, pattern 1 has 16 (after step 28).
        tick(12);assert(j.jamPosition[1]==1&&j.jamPosition[0]==13);
        // NOW joins at the step it would be on: step 29 of an 8-row clip is its row 5, so next is 6.
        j.push({Command::JamLaunch,2,3,0});tick(1);assert(j.jamClip[2]==3&&j.jamPosition[2]==6);
        // A stop on the beat (4 steps): waits, then lets the track's note go.
        tick(1);j.push({Command::JamLaunch,0,-1,4});tick(1);assert(j.jamClip[0]==1&&j.notesOn(0)==1);   // step 31: not yet
        tick(2);assert(j.jamClip[0]==-1&&j.notesOn(0)==0);   // step 32: stopped
        // Stopping every track ends the jam and stops the transport.
        j.push({Command::JamLaunch,-1,-1,0});tick(1);assert(!j.playing&&!j.jamActive);
        // A whole row (every track) at once, on the next bar.
        j.push({Command::JamLaunch,-1,4,16});tick(16);for(int t=0;t<Tracks;t++)assert(j.jamClip[size_t(t)]==4);
        // The song takes over from a jam; Stop ends it.
        j.push({Command::PlaySong,0,0});tick(1);assert(!j.jamActive&&j.playing);j.push({Command::Stop});tick(1);assert(!j.playing&&!j.jamActive);
        // Into a jam from a playing pattern: every track carries on from where it was.
        j.push({Command::Play,0,5});tick(5);j.push({Command::JamLaunch,3,1,16});tick(1);
        assert(j.jamActive&&j.jamClip[0]==5&&j.jamPosition[0]==6&&j.jamClip[3]==5&&j.jamCued[3]==1);
        std::cout<<"PASS: jam: launches on the quantise, per-clip lengths, NOW joins in step, stops, whole rows, the song takes over, from a playing pattern\n";
    }
    std::cout<<"PASS: overlapping note columns, independent OFF and blank-row automation, song ordering/repeats/loop boundaries, pattern looping, independent copies, full-bank installation\n";
}
