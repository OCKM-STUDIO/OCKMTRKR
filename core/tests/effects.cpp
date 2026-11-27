#include "engine/Engine.hpp"
#include <cassert>
#include <iostream>
#include <string>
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
    {   // Live effects on chosen tracks: each changes only those tracks while held, and they come
        // back as they were when it's let go.
        auto run=[](int effects,int tracks,int hz,std::vector<float>& out){
            Engine e;e.samples[0]=sine(hz);e.samples[1]=sine(hz);
            for(size_t i=0;i<e.samples[1].pcm.size()/2;i++)e.samples[1].pcm[i*2]=0;   // instrument 2: right only
            for(size_t i=0;i<e.samples[0].pcm.size()/2;i++)e.samples[0].pcm[i*2+1]=0; // instrument 1: left only
            e.push({Command::On,0,60,127,0});e.push({Command::On,1,60,127,1});
            out.assign(48000*2,0);std::vector<float> b(6000*2);
            e.render(b.data(),6000);std::copy(b.begin(),b.end(),out.begin());
            e.push({Command::Live,effects,tracks});e.render(b.data(),6000);std::copy(b.begin(),b.end(),out.begin()+12000);
            for(int k=2;k<6;k++){e.render(b.data(),6000);std::copy(b.begin(),b.end(),out.begin()+k*12000);}
            e.push({Command::Live,0,tracks});e.render(b.data(),6000);std::copy(b.begin(),b.end(),out.begin()+6*12000);
            e.render(b.data(),6000);std::copy(b.begin(),b.end(),out.begin()+7*12000);
        };
        std::vector<float> dry,fx;run(0,1,4000,dry);
        // Filter on track 1 only: its highs fade while held; track 2 (right) is untouched; back after.
        run(LiveFilter,1,4000,fx);
        assert(rms(fx,30000,36000,0)<rms(dry,30000,36000,0)*.2&&std::abs(rms(fx,30000,36000,1)-rms(dry,30000,36000,1))<1e-6);
        assert(rms(fx,44000,48000,0)>rms(dry,44000,48000,0)*.9);
        // Tape stop: silent once stopped; Repeat: the same 1/16 over and over (120 BPM: 6000 frames).
        run(LiveTapeStop,1,300,fx);run(0,1,300,dry);
        auto crossings=[](const std::vector<float>& v,int from,int to){int n=0;for(int i=from+1;i<to;i++)n+=(v[size_t(i)*2]>0)!=(v[size_t(i-1)*2]>0);return n;};
        assert(crossings(fx,30000,36000)<crossings(dry,30000,36000)/4&&std::abs(rms(fx,33000,36000,1)-rms(dry,33000,36000,1))<1e-6);   // slowed right down
        assert(rms(fx,44000,48000,0)>rms(dry,44000,48000,0)*.9);
        run(LiveRepeat,1,300,fx);double diff=0;for(int i=20000;i<26000;i++)diff+=std::abs(fx[size_t(i)*2]-fx[size_t(i+6000)*2]);assert(diff/6000<.01);
        // High-pass sweep: track 1's lows go while held, and come back after.
        run(LiveHighPass,1,50,fx);run(0,1,50,dry);
        assert(rms(fx,30000,36000,0)<rms(dry,30000,36000,0)*.2&&std::abs(rms(fx,30000,36000,1)-rms(dry,30000,36000,1))<1e-6);
        assert(rms(fx,44000,48000,0)>rms(dry,44000,48000,0)*.9);
        // A throw is heard even when the project's reverb level is 0 (older projects), and rings on after.
        {Engine e;e.samples[0].pcm.assign(4800*2,.4f);e.push({Command::ReverbEffects,70,60,0});e.push({Command::Live,LiveReverb,1});e.push({Command::On,0,60,127,0});
         std::vector<float> b(24000*2);e.render(b.data(),12000);e.push({Command::Live,0,1});e.render(b.data()+24000,12000);assert(rms(b,14000,22000)>.01);}
        // Reverb throw: a tail after letting go, with no reverb send set on the instrument.
        {Engine e;e.samples[0].pcm.assign(4800*2,.4f);e.push({Command::ReverbEffects,70,60,100});e.push({Command::Live,LiveReverb,1});e.push({Command::On,0,60,127,0});
         std::vector<float> b(24000*2);e.render(b.data(),24000);assert(rms(b,8000,20000)>.002);
         Engine f;f.samples[0].pcm.assign(4800*2,.4f);f.push({Command::ReverbEffects,70,60,100});f.push({Command::On,0,60,127,0});f.render(b.data(),24000);assert(rms(b,8000,20000)==0);}
        std::cout<<"PASS: live filter sweep, tape stop, repeat and reverb throw act on chosen tracks only and let go cleanly\n";
    }
    {   // Tables. 120 BPM, SPEED 1/16: a row every 6000 frames.
        auto crossings=[](const std::vector<float>& v,int from,int to){int n=0;for(int i=from+1;i<to;i++)n+=(v[size_t(i)*2]>0)!=(v[size_t(i-1)*2]>0);return n;};
        auto run=[](std::vector<TableRow> rows,int length,int loop,int frames){
            Engine e;e.samples[0]=sine(440);
            e.push({Command::TableSettings,0,1,4,length,loop});
            for(size_t r=0;r<rows.size();r++){Command c{Command::TableRowEdit,0,int(r),rows[r].transpose,rows[r].volume,rows[r].fx1,rows[r].value1,rows[r].fx2};c.column=rows[r].value2;e.push(c);}
            e.push({Command::On,0,60,127,0});std::vector<float> b(size_t(frames)*2);e.render(b.data(),unsigned(frames));return b;};
        // An octave arpeggio, looping: row 0 at the note, row 1 an octave up, then row 0 again.
        auto arp=run({{0,100},{12,100}},2,0,24000);
        const int low=crossings(arp,500,5500),high=crossings(arp,6500,11500);
        assert(high>low*1.8&&high<low*2.2&&std::abs(crossings(arp,12500,17500)-low)<=2);
        // A gate: volume 100 then 0.
        auto gate=run({{0,100},{0,0}},2,0,24000);assert(rms(gate,1000,5500)>.05&&rms(gate,7000,11500)<.001&&rms(gate,13000,17500)>.05);
        // LOOP off: stays on its last row (here the octave).
        auto once=run({{0,100},{12,100}},2,-1,24000);assert(crossings(once,18500,23500)>low*1.8);
        // Effects in a row: P (pan) to the left on row 1.
        auto pan=run({{0,100},{0,100,Pan,0}},2,-1,24000);assert(rms(pan,20000,23000,1)<rms(pan,20000,23000,0)*.05);
        // K in a row adds to its transpose: TSP +7 with K +5 is an octave.
        auto k=run({{0,100},{7,100,Pitch,PitchCentre+5}},2,-1,24000);assert(std::abs(crossings(k,18500,23500)-high)<=3);
        // Off: the note plays plain.
        {Engine e;e.samples[0]=sine(440);Command c{Command::TableRowEdit,0,0,12,0};c.column=0;e.push(c);e.push({Command::On,0,60,127,0});std::vector<float> b(12000*2);e.render(b.data(),12000);assert(std::abs(crossings(b,500,5500)-low)<=2&&rms(b,1000,5000)>.05);}
        std::cout<<"PASS: tables: arpeggio loops, gate, loop off holds the last row, effects and K in rows, off plays plain\n";
    }
    {   // Q (chord): one step plays the shape's notes in its note column, about as loud as one note.
        auto tone=[](const std::vector<float>& b,int from,int to,double hz){double re=0,im=0;for(int i=from;i<to;i++){re+=b[size_t(i)*2]*std::cos(2*3.141592653589793*hz*i/Rate);im+=b[size_t(i)*2]*std::sin(2*3.141592653589793*hz*i/Rate);}return std::sqrt(re*re+im*im)/(to-from);};
        auto play=[](int effect,int value){Engine e;e.samples[0]=sine(440);e.samples[0].root=60;e.push({Command::Edit,0,0,60,127,0,effect,value});e.push({Command::PatternLength,0,32});e.push({Command::Play});
            std::vector<float> b(12000*2);e.render(b.data(),12000);return b;};
        const double third=440*std::pow(2.,4/12.),minorThird=440*std::pow(2.,3/12.),fifth=440*std::pow(2.,7/12.),seventh=440*std::pow(2.,10/12.);
        auto plain=play(NoEffect,0),major=play(Chord,0),minor7=play(Chord,4);
        assert(tone(plain,2000,10000,third)<.002&&tone(major,2000,10000,third)>.03&&tone(major,2000,10000,fifth)>.03&&tone(major,2000,10000,440)>.03);
        assert(tone(major,2000,10000,minorThird)<.01);
        assert(tone(minor7,2000,10000,minorThird)>.03&&tone(minor7,2000,10000,seventh)>.03&&tone(minor7,2000,10000,third)<.01);
        assert(rms(major,2000,10000)>rms(plain,2000,10000)*.8&&rms(major,2000,10000)<rms(plain,2000,10000)*1.25);
        assert(std::string(ChordShapes[0].tag)=="MAJ"&&effectMaxValue(Chord)==ChordCount-1);
        // The next note in the column cuts the whole chord; clearing the step lets the whole chord go.
        {Engine e;e.samples[0]=sine(440);e.samples[0].root=60;e.push({Command::Edit,0,0,60,127,0,Chord,0});e.push({Command::Edit,4,0,72,127,0});e.push({Command::PatternLength,0,32});e.push({Command::Play});
         std::vector<float> b(30000*2);e.render(b.data(),30000);assert(tone(b,2000,10000,third)>.03&&tone(b,26000,30000,third)<.002);}
        {Engine e;e.samples[0].synth=true;Command c{Command::SynthParameters,0};c.patch.engine=BraidsEngine;c.patch.attack=0;c.patch.sustain=100;c.patch.release=0;e.push(c);
         e.push({Command::Edit,0,0,60,127,0,Chord,0});e.push({Command::PatternLength,0,32});e.push({Command::Play});
         std::vector<float> b(12000*2);e.render(b.data(),12000);assert(rms(b,8000,12000)>.01);
         e.push({Command::Edit,0,0,-1,100,-1});e.render(b.data(),12000);assert(rms(b,8000,12000)<.001);}
        // Hearing a chord step plays the chord too.
        {Engine e;e.samples[0]=sine(440);e.samples[0].root=60;e.push({Command::Audition,0,60,100,0,Chord,0});std::vector<float> b(12000*2);e.render(b.data(),12000);assert(tone(b,2000,10000,third)>.03);}
        // Tables can't start chords: a table row's Q is clamped to the last table effect.
        {Engine e;e.samples[0]=sine(440);e.push({Command::TableSettings,0,1,4,1,0});Command c{Command::TableRowEdit,0,0,0,100,Chord,0};c.column=0;e.push(c);e.push({Command::On,0,60,127,0});std::vector<float> b(12000*2);e.render(b.data(),12000);assert(tone(b,2000,10000,third)<.002);}
        // The same chord again later in the column plays the whole chord every time, sample, Braids and Plaits, with the handheld's budget too.
        for(int kind=0;kind<4;kind++){
            Engine e;if(kind>=2)e.budget=rg40xxvBudget();
            if(kind){e.samples[0].synth=true;Command c{Command::SynthParameters,0};c.patch.engine=kind==1?BraidsEngine:PlaitsEngine;c.patch.model=kind==3?0:8;c.patch.attack=0;c.patch.sustain=100;c.patch.release=20;e.push(c);}
            else{e.samples[0]=sine(440);e.samples[0].pcm.resize(48000*2*8);for(int i=48000;i<48000*8;i++)e.samples[0].pcm[size_t(i)*2]=e.samples[0].pcm[size_t(i)*2+1]=float(.3*std::sin(2*3.141592653589793*440*i/Rate));e.samples[0].root=60;}
            e.push({Command::Edit,0,0,60,100,0,Chord,0});e.push({Command::Edit,16,0,60,100,0,Chord,0});e.push({Command::PatternLength,0,32});e.push({Command::Play});
            std::vector<float> b(size_t(6000*32*2)*2);e.render(b.data(),unsigned(6000*32*2));
            const double base=kind?261.6255653:440,major3=base*std::pow(2.,4/12.);
            for(int at:{0,16,32,48}){const int f=at*6000;assert(tone(b,f+1000,f+5000,major3)>tone(b,f+1000,f+5000,base)*.5);}
        }
        // Editing a chord step while it plays: another field (velocity) keeps the whole chord; a new shape lets it go.
        {Engine e;e.samples[0].synth=true;Command c{Command::SynthParameters,0};c.patch.engine=PlaitsEngine;c.patch.model=8;c.patch.attack=0;c.patch.sustain=100;c.patch.release=0;e.push(c);
         e.push({Command::Edit,0,0,60,100,0,Chord,0});e.push({Command::PatternLength,0,32});e.push({Command::Play});
         const double major3=261.6255653*std::pow(2.,4/12.);std::vector<float> b(12000*2);e.render(b.data(),12000);assert(tone(b,8000,12000,major3)>.01);
         e.push({Command::Edit,0,0,60,90,0,Chord,0});e.render(b.data(),12000);assert(tone(b,8000,12000,major3)>.01);    // velocity: still the chord
         e.push({Command::Edit,0,0,60,90,0,Chord,1});e.render(b.data(),12000);assert(rms(b,8000,12000)<.001);}           // another shape: let go
        {   // A full project on the handheld's budget: other notes give way, and a held chord keeps all its notes.
            Engine e;e.budget=rg40xxvBudget();
            for(int i=0;i<2;i++){e.samples[size_t(i)].synth=true;Command c{Command::SynthParameters,i};c.patch.engine=i?PlaitsEngine:BraidsEngine;c.patch.model=i?0:3;c.patch.attack=0;c.patch.sustain=100;c.patch.release=30;e.push(c);
                e.push({Command::InstrumentDrive,i,30,0,0});}
            for(int t=0;t<15;t++)for(int r=t%4;r<32;r+=4)e.push({Command::Edit,r,t,48+t,100,0});
            e.push({Command::Edit,0,15,60,100,1,Chord,4});e.push({Command::Edit,16,15,60,100,1,Chord,4});
            e.push({Command::PatternLength,0,32});e.push({Command::Play});
            std::vector<float> b(size_t(6000)*2);
            for(int step=0;step<32*3;step++){e.render(b.data(),6000);if(step>=1)assert(e.notesOn(15)==4);}   // every step of three loops: the whole chord
            assert(e.voiceLoad.load()>.9f);   // the budget really was full
        }
        {   // A Plaits 6-op FM chord, as in a real project: every note of it sounds on every loop,
            // not just the first, while another Plaits instrument takes turns on the same voices
            // (each note now starts from a freshly initialised Plaits).
            Engine e;e.samples[0].synth=true;Command c{Command::SynthParameters,0};c.patch.engine=PlaitsEngine;c.patch.model=3;c.patch.timbre=28;c.patch.colour=31;c.patch.harmonics=8;
            c.patch.attack=0;c.patch.decay=50;c.patch.sustain=52;c.patch.release=66;e.push(c);
            for(int r:{0,16,24})e.push({Command::Edit,r,3,52,100,0,Chord,1});
            e.push({Command::Edit,28,3,55,100,0,Chord,0});
            // Another Plaits instrument on track 3 (model 10), sharing the voice slots, muted so only the chord is measured.
            e.samples[1].synth=true;Command d{Command::SynthParameters,1};d.patch.engine=PlaitsEngine;d.patch.model=10;d.patch.sustain=40;d.patch.release=35;e.push(d);
            for(int r:{0,3,6,9,12,15,18,21,24,27,30})e.push({Command::Edit,r,2,40,100,1});
            e.push({Command::TrackMixer,2,100,50,1,0});
            e.push({Command::PatternLength,0,32});e.push({Command::Play});
            auto hz=[](int n){return 440*std::pow(2.,(n-69)/12.);};
            std::vector<float> b(size_t(6000)*2);
            for(int step=0;step<32*6;step++){e.render(b.data(),6000);
                if(step%32==18)for(int n:{52,55,59})assert(tone(b,0,6000,hz(n))>.004);}   // E, G and B all there, every loop
        }
        std::cout<<"PASS: chords: shapes, level, cut by the next note, released when cleared, heard on audition, not from tables\n";
    }
    {   // Track effects: two slots a track, after the instruments, before level and pan.
        auto run=[](int track,TrackFxSlot fx,double hz,int frames,int slot=0){Engine e;e.samples[0]=sine(hz);e.samples[0].pcm.resize(size_t(frames)*2+96000,0);
            for(int i=48000;i<frames;i++)e.samples[0].pcm[size_t(i)*2]=e.samples[0].pcm[size_t(i)*2+1]=float(.3*std::sin(2*3.141592653589793*hz*i/Rate));
            e.push({Command::TrackEffect,track,slot,fx.type,fx.a,fx.b,fx.c});e.push({Command::On,0,60,127,0});std::vector<float> b(size_t(frames)*2);e.render(b.data(),unsigned(frames));return b;};
        auto plain=run(0,{},440,24000);
        // Off, or on another track, changes nothing.
        assert(run(0,{TFOff,50,50,50},440,24000)==plain&&run(3,trackFxDefaults(TFChorus),440,24000)==plain);
        // A filter: low-pass keeps 100 Hz and loses 8 kHz; high-pass the other way round.
        auto lp=TrackFxSlot{TFFilter,0,40,0},hp=TrackFxSlot{TFFilter,2,70,0};
        assert(rms(run(0,lp,100,24000),4000,20000)>rms(run(0,{},100,24000),4000,20000)*.8&&rms(run(0,lp,8000,24000),4000,20000)<rms(run(0,{},8000,24000),4000,20000)*.1);
        assert(rms(run(0,hp,100,24000),4000,20000)<rms(run(0,{},100,24000),4000,20000)*.1&&rms(run(0,hp,8000,24000),4000,20000)>rms(run(0,{},8000,24000),4000,20000)*.8);
        // Resonance lifts the cutoff: a 2.6 kHz tone through a low-pass at 2.6 kHz, flat and resonant.
        assert(rms(run(0,{TFFilter,0,70,90},2600,24000),4000,20000)>rms(run(0,{TFFilter,0,70,0},2600,24000),4000,20000)*2);
        // Tremolo, a square at 1/16 (120 BPM: 6000 frames a cycle), full depth: on, off, on.
        auto trem=run(0,{TFTremolo,1,100,100},440,24000);assert(rms(trem,6200,8800)>.05&&rms(trem,9200,11800)<.005&&rms(trem,12200,14800)>.05);
        // Auto-pan swings it from one side to the other.
        auto pan=run(0,{TFAutoPan,1,100,100},440,24000);assert(rms(pan,6200,8800,1)>.05&&rms(pan,6200,8800,0)<.005&&rms(pan,9200,11800,0)>.05&&rms(pan,9200,11800,1)<.005);
        // A delay at 1/8 (12000 frames at 120 BPM): a click comes back an eighth later, then quieter.
        {Engine e;e.samples[0].pcm.assign(480*2,0);for(int i=0;i<480;i++)e.samples[0].pcm[size_t(i)*2]=e.samples[0].pcm[size_t(i)*2+1]=.4f;
         e.push({Command::TrackEffect,0,1,TFDelay,3,50,100});e.push({Command::On,0,60,127,0});std::vector<float> b(40000*2);e.render(b.data(),40000);
         assert(rms(b,100,400)>.1&&rms(b,1000,11000)==0&&rms(b,12100,12400)>.1&&rms(b,24100,24400)>.01&&rms(b,24100,24400)<rms(b,12100,12400));
         e.push({Command::Stop});e.render(b.data(),40000);assert(rms(b,0,40000)==0);}   // Stop clears its tail
        // Chorus, flanger and phaser change the sound, stay in range, and a chorus at mix 0 is the dry sound.
        for(int t:{TFChorus,TFFlanger,TFPhaser}){auto x=run(0,trackFxDefaults(t),440,48000);double diff=0;for(size_t i=0;i<x.size();i++)diff+=std::abs(x[i]-plain[i%plain.size()]);assert(diff>1&&rms(x,1000,47000)>.02);}
        {auto dry=run(0,{TFChorus,35,50,0},440,24000);assert(rms(dry,2000,20000)>rms(plain,2000,20000)*.99&&rms(dry,2000,20000)<rms(plain,2000,20000)*1.01);}
        // Drive, soft and full: louder in the middle but still bounded (rms() checks |x| <= 1).
        assert(rms(run(0,{TFDrive,100,DriveSoft,100},440,24000),4000,20000)>rms(plain,4000,20000));
        // Both slots at once, in order.
        {Engine e;e.samples[0]=sine(440);e.push({Command::TrackEffect,0,0,TFDrive,60,DriveHard,100});e.push({Command::TrackEffect,0,1,TFFilter,0,30,0});e.push({Command::On,0,60,127,0});
         std::vector<float> b(24000*2);e.render(b.data(),24000);assert(rms(b,4000,20000)>.01);}
        // The handheld's budget counts a slot in use; turning it off gives it back.
        {Engine e;e.budget=rg40xxvBudget();e.push({Command::TrackEffect,2,0,TFChorus,35,50,50});float s[2];e.render(s,0);assert(e.voiceLoad.load()>0);
         e.push({Command::TrackEffect,2,0,TFOff,0,0,0});e.render(s,0);assert(e.voiceLoad.load()==0);}
        // Settings stay in range, whatever is sent.
        assert(trackFxMax(TFDelay,0)==TrackFxDivisions-1&&trackFxMax(TFFilter,0)==2&&trackFxMax(TFChorus,2)==100&&std::string(trackFxParam(TFFlanger,2))=="FEEDBACK");
        assert(trackFxFromKey("autopan")==TFAutoPan&&trackFxFromKey("nope")==-1);
        std::cout<<"PASS: track effects: off leaves it alone, filter, resonance, tremolo, auto-pan, delay (and Stop), chorus, flanger, phaser, drive, two slots, budget\n";
    }
    {   // Clearing a step lets go of the held synth note it started; editing another step doesn't.
        Engine e;e.samples[0].synth=true;Command c{Command::SynthParameters,0};c.patch.engine=BraidsEngine;c.patch.attack=0;c.patch.sustain=100;c.patch.release=0;e.push(c);
        e.push({Command::Edit,0,0,60,127,0});e.push({Command::PatternLength,0,32});e.push({Command::Play});
        std::vector<float> b(12000*2);e.render(b.data(),12000);assert(rms(b,8000,12000)>.01);
        e.push({Command::Edit,5,0,-1,100,-1});e.render(b.data(),12000);assert(rms(b,8000,12000)>.01);   // another step: still sounding
        e.push({Command::Edit,0,0,-1,100,-1});e.render(b.data(),12000);assert(rms(b,8000,12000)<.001); // its own step cleared: gone
        std::cout<<"PASS: clearing a step releases the held note it started\n";
    }
    std::cout<<"PASS: low/high-pass frequency response, row filter overrides, timed echoes, stereo feedback decay, tempo sync, row delay sends, zero-send override, Stop/Panic/reset clearing tails, bounded parameter sweeps, blank-row filter/pan/delay automation, lane isolation, no retrigger, new-note defaults\n";
}
