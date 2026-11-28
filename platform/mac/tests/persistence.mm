#include "synth/BuiltInPresets.hpp"
#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include "project/ProjectWriter.hpp"
#include <fstream>
#include <sstream>
#include <cassert>

static NSArray* legacyRows(NSDictionary* p){NSMutableArray* rows=[NSMutableArray array];for(NSArray* row in [p[@"patterns"][0] subarrayWithRange:NSMakeRange(0,LegacyRows)]){NSMutableArray* tracks=[NSMutableArray array];for(NSArray* columns in row)[tracks addObject:columns[0]];[rows addObject:tracks];}return rows;}
static NSMutableDictionary* legacyProject(NSDictionary* p,int version){NSMutableDictionary* old=[p mutableCopy];old[@"version"]=@(version);old[@"rows"]=legacyRows(p);[old removeObjectsForKeys:@[@"patterns",@"columns",@"song"]];return old;}
static NSMutableDictionary* deepMutable(NSDictionary* d){return [NSPropertyListSerialization propertyListWithData:[NSPropertyListSerialization dataWithPropertyList:d format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil] options:NSPropertyListMutableContainers format:nil error:nil];}
// Projects before version 19 stored 32 rows a pattern and no new-pattern length.
static void olderShape(NSMutableDictionary* d){NSMutableArray* bank=[NSMutableArray array];for(NSArray* pattern in d[@"patterns"])[bank addObject:[pattern count]>LegacyRows?[pattern subarrayWithRange:NSMakeRange(0,LegacyRows)]:pattern];if(d[@"patterns"])d[@"patterns"]=bank;[d removeObjectsForKeys:@[@"newPatternLength",@"patternNames",@"trackNames",@"trackFx"]];}
int main(){@autoreleasepool {
    [NSApplication sharedApplication];testMode=true;
    NSURL* dir=[[NSURL fileURLWithPath:NSTemporaryDirectory()] URLByAppendingPathComponent:[@"TrackerMac-tests-" stringByAppendingString:NSUUID.UUID.UUIDString] isDirectory:YES];
    assert([NSFileManager.defaultManager createDirectoryAtURL:dir withIntermediateDirectories:YES attributes:nil error:nil]);
    TrackerView* a=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];a->recoveryURL=[dir URLByAppendingPathComponent:@"Recovery.trackermac"];
    [a demoPattern:nil];a->tempo.integerValue=137;[a tempo:nil];a->volume.integerValue=31;[a volume:nil];a->engine.samples[0].root=57;a->engine.samples[0].oneShot=true;[a markChanged];
    NSDictionary* expected=[a project];assert(a->changed);assert([a writeRecovery]);assert(!a->recoveryPending);
    TrackerView* b=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];b->recoveryURL=a->recoveryURL;[b restoreSession];assert([[b project] isEqual:expected]);assert(b->changed);assert(!b->engine.playing);
    // Failed project imports must be transactional: neither notes nor samples change.
    for(id bad in @[[NSNull null],@[],@{},@{@"version":@1},@{@"version":@"bad"}]){assert(![b restoreProject:bad]);assert([[b project] isEqual:expected]);}
    NSMutableDictionary* missing=[expected mutableCopy];NSMutableArray* tracks=[expected[@"instruments"] mutableCopy];NSMutableDictionary* tr=[tracks[0] mutableCopy];tr[@"demo"]=@(-1);tr[@"path"]=[dir.path stringByAppendingPathComponent:@"missing.wav"];tracks[0]=tr;missing[@"instruments"]=tracks;assert(![b restoreProject:missing]);assert([[b project]isEqual:expected]);
    NSMutableDictionary* badRows=legacyProject(expected,7);NSMutableArray* rows=[legacyRows(expected) mutableCopy];rows[0]=@[@[@128,@100],@[@60,@100],@[@60,@100],@[@60,@100]];badRows[@"rows"]=rows;assert(![b restoreProject:badRows]);
    // Undo/redo restores the complete pattern.
    [b->patternUndo removeAllActions];[b->patternUndo beginUndoGrouping];[b clear:nil];[b->patternUndo endUndoGrouping];assert(b->cells[0][0][0].note==-1);[b->patternUndo undo];assert([[b project]isEqual:expected]);[b->patternUndo redo];assert(b->cells[0][0][0].note==-1);
    // Failed recovery is kept untouched even on subsequent attempted autosaves.
    NSData* invalid=[@"invalid JSON" dataUsingEncoding:NSUTF8StringEncoding];assert([invalid writeToURL:a->recoveryURL atomically:YES]);
    TrackerView* c=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];c->recoveryURL=a->recoveryURL;[c restoreSession];assert(c->recoveryBlocked);[c demoPattern:nil];assert(![c writeRecovery]);assert([[NSData dataWithContentsOfURL:c->recoveryURL]isEqual:invalid]);
    // Exercise the actual Apple audio loader with 44.1kHz mono PCM -> 48kHz stereo.
    NSURL* wav=[dir URLByAppendingPathComponent:@"tone.wav"];
    AudioStreamBasicDescription f{44100,kAudioFormatLinearPCM,kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked,2,1,2,1,16,0};AudioFileID file=nullptr;
    assert(AudioFileCreateWithURL((__bridge CFURLRef)wav,kAudioFileWAVEType,&f,kAudioFileFlags_EraseFile,&file)==noErr);
    std::vector<int16_t> tone(4410);for(size_t i=0;i<tone.size();i++)tone[i]=int16_t(12000*std::sin(2*3.141592653589793*440*i/44100));UInt32 bytes=UInt32(tone.size()*2);assert(AudioFileWriteBytes(file,false,0,&bytes,tone.data())==noErr);AudioFileClose(file);
    Sample sample;NSString* error=nil;assert(loadSample(wav,sample,&error));assert(std::abs(int(sample.pcm.size()/2)-4800)<4);float peak=0;for(size_t i=0;i<sample.pcm.size();i+=2){assert(std::isfinite(sample.pcm[i]));assert(std::abs(sample.pcm[i]-sample.pcm[i+1])<.00001);peak=std::max(peak,std::abs(sample.pcm[i]));}assert(peak>.2);
    assert(!loadSample(a->recoveryURL,sample,&error));
    // Save/load includes external sample references and converted audio.
    a->paths[0]=wav.path;a->demoIDs[0]=@(-1);[a pauseAudio];a->engine.samples[0]=sample;expected=[a project];assert([a write:expected to:[dir URLByAppendingPathComponent:@"Saved.trackermac"]]);assert([b restoreProject:expected]);assert(b->engine.samples[0].pcm==sample.pcm);assert([[b project]isEqual:expected]);
    // The browser and drag/drop share the same load-to-track path.
    // ROOT comes from the sample itself: this 0.1 s tone is too short to judge, so C4 plays it as recorded.
    b->engine.samples[2].root=48;[b loadLibraryURL:wav instrument:2];assert(b->selectedInstrument==2);assert([b->paths[2]isEqual:wav.path]);assert(b->engine.samples[2].root==60);
    {NSURL* a3=[dir URLByAppendingPathComponent:@"a3.wav"];AudioFileID f3=nullptr;assert(AudioFileCreateWithURL((__bridge CFURLRef)a3,kAudioFileWAVEType,&f,kAudioFileFlags_EraseFile,&f3)==noErr);
     std::vector<int16_t> t3(44100);for(size_t i=0;i<t3.size();i++)t3[i]=int16_t(12000*std::sin(2*3.141592653589793*220*i/44100));UInt32 n3=UInt32(t3.size()*2);assert(AudioFileWriteBytes(f3,false,0,&n3,t3.data())==noErr);AudioFileClose(f3);
     // From the Instrument screen, a loaded sample lands you on its CHOP row.
     [b chooseTab:TabInstrument];assert([b loadLibraryURL:wav instrument:6]);{auto f=[b screenFields];assert(f[size_t(b->screenRow)]==IChop&&!b->screenListFocus&&b->currentTab==TabInstrument);}[b showTab:TabPattern];
     assert([b loadLibraryURL:a3 instrument:5]);assert(b->engine.samples[5].root==57);[b loadLibraryURL:wav instrument:2];}   // a second of 220 Hz is A3assert(b->engine.samples[2].pcm==sample.pcm);assert(b->changed);
    // A note stores its own instrument; applying/changing one does not alter other rows.
    b->selectedRow=31;b->selectedTrack=15;b->selectedInstrument=2;
    [b->patternUndo removeAllActions];[b->patternUndo beginUndoGrouping];[b useInstrument:nil];[b->patternUndo endUndoGrouping];assert(b->cells[31][15][0].instrument==2&&b->cells[31][15][0].note==60);[b->patternUndo undo];assert(b->cells[31][15][0].note==-1);[b->patternUndo redo];assert(b->cells[31][15][0].instrument==2);
    b->selectedInstrument=0;[b useInstrument:nil];assert(b->cells[31][15][0].instrument==0);[b noteOffStep:nil];assert(b->cells[31][15][0].note==-2);
    NSDictionary* withOff=[b project];assert([a restoreProject:withOff]);assert(a->cells[31][15][0].note==-2);assert(a->engine.samples[47].pcm.empty());
    // Migrate a genuine v1-shaped project and keep its four instruments/notes unchanged.
    NSMutableArray* oldTracks=[NSMutableArray array];for(int i=0;i<4;i++){NSMutableDictionary* old=[expected[@"instruments"][i]mutableCopy];[old removeObjectForKey:@"demo"];[oldTracks addObject:old];}
    NSMutableArray* oldRows=[NSMutableArray array];for(int r=0;r<LegacyRows;r++){NSMutableArray* row=[NSMutableArray array];for(int t=0;t<4;t++){id cell=legacyRows(expected)[r][t];[row addObject:@[cell[0],cell[1]]];}[oldRows addObject:row];}
    NSDictionary* v1=@{@"version":@1,@"tracks":oldTracks,@"rows":oldRows,@"bpm":@137,@"volume":@31};
    assert([b restoreProject:v1]);for(int r=0;r<LegacyRows;r++)for(int t=0;t<Tracks;t++){if(t<4){assert(b->cells[r][t][0].note==[oldRows[r][t][0]intValue]);assert(b->cells[r][t][0].instrument==(b->cells[r][t][0].note>=0?t:-1));}else assert(b->cells[r][t][0].note==-1);}
    assert(b->engine.samples[0].pcm==sample.pcm);assert(b->engine.samples[4].pcm.empty());
    b->recoveryURL=[dir URLByAppendingPathComponent:@"Legacy.trackermac"];assert([b write:v1 to:b->recoveryURL]);[b restoreSession];assert(!b->recoveryBlocked);BOOL backup=NO;for(NSString* file in [NSFileManager.defaultManager contentsOfDirectoryAtPath:dir.path error:nil])if([file hasPrefix:@"Recovery-v1-"])backup=YES;assert(backup);
    // Reject out-of-range instrument references without changing the loaded project.
    NSMutableDictionary* bad=legacyProject(withOff,7);NSMutableArray* rs=[legacyRows(withOff)mutableCopy];NSMutableArray* r0=[rs[0]mutableCopy];r0[0]=@[@60,@100,@48,@0,@0];rs[0]=r0;bad[@"rows"]=rs;NSDictionary* before=[b project];assert(![b restoreProject:bad]);assert([[b project]isEqual:before]);
    // V2 migration keeps all 16 tracks; v3 effects survive persistence and validation.
    NSMutableDictionary* v2=legacyProject(withOff,2);v2[@"version"]=@2;NSMutableArray* v2Rows=[NSMutableArray array];
    for(NSArray* row in legacyRows(withOff)){NSMutableArray* old=[NSMutableArray array];for(NSArray* c in row)[old addObject:@[c[0],c[1],c[2]]];[v2Rows addObject:old];}v2[@"rows"]=v2Rows;
    assert([b restoreProject:v2]);assert(b->cells[31][15][0].note==-2&&b->cells[31][15][0].effect==NoEffect);
    b->cells[7][15][0]={72,55,2,Offset,99};NSDictionary* fxProject=[b project];assert([a restoreProject:fxProject]);assert(a->cells[7][15][0].effect==Offset&&a->cells[7][15][0].value==99);
    NSMutableDictionary* invalidFX=legacyProject(fxProject,7);NSMutableArray* fxRows=[legacyRows(fxProject)mutableCopy];NSMutableArray* fxRow=[fxRows[7]mutableCopy];fxRow[15]=@[@72,@55,@2,@2,@100];fxRows[7]=fxRow;invalidFX[@"rows"]=fxRows;
    assert(![a restoreProject:invalidFX]);assert([[a project]isEqual:fxProject]);
    // V3 imports with dry instrument defaults; v4 saves filters, delay and new row commands.
    NSMutableDictionary* v3=legacyProject(fxProject,3);v3[@"version"]=@3;[v3 removeObjectForKey:@"delay"];
    NSMutableArray* dryBank=[NSMutableArray array];for(NSDictionary* i in v3[@"instruments"]){NSMutableDictionary* d=[i mutableCopy];[d removeObjectsForKeys:@[@"filter",@"cutoff",@"send"]];[dryBank addObject:d];}v3[@"instruments"]=dryBank;
    assert([b restoreProject:v3]);assert(b->instrumentEffects[0].filter==0&&b->instrumentEffects[0].send==0&&b->delaySettings.feedback==35);
    b->instrumentEffects[2]={2,43,65};b->delaySettings={2,67,72};b->cells[8][15][0]={60,100,2,DelaySend,80};b->cells[9][15][0]={60,100,2,LowPass,25};
    NSDictionary* wetProject=[b project];assert([a restoreProject:wetProject]);assert([[a project]isEqual:wetProject]);assert(a->instrumentEffects[2].filter==2&&a->instrumentEffects[2].send==65&&a->delaySettings.division==2);
    NSMutableDictionary* badDelay=[wetProject mutableCopy];badDelay[@"delay"]=@{@"division":@1,@"feedback":@100,@"mix":@40};assert(![a restoreProject:badDelay]);assert([[a project]isEqual:wetProject]);
    NSMutableDictionary* badFilter=[wetProject mutableCopy];NSMutableArray* invalidBank=[wetProject[@"instruments"]mutableCopy];NSMutableDictionary* invalidInstrument=[invalidBank[2]mutableCopy];invalidInstrument[@"cutoff"]=@101;invalidBank[2]=invalidInstrument;badFilter[@"instruments"]=invalidBank;assert(![a restoreProject:badFilter]);assert([[a project]isEqual:wetProject]);
    // V5 stores a real synth (no sample path), complete patch and blank-row modulation.
    assert([b createSynthAtSlot:47]);b->swingControl.integerValue=63;[b swingChanged:nil];b->synthPatches[47]={25,12,89,34,56,78,90};[b sendSynthPatch:47];
    b->cells[0][15][0]={60,99,47,Timbre,80};b->cells[1][15][0]={-1,100,-1,Colour,22};
    NSDictionary* synthProject=[b project];assert([a restoreProject:synthProject]);assert([[a project]isEqual:synthProject]);assert(a->swingControl.integerValue==63);assert(a->engine.samples[47].synth&&a->synthPatches[47].model==25&&a->synthPatches[47].engine==BraidsEngine&&a->synthPatches[47].release==90);assert([a freeInstrument]!=47);
    for(NSString* key in @[@"model",@"timbre",@"colour",@"attack",@"decay",@"sustain",@"release"]){
        NSMutableDictionary* bad=[synthProject mutableCopy];NSMutableArray* bank=[synthProject[@"instruments"]mutableCopy];NSMutableDictionary* inst=[bank[47]mutableCopy];NSMutableDictionary* patch=[inst[@"synth"]mutableCopy];patch[key]=@999;inst[@"synth"]=patch;bank[47]=inst;bad[@"instruments"]=bank;
        assert(![a restoreProject:bad]);assert([[a project]isEqual:synthProject]);
    }
    NSMutableDictionary* v4=legacyProject(wetProject,4);v4[@"version"]=@4;
    assert([c restoreProject:v4]);assert(c->swingControl.integerValue==50);assert(!c->engine.samples[0].synth);assert(c->synthPatches[0].model==1);assert(c->cells[8][15][0].effect==DelaySend);
    NSMutableDictionary* badSwing=[synthProject mutableCopy];badSwing[@"swing"]=@76;assert(![a restoreProject:badSwing]);assert([[a project]isEqual:synthProject]);
    // Loading a sample into a synth slot fully converts it back to a sampler.
    assert([a loadLibraryURL:wav instrument:47]);assert(!a->engine.samples[47].synth&&a->engine.samples[47].pcm==sample.pcm);assert(normalizeProject([a project]));
    // Mixer settings persist independently of instruments; v5 restores a neutral mix.
    b->trackMix[0]={37,12,true,false};b->trackMix[15]={82,93,false,true};NSDictionary* mixed=[b project];assert([a restoreProject:mixed]);assert([[a project]isEqual:mixed]);assert(a->trackMix[15].solo&&a->trackMix[0].mute);
    NSMutableDictionary* oldSynth=legacyProject(mixed,5);oldSynth[@"version"]=@5;[oldSynth removeObjectForKey:@"mixer"];assert([c restoreProject:oldSynth]);assert(c->synthPatches[47].model==25&&c->synthPatches[47].engine==BraidsEngine&&c->swingControl.integerValue==63);for(auto m:c->trackMix)assert(m.level==100&&m.pan==50&&!m.mute&&!m.solo);
    for(NSString* key in @[@"level",@"pan",@"mute",@"solo"]){NSMutableDictionary* bad=[mixed mutableCopy];NSMutableArray* mix=[mixed[@"mixer"]mutableCopy];NSMutableDictionary* lane=[mix[0]mutableCopy];lane[key]=[key isEqual:@"level"]?@401:@101;mix[0]=lane;bad[@"mixer"]=mix;assert(![a restoreProject:bad]);assert([[a project]isEqual:mixed]);}
    NSMutableDictionary* shortMix=[mixed mutableCopy];shortMix[@"mixer"]=@[];assert(![a restoreProject:shortMix]);assert([[a project]isEqual:mixed]);
    // V6 mix levels keep their exact values; v7 can save gain above unity.
    NSMutableDictionary* v6=legacyProject(mixed,6);v6[@"version"]=@6;assert([c restoreProject:v6]);assert(c->trackMix[0].level==37&&c->trackMix[15].level==82&&c->trackMix[0].mute&&c->trackMix[15].solo);
    b->trackMix[3].level=400;b->trackMix[15].level=201;NSDictionary* boosted=[b project];assert([a restoreProject:boosted]);assert([[a project]isEqual:boosted]);assert(a->trackMix[3].level==400&&a->trackMix[15].level==201);
    NSMutableDictionary* invalidV6=legacyProject(boosted,6);invalidV6[@"version"]=@6;assert(![a restoreProject:invalidV6]);assert([[a project]isEqual:boosted]);
    // Nondestructive sample edits survive project/recovery round trips and never write the WAV.
    NSData* fileBefore=[NSData dataWithContentsOfURL:wav];assert([b loadLibraryURL:wav instrument:0]);auto raw=b->engine.samples[0].pcm;
    uint64_t revision=b->sampleGenerations[0];SampleEdit edit{128,1024,64,96,true,true};edit.chops={256,512,768};assert([b applySampleEdit:edit slot:0 generation:revision]);assert(b->engine.samples[0].edit==edit&&b->engine.samples[0].slices.size()==4&&b->engine.samples[0].pcm.size()==(1024-128)*2&&*b->engine.samples[0].original==raw);
    NSDictionary* edited=[b project];assert([edited[@"version"]intValue]==24);assert([a restoreProject:edited]);assert([[a project]isEqual:edited]);assert(a->engine.samples[0].pcm==b->engine.samples[0].pcm&&a->engine.samples[0].slices.size()==4);assert([[NSData dataWithContentsOfURL:wav]isEqual:fileBefore]);
    assert(![b applySampleEdit:SampleEdit{} slot:0 generation:revision]); // stale editor cannot overwrite a replaced instrument
    assert([a applySampleEdit:SampleEdit{} slot:0 generation:a->sampleGenerations[0]]);assert(a->engine.samples[0].pcm==raw);
    assert([a restoreProject:edited]);NSDictionary* safe=[a project];
    for(id badEdit in @[@{},@{@"start":@0,@"end":@999999,@"fadeIn":@0,@"fadeOut":@0,@"reverse":@NO,@"normalize":@NO},@{@"start":@0,@"end":@1024,@"fadeIn":@1024,@"fadeOut":@0,@"reverse":@NO,@"normalize":@NO},@{@"start":@0,@"end":@1024,@"fadeIn":@0,@"fadeOut":@0,@"reverse":@2,@"normalize":@NO}]){
        NSMutableDictionary* broken=[edited mutableCopy];NSMutableArray* bank=[edited[@"instruments"]mutableCopy];NSMutableDictionary* inst=[bank[0]mutableCopy];inst[@"sampleEdit"]=badEdit;bank[0]=inst;broken[@"instruments"]=bank;assert(![a restoreProject:broken]);assert([[a project]isEqual:safe]);
    }
    NSMutableDictionary* v8=[edited mutableCopy];v8[@"version"]=@8;olderShape(v8);assert([a restoreProject:v8]);assert(a->engine.samples[0].edit==SampleEdit{}&&a->engine.samples[0].pcm==raw); // v8 ignores unrecognized edit metadata
    NSMutableDictionary* v10=[edited mutableCopy];v10[@"version"]=@10;olderShape(v10);assert([a restoreProject:v10]);assert(a->engine.samples[0].edit.start==128&&a->engine.samples[0].edit.chops.empty()&&a->engine.samples[0].slices.empty()); // v10 keeps the trim and drops chop markers
    NSMutableDictionary* badSlice=[edited mutableCopy];NSMutableArray* slicePatterns=[edited[@"patterns"]mutableCopy];NSMutableArray* sliceRows=[slicePatterns[0]mutableCopy];NSMutableArray* sliceRow=[sliceRows[0]mutableCopy];NSMutableArray* sliceTracks=[sliceRow[0]mutableCopy];sliceTracks[0]=@[@60,@100,@0,@9,@1];sliceRow[0]=sliceTracks;sliceRows[0]=sliceRow;slicePatterns[0]=sliceRows;badSlice[@"patterns"]=slicePatterns;badSlice[@"version"]=@10;olderShape(badSlice);assert(![a restoreProject:badSlice]);
    assert([a restoreProject:edited]);assert([a loadLibraryURL:wav instrument:0]);assert(a->engine.samples[0].edit==SampleEdit{}&&!a->engine.samples[0].original);assert([[NSData dataWithContentsOfURL:wav]isEqual:fileBefore]);
    b->recoveryURL=[dir URLByAppendingPathComponent:@"Edited.trackermac"];assert([b writeRecovery]);c->recoveryURL=b->recoveryURL;c->recoveryBlocked=NO;[c restoreSession];assert(c->engine.samples[0].edit==edit&&c->engine.samples[0].pcm==b->engine.samples[0].pcm);
    NSMutableDictionary* v11=[edited mutableCopy];v11[@"version"]=@11;olderShape(v11);assert([a restoreProject:v11]);assert([[a project][@"version"] intValue]==24);assert(a->engine.samples[0].pcm==b->engine.samples[0].pcm&&a->engine.samples[0].edit.chops.size()==3);
    // Version 14: slices on keys, tune and fine save and load; a synth can't have them; old SLC steps lose their effect.
    {a->engine.samples[0].sliceKeys=true;a->engine.samples[0].tune=-5;a->engine.samples[0].fine=17;
     NSDictionary* sliced=[a project];assert([sliced[@"instruments"][0][@"keys"]isEqual:@"slices"]&&[sliced[@"instruments"][0][@"tune"]intValue]==-5&&[sliced[@"instruments"][0][@"fine"]intValue]==17);
     assert([b restoreProject:sliced]);assert(b->engine.samples[0].sliceKeys&&b->engine.samples[0].tune==-5&&b->engine.samples[0].fine==17);assert([[b project]isEqual:sliced]);
     NSMutableDictionary* tooHigh=deepMutable(sliced);tooHigh[@"instruments"][0][@"tune"]=@25;assert(![b restoreProject:tooHigh]);
     NSMutableDictionary* synthSlices=deepMutable(sliced);synthSlices[@"instruments"][4][@"type"]=@"braids";synthSlices[@"instruments"][4][@"keys"]=@"slices";assert(![b restoreProject:synthSlices]);
     NSMutableDictionary* oldSlc=deepMutable(sliced);oldSlc[@"version"]=@13;olderShape(oldSlc);[oldSlc removeObjectForKey:@"keys"];oldSlc[@"patterns"][0][3][2][0]=@[@60,@100,@0,@9,@3];
     for(NSMutableDictionary* inst in oldSlc[@"instruments"]){[inst removeObjectForKey:@"keys"];[inst removeObjectForKey:@"tune"];[inst removeObjectForKey:@"fine"];}
     assert([b restoreProject:oldSlc]);assert(b->cells[3][2][0].note==60&&b->cells[3][2][0].effect==NoEffect&&!b->engine.samples[0].sliceKeys&&b->engine.samples[0].tune==0);
     a->engine.samples[0].sliceKeys=false;a->engine.samples[0].tune=0;a->engine.samples[0].fine=0;}
    // Version 16: an instrument's level saves and loads, and reaches the engine; out of range is refused.
    {a->instrumentEffects[3].level=-7;NSDictionary* levelled=[a project];assert([levelled[@"instruments"][3][@"level"]intValue]==-7);
     assert([b restoreProject:levelled]);assert(b->instrumentEffects[3].level==-7&&[[b project]isEqual:levelled]);
     NSMutableDictionary* loud=deepMutable(levelled);loud[@"instruments"][3][@"level"]=@13;assert(![b restoreProject:loud]);a->instrumentEffects[3].level=0;}
    // Version 15: Loop BPM, Sync and Stretch save and load; a synced, stretched sample is made for the project's tempo.
    {a->engine.samples[0].bpm10=1200;a->engine.samples[0].sync=true;a->engine.samples[0].stretch=true;
     NSMutableDictionary* timed=deepMutable([a project]);timed[@"bpm"]=@60;
     assert([timed[@"instruments"][0][@"bpm"]doubleValue]==120&&[timed[@"instruments"][0][@"sync"]intValue]==1&&[timed[@"instruments"][0][@"stretch"]intValue]==1);
     assert([b restoreProject:timed]);const Sample& s=b->engine.samples[0];
     assert(s.bpm10==1200&&s.sync&&s.stretch&&s.stretched&&s.stretchedRatio==2&&s.stretched->size()==2*sampleSource(s).size());   // 120 BPM at 60: twice as long
     NSMutableDictionary* wrong=deepMutable(timed);wrong[@"instruments"][0][@"bpm"]=@12;assert(![b restoreProject:wrong]);
     NSMutableDictionary* synth=deepMutable(timed);synth[@"instruments"][4][@"type"]=@"braids";synth[@"instruments"][4][@"stretch"]=@1;assert(![b restoreProject:synth]);
     a->engine.samples[0].bpm10=0;a->engine.samples[0].sync=false;a->engine.samples[0].stretch=false;}
    // Version 13: a Rings instrument keeps all four controls and its envelope through a save, and an older version can't hold one.
    {[a createSynthAtSlot:9 engine:RingsEngine];SynthPatch r=a->synthPatches[9];r.model=4;r.harmonics=33;r.timbre=44;r.colour=77;r.position=12;r.release=81;a->synthPatches[9]=r;
     NSDictionary* withRings=[a project];assert([withRings[@"instruments"][9][@"type"]isEqual:@"rings"]&&[withRings[@"instruments"][9][@"synth"][@"position"]intValue]==12);
     assert([b restoreProject:withRings]);const SynthPatch& back=b->synthPatches[9];assert(back.engine==RingsEngine&&back.model==4&&back.harmonics==33&&back.timbre==44&&back.colour==77&&back.position==12&&back.release==81);
     assert(b->engine.samples[9].synth&&[b->names[9] containsString:@"Rings"]);assert([[b project]isEqual:withRings]);
     NSMutableDictionary* old=[withRings mutableCopy];old[@"version"]=@12;olderShape(old);assert(![b restoreProject:old]);
     NSMutableDictionary* bad=[withRings mutableCopy];NSMutableArray* insts=[bad[@"instruments"] mutableCopy];NSMutableDictionary* inst=[insts[9] mutableCopy];NSMutableDictionary* synth=[inst[@"synth"] mutableCopy];synth[@"model"]=@(RingsModels);inst[@"synth"]=synth;insts[9]=inst;bad[@"instruments"]=insts;assert(![b restoreProject:bad]);}
    NSMutableDictionary* earlyPlaits=[edited mutableCopy];earlyPlaits[@"version"]=@11;olderShape(earlyPlaits);NSMutableArray* plaitsBank=[edited[@"instruments"]mutableCopy];NSMutableDictionary* plaitsSlot=[plaitsBank[2]mutableCopy];plaitsSlot[@"type"]=@"plaits";plaitsSlot[@"path"]=@"";plaitsSlot[@"demo"]=@(-1);plaitsSlot[@"oneShot"]=@NO;plaitsSlot[@"root"]=@60;plaitsSlot[@"sampleEdit"]=sampleEditDictionary(SampleEdit{});NSMutableDictionary* plaitsPatch=[plaitsSlot[@"synth"]mutableCopy];plaitsPatch[@"model"]=@8;plaitsPatch[@"harmonics"]=@40;plaitsPatch[@"engine"]=@"plaits";plaitsSlot[@"synth"]=plaitsPatch;plaitsBank[2]=plaitsSlot;earlyPlaits[@"instruments"]=plaitsBank;
    NSDictionary* beforePlaits=[a project];assert(![a restoreProject:earlyPlaits]);assert([[a project]isEqual:beforePlaits]);
    assert([a createSynthAtSlot:2 engine:PlaitsEngine]);a->synthPatches[2].model=8;a->synthPatches[2].harmonics=33;a->synthPatches[2].timbre=44;a->synthPatches[2].colour=55;[a sendSynthPatch:2];
    assert([a createSynthAtSlot:3 engine:BraidsEngine]);a->synthPatches[3].model=25;[a sendSynthPatch:3];
    a->cells[0][0][0].note=60;a->cells[0][0][0].velocity=100;a->cells[0][0][0].instrument=2;a->cells[0][0][0].effect=Timbre;a->cells[0][0][0].value=70;[a sendCell:0 track:0];
    NSDictionary* both=[a project];assert([both[@"instruments"][2][@"type"]isEqual:@"plaits"]&&[both[@"instruments"][2][@"synth"][@"engine"]isEqual:@"plaits"]&&[both[@"instruments"][2][@"synth"][@"model"]intValue]==8&&[both[@"instruments"][2][@"synth"][@"harmonics"]intValue]==33);
    assert([both[@"instruments"][3][@"type"]isEqual:@"braids"]&&[both[@"instruments"][3][@"synth"][@"engine"]isEqual:@"braids"]&&[both[@"instruments"][3][@"synth"][@"model"]intValue]==25);
    NSArray* step=both[@"patterns"][0][0][0][0];assert(step.count==5&&[step[2]intValue]==2&&[step[3]intValue]==int(Timbre)&&[step[4]intValue]==70);
    assert([b restoreProject:both]);assert(b->synthPatches[2].engine==PlaitsEngine&&b->synthPatches[2].model==8&&b->synthPatches[2].harmonics==33&&b->synthPatches[2].colour==55);assert(b->synthPatches[3].engine==BraidsEngine&&b->synthPatches[3].model==25);
    puts("PASS: v9 sample-edit project/recovery round-trips, exact rendered audio, source file byte preservation, reset, stale editor rejection, malformed edits, source-length validation, v8 migration, v11 compatibility and v12 Plaits separation");
    // New Project returns every setting to the launch state and clears the saved path.
    {TrackerView* n=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];n->recoveryURL=[dir URLByAppendingPathComponent:@"NewProject.trackermac"];NSDictionary* fresh=[n project];
     [n demoPattern:nil];[n newPattern:nil];n->tempo.integerValue=150;[n tempo:nil];n->swingControl.integerValue=62;[n swingChanged:nil];n->synthPatches[5].engine=PlaitsEngine;n->engine.samples[5].synth=true;n->trackMix[2].mute=true;n->columnCounts[1]=3;
     n->projectURL=[dir URLByAppendingPathComponent:@"Old.trackermac"];[n markChanged];assert(![[n project]isEqual:fresh]);
     assert([n startNewProject]);assert([[n project]isEqual:fresh]);assert(!n->changed);assert(!n->projectURL);assert(!n->patternUndo.canUndo);assert(n->patterns.size()==1);
     NSDictionary* saved=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfURL:n->recoveryURL] options:0 error:nil];assert([saved[@"savedProjectPath"]isEqual:@""]&&![saved[@"hasUnsavedChanges"]boolValue]);
     [n shutdown];puts("PASS: New Project resets to launch state, clears path and undo, writes recovery");}
    // The shared fixture that core/tests/project.cpp reads must be a project the Mac accepts,
    // and saving it again must give back the same project.
    {TrackerView* f=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];f->recoveryURL=[dir URLByAppendingPathComponent:@"Fixture.trackermac"];
     NSDictionary* fixture=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:@"tests/fixtures/demo-v18.trkr"] options:0 error:nil];assert(fixture);
     // Saved again it's version 19: the same project, with 64 rows a pattern (the new ones empty) and new patterns at 32.
     NSMutableDictionary* upgraded=[fixture mutableCopy];upgraded[@"version"]=@24;upgraded[@"motions"]=@[];{NSMutableArray* none=[NSMutableArray array];for(NSUInteger i=0;i<[fixture[@"patterns"]count];i++){NSMutableArray* row=[NSMutableArray array];for(int t=0;t<Tracks;t++)[row addObject:@(-1)];[none addObject:row];}upgraded[@"patternMotions"]=none;}{NSMutableArray* fx=[NSMutableArray array];for(int t=0;t<Tracks;t++)[fx addObject:@[@[@"off",@50,@50,@50],@[@"off",@50,@50,@50]]];upgraded[@"trackFx"]=fx;}upgraded[@"newPatternLength"]=@32;{NSMutableArray* pn=[NSMutableArray array];for(NSUInteger i=0;i<[fixture[@"patterns"]count];i++)[pn addObject:@""];NSMutableArray* tn=[NSMutableArray array];for(int t=0;t<Tracks;t++)[tn addObject:@""];upgraded[@"patternNames"]=pn;upgraded[@"trackNames"]=tn;}
     {NSMutableArray* empty=[NSMutableArray array];for(int t=0;t<Tracks;t++){NSMutableArray* cols=[NSMutableArray array];for(int c=0;c<NoteColumns;c++)[cols addObject:@[@(-1),@100,@(-1),@0,@0]];[empty addObject:cols];}
      NSMutableArray* bank=[NSMutableArray array];for(NSArray* pattern in fixture[@"patterns"]){NSMutableArray* rows=[pattern mutableCopy];while(rows.count<Rows)[rows addObject:empty];[bank addObject:rows];}upgraded[@"patterns"]=bank;}
     assert([f restoreProject:fixture]);assert([[f project]isEqual:upgraded]);
     assert([f restoreProject:upgraded]);assert([[f project]isEqual:upgraded]);
     // What the handheld writes (core/project/ProjectWriter.hpp) opens on the Mac as the same project.
     {Project core;std::string why;std::ifstream in("tests/fixtures/demo-v18.trkr");std::stringstream text;text<<in.rdbuf();assert(parseProject(text.str(),core,why));
      const std::string written=writeProject(core);NSDictionary* handheld=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:written.data() length:written.size()] options:0 error:nil];
      assert(handheld);TrackerView* g=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];g->recoveryURL=[dir URLByAppendingPathComponent:@"Handheld.trkr"];
      assert([g restoreProject:handheld]);assert([[g project]isEqual:upgraded]);[g shutdown];}
     // Motions from the handheld open on the Mac and save back as they were.
     {Project core;std::string why;std::ifstream in("tests/fixtures/demo-v18.trkr");std::stringstream text;text<<in.rdbuf();assert(parseProject(text.str(),core,why));
      core.motions[2]=newMotion(AcidEngine);core.motions[2].lanes[0].values[0]=20;core.motions[2].lanes[0].values[7]=80;core.motions[2].lanes[1].target=MotionReverb;core.motions[2].lanes[1].glide=true;core.motions[2].lanes[1].values[3]=40;core.motionNames[2]="SWEEP";
      core.patternMotions[0][1]=2;core.patterns[0][4][1][0]={-1,100,-1,MotionFx,3};
      const std::string written=writeProject(core);NSDictionary* handheld=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:written.data() length:written.size()] options:0 error:nil];
      TrackerView* g=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];g->recoveryURL=[dir URLByAppendingPathComponent:@"Motion.trkr"];assert([g restoreProject:handheld]);
      NSData* saved=[NSJSONSerialization dataWithJSONObject:[g project] options:0 error:nil];Project back;assert(parseProject(std::string((const char*)saved.bytes,saved.length),back,why));
      assert(back.motions==core.motions&&back.motionNames==core.motionNames&&back.patternMotions[0]==core.patternMotions[0]&&back.patterns[0][4][1][0].effect==MotionFx);[g shutdown];}
     // A BSS and an 03 from the handheld, with A on a step, open on the Mac and save back unchanged.
     {Project core;std::string why;std::ifstream in("tests/fixtures/demo-v18.trkr");std::stringstream text;text<<in.rdbuf();assert(parseProject(text.str(),core,why));
      core.instruments[10].type="bss";core.instruments[10].synth=builtInPresets(BssEngine)[4].patch;
      core.instruments[11].type="acid";core.instruments[11].synth=builtInPresets(AcidEngine)[3].patch;
      core.instruments[12].type="fmkit";core.instruments[12].synth=builtInPresets(FmKitEngine)[8*2+3].patch;
      core.patterns[0][1][2][0]={40,100,11,Acid,AcidBoth};
      const std::string written=writeProject(core);NSDictionary* handheld=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:written.data() length:written.size()] options:0 error:nil];
      TrackerView* g=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];g->recoveryURL=[dir URLByAppendingPathComponent:@"Bass.trkr"];
      assert([g restoreProject:handheld]);NSDictionary* back=[g project];
      assert([back[@"instruments"][10][@"type"]isEqual:@"bss"]&&[back[@"instruments"][11][@"synth"][@"controls"][@"grit"]intValue]==28);
      assert([back[@"instruments"][10][@"synth"]isEqual:handheld[@"instruments"][10][@"synth"]]&&[back[@"instruments"][11][@"synth"]isEqual:handheld[@"instruments"][11][@"synth"]]);
      assert(g->synthPatches[11].engine==AcidEngine&&g->synthPatches[11].controls==core.instruments[11].synth.controls);
      assert([back[@"instruments"][12][@"synth"]isEqual:handheld[@"instruments"][12][@"synth"]]&&g->synthPatches[12].engine==FmKitEngine&&g->synthPatches[12].controls==core.instruments[12].synth.controls);
      {   // version 22 kept the basses' controls under "bass", and had no FM Kit
        NSMutableDictionary* v22=[handheld mutableCopy];v22[@"version"]=@22;NSMutableArray* insts=[v22[@"instruments"] mutableCopy];
        for(NSUInteger i=10;i<12;i++){NSMutableDictionary* inst=[insts[i] mutableCopy];NSMutableDictionary* sy=[inst[@"synth"] mutableCopy];sy[@"bass"]=sy[@"controls"];[sy removeObjectForKey:@"controls"];inst[@"synth"]=sy;insts[i]=inst;}
        v22[@"instruments"]=insts;assert(![g restoreProject:v22]);   // FM Kit isn't a version 22 type
        insts[12]=handheld[@"instruments"][0];v22[@"instruments"]=insts;assert([g restoreProject:v22]);assert(g->synthPatches[11].controls==core.instruments[11].synth.controls);
        assert([g restoreProject:handheld]);}
      NSMutableDictionary* bad=[handheld mutableCopy];NSMutableArray* insts=[bad[@"instruments"] mutableCopy];NSMutableDictionary* i11=[insts[11] mutableCopy];NSMutableDictionary* sy=[i11[@"synth"] mutableCopy];NSMutableDictionary* bs=[sy[@"controls"] mutableCopy];
      bs[@"grit"]=@101;sy[@"controls"]=bs;i11[@"synth"]=sy;insts[11]=i11;bad[@"instruments"]=insts;assert(![g restoreProject:bad]);
      [g shutdown];puts("PASS: BSS, 03 and FM Kit instruments from the handheld open on the Mac and save back unchanged; version 22 basses still open");}
     [f shutdown];puts("PASS: tests/fixtures/demo-v18.trkr (Rings and tables included) opens on the Mac and saves back as the same project in version 19");}
    // A handheld export (project + Samples/, relative paths) opens from its own folder, and a
    // handheld path that isn't on this Mac is found by file name next to the project.
    {namespace fs=std::filesystem;const fs::path root=fs::path(dir.path.UTF8String)/"export-test";fs::create_directories(root/"src");
     std::vector<float> tone(48000*2);for(size_t i=0;i<tone.size();i++)tone[i]=.3f*float(std::sin(double(i/2)*.05));
     assert(writeWav((root/"src"/"Kick.wav").string(),tone));
     Project core;std::string why;std::ifstream in("tests/fixtures/demo-v18.trkr");std::stringstream text;text<<in.rdbuf();assert(parseProject(text.str(),core,why));
     core.instruments[1].type="sample";core.instruments[1].path=(root/"src"/"Kick.wav").string();core.instruments[1].demo=-1;core.instruments[1].edit=SampleEdit{};core.instruments[1].sliceKeys=false;
     SampleFinder finder;std::vector<std::string> missing;assert(exportProject(core,finder,(root/"out").string(),"Exported",missing,why)&&missing.empty());
     fs::remove_all(root/"src");
     NSURL* out=[NSURL fileURLWithPath:@((root/"out").c_str()) isDirectory:YES];
     NSDictionary* exported=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfURL:[out URLByAppendingPathComponent:@"Exported.trkr"]] options:0 error:nil];
     assert([exported[@"instruments"][1][@"path"]isEqual:@"Samples/Kick.wav"]);
     TrackerView* g=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];g->recoveryURL=[dir URLByAppendingPathComponent:@"Export.trkr"];
     g->openingFolder=out;assert([g restoreProject:exported]);g->openingFolder=nil;
     assert([g->paths[1] hasSuffix:@"/out/Samples/Kick.wav"]&&g->engine.samples[1].pcm.size()==tone.size());
     NSMutableDictionary* moved=[exported mutableCopy];NSMutableArray* insts=[moved[@"instruments"] mutableCopy];NSMutableDictionary* one=[insts[1] mutableCopy];one[@"path"]=@"/userdata/samples/Drums/Kick.wav";insts[1]=one;moved[@"instruments"]=insts;
     g->openingFolder=out;assert([g restoreProject:moved]);g->openingFolder=nil;assert([g->paths[1] hasSuffix:@"/out/Samples/Kick.wav"]);
     [g shutdown];fs::remove_all(root);puts("PASS: a handheld export opens on the Mac from its own folder; missing paths are found by name");}
    // The Table window edits the selected instrument's table; K shows as signed semitones; it saves.
    {TrackerView* t=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];t->recoveryURL=[dir URLByAppendingPathComponent:@"Table.trkr"];t->selectedInstrument=2;[t showTable:nil];
     t->tableOn.state=NSControlStateValueOn;[t->tableLength selectItemAtIndex:2];[t->tableLoop selectItemAtIndex:0];
     [(NSTextField*)t->tableCells[1][0] setStringValue:@"+7"];[(NSPopUpButton*)t->tableCells[1][2] selectItemAtIndex:Pitch];[t tableChanged:nil];
     assert(t->instrumentTables[2].on&&t->instrumentTables[2].length==3&&t->instrumentTables[2].loop==-1&&t->instrumentTables[2].rows[1].transpose==7&&t->instrumentTables[2].rows[1].fx1==Pitch&&t->instrumentTables[2].rows[1].value1==PitchCentre);
     [(NSTextField*)t->tableCells[1][3] setStringValue:@"-5"];[t tableChanged:nil];assert(t->instrumentTables[2].rows[1].value1==PitchCentre-5);
     assert(!((NSView*)t->tableCells[2][0]).hidden&&((NSView*)t->tableCells[3][0]).hidden&&t->tableRowLabels[3].hidden);   // Length 3: rows 04-16 hidden
     t->instrumentTables[2].rows[5].transpose=5;[t->tableLength selectItemAtIndex:2];[t tableChanged:nil];assert(t->instrumentTables[2].rows[5].transpose==5);   // and kept
     assert([[(NSTextField*)t->tableCells[1][3] stringValue] isEqual:@"-5"]);
     NSDictionary* saved=[t project];TrackerView* u=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];u->recoveryURL=t->recoveryURL;assert([u restoreProject:saved]);assert(u->instrumentTables[2]==t->instrumentTables[2]);
     [t->tableWindow orderOut:nil];[t shutdown];[u shutdown];puts("PASS: the Table window edits a table, shows K in semitones, and it saves and loads");}
    // Projects were .trackermac before .trkr: an old recovery file is carried over once and kept.
    {NSURL* legacy=[dir URLByAppendingPathComponent:@"Moved.trackermac"],*current=[dir URLByAppendingPathComponent:@"Moved.trkr"];
     NSDictionary* fixture=[NSJSONSerialization JSONObjectWithData:[NSData dataWithContentsOfFile:@"tests/fixtures/demo-v18.trkr"] options:0 error:nil];
     TrackerView* m=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];m->recoveryURL=current;assert([m write:fixture to:legacy]);
     [m restoreSession];assert(!m->recoveryBlocked);{TrackerView* ref=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,800)];ref->recoveryURL=[dir URLByAppendingPathComponent:@"Ref.trkr"];assert([ref restoreProject:fixture]);assert([[m project]isEqual:[ref project]]);[ref shutdown];}
     assert([NSFileManager.defaultManager fileExistsAtPath:current.path]&&[NSFileManager.defaultManager fileExistsAtPath:legacy.path]);
     [m shutdown];puts("PASS: an old Recovery.trackermac is carried over to Recovery.trkr and kept");}
    // Unwritable destination leaves recovery pending.
    a->recoveryURL=[wav URLByAppendingPathComponent:@"bad.trackermac"];[a markChanged];assert(![a writeRecovery]);assert(a->recoveryPending);
    [a shutdown];[b shutdown];[c shutdown];
    printf("PASS: recovery round-trip, dirty state, undo/redo, malformed projects, missing files, recovery preservation, audio decoding/resampling, project audio round-trip, per-step instrument edits, 16-track persistence, v1 migration and backup, v2 migration, v3 migration, v4 filter/delay round-trip and validation, invalid instrument rejection, save failure\n");
    // Delete only the uniquely named fixtures created by this test invocation.
    [NSFileManager.defaultManager removeItemAtURL:dir error:nil];
}return 0;}
