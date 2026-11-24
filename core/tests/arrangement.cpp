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
    std::cout<<"PASS: overlapping note columns, independent OFF and blank-row automation, song ordering/repeats/loop boundaries, pattern looping, independent copies, full-bank installation\n";
}
