#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "engine/AudioEffects.hpp"
#include "engine/Reverb.hpp"
#include "engine/Table.hpp"
#include "engine/Motion.hpp"
#include "engine/SampleEditing.hpp"
#include "engine/VoiceBudget.hpp"
#include "synth/BraidsSynth.hpp"
#include "synth/PlaitsSynth.hpp"
#include "synth/HitSynth.hpp"
#include <memory>

namespace tracker {
// Rows: steps a pattern can hold (64, four bars). Projects before version 19 stored 32 (LegacyRows).
constexpr int LegacyRows=32, DefaultPatternLength=32;
constexpr int MaxNameLength=16;   // pattern and track names (project version 20)
constexpr int Tracks=16, Instruments=48, Rows=64, Voices=64, NoteColumns=4, MaxPatterns=32, MaxSong=128;
constexpr double Rate=48000;
constexpr int MaxTrackLevel=400;
enum Effect { NoEffect, Pan, Offset, Chance, LowPass, HighPass, DelaySend, Timbre, Colour, Pitch, ReverbSend, Chord, Acid, MotionFx, ShapeFx };
constexpr int LastEffect=ShapeFx;   // S: this note's shape, one of shapePresets() (01..), 00 none; the instrument's own otherwise   // M: 01..32 switches the track to that motion from this step, 00 stops it
// A on a BSS or 03 note: an accent, a slide from the note before, or both.
enum AcidMove { AcidAccent, AcidSlide, AcidBoth };
inline bool acidAccent(int effect,int value){return effect==Acid&&(value==AcidAccent||value==AcidBoth);}
inline bool acidSlide(int effect,int value){return effect==Acid&&(value==AcidSlide||value==AcidBoth);}
constexpr int LastTableEffect=ReverbSend;   // a table changes a sounding note, so it can't start a chord
// Q (chord): the step's note plus up to three more, in semitones above it. The value picks the shape.
struct ChordShape { const char* tag; const char* name; int count; int notes[4]; };
inline constexpr ChordShape ChordShapes[]={
    {"MAJ","major",3,{0,4,7}},{"MIN","minor",3,{0,3,7}},{"7","seventh",4,{0,4,7,10}},{"MA7","major 7th",4,{0,4,7,11}},
    {"MI7","minor 7th",4,{0,3,7,10}},{"SU2","sus2",3,{0,2,7}},{"SU4","sus4",3,{0,5,7}},{"DIM","diminished",3,{0,3,6}},
    {"AUG","augmented",3,{0,4,8}},{"6","sixth",4,{0,4,7,9}},{"MI6","minor 6th",4,{0,3,7,9}},{"AD9","add 9",4,{0,4,7,14}},
    {"MI9","minor 9th (no 5th)",4,{0,3,10,14}},{"M11","minor 11th (dub)",4,{0,3,10,17}},{"5","power (root, 5th)",2,{0,7}},
    {"5+8","root, 5th, octave",3,{0,7,12}},{"OCT","octave",2,{0,12}}};
constexpr int ChordCount=int(sizeof(ChordShapes)/sizeof(ChordShapes[0]));
// Pitch (K) shifts one step by -24..+24 semitones, stored 0..48 with 24 as no change.
constexpr int PitchCentre=24;
inline int effectMaxValue(int effect){return effect==Offset?99:effect==Pitch?2*PitchCentre:effect==Chord?ChordCount-1:effect==Acid?AcidBoth:effect==MotionFx?Motions:effect==ShapeFx?int(shapePresets().size()):100;}
struct TrackMix { int level=100,pan=50; bool mute=false,solo=false; };
struct Cell { int note=-1, velocity=100, instrument=-1, effect=NoEffect, value=0; };
using PatternData = std::array<std::array<std::array<Cell,NoteColumns>,Tracks>,Rows>;
struct Command {
    enum Type { On, Off, Play, Stop, Panic, Edit, Tempo, Volume, Sustain, InstrumentEffects, DelayEffects, SynthParameters, Audition, Swing, TrackMixer, SongEntry, SongLength, PlaySong, CopyPattern, PatternLength, Cue, InstrumentLevel,
        InstrumentDrive,    // a instrument, b drive 0..100, c DriveType, d reverb send 0..100
        InstrumentEQ,       // a instrument, b low, c mid, d mid frequency 0..100, e high (dB)
        ReverbEffects,      // a size, b tone, c level, 0..100
        Live,               // a LiveEffect bits held, b the tracks they apply to (bit per track)
        TableSettings,      // a instrument, b on, c speed, d length, e loop row (-1 off)
        TableRowEdit,       // a instrument, b row, c transpose, d volume, e fx1, f value1, g fx2, column value2
        TrackEffect,        // a track, b slot, c type, d e f its three settings
        JamLaunch,          // a track (-1 every track), b pattern (-1 stops it), c quantise in steps (0 now)
        MotionSettings,     // a motion, b used, c engine (MotionSamples for samples), d length
        MotionLaneSet,      // a motion, b lane, c target (-1 unused), d glide
        MotionStepEdit,     // a motion, b lane, c step, d value (MotionBlank for none)
        PatternMotion,      // a pattern, b track, c motion (-1 none)
        Finish,             // stop the sequencer and let every note go, its release and the effects' tails ringing on (an export's end)
        MidiClock           // a the MIDI outputs to send clock, Start and Stop to (a bit each), 0 none
    } type;
    int a=0,b=0,c=0,d=0,e=-1,f=0,g=0;
    SynthPatch patch{};
    int pattern=0,column=0;
};
// One producer (main/UI thread), one consumer (audio callback). Never blocks audio.
class Engine {
    struct Voice { int track=0,note=0,instrument=0; double pos=0,step=1; float gain=0,env=0,releaseRate=float(1./(.035*Rate)); bool active=false,releasing=false,held=false,sequence=false; uint64_t age=0; float left=1,right=1,targetLeft=1,targetRight=1; int filterOverride=-1; float cutoffOverride=1,sendOverride=-1,send=0; VoiceFilter filter{}; int timbreOverride=-1,colourOverride=-1,harmonicsOverride=-1,positionOverride=-1,envelopeStage=0,auditionFrames=0; bool synth=false,releaseStarted=false; int column=0; bool sliced=false,sliceReverse=false; int sliceStart=0,sliceEnd=0,sliceLength=0,sliceFadeIn=0,sliceFadeOut=0; float sliceGain=1; float cost=0; int transpose=0; float reverbOverride=-1,reverbSend=0; DriveState drive{}; EqState eq{};
        // The instrument's table, as this note runs it.
        int stepPattern=-1,stepRow=-1;   // the step that started it, if the sequencer did
        bool chordNote=false;            // one of a chord's notes: given up for room last
        int stepNote=-1,stepChord=-1;    // that step's note, and its chord shape (-1 for none): a chord's notes all belong to it
        bool table=false; int tableRow=0,tableTranspose=0; double tableFrames=0,baseStep=1; float tableVolume=1,tableGain=1;
        // BSS, 03 or OCKM Mono: the track's one bass voice. bassNote is the pitch it was last sent; after a
        // release it plays on until the instrument's own tail has been quiet a moment.
        bool bass=false,bassOff=false; int bassNote=-1,quiet=0; float velocity01=0;
        // FM Kit or keys: a note on its own envelope (the voice's only fades it out when cut).
        bool hit=false;
        // Given up for room: it fades out over StealFade frames, no longer counted in the budget.
        bool stolen=false; float stealGain=1;
        float motionVolume=1,motionGain=1;   // a motion's Volume lane: where it's going, and where it is
        int gateRows=-1;   // BSS or 03 from a pattern: steps left before it lets go (-1: hold)
        int shape=-1;      // an S step's shape (a preset), or -1 for the instrument's own
        // MIDI out: no sound here; its note goes out to a synth. midiOn: its note on was sent (at midiPitch).
        bool midi=false,midiOn=false; int midiPort=0,midiChannel=0,midiPitch=0;
    };
    std::array<Voice,Voices> voices{};
    std::unique_ptr<BraidsVoice[]> synthVoices{new BraidsVoice[Voices]};
    std::unique_ptr<PlaitsVoice[]> plaitsVoices{new PlaitsVoice[Voices]};
    std::unique_ptr<RingsVoice[]> ringsVoices{new RingsVoice[Voices]};
    std::unique_ptr<BassUnit[]> bassUnits{new BassUnit[Tracks]};   // BSS, 03 and OCKM Mono, one each per track
    std::unique_ptr<HitVoice[]> hitVoices{new HitVoice[Voices]};   // FM Kit and the keys, one a voice
    std::array<SynthPatch,Instruments> patches{};
    std::array<float,Instruments> attackRates{},decayRates{},releaseRates{};
    // Four-column pattern edits can enqueue 2048 cells at once. Keep headroom for undo/redo bursts.
    std::unique_ptr<std::array<Command,16384>> queue{new std::array<Command,16384>{}};
    std::atomic<unsigned> read{0},write{0};
    std::unique_ptr<PatternData[]> patterns{new PatternData[MaxPatterns]};
    std::array<int,MaxPatterns> patternLengths{};bool swingOdd=false;
    std::array<int,MaxSong> song{};int songLength=1,activePattern=0,orderPosition=0;bool songMode=false,advancePattern=false;
    // JAM: every track plays its own pattern (its clip) at its own position, on one clock.
    // clipCued: -2 nothing waiting, -1 a stop, else the pattern to launch, when jamStep reaches a
    // multiple of cueSteps (0: now, joining at the step it would be on had it been playing).
    bool jamming=false;long jamStep=0;
    std::array<int,Tracks> clipPattern{},clipCursor{},clipCued{},cueSteps{};
    double untilRow=0; int cursor=0,swing=50; float volume=.45f; uint64_t age=0;
    std::array<InstrumentFX,Instruments> effects{};
    std::array<float,Instruments> coefficients{};
    std::array<DriveShape,Instruments> drives{};
    std::array<EqShape,Instruments> eqs{};
    ReverbSettings reverbSettings;SharedReverb reverb;
    // Two effect slots on every track (TrackEffects.hpp), and what the ones in use cost.
    std::unique_ptr<std::array<std::array<TrackFxUnit,TrackFxSlots>,Tracks>> trackFx{new std::array<std::array<TrackFxUnit,TrackFxSlots>,Tracks>};
    uint32_t tracksWithFx=0;float fxCost=0;
    void trackFxChanged(){tracksWithFx=0;fxCost=0;for(int t=0;t<Tracks;t++)for(const auto& u:(*trackFx)[size_t(t)])if(u.on()){tracksWithFx|=1u<<t;fxCost+=budget.limited()?budget.trackFx[size_t(u.type())]:0.f;}}
    LiveBus live;int liveTracks=0xFFFF;float throwLevel=0;   // throwLevel: the reverb's return floor while a throw rings out
    std::array<InstrumentTable,Instruments> tables{};
    const std::vector<ShapePreset>& presets=shapePresets();   // made here, not first on the audio thread
    const InstrumentTable& tableFor(const Voice& v) const {return v.shape>=0?presets[size_t(v.shape)].table:tables[size_t(v.instrument)];}
    // Motion: the project's motions, each pattern's track setting, and what each track is running.
    std::unique_ptr<std::array<Motion,Motions>> motions{new std::array<Motion,Motions>{}};
    std::array<std::array<int,Tracks>,MaxPatterns> patternMotion=[]{std::array<std::array<int,Tracks>,MaxPatterns> a{};for(auto& p:a)p.fill(-1);return a;}();
    struct TrackMotion { int motion=-1,step=0,pattern=-1; std::array<float,MotionLanes> value{},target{},rate{}; std::array<int,MotionLanes> applied{}; std::array<bool,MotionLanes> set{}; bool controls=false; };
    std::array<TrackMotion,Tracks> trackMotions{};
    std::array<std::array<int,EngineControlCount>,Tracks> motionControl=[]{std::array<std::array<int,EngineControlCount>,Tracks> a{};for(auto& t:a)t.fill(MotionBlank);return a;}();
    std::array<float,Instruments> levelGains=[]{std::array<float,Instruments> g;g.fill(1.f);return g;}();   // each instrument's LEVEL as a gain
    DelaySettings delaySettings;StereoDelay delay;
    std::array<TrackMix,Tracks> mixer{};
    std::array<float,Tracks> mixGain{},mixLeft{},mixRight{};
    bool anySolo=false;
    bool sustain=false; uint32_t random=0x12345678;
    void on(int track,int note,int velocity,int instrument,bool sequence=false,int effect=NoEffect,int value=0,int column=0) {
        if(track<0||track>=Tracks||note<0||note>127||instrument<0||instrument>=Instruments||samples[instrument].empty()) return;
        const bool bass=samples[instrument].synth&&isBassEngine(patches[instrument].engine);
        if(bass&&effect==Chord)effect=NoEffect;   // mono: a chord's root alone
        // A chord is one voice per note, quieter each so the chord is about as loud as one note.
        if(effect==Chord){
            const ChordShape& shape=ChordShapes[std::clamp(value,0,ChordCount-1)];
            const uint64_t before=age;const float gain=1.f/std::sqrt(float(shape.count));
            for(int i=0;i<shape.count;i++)if(note+shape.notes[i]<=127)on(track,note+shape.notes[i],velocity,instrument,sequence,NoEffect,0,column);
            for(auto& v:voices)if(v.active&&v.age>before){v.gain*=gain;v.chordNote=true;}
            lastNote.store(note);return;
        }
        if(samples[instrument].synth&&isMidiEngine(patches[instrument].engine)){midiNoteOn(track,note,velocity,instrument,sequence,effect,value,column);lastNote.store(note);return;}
        const Sample& sound=samples[instrument];
        // Slices on keys: the note picks the slice. A slice the sample doesn't have is silent.
        const int slice=!sound.synth&&sound.sliceKeys?note-SliceBaseNote:-1;
        if(!sound.synth&&sound.sliceKeys&&(slice<0||slice>=sound.sliceCount()))return;
        const int shift=effect==Pitch?std::clamp(value,0,2*PitchCentre)-PitchCentre:0;
        // PITCH is turntable style unless STRETCH is on (then it's in the rendered audio). SYNC without
        // STRETCH plays faster or slower to fit the project's tempo, pitch and all.
        const double semitones=(slice>=0?0.:note-sound.root)+(sound.stretch?0.:sound.tune+sound.fine/100.)+shift;
        const double speed=!sound.synth&&!sound.stretch&&sound.sync&&sound.bpm10>0?bpm.load()*10./sound.bpm10:1.;
        const float cost=voiceCost(instrument);
        // A bass note takes over the track's bass voice, if one is sounding: that's what lets it slide.
        auto it=bass?std::find_if(voices.begin(),voices.end(),[track](auto& v){return v.active&&v.bass&&v.track==track;}):voices.end();
        const bool takingOver=it!=voices.end();
        if(!takingOver){
            if(budget.limited())makeRoom(cost);
            it=std::find_if(voices.begin(),voices.end(),[](auto& v){return !v.active;});
            if(it==voices.end()) it=std::min_element(voices.begin(),voices.end(),[](auto&a,auto&b){return a.age<b.age;});
        }
        dropVoice(*it);
        *it={track,note,instrument,0,std::pow(2.,semitones/12.)*speed,velocity/127.f*levelGains[instrument],0,float(1./(.035*Rate)),true,false,false,sequence,++age};
        it->column=column;it->synth=sound.synth;it->cost=cost;it->transpose=it->synth?shift:0;it->baseStep=it->step;
        const bool hit=sound.synth&&ringsOut(patches[instrument].engine);
        if(bass||hit){
            // The instrument makes its own envelope and takes the velocity itself.
            it->bass=bass;it->hit=hit;it->env=1;it->gain=levelGains[instrument];it->velocity01=velocity/127.f;
            if(bass&&sequence){const int g=engineGateControl(patches[instrument].engine);it->gateRows=g>=0?gateSteps(patches[instrument].controls[size_t(g)]):-1;}
        }
        else if(it->synth){auto slot=it-voices.begin();const int kind=patches[instrument].engine;if(kind==PlaitsEngine)plaitsVoices[slot].start(patches[instrument].model);else if(kind==RingsEngine)ringsVoices[slot].start(patches[instrument].model);else synthVoices[slot].start(patches[instrument].model);}
        motionOnNewVoice(*it);   // the track's motion first, so the step's own effect wins
        if(effect==Timbre)it->timbreOverride=value;
        if(effect==Colour)it->colourOverride=value;
        if(slice>=0&&!sound.slices.empty()){
            const auto& region=sound.slices[size_t(slice)];
            it->sliced=true;it->sliceReverse=region.reverse;it->sliceStart=region.start;it->sliceEnd=region.end;it->sliceLength=region.end-region.start;it->sliceFadeIn=region.fadeIn;it->sliceFadeOut=region.fadeOut;it->sliceGain=region.gain;it->pos=0;
        }
        // Offset starts partway in: through the slice when sliced, else through the sample.
        if(effect==Offset&&!it->synth)it->pos=(it->sliced?it->sliceLength:double(sound.pcm.size()/2))*std::clamp(value,0,99)/100.;
        if(effect==Pan){it->left=std::min(1.f,(100-value)/50.f);it->right=std::min(1.f,value/50.f);}
        it->targetLeft=it->left;it->targetRight=it->right;
        const auto& fx=effects[instrument];int mode=it->filterOverride>=0?it->filterOverride:fx.filter;float coefficient=it->filterOverride>=0?it->cutoffOverride:coefficients[instrument];
        if(effect==LowPass||effect==HighPass){mode=effect==LowPass?1:2;coefficient=filterCoefficient(value);it->filterOverride=mode;it->cutoffOverride=coefficient;}
        if(effect==DelaySend)it->sendOverride=value/100.f;
        it->send=it->sendOverride>=0?it->sendOverride:fx.send/100.f;
        if(effect==ReverbSend)it->reverbOverride=value/100.f;
        it->reverbSend=it->reverbOverride>=0?it->reverbOverride:fx.reverb/100.f;
        it->filter.prepare(mode,coefficient);
        // Its shape: the S step's if it has one (S00: none), else the instrument's own.
        if(effect==ShapeFx)it->shape=value>0?std::min(value-1,int(presets.size())-1):-1;
        if(effect==ShapeFx?value>0:(tables[instrument].on&&tables[instrument].length>0)){it->table=true;it->tableRow=0;applyTableRow(*it);it->tableGain=it->tableVolume;}
        if(hit){   // after the table's first row too
            const auto& patch=patches[instrument];
            std::array<int,EngineControlCount> scratch;
            hitVoices[size_t(it-voices.begin())].start(patch.engine,soundValues(*it,patch,scratch),std::clamp(note+it->transpose,0,127),it->velocity01,it->timbreOverride,it->colourOverride);
        }
        if(bass){   // after the table's first row, so a transposing table starts where it says
            BassUnit& unit=bassUnits[size_t(track)];
            if(!takingOver)unit.allOff();
            it->bassNote=std::clamp(note+it->transpose,0,127);
            unit.noteOn(patches[instrument].engine,patches[instrument].controls.data(),it->bassNote,it->velocity01,acidAccent(effect,value),takingOver&&acidSlide(effect,value));
        }
        lastNote.store(note);
    }
    // ---- MIDI out ----
    // Events for the platform to send, stamped with the frame they belong to (see framesDone). One
    // producer (the audio thread), one consumer (the platform's MIDI thread). Full: the event is lost.
public:
    struct MidiEvent { uint64_t frame=0; uint8_t port=0,size=0; uint8_t data[3]{}; };
    bool popMidi(MidiEvent& e){
        const unsigned r=midiRead.load(std::memory_order_relaxed);
        if(r==midiWrite.load(std::memory_order_acquire))return false;
        e=(*midiRing)[r];midiRead.store((r+1)%unsigned(midiRing->size()),std::memory_order_release);return true;
    }
    // Frames rendered so far: an event's frame minus this is how far into the next buffer it lands
    // (negative: in the one just rendered).
    std::atomic<uint64_t> framesDone{0};
private:
    std::unique_ptr<std::array<MidiEvent,4096>> midiRing{new std::array<MidiEvent,4096>{}};
    std::atomic<unsigned> midiRead{0},midiWrite{0};
    uint64_t frameClock=0;   // the frame being rendered
    int clockPorts=0; double clockUntil=0; bool clockPlaying=false;
    void midiSend(int port,int a,int b=0,int c=0,int size=3){
        const unsigned w=midiWrite.load(std::memory_order_relaxed),next=(w+1)%unsigned(midiRing->size());
        if(next==midiRead.load(std::memory_order_acquire))return;
        MidiEvent& e=(*midiRing)[w];e.frame=frameClock;e.port=uint8_t(port);e.size=uint8_t(size);e.data[0]=uint8_t(a);e.data[1]=uint8_t(b);e.data[2]=uint8_t(c);
        midiWrite.store(next,std::memory_order_release);
    }
    bool midiMuted(int t) const {const auto& m=mixer[size_t(t)];return m.mute||(anySolo&&!m.solo);}
    // A voice ends: a MIDI note it sent lets go.
    void dropVoice(Voice& v){if(v.active&&v.midi&&v.midiOn){midiSend(v.midiPort,0x80|v.midiChannel,v.midiPitch,0);v.midiOn=false;}v.active=false;}
    // Notes letting go are sent before any new note, so the same note again isn't cut by its own end.
    void flushMidiReleases(){for(auto& v:voices)if(v.active&&v.midi&&v.releasing)dropVoice(v);}
    // A MIDI note's state, every frame: sounding at its pitch (K and the table's moves) unless it's
    // letting go or the table's volume is at 0 (a shape's gate). A new pitch is a new note, as an arp plays.
    void midiUpdate(Voice& v){
        const int pitch=std::clamp(v.note+v.transpose,0,127);
        const bool want=!v.releasing&&(!v.table||v.tableVolume>0);
        if(v.midiOn&&(!want||pitch!=v.midiPitch)){midiSend(v.midiPort,0x80|v.midiChannel,v.midiPitch,0);v.midiOn=false;}
        if(want&&!v.midiOn){
            const int velocity=std::clamp(int(std::lround(v.velocity01*127.f*(v.table?v.tableVolume:1.f))),1,127);
            midiSend(v.midiPort,0x90|v.midiChannel,pitch,velocity);v.midiOn=true;v.midiPitch=pitch;
        }
    }
    void midiNoteOn(int track,int note,int velocity,int instrument,bool sequence,int effect,int value,int column){
        if(midiMuted(track))return;
        flushMidiReleases();
        auto it=std::find_if(voices.begin(),voices.end(),[](auto& v){return !v.active;});
        if(it==voices.end())it=std::min_element(voices.begin(),voices.end(),[](auto&a,auto&b){return a.age<b.age;});
        dropVoice(*it);
        *it={track,note,instrument,0,1,1,1,float(1./(.035*Rate)),true,false,false,sequence,++age};
        Voice& v=*it;const SynthPatch& p=patches[size_t(instrument)];
        v.column=column;v.synth=true;v.midi=true;v.cost=0;v.velocity01=velocity/127.f;
        v.midiPort=std::clamp(p.controls[0],0,MidiOuts-1);v.midiChannel=std::clamp(p.controls[1],1,16)-1;
        v.transpose=effect==Pitch?std::clamp(value,0,2*PitchCentre)-PitchCentre:0;
        if(effect==ShapeFx)v.shape=value>0?std::min(value-1,int(presets.size())-1):-1;
        if(effect==ShapeFx?value>0:(tables[size_t(instrument)].on&&tables[size_t(instrument)].length>0)){v.table=true;v.tableRow=0;applyTableRow(v);v.tableGain=v.tableVolume;}
        midiUpdate(v);
    }
    // Clock (24 a beat, straight, swing or not) to the chosen outputs, with Start as playback
    // starts and Stop as it stops. Called at the top of every frame, before its notes.
    void midiClockFrame(){
        const bool now=playing.load(std::memory_order_relaxed);
        if(now!=clockPlaying){
            clockPlaying=now;
            for(int o=0;o<MidiOuts;o++)if(clockPorts>>o&1)midiSend(o,now?0xFA:0xFC,0,0,1);
            if(now)clockUntil=0;   // the first tick with the Start: beat one
        }
        if(!clockPorts)return;
        if(clockUntil<=0){for(int o=0;o<MidiOuts;o++)if(clockPorts>>o&1)midiSend(o,0xF8,0,0,1);clockUntil+=Rate*60./bpm.load()/24.;}
        clockUntil--;
    }
    float voiceCost(int instrument) const {
        if(!budget.limited())return 0;
        const float extra=drives[instrument].on||eqs[instrument].on?budget.driveEq:0.f;
        if(!samples[instrument].synth)return budget.sample+extra;
        const auto& p=patches[instrument];
        if(isMidiEngine(p.engine))return 0;
        if(p.engine==RingsEngine)return budget.rings[std::clamp(p.model,0,RingsModels-1)]+extra;
        if(p.engine==BssEngine)return budget.bss+extra;
        if(p.engine==AcidEngine)return budget.acid+extra;
        if(p.engine==MonoEngine)return budget.mono[size_t(std::clamp(p.controls[0],0,MonoModels-1))]+extra;
        if(p.engine==FmKitEngine)return budget.fmDrum+extra;
        if(isKeysEngine(p.engine))return budget.keys[size_t(p.engine-RhodesEngine)]+extra;
        return extra+(p.engine==PlaitsEngine?budget.plaits[std::clamp(p.model,0,PlaitsModels-1)]:budget.braids[std::clamp(p.model,0,SynthModels-1)]);
    }
    // Free voices until `cost` fits in the budget: fading voices first, then the oldest note,
    // and a chord's notes only when nothing else is left, so a held chord stays whole. A freed
    // voice fades out over 4 ms rather than stopping dead, which would click.
    void makeRoom(float cost) {
        const float limit=budgetLimit();
        float used=fxCost;for(const auto& v:voices)if(v.active&&!v.stolen)used+=v.cost;
        while(used+cost>limit+1e-3f){   // a little slack: a lowered budget is a float
            Voice* victim=nullptr;
            for(auto& v:voices)if(v.active&&!v.midi&&!v.stolen&&v.releasing&&(!victim||v.age<victim->age))victim=&v;
            if(!victim)for(auto& v:voices)if(v.active&&!v.midi&&!v.stolen&&!v.chordNote&&(!victim||v.age<victim->age))victim=&v;
            if(!victim)for(auto& v:voices)if(v.active&&!v.midi&&!v.stolen&&(!victim||v.age<victim->age))victim=&v;
            if(!victim)return;
            victim->stolen=true;used-=victim->cost;
        }
    }
    static constexpr int StealFade=192;   // 4 ms
    // Whether the next note after a voice's step, in its pattern's column, slides from it: then its
    // Gate holds on until that note takes it over.
    bool slidInto(const Voice& v) const {
        if(v.stepPattern<0||v.stepPattern>=MaxPatterns)return false;
        const int length=patternLengths[v.stepPattern];
        for(int i=1;i<=length;i++){
            const Cell& c=patterns[v.stepPattern][(v.stepRow+i)%length][v.track][v.column];
            if(c.note!=-1)return c.note>=0&&acidSlide(c.effect,c.value);
        }
        return false;
    }
    // The budget as it stands: lowered while real buffers run late (see reportLoad).
    float budgetLimit() const { return budget.total*squeeze; }
    // An effect on a note that's already sounding: from a step with no note, or its table.
    static void effectOnVoice(Voice& v,int effect,int value){
        if(effect==Pan){v.targetLeft=std::min(1.f,(100-value)/50.f);v.targetRight=std::min(1.f,value/50.f);}
        if(effect==LowPass||effect==HighPass){v.filterOverride=effect==LowPass?1:2;v.cutoffOverride=filterCoefficient(value);}
        if(effect==DelaySend)v.sendOverride=value/100.f;
        if(effect==ReverbSend)v.reverbOverride=value/100.f;
        if(v.synth&&effect==Timbre)v.timbreOverride=value;
        if(v.synth&&effect==Colour)v.colourOverride=value;
    }
    void automate(int track,int effect,int value,int column) {
        if(effect!=Pan&&effect!=LowPass&&effect!=HighPass&&effect!=DelaySend&&effect!=ReverbSend&&effect!=Timbre&&effect!=Colour)return;
        for(auto& v:voices)if(v.active&&v.sequence&&v.track==track&&v.column==column)effectOnVoice(v,effect,value);
    }
    // A note's table moves to its row: transpose (K in the row adds to it), volume, effects.
    void applyTableRow(Voice& v){
        const auto& t=tableFor(v);const TableRow& r=t.rows[size_t(std::clamp(v.tableRow,0,TableRows-1))];
        int semitones=std::clamp(r.transpose,-MaxTableTranspose,MaxTableTranspose);
        for(int k=0;k<2;k++){const int fx=k?r.fx2:r.fx1,value=k?r.value2:r.value1;
            if(fx==Pitch)semitones+=std::clamp(value,0,2*PitchCentre)-PitchCentre;
            else if(fx==Offset&&!v.synth){const double n=v.sliced?v.sliceLength:double(samples[v.instrument].pcm.size()/2);v.pos=n*std::clamp(value,0,99)/100.;}
            else if(fx)effectOnVoice(v,fx,value);}
        if(v.synth){v.transpose+=semitones-v.tableTranspose;}else v.step=v.baseStep*std::pow(2.,semitones/12.);
        v.tableTranspose=semitones;
        v.tableVolume=std::clamp(r.volume,0,100)/100.f;
        v.tableFrames+=Rate*60./bpm.load()*tableSpeedBeats(t.speed);
    }
    void advanceTable(Voice& v){
        const auto& t=tableFor(v);
        if(!t.on){v.table=false;return;}
        if(--v.tableFrames>0)return;
        int next=v.tableRow+1;
        if(next>=std::clamp(t.length,1,TableRows)){if(t.loop<0||t.loop>=t.length){v.tableFrames=1e18;return;}next=t.loop;}   // off: stays on its last row
        const int was=v.transpose;
        v.tableRow=next;applyTableRow(v);
        // Sounds that take their pitch only when struck (the keys, FM Kit, Rings) can't glide to
        // the new note: an arp strikes them again there, as a real arpeggiator plays a new note.
        if(v.synth&&v.transpose!=was&&!v.releasing){
            const auto slot=size_t(&v-voices.data());const SynthPatch& patch=patches[v.instrument];
            if(v.hit){std::array<int,EngineControlCount> scratch;hitVoices[slot].start(patch.engine,soundValues(v,patch,scratch),std::clamp(v.note+v.transpose,0,127),v.velocity01,v.timbreOverride,v.colourOverride);}
            else if(patch.engine==RingsEngine)ringsVoices[slot].start(patch.model);
        }
    }
    void command(const Command& c) {
        switch(c.type) {
        case Command::On: if(c.c) on(c.a,c.b,std::clamp(c.c,1,127),c.d); else off(c.b); break;
        case Command::Off: off(c.b); break;
        case Command::Audition: {auto before=age;on(c.a,c.b,100,c.d,false,c.e==Chord?int(Chord):int(NoEffect),c.f);if(age!=before)for(auto& v:voices)if(v.active&&v.age>before&&!v.sequence)v.auditionFrames=int(Rate*.6);break;}   // e Chord, f its shape: hear the whole chord
        case Command::SynthParameters: if(c.a>=0&&c.a<Instruments){patches[c.a]=clampPatch(c.patch);updateEnvelopeRates(c.a);}break;
        case Command::JamLaunch: jamLaunch(c.a,c.b,c.c);break;
        case Command::MotionSettings: if(c.a>=0&&c.a<Motions){auto& m=(*motions)[size_t(c.a)];m.used=c.b!=0;m.engine=c.c;m.length=std::clamp(c.d,1,MotionSteps);}break;
        case Command::MotionLaneSet: if(c.a>=0&&c.a<Motions&&c.b>=0&&c.b<MotionLanes){auto& l=(*motions)[size_t(c.a)].lanes[size_t(c.b)];l.target=c.c;l.glide=c.d!=0;}break;
        case Command::MotionStepEdit: if(c.a>=0&&c.a<Motions&&c.b>=0&&c.b<MotionLanes&&c.c>=0&&c.c<MotionSteps)(*motions)[size_t(c.a)].lanes[size_t(c.b)].values[size_t(c.c)]=c.d;break;
        case Command::PatternMotion: if(c.a>=0&&c.a<MaxPatterns&&c.b>=0&&c.b<Tracks)patternMotion[size_t(c.a)][size_t(c.b)]=c.c>=0&&c.c<Motions?c.c:-1;break;
        case Command::PlaySong: jamming=false;songMode=true;orderPosition=std::clamp(c.b,0,songLength-1);activePattern=song[orderPosition];startPlayback(c.a);break;
        case Command::Play: jamming=false;songMode=false;activePattern=std::clamp(c.b,0,MaxPatterns-1);cuedPattern=-1;startPlayback(c.a);break;
        // Play pattern b when the current one reaches its end (leaves song mode then). b = -1 cancels.
        case Command::Cue: cuedPattern=c.b<0?-1:std::clamp(c.b,0,MaxPatterns-1);break;
        case Command::SongEntry: if(c.a>=0&&c.a<MaxSong)song[c.a]=std::clamp(c.b,0,MaxPatterns-1);break;
        case Command::SongLength: songLength=std::clamp(c.a,1,MaxSong);orderPosition=std::min(orderPosition,songLength-1);break;
        case Command::CopyPattern: if(c.a>=0&&c.a<MaxPatterns&&c.b>=0&&c.b<MaxPatterns){patterns[c.b]=patterns[c.a];patternLengths[c.b]=patternLengths[c.a];patternMotion[size_t(c.b)]=patternMotion[size_t(c.a)];}break;   // its tracks' motions too
        case Command::PatternLength: if(c.a>=0&&c.a<MaxPatterns){patternLengths[c.a]=std::clamp(c.b,1,Rows);if(c.a==activePattern&&cursor>=patternLengths[c.a]){cursor=0;advancePattern=true;}}break;
        case Command::Finish: playing=false;cuedPattern=-1;jamming=false;jamActive.store(false);stopMotions();
            for(auto& v:voices)if(v.active&&!v.releasing){v.releasing=true;v.releaseStarted=false;v.releaseRate=v.synth?releaseRates[v.instrument]:float(1./(.035*Rate));v.held=false;}
            break;
        case Command::Stop: playing=false;cuedPattern=-1;jamming=false;jamActive.store(false);stopMotions(); [[fallthrough]];
        case Command::Panic: resetVoices(); sustain=false; break;
        case Command::Edit: if(c.a>=0&&c.a<Rows&&c.b>=0&&c.b<Tracks&&c.pattern>=0&&c.pattern<MaxPatterns&&c.column>=0&&c.column<NoteColumns){
            Cell& cell=patterns[c.pattern][c.a][c.b][c.column];
            cell={std::clamp(c.c,-2,127),std::clamp(c.d,1,127),std::clamp(c.e,-1,Instruments-1),std::clamp(c.f,0,LastEffect),std::clamp(c.g,0,effectMaxValue(c.f))};
            // A step cleared or changed lets go of the note it started, so a held synth doesn't ring on.
            for(auto& v:voices)if(v.active&&v.sequence&&!v.releasing&&v.stepPattern==c.pattern&&v.stepRow==c.a&&v.track==c.b&&v.column==c.column&&(cell.note!=v.stepNote||cell.instrument!=v.instrument||(cell.effect==Chord?cell.value:-1)!=v.stepChord)){
                v.releasing=true;v.releaseStarted=false;v.releaseRate=v.synth?releaseRates[v.instrument]:float(1./(.035*Rate));}
        } break;
        case Command::TrackMixer: if(c.a>=0&&c.a<Tracks){
            mixer[c.a]={std::clamp(c.b,0,MaxTrackLevel),std::clamp(c.c,0,100),c.d>0,c.e>0};
            anySolo=std::any_of(mixer.begin(),mixer.end(),[](const auto& m){return m.solo;});
        }break;
        case Command::Swing: swing=std::clamp(c.a,50,75);break;
        case Command::Tempo: bpm=std::clamp(c.a,40,240);delay.configure(delaySettings,bpm.load());for(auto& t:*trackFx)for(auto& u:t)u.retime(bpm.load()); break;
        case Command::TrackEffect: if(c.a>=0&&c.a<Tracks&&c.b>=0&&c.b<TrackFxSlots){(*trackFx)[size_t(c.a)][size_t(c.b)].configure({c.c,c.d,c.e,c.f},bpm.load());trackFxChanged();} break;
        case Command::Volume: volume=std::clamp(c.a,0,100)/100.f; break;
        case Command::InstrumentLevel: if(c.a>=0&&c.a<Instruments)levelGains[c.a]=std::pow(10.f,std::clamp(c.b,-24,12)/20.f);break;
        case Command::InstrumentEffects: if(c.a>=0&&c.a<Instruments){auto& fx=effects[c.a];fx.filter=std::clamp(c.b,0,2);fx.cutoff=std::clamp(c.c,0,100);fx.send=std::clamp(c.d,0,100);coefficients[c.a]=filterCoefficient(fx.cutoff);}break;
        case Command::InstrumentDrive: if(c.a>=0&&c.a<Instruments){auto& fx=effects[c.a];fx.drive=std::clamp(c.b,0,100);fx.driveType=std::clamp(c.c,0,DriveTypes-1);fx.reverb=std::clamp(c.d,0,100);drives[c.a].prepare(fx.drive,fx.driveType);}break;
        case Command::InstrumentEQ: if(c.a>=0&&c.a<Instruments){auto& fx=effects[c.a];fx.eqLow=std::clamp(c.b,-MaxEqGain,MaxEqGain);fx.eqMid=std::clamp(c.c,-MaxEqGain,MaxEqGain);fx.eqFreq=std::clamp(c.d,0,100);fx.eqHigh=std::clamp(c.e,-MaxEqGain,MaxEqGain);eqs[c.a].prepare(fx.eqLow,fx.eqMid,fx.eqFreq,fx.eqHigh);}break;
        case Command::TableSettings: if(c.a>=0&&c.a<Instruments){auto& t=tables[c.a];t.on=c.b!=0;t.speed=std::clamp(c.c,0,TableSpeeds-1);t.length=std::clamp(c.d,1,TableRows);t.loop=std::clamp(c.e,-1,TableRows-1);}break;
        case Command::TableRowEdit: if(c.a>=0&&c.a<Instruments&&c.b>=0&&c.b<TableRows){
            const int f1=std::clamp(c.e,0,LastTableEffect),f2=std::clamp(c.g,0,LastTableEffect);
            tables[c.a].rows[c.b]={std::clamp(c.c,-MaxTableTranspose,MaxTableTranspose),std::clamp(c.d,0,100),f1,std::clamp(c.f,0,effectMaxValue(f1)),f2,std::clamp(c.column,0,effectMaxValue(f2))};}break;
        case Command::Live: liveTracks=c.b&0xFFFF;live.set(c.a&LiveAll,bpm.load());break;
        case Command::ReverbEffects: reverbSettings={std::clamp(c.a,0,100),std::clamp(c.b,0,100),std::clamp(c.c,0,100)};reverb.configure(reverbSettings);break;
        case Command::DelayEffects: delaySettings={std::clamp(c.a,0,4),std::clamp(c.b,0,85),std::clamp(c.c,0,100)};delay.configure(delaySettings,bpm.load());break;
        case Command::MidiClock: clockPorts=c.a&((1<<MidiOuts)-1);break;
        case Command::Sustain: sustain=c.a; if(!sustain) for(auto& v:voices) if(v.held&&!v.releasing){v.held=false;v.releasing=true;v.releaseRate=v.synth?releaseRates[v.instrument]:float(1./(.035*Rate));} break;
        }
    }
    void off(int note) { for(auto& v:voices) if(v.active&&!v.releasing&&!v.sequence&&v.note==note&&(v.synth||!samples[v.instrument].oneShot)) {if(sustain) v.held=true; else {v.releasing=true;v.releaseRate=v.synth?releaseRates[v.instrument]:float(1./(.035*Rate));}} }
void updateEnvelopeRates(int i){const auto& p=patches[i];attackRates[i]=1.f/(envelopeSeconds(p.attack)*Rate);decayRates[i]=(1-p.sustain/100.f)/(envelopeSeconds(p.decay)*Rate);releaseRates[i]=1.f/(envelopeSeconds(p.release)*Rate);}
// Into the jam: from the song or pattern playing, every track carries on where it was;
// from silence, every track starts stopped and the clock at its first step.
void jamLaunch(int track,int pattern,int quantise){
    if(!jamming){
        if(playing){clipPattern.fill(activePattern);clipCursor.fill(cursor);jamStep=cursor;}
        else{clipPattern.fill(-1);clipCursor.fill(0);jamStep=0;playing=true;untilRow=0;swingOdd=false;for(auto& v:voices)if(v.sequence)dropVoice(v);}
        clipCued.fill(-2);jamming=true;songMode=false;cuedPattern=-1;
    }
    const int p=pattern<0?-1:std::clamp(pattern,0,MaxPatterns-1),q=std::clamp(quantise,0,4096);
    for(int t=0;t<Tracks;t++)if(track<0||track==t){clipCued[size_t(t)]=p;cueSteps[size_t(t)]=q;}
}
// ---- Motion ----
// Whether a track's motion moves this instrument: made for its engine (or for samples).
bool motionMatches(int t,int instrument) const {
    const auto& m=trackMotions[size_t(t)];if(m.motion<0)return false;
    const int engine=(*motions)[size_t(m.motion)].engine;
    return samples[size_t(instrument)].synth?patches[size_t(instrument)].engine==engine:engine==MotionSamples;
}
// The controls a voice's sound reads: the patch's, with the track's motion in place.
const int* soundValues(const Voice& v,const SynthPatch& patch,std::array<int,EngineControlCount>& scratch) const {
    if(!trackMotions[size_t(v.track)].controls||!motionMatches(v.track,v.instrument))return patch.controls.data();
    scratch=patch.controls;const auto& o=motionControl[size_t(v.track)];
    for(int k=0;k<EngineControlCount;k++)if(o[size_t(k)]!=MotionBlank)scratch[size_t(k)]=o[size_t(k)];
    return scratch.data();
}
static void motionOnVoice(Voice& v,int target,int value){
    switch(target){
    case MotionLowPass: effectOnVoice(v,LowPass,value);break;
    case MotionHighPass: effectOnVoice(v,HighPass,value);break;
    case MotionPan: effectOnVoice(v,Pan,value);break;
    case MotionDelay: effectOnVoice(v,DelaySend,value);break;
    case MotionReverb: effectOnVoice(v,ReverbSend,value);break;
    case MotionTimbre: effectOnVoice(v,Timbre,value);break;
    case MotionColour: effectOnVoice(v,Colour,value);break;
    case MotionHarmonics: if(v.synth)v.harmonicsOverride=value;break;
    case MotionPosition: if(v.synth)v.positionOverride=value;break;
    case MotionVolume: v.motionVolume=value/100.f;break;
    default: break;
    }
}
// A new note on a track with a motion takes its lanes as they stand.
void motionOnNewVoice(Voice& v){
    if(!motionMatches(v.track,v.instrument))return;
    const auto& m=trackMotions[size_t(v.track)];const Motion& mo=(*motions)[size_t(m.motion)];
    for(int l=0;l<MotionLanes;l++)if(m.set[size_t(l)]&&m.applied[size_t(l)]!=MotionBlank){
        motionOnVoice(v,mo.lanes[size_t(l)].target,m.applied[size_t(l)]);
        if(mo.lanes[size_t(l)].target==MotionPan){v.left=v.targetLeft;v.right=v.targetRight;}
        if(mo.lanes[size_t(l)].target==MotionVolume)v.motionGain=v.motionVolume;
    }
}
void startMotion(int t,int motion,int step){
    auto& m=trackMotions[size_t(t)];
    const int next=motion>=0&&motion<Motions&&(*motions)[size_t(motion)].used?motion:-1;
    m.step=step;
    if(next==m.motion)return;   // the same one carries on from the new step, its values as they are
    m.motion=next;m.rate.fill(0);m.applied.fill(MotionBlank);m.set.fill(false);m.controls=false;motionControl[size_t(t)].fill(MotionBlank);
}
void stopMotions(){for(int t=0;t<Tracks;t++){startMotion(t,-1,0);trackMotions[size_t(t)].pattern=-1;}}
// One lane's value has moved: into the track's controls, or onto its sounding notes.
void applyMotionLane(int t,int l){
    auto& m=trackMotions[size_t(t)];const Motion& mo=(*motions)[size_t(m.motion)];const int target=mo.lanes[size_t(l)].target;
    const int value=std::clamp(int(std::lround(m.value[size_t(l)])),motionTargetMin(mo.engine,target),motionTargetMax(mo.engine,target));
    if(value==m.applied[size_t(l)])return;
    m.applied[size_t(l)]=value;
    if(target>=0&&target<EngineControlCount){motionControl[size_t(t)][size_t(target)]=value;m.controls=true;return;}
    for(auto& v:voices)if(v.active&&v.track==t&&motionMatches(t,v.instrument))motionOnVoice(v,target,value);
}
// A step of a track's motion, before the step's notes: the pattern's setting from its first
// step (or wherever playback starts), an M on the step switching it, then the step's values.
void motionRow(int p,int r,int t){
    auto& m=trackMotions[size_t(t)];
    if(r==0||m.pattern!=p){m.pattern=p;startMotion(t,patternMotion[size_t(p)][size_t(t)],r);}
    for(int col=0;col<NoteColumns;col++){const Cell& c=patterns[p][r][t][col];if(c.effect==MotionFx)startMotion(t,c.value-1,0);}
    if(m.motion<0)return;
    const Motion& mo=(*motions)[size_t(m.motion)];
    const int s=m.step%std::clamp(mo.length,1,MotionSteps);m.step++;
    const double stepFrames=Rate*60./bpm.load()/4.;
    for(int l=0;l<MotionLanes;l++){
        const MotionLane& lane=mo.lanes[size_t(l)];
        if(lane.target<0||!motionTargetValid(mo.engine,lane.target))continue;
        const int v=lane.values[size_t(s)];
        if(v==MotionBlank)continue;
        if(lane.glide&&m.set[size_t(l)]){m.target[size_t(l)]=float(v);m.rate[size_t(l)]=float((v-m.value[size_t(l)])/stepFrames);}
        else{m.value[size_t(l)]=m.target[size_t(l)]=float(v);m.rate[size_t(l)]=0;}
        m.set[size_t(l)]=true;
        applyMotionLane(t,l);
    }
}
// Every frame while playing: gliding lanes slide on.
void motionFrame(){
    for(int t=0;t<Tracks;t++){
        auto& m=trackMotions[size_t(t)];if(m.motion<0)continue;
        for(int l=0;l<MotionLanes;l++){
            float& rate=m.rate[size_t(l)];if(rate==0)continue;
            float& value=m.value[size_t(l)];const float target=m.target[size_t(l)];
            value+=rate;if((rate>0&&value>=target)||(rate<0&&value<=target)){value=target;rate=0;}
            applyMotionLane(t,l);
        }
    }
}
public:
// Loads every motion and each pattern's track settings at once. Audio must be stopped.
void installMotions(const std::array<Motion,Motions>& all,const std::vector<std::array<int,Tracks>>& byPattern){
    *motions=all;
    for(int p=0;p<MaxPatterns;p++)patternMotion[size_t(p)]=p<int(byPattern.size())?byPattern[size_t(p)]:[]{std::array<int,Tracks> a{};a.fill(-1);return a;}();
    stopMotions();
}
private:
// One step of one track's note columns from a pattern's row: notes, OFFs and automation.
void playRow(int p,int r,int t){
    motionRow(p,r,t);
    for(int col=0;col<NoteColumns;col++){
        const Cell& cell=patterns[p][r][t][col];
        if(cell.note==-1){automate(t,cell.effect,cell.value,col);continue;}
        if(cell.note>=0&&cell.effect==Chance){random=random*1664525+1013904223;if(int(random%100)>=cell.value)continue;}
        // New notes choke only this sequencer lane, with a 2ms anti-click tail. A Rings
        // resonator rings out over its own release instead: the ring is the sound.
        for(auto& v:voices) if(v.active&&v.sequence&&v.track==t&&v.column==col){v.releasing=true;v.releaseStarted=false;const bool ringOut=v.synth&&patches[v.instrument].engine==RingsEngine;v.releaseRate=cell.note==-2||ringOut?(v.synth?releaseRates[v.instrument]:float(1./(.035*Rate))):float(1./(.002*Rate));}
        if(cell.note>=0){const auto before=age;on(t,cell.note,cell.velocity,cell.instrument,true,cell.effect,cell.value,col);
            if(age!=before)for(auto& v:voices)if(v.active&&v.age>before){v.stepPattern=p;v.stepRow=r;v.stepNote=cell.note;v.stepChord=cell.effect==Chord?cell.value:-1;}}
    }
}
// A step of the jam: launches and stops that are due, then each playing clip's row.
void jamTick(){
    int shown=-1;
    for(int t=0;t<Tracks;t++){
        const int cued=clipCued[size_t(t)],q=cueSteps[size_t(t)];
        if(cued!=-2&&(q<=0||jamStep%q==0)){
            if(cued==-1){clipPattern[size_t(t)]=-1;for(auto& v:voices)if(v.active&&v.sequence&&v.track==t&&!v.releasing){v.releasing=true;v.releaseStarted=false;v.releaseRate=v.synth?releaseRates[v.instrument]:float(1./(.035*Rate));}}
            else{clipPattern[size_t(t)]=cued;clipCursor[size_t(t)]=q<=0?int(jamStep%patternLengths[cued]):0;}
            clipCued[size_t(t)]=-2;
        }
        const int p=clipPattern[size_t(t)];
        if(p<0)continue;
        const int r=clipCursor[size_t(t)]%patternLengths[p];
        playRow(p,r,t);
        clipCursor[size_t(t)]=(r+1)%patternLengths[p];
        if(shown<0){shown=t;row=r;playingPattern=p;}
    }
    for(int t=0;t<Tracks;t++){jamClip[size_t(t)].store(clipPattern[size_t(t)],std::memory_order_relaxed);jamCued[size_t(t)].store(clipCued[size_t(t)],std::memory_order_relaxed);jamPosition[size_t(t)].store(clipCursor[size_t(t)],std::memory_order_relaxed);}
    jamClock.store(jamStep,std::memory_order_relaxed);
    jamStep++;
    // Every track stopped and nothing waiting: the jam is over and the transport stops.
    bool any=false;for(int t=0;t<Tracks;t++)if(clipPattern[size_t(t)]>=0||clipCued[size_t(t)]!=-2)any=true;
    if(!any){jamming=false;playing=false;}
}
void startPlayback(int start){stopMotions();for(auto& v:voices)if(v.sequence)dropVoice(v);playing=true;cursor=std::clamp(start,0,patternLengths[activePattern]-1);swingOdd=cursor%2;untilRow=0;advancePattern=false;playingPattern=activePattern;songPosition=songMode?orderPosition:-1;}
public:
    // The master volume (0..1), so a preview outside the engine can match a note's level.
    float masterVolume() const {return volume;}
    float instrumentGain(int i) const {return i>=0&&i<Instruments?levelGains[size_t(i)]:1.f;}
    // Call only with audio stopped. Drain queued controls before replacing the bank.
    void installPatterns(const std::vector<PatternData>& bank,const std::vector<int>& lengths={}){float scratch[2];render(scratch,0);playing=false;resetVoices();for(int i=0;i<MaxPatterns;i++){patterns[i]=i<int(bank.size())?bank[i]:PatternData{};patternLengths[i]=i<int(lengths.size())?std::clamp(lengths[i],1,Rows):DefaultPatternLength;}advancePattern=false;}
    Engine(){for(auto& t:*trackFx)for(auto& u:t)u.allocate();patternLengths.fill(DefaultPatternLength);mixGain.fill(1);mixLeft.fill(1);mixRight.fill(1);for(auto& meter:trackPeaks)meter.store(0);for(int i=0;i<Instruments;i++)updateEnvelopeRates(i);coefficients.fill(filterCoefficient(70));delay.configure(delaySettings,120);delay.clear();}
    // Sample replacement is only allowed while the AudioUnit is stopped.
    std::array<Sample,Instruments> samples;
    // Set before audio starts. The default is no budget (64 voices of anything).
    VoiceBudget budget;
    float squeeze=1;   // audio thread only: see reportLoad
    // Updated once per render: voices sounding, and their cost as a share of the budget (0 when unlimited).
    std::atomic<int> voicesSounding{0};
    // Idle: stopped, no voice sounding, nothing held on the live bus, and the output silent
    // (under -120 dB) for a second, so every tail has rung out. Then a render only keeps the
    // clock: no mixer, no effects, just silence, which costs next to nothing. The platform can
    // let the processor slow down while it is so. Any command wakes it, before its frames.
    std::atomic<bool> idle{false};
    long quietFrames=0;   // audio thread only
    // The jam as last stepped, for the screen: each track's clip (-1 stopped), what's waiting
    // (-2 nothing, -1 a stop, else a pattern), its next row, and the clock in steps.
    std::array<std::atomic<int>,Tracks> jamClip{},jamCued{},jamPosition{};
    std::atomic<long> jamClock{0};std::atomic<bool> jamActive{false};
    // Notes sounding (not fading) on a track: for tests. Read it with the audio stopped.
    int notesOn(int track) const { int n=0; for(const auto& v:voices) if(v.active&&!v.releasing&&!v.stolen&&v.track==track) n++; return n; }
    // The safety net under the cost table, called from the audio thread after each buffer with
    // the share of the buffer's time that rendering took. A late buffer (over 85%) lowers the
    // budget by a tenth, down to half, and frees notes to fit at once; on-time buffers (under
    // 70%) let it back up, a tenth every 50 buffers or so. The costs are measured, so this should
    // only act when something unexpected takes the time: an effect the table doesn't know, or the
    // system busy elsewhere. The meter shows the load against the lowered budget.
    void reportLoad(float load) {
        if(!budget.limited())return;
        if(load>.85f){squeeze=std::max(.5f,squeeze-.1f);makeRoom(0);}
        else if(load<.7f)squeeze=std::min(1.f,squeeze+.002f);
        budgetShare.store(squeeze,std::memory_order_relaxed);
    }
    std::atomic<float> budgetShare{1};   // the share of the budget in use after late buffers (1: all of it)
    std::atomic<float> voiceLoad{0};
    std::atomic<bool> playing{false};
    std::atomic<int> row{0},lastNote{-1},bpm{120},playingPattern{0},songPosition{-1},cuedPattern{-1};
    std::atomic<float> peak{0};
    std::array<std::atomic<float>,Tracks> trackPeaks{};
    std::atomic<bool> overflow{false};
    bool push(Command c) {
        unsigned w=write.load(std::memory_order_relaxed),next=(w+1)%queue->size();
        if(next==read.load(std::memory_order_acquire)){overflow=true; return false;}
        (*queue)[w]=c;write.store(next,std::memory_order_release);return true;
    }
    void resetVoices() {for(auto& v:voices)dropVoice(v);delay.clear();reverb.clear();for(auto& t:*trackFx)for(auto& u:t)u.reset();live.clear();throwLevel=0;for(auto& meter:trackPeaks)meter.store(0);}
    void render(float* out,unsigned frames) {
        if(overflow.exchange(false)){resetVoices();playing=false;read.store(write.load(std::memory_order_acquire));}
        auto r=read.load(std::memory_order_relaxed),w=write.load(std::memory_order_acquire);
        const bool woken=r!=w;
        while(r!=w){command((*queue)[r]);r=(r+1)%queue->size();}read.store(r,std::memory_order_release);
        if(woken)quietFrames=0;
        if(!woken&&quietFrames>=long(Rate)&&!playing.load(std::memory_order_relaxed)&&!live.effects()&&throwLevel<=0
           &&std::none_of(voices.begin(),voices.end(),[](const Voice& v){return v.active;})){
            std::fill(out,out+size_t(frames)*2,0.f);
            for(unsigned i=0;i<frames;i++,frameClock++)midiClockFrame();   // a clock sent while stopped keeps going
            framesDone.store(frameClock,std::memory_order_release);
            if(!idle.load(std::memory_order_relaxed)){peak=0;for(auto& m:trackPeaks)m.store(0,std::memory_order_relaxed);voicesSounding.store(0,std::memory_order_relaxed);}
            idle.store(true,std::memory_order_relaxed);
            return;
        }
        idle.store(false,std::memory_order_relaxed);
        float p=0;std::array<float,Tracks> meterPeaks{};
        for(unsigned i=0;i<frames;i++,frameClock++) {
            midiClockFrame();
            if(playing)motionFrame();
            if(playing&&untilRow<=0) {
                // A bass note's Gate runs out at a step: it lets go before that step's notes play,
                // unless the next note in its column slides from it.
                for(auto& v:voices)if(v.active&&v.bass&&v.sequence&&!v.releasing&&v.gateRows>0&&--v.gateRows==0&&!slidInto(v)){v.releasing=true;v.releaseStarted=false;}
                if(jamming){jamTick();jamActive.store(jamming,std::memory_order_relaxed);}
                else{
                jamActive.store(false,std::memory_order_relaxed);
                if(advancePattern){if(cuedPattern>=0){songMode=false;activePattern=cuedPattern;cuedPattern=-1;}else if(songMode){orderPosition=(orderPosition+1)%songLength;activePattern=song[orderPosition];}advancePattern=false;}
                row=cursor;playingPattern=activePattern;songPosition=songMode?orderPosition:-1;
                for(int t=0;t<Tracks;t++)playRow(activePattern,cursor,t);
                cursor=(cursor+1)%patternLengths[activePattern];if(cursor==0)advancePattern=true;
                }
                untilRow+=Rate*60./bpm.load()/4.*(swingOdd?(100-swing)/50.:swing/50.);swingOdd=!swingOdd;
            }
            if(playing)untilRow--;
            float l=0,rch=0,sendL=0,sendR=0,roomL=0,roomR=0,liveL=0,liveR=0;
            std::array<float,Tracks> dryL{},dryR{},echoL{},echoR{},verbL{},verbR{};
            for(auto& v:voices) if(v.active) {
                const Sample& sound=samples[v.instrument];const auto& pcm=sound.pcm; size_t n=pcm.size()/2;
                if(!v.synth&&v.sliced){if(v.sliceLength<=0||v.pos>=v.sliceLength){v.active=false;continue;}}
                else if(!v.synth&&v.pos>=n){v.active=false;continue;}
                if(v.auditionFrames>0&&--v.auditionFrames==0){v.releasing=true;v.releaseRate=v.synth?releaseRates[v.instrument]:float(1./(.035*Rate));}
                if(v.midi){   // no sound: its note's state, its table stepping on
                    if(midiMuted(v.track))v.releasing=true;
                    if(v.table&&!v.releasing)advanceTable(v);
                    midiUpdate(v);
                    if(v.releasing)dropVoice(v);
                    continue;
                }
                if(v.bass||(v.hit&&!v.releasing)){}   // its own envelope
                else if(v.releasing){
                    if(v.hit&&!v.releaseStarted){v.releaseRate=std::max(v.releaseRate,float(1./(.035*Rate)));v.releaseStarted=true;}   // cut: 35 ms at most
                    if(v.synth&&!v.releaseStarted){v.releaseRate*=v.env;v.releaseStarted=true;}
                    v.env=std::max(0.f,v.env-v.releaseRate);
                }else if(v.synth){
                    const auto& patch=patches[v.instrument];float sustainLevel=patch.sustain/100.f;
                    if(v.envelopeStage==0){v.env=std::min(1.f,v.env+attackRates[v.instrument]);if(v.env>=1)v.envelopeStage=1;}
                    else if(v.envelopeStage==1){v.env=std::max(sustainLevel,v.env-decayRates[v.instrument]);if(v.env<=sustainLevel)v.envelopeStage=2;}
                    else v.env+=(sustainLevel-v.env)*.002f;
                }else v.env=std::min(1.f,v.env+float(1./(.002*Rate)));
                v.left+=(v.targetLeft-v.left)*.002f;v.right+=(v.targetRight-v.right)*.002f;
                if(v.table){advanceTable(v);v.tableGain+=(v.tableVolume-v.tableGain)*.02f;}   // about 1 ms, so a gate is crisp but doesn't click
                float vl,vr;
                if(v.bass){
                    const auto& patch=patches[v.instrument];
                    BassUnit& unit=bassUnits[size_t(v.track)];
                    if(v.releasing&&!v.bassOff){unit.noteOff();v.bassOff=true;}
                    const int pitch=std::clamp(v.note+v.transpose,0,127);   // K, or a table, moves it: a slide there
                    std::array<int,EngineControlCount> scratch;const int* values=soundValues(v,patch,scratch);
                    if(!v.releasing&&pitch!=v.bassNote){unit.noteOn(patch.engine,values,pitch,v.velocity01,false,true);v.bassNote=pitch;}
                    float side=0;const float mid=unit.next(patch.engine,values,v.timbreOverride,v.colourOverride,side);
                    vl=(mid+side)*v.gain*v.left;vr=(mid-side)*v.gain*v.right;
                    if(v.bassOff){v.quiet=std::abs(mid)+std::abs(side)<1e-5f?v.quiet+1:0;if(v.quiet>2400)v.active=false;}
                }else if(v.hit){
                    const auto slot=&v-voices.data();
                    if(!hitVoices[slot].busy()){v.active=false;continue;}
                    std::array<int,EngineControlCount> scratch;
                    const float sample=hitVoices[slot].next(soundValues(v,patches[v.instrument],scratch),v.timbreOverride,v.colourOverride);
                    vl=sample*v.gain*v.env*v.left;vr=sample*v.gain*v.env*v.right;
                }else if(v.synth){
                    const auto& patch=patches[v.instrument];
                    int timbre=v.timbreOverride>=0?v.timbreOverride:patch.timbre,colour=v.colourOverride>=0?v.colourOverride:patch.colour;
                    const auto slot=&v-voices.data();
                    const int pitch=std::clamp(v.note+v.transpose,0,127);   // K moves a synth note too
                    const int harmonics=v.harmonicsOverride>=0?v.harmonicsOverride:patch.harmonics,position=v.positionOverride>=0?v.positionOverride:patch.position;
                    float sample=patch.engine==PlaitsEngine?plaitsVoices[slot].next(pitch,patch.model,harmonics,timbre,colour)
                        :patch.engine==RingsEngine?ringsVoices[slot].next(pitch,patch.model,harmonics,timbre,colour,position)
                        :synthVoices[slot].next(pitch,patch.model,timbre,colour);
                    vl=sample*v.gain*v.env*v.left;vr=sample*v.gain*v.env*v.right;
                }else if(v.sliced){
                    const auto& source=playSource(sound);
                    double read=v.sliceReverse?v.sliceEnd-v.pos:v.sliceStart+v.pos;read=std::clamp(read,(double)v.sliceStart,v.sliceEnd-1e-9);
                    size_t last=size_t(v.sliceEnd-1),a=std::min(size_t(read),last),b=std::min(a+1,last);
                    if(b*2+1>=source.size()){v.active=false;continue;}
                    float frac=float(read-a),fade=1;int frame=int(v.pos);
                    if(v.sliceFadeIn)fade*=std::min(1.f,frame/float(v.sliceFadeIn));if(v.sliceFadeOut)fade*=std::min(1.f,float(v.sliceLength-1-frame)/v.sliceFadeOut);
                    float g=v.gain*v.env*v.sliceGain*fade*std::min(1.,(v.sliceLength-v.pos)/64.);
                    vl=(source[a*2]*(1-frac)+source[b*2]*frac)*g*v.left;vr=(source[a*2+1]*(1-frac)+source[b*2+1]*frac)*g*v.right;
                }else{
                    size_t a=static_cast<size_t>(v.pos),b=std::min(a+1,n-1);float f=v.pos-a;
                    float g=v.gain*v.env*std::min(1.,(n-v.pos)/64.);
                    vl=(pcm[a*2]*(1-f)+pcm[b*2]*f)*g*v.left;vr=(pcm[a*2+1]*(1-f)+pcm[b*2+1]*f)*g*v.right;
                }
                if(v.motionGain!=v.motionVolume||v.motionGain!=1){v.motionGain+=(v.motionVolume-v.motionGain)*.004f;vl*=v.motionGain;vr*=v.motionGain;}   // a motion's Volume, smoothed
                if(v.stolen){const float g=v.stealGain;vl*=g;vr*=g;v.stealGain-=1.f/StealFade;if(v.stealGain<=0)v.active=false;}
                const auto& fx=effects[v.instrument];
                v.filter.process(vl,vr,v.filterOverride>=0?v.filterOverride:fx.filter,v.filterOverride>=0?v.cutoffOverride:coefficients[v.instrument]);
                if(v.table){vl*=v.tableGain;vr*=v.tableGain;}
                drives[v.instrument].process(vl,vr,v.drive);
                processEq(eqs[v.instrument],v.eq,vl,vr);
                v.send+=((v.sendOverride>=0?v.sendOverride:fx.send/100.f)-v.send)*.002f;
                v.reverbSend+=((v.reverbOverride>=0?v.reverbOverride:fx.reverb/100.f)-v.reverbSend)*.002f;
                dryL[v.track]+=vl;dryR[v.track]+=vr;echoL[v.track]+=vl*v.send;echoR[v.track]+=vr*v.send;verbL[v.track]+=vl*v.reverbSend;verbR[v.track]+=vr*v.reverbSend;
                v.pos+=v.step;if((v.releasing||(v.synth&&v.envelopeStage==2&&patches[v.instrument].sustain==0))&&v.env<=0)v.active=false;
            }
            // Mixer operates after per-note FX, before the shared delay and master.
            // Smooth each lane once per frame so multiple voices share its gain.
            for(int t=0;t<Tracks;t++){
                const auto& m=mixer[t];float target=(!m.mute&&(!anySolo||m.solo))?m.level/100.f:0.f;
                auto smooth=[](float& value,float target){value+=(target-value)*.004f;if(std::abs(value-target)<.00001f)value=target;};
                smooth(mixGain[t],target);smooth(mixLeft[t],std::min(1.f,(100-m.pan)/50.f));smooth(mixRight[t],std::min(1.f,m.pan/50.f));
                float gl=mixGain[t]*mixLeft[t],gr=mixGain[t]*mixRight[t];
                if(tracksWithFx>>t&1)for(auto& u:(*trackFx)[size_t(t)])if(u.on())u.process(dryL[t],dryR[t]);
                float tl=dryL[t]*gl,tr=dryR[t]*gr;sendL+=echoL[t]*gl;sendR+=echoR[t]*gr;roomL+=verbL[t]*gl;roomR+=verbR[t]*gr;
                if(liveTracks>>t&1){liveL+=tl;liveR+=tr;}else{l+=tl;rch+=tr;}
                meterPeaks[t]=std::max({meterPeaks[t],std::abs(tl),std::abs(tr)});
            }
            // The live bus: the chosen tracks through the held effects; a reverb throw sends them all.
            // A throw sends the tracks in hard and lifts the reverb's return; after letting go the
            // return eases back over four seconds, so the tail rings out rather than stopping.
            if(live.effects()&LiveReverb){roomL+=liveL*3;roomR+=liveR*3;throwLevel=std::min(1.2f,throwLevel+.001f);}
            else throwLevel=std::max(0.f,throwLevel-1.2f/(48000*4));
            live.process(liveL,liveR);l+=liveL;rch+=liveR;
            float wetL,wetR;delay.process(sendL,sendR,wetL,wetR);l+=wetL;rch+=wetR;
            reverb.process(roomL,roomR,wetL,wetR,throwLevel);l+=wetL;rch+=wetR;
            out[2*i]=std::tanh(l*volume);out[2*i+1]=std::tanh(rch*volume);
            p=std::max({p,std::abs(out[2*i]),std::abs(out[2*i+1])});
        }
        framesDone.store(frameClock,std::memory_order_release);
        quietFrames=p<1e-6f?quietFrames+long(frames):0;
        peak=p;for(int t=0;t<Tracks;t++)trackPeaks[t].store(meterPeaks[t],std::memory_order_relaxed);
        int sounding=0;float used=fxCost;for(const auto& v:voices)if(v.active&&!v.stolen){sounding++;used+=v.cost;}
        voicesSounding.store(sounding,std::memory_order_relaxed);voiceLoad.store(budget.limited()?used/budgetLimit():0.f,std::memory_order_relaxed);
    }
};
// An instrument's table, into the engine.
inline void sendTable(Engine& e, int i, const InstrumentTable& t) {
    e.push({Command::TableSettings, i, t.on ? 1 : 0, t.speed, t.length, t.loop});
    for (int r = 0; r < TableRows; r++) {
        const TableRow& row = t.rows[size_t(r)];
        Command c{Command::TableRowEdit, i, r, row.transpose, row.volume, row.fx1, row.value1, row.fx2};
        c.column = row.value2;
        e.push(c);
    }
}

inline Sample demo(int track) {
    Sample s;s.oneShot=(track==1||track==2);s.pcm.resize(static_cast<size_t>(Rate*(track==2?.15:1.8))*2);
    uint32_t noise=12345;
    for(size_t i=0;i<s.pcm.size()/2;i++) {
        double t=i/Rate;float v;
        noise=noise*1664525+1013904223;
        if(track==1)v=std::sin(2*3.141592653589793*(48*t+10*(1-std::exp(-t*30))))*std::exp(-t*8);
        else if(track==2)v=(int32_t(noise)/2147483648.f)*std::exp(-t*45)*.5;
        else {double f=track==3?130.8128:261.6256;v=(std::sin(2*3.141592653589793*f*t)+.3*std::sin(2*3.141592653589793*f*2*t))*std::exp(-t*3)*.55;}
        s.pcm[i*2]=s.pcm[i*2+1]=v;
    }return s;
}
}
