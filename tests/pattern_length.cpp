#include "../src/Engine.hpp"
#include <cassert>
#include <iostream>
using namespace tracker;
int main(){
    Engine e;std::vector<float> out(48000*2);auto frames=[&](unsigned n){e.render(out.data(),n);};
    e.samples[0].pcm.assign(48000*2,.1f);
    auto note=[&](int pattern,int row,int pitch){Command c{Command::Edit,row,0,pitch,100,0};c.pattern=pattern;e.push(c);};
    note(0,0,60);note(0,3,99);note(1,0,72);
    e.push({Command::PatternLength,0,3});e.push({Command::PatternLength,1,1});e.push({Command::SongEntry,1,1});e.push({Command::SongLength,2});e.push({Command::PlaySong});
    frames(6000);assert(e.row==0&&e.songPosition==0&&e.lastNote==60);
    frames(6000);assert(e.row==1);frames(6000);assert(e.row==2);
    frames(6000);assert(e.row==0&&e.songPosition==1&&e.lastNote==72);
    frames(6000);assert(e.row==0&&e.songPosition==0&&e.lastNote==60);
    // Pattern mode loops independently; hidden notes return when extended.
    e.push({Command::Play,0,0});for(int i=0;i<7;i++){frames(6000);assert(e.row==i%3&&e.lastNote!=99);}
    e.push({Command::PatternLength,0,4});e.push({Command::Play,3,0});frames(1);assert(e.row==3&&e.lastNote==99);
    // Length clamps and cursor starts never address hidden rows.
    e.push({Command::PatternLength,0,0});e.push({Command::Play,31,0});frames(1);assert(e.row==0);
    e.push({Command::PatternLength,0,99});e.push({Command::Play,31,0});frames(6000);assert(e.row==31);
    e.push({Command::PatternLength,0,2});frames(1);assert(e.row==0);
    e.push({Command::CopyPattern,0,2});e.push({Command::Play,31,2});frames(6000);assert(e.row==1);frames(1);assert(e.row==0);
    // Swing pairs continue across odd pattern boundaries: 3 + 1 rows = four steady sixteenths.
    e.push({Command::PatternLength,0,3});e.push({Command::Swing,60});e.push({Command::PlaySong});frames(7200);assert(e.row==0);
    frames(4800);assert(e.row==1);frames(7200);assert(e.row==2&&e.songPosition==0);frames(4800);assert(e.row==0&&e.songPosition==1);frames(1);assert(e.row==0&&e.songPosition==0);
    // Full-bank restore installs independent lengths, defaulting legacy banks to 32.
    std::vector<PatternData> bank(2);e.installPatterns(bank,{2,7});e.push({Command::Play,31,1});frames(1);assert(e.row==6);
    e.installPatterns(bank);e.push({Command::Play,31,1});frames(1);assert(e.row==31);
    std::cout<<"PASS: mixed-length song timing/looping, hidden notes, live shortening, cursor bounds, independent copies, continuous swing and bank installation\n";
}
