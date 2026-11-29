#pragma once
#import <Foundation/Foundation.h>
#include "engine/Engine.hpp"
using namespace tracker;
static bool projectInteger(id x,int low,int high){return [x isKindOfClass:NSNumber.class]&&std::isfinite([x doubleValue])&&[x doubleValue]==[x intValue]&&[x intValue]>=low&&[x intValue]<=high;}
static NSDictionary* synthDictionary(SynthPatch p){
    NSMutableDictionary* d=[@{@"model":@(p.model),@"timbre":@(p.timbre),@"colour":@(p.colour),@"attack":@(p.attack),@"decay":@(p.decay),@"sustain":@(p.sustain),@"release":@(p.release),@"harmonics":@(p.harmonics),@"position":@(p.position),@"engine":@(synthTypeKey(p.engine))} mutableCopy];
    if(usesControls(p.engine)){NSMutableDictionary* b=[NSMutableDictionary dictionary];for(int k=0;k<engineControlCount(p.engine);k++)b[@(engineControls(p.engine)[k].id)]=@(p.controls[size_t(k)]);d[@"controls"]=b;}
    return d;}
static SynthPatch synthFromDictionary(NSDictionary* p){SynthPatch s;s.model=[p[@"model"]intValue];s.timbre=[p[@"timbre"]intValue];s.colour=[p[@"colour"]intValue];s.attack=[p[@"attack"]intValue];s.decay=[p[@"decay"]intValue];s.sustain=[p[@"sustain"]intValue];s.release=[p[@"release"]intValue];if(p[@"harmonics"])s.harmonics=[p[@"harmonics"]intValue];if(p[@"position"])s.position=[p[@"position"]intValue];s.engine=[p[@"engine"]isKindOfClass:NSString.class]?std::max(0,synthEngineOf([p[@"engine"]UTF8String])):BraidsEngine;
    if(usesControls(s.engine)){s.model=0;id b=p[@"controls"];for(int k=0;k<engineControlCount(s.engine);k++){const auto& c=engineControls(s.engine)[k];s.controls[size_t(k)]=[b isKindOfClass:NSDictionary.class]&&b[@(c.id)]?[b[@(c.id)]intValue]:c.def;}}
    return s;}
// An instrument's table as saved: {"on", "speed", "length", "loop", "rows": 16 x [tsp, vol, fx1, v1, fx2, v2]}.
static NSDictionary* tableDictionary(const InstrumentTable& t){
    NSMutableArray* rows=[NSMutableArray array];for(const auto& r:t.rows)[rows addObject:@[@(r.transpose),@(r.volume),@(r.fx1),@(r.value1),@(r.fx2),@(r.value2)]];
    return @{@"on":@(t.on?1:0),@"speed":@(t.speed),@"length":@(t.length),@"loop":@(t.loop),@"rows":rows};
}
static BOOL validTableDictionary(id t){
    if(![t isKindOfClass:NSDictionary.class]||!projectInteger(t[@"on"],0,1)||!projectInteger(t[@"speed"],0,TableSpeeds-1)||!projectInteger(t[@"length"],1,TableRows)||!projectInteger(t[@"loop"],-1,TableRows-1))return NO;
    id rows=t[@"rows"];if(![rows isKindOfClass:NSArray.class]||[rows count]!=TableRows)return NO;
    for(id r in rows){if(![r isKindOfClass:NSArray.class]||[r count]!=6||!projectInteger(r[0],-MaxTableTranspose,MaxTableTranspose)||!projectInteger(r[1],0,100)||!projectInteger(r[2],0,LastTableEffect)||!projectInteger(r[4],0,LastTableEffect))return NO;
        if(!projectInteger(r[3],0,effectMaxValue([r[2]intValue]))||!projectInteger(r[5],0,effectMaxValue([r[4]intValue])))return NO;}
    return YES;
}
static InstrumentTable tableFromDictionary(NSDictionary* t){
    InstrumentTable out;if(!validTableDictionary(t))return out;
    out.on=[t[@"on"]intValue];out.speed=[t[@"speed"]intValue];out.length=[t[@"length"]intValue];out.loop=[t[@"loop"]intValue];
    for(int i=0;i<TableRows;i++){NSArray* r=t[@"rows"][i];out.rows[i]={[r[0]intValue],[r[1]intValue],[r[2]intValue],[r[3]intValue],[r[4]intValue],[r[5]intValue]};}
    return out;
}
// Validates before allocation or audio state changes; migrates original 4-track projects.
static NSDictionary* normalizeLegacyProject(id p,bool allowPlaits=false,bool allowRings=false){
    if(![p isKindOfClass:NSDictionary.class]||!projectInteger(p[@"version"],1,7)||!projectInteger(p[@"bpm"],40,240)||!projectInteger(p[@"volume"],0,100))return nil;
    NSMutableArray* mix=[NSMutableArray array];
    if([p[@"version"]intValue]>=6){
        id input=p[@"mixer"];if(![input isKindOfClass:NSArray.class]||[input count]!=Tracks)return nil;
        for(id track in input){
            if(![track isKindOfClass:NSDictionary.class]||!projectInteger(track[@"level"],0,[p[@"version"]intValue]>=7?MaxTrackLevel:100)||!projectInteger(track[@"pan"],0,100)||!projectInteger(track[@"mute"],0,1)||!projectInteger(track[@"solo"],0,1))return nil;
            [mix addObject:track];
        }
    }else for(int t=0;t<Tracks;t++)[mix addObject:@{@"level":@100,@"pan":@50,@"mute":@NO,@"solo":@NO}];
    BOOL synths=[p[@"version"]intValue]>=5;
    if(synths&&!projectInteger(p[@"swing"],50,75))return nil;
    BOOL audioFX=[p[@"version"]intValue]>=4;
    id delay=p[@"delay"];
    if(audioFX&&(![delay isKindOfClass:NSDictionary.class]||!projectInteger(delay[@"division"],0,4)||!projectInteger(delay[@"feedback"],0,85)||!projectInteger(delay[@"mix"],0,100)))return nil;
    BOOL effects=[p[@"version"] intValue]>=3;BOOL legacy=[p[@"version"] intValue]==1;NSUInteger count=legacy?4:Instruments;NSUInteger tracks=legacy?4:Tracks;
    id bank=p[legacy?@"tracks":@"instruments"];id rows=p[@"rows"];
    if(![bank isKindOfClass:NSArray.class]||[bank count]!=count||![rows isKindOfClass:NSArray.class]||[rows count]!=LegacyRows)return nil;
    NSMutableArray* instruments=[NSMutableArray array];
    for(NSUInteger i=0;i<count;i++){
        id inst=bank[i];if(![inst isKindOfClass:NSDictionary.class]||![inst[@"path"]isKindOfClass:NSString.class]||!projectInteger(inst[@"root"],0,127)||!projectInteger(inst[@"oneShot"],0,1))return nil;
        if(!legacy&&(!projectInteger(inst[@"demo"],-1,3)||([inst[@"path"]length]&&[inst[@"demo"]intValue]!=-1)))return nil;
        if(audioFX&&(!projectInteger(inst[@"filter"],0,2)||!projectInteger(inst[@"cutoff"],0,100)||!projectInteger(inst[@"send"],0,100)))return nil;
        if(synths){
            BOOL plaits=[inst[@"type"]isEqual:@"plaits"],braids=[inst[@"type"]isEqual:@"braids"],rings=[inst[@"type"]isEqual:@"rings"];
            if(![inst[@"type"]isEqual:@"sample"]&&!braids&&!(plaits&&allowPlaits)&&!(rings&&allowRings))return nil;
            id patch=inst[@"synth"];if(![patch isKindOfClass:NSDictionary.class]||!projectInteger(patch[@"model"],0,plaits?PlaitsModels-1:rings?RingsModels-1:SynthModels-1))return nil;
            for(NSString* key in @[@"timbre",@"colour",@"attack",@"decay",@"sustain",@"release"])if(!projectInteger(patch[key],0,100))return nil;
            if((plaits||rings)&&!projectInteger(patch[@"harmonics"],0,100))return nil;
            if(patch[@"harmonics"]&&!projectInteger(patch[@"harmonics"],0,100))return nil;
            if(rings&&!projectInteger(patch[@"position"],0,100))return nil;
            if(patch[@"position"]&&!projectInteger(patch[@"position"],0,100))return nil;
            if((plaits||braids||rings)&&patch[@"engine"]&&![patch[@"engine"]isEqual:plaits?@"plaits":rings?@"rings":@"braids"])return nil;
            if((braids||plaits||rings)&&([inst[@"path"]length]||[inst[@"demo"]intValue]!=-1||[inst[@"oneShot"]boolValue]||[inst[@"root"]intValue]!=60))return nil;
        }
        NSMutableDictionary* n=[inst mutableCopy];if(!synths){n[@"type"]=@"sample";n[@"synth"]=synthDictionary(SynthPatch{});}if(!audioFX){n[@"filter"]=@0;n[@"cutoff"]=@70;n[@"send"]=@0;}if(legacy)n[@"demo"]=[inst[@"path"]length]?@(-1):@(i);[instruments addObject:n];
    }
    while(instruments.count<Instruments)[instruments addObject:@{@"path":@"",@"root":@60,@"oneShot":@NO,@"demo":@(-1),@"filter":@0,@"cutoff":@70,@"send":@0,@"type":@"sample",@"synth":synthDictionary(SynthPatch{})}];
    NSMutableArray* outRows=[NSMutableArray array];
    for(id row in rows){
        if(![row isKindOfClass:NSArray.class]||[row count]!=tracks)return nil;
        NSMutableArray* outRow=[NSMutableArray array];for(NSUInteger t=0;t<tracks;t++){
            id c=row[t];if(![c isKindOfClass:NSArray.class]||[c count]!=(legacy?2:(effects?5:3))||!projectInteger(c[0],legacy?-1:-2,127)||!projectInteger(c[1],1,127)||(!legacy&&!projectInteger(c[2],-1,Instruments-1)))return nil;
            int instrument=legacy?([c[0]intValue]>=0?(int)t:-1):[c[2]intValue];if([c[0]intValue]>=0&&instrument<0)return nil;
            if(effects&&(!projectInteger(c[3],0,synths?int(Colour):audioFX?int(DelaySend):int(Chance))||!projectInteger(c[4],0,[c[3]intValue]==Offset?99:100)))return nil;
            [outRow addObject:@[c[0],c[1],@(instrument),effects?c[3]:@0,effects?c[4]:@0]];
        }
        while(outRow.count<Tracks)[outRow addObject:@[@(-1),@100,@(-1),@0,@0]];[outRows addObject:outRow];
    }
    NSMutableDictionary* result=[p mutableCopy];result[@"version"]=@7;result[@"mixer"]=mix;result[@"swing"]=synths?p[@"swing"]:@50;result[@"delay"]=audioFX?delay:@{@"division":@1,@"feedback":@35,@"mix":@40};result[@"instruments"]=instruments;result[@"rows"]=outRows;[result removeObjectForKey:@"tracks"];return result;
}

static NSArray* patternDictionary(const PatternData& pattern){
    NSMutableArray* rows=[NSMutableArray array];for(const auto& row:pattern){NSMutableArray* tracks=[NSMutableArray array];for(const auto& track:row){NSMutableArray* columns=[NSMutableArray array];for(auto c:track)[columns addObject:@[@(c.note),@(c.velocity),@(c.instrument),@(c.effect),@(c.value)]];[tracks addObject:columns];}[rows addObject:tracks];}return rows;
}
static PatternData patternFromDictionary(NSArray* rows){PatternData result{};for(int r=0;r<Rows;r++)for(int t=0;t<Tracks;t++)for(int col=0;col<NoteColumns;col++){id c=rows[r][t][col];result[r][t][col]={[c[0]intValue],[c[1]intValue],[c[2]intValue],[c[3]intValue],[c[4]intValue]};}return result;}
static NSDictionary* normalizePatternProject(id p,int maxEffect=int(Colour),bool allowPlaits=false,bool allowRings=false){
    if(![p isKindOfClass:NSDictionary.class]||!projectInteger(p[@"version"],1,8))return nil;
    if([p[@"version"]intValue]<8){
        NSMutableDictionary* result=[normalizeLegacyProject(p) mutableCopy];if(!result)return nil;
        PatternData pattern{};for(int r=0;r<LegacyRows;r++)for(int t=0;t<Tracks;t++){id c=result[@"rows"][r][t];pattern[r][t][0]={[c[0]intValue],[c[1]intValue],[c[2]intValue],[c[3]intValue],[c[4]intValue]};}
        result[@"patterns"]=@[patternDictionary(pattern)];NSMutableArray* counts=[NSMutableArray array];for(int t=0;t<Tracks;t++)[counts addObject:@1];result[@"columns"]=counts;result[@"song"]=@[@0];result[@"version"]=@8;[result removeObjectForKey:@"rows"];return result;
    }
    id bank=p[@"patterns"],counts=p[@"columns"],song=p[@"song"];
    if(![bank isKindOfClass:NSArray.class]||![bank count]||[bank count]>MaxPatterns||![counts isKindOfClass:NSArray.class]||[counts count]!=Tracks||![song isKindOfClass:NSArray.class]||![song count]||[song count]>MaxSong)return nil;
    for(id count in counts)if(!projectInteger(count,1,NoteColumns))return nil;
    for(id entry in song)if(!projectInteger(entry,0,(int)[bank count]-1))return nil;
    for(id rows in bank){
        if(![rows isKindOfClass:NSArray.class]||[rows count]!=Rows)return nil;
        for(id row in rows){if(![row isKindOfClass:NSArray.class]||[row count]!=Tracks)return nil;
            for(int t=0;t<Tracks;t++){id columns=row[t];if(![columns isKindOfClass:NSArray.class]||[columns count]!=NoteColumns)return nil;
                for(int col=0;col<NoteColumns;col++){id c=columns[col];
                    if(![c isKindOfClass:NSArray.class]||[c count]!=5||!projectInteger(c[0],-2,127)||!projectInteger(c[1],1,127)||!projectInteger(c[2],-1,Instruments-1)||!projectInteger(c[3],0,maxEffect)||!projectInteger(c[4],0,effectMaxValue([c[3]intValue]))||([c[0]intValue]>=0&&[c[2]intValue]<0))return nil;
                    if(col>=[counts[t]intValue]&&([c[0]intValue]!=-1||[c[2]intValue]!=-1||[c[3]intValue]!=0))return nil;
                }
            }
        }
    }
    // Reuse the established instrument, mixer and tempo validator.
    NSMutableDictionary* legacy=[p mutableCopy];legacy[@"version"]=@7;NSMutableArray* first=[NSMutableArray array];
    for(id row in [bank[0] subarrayWithRange:NSMakeRange(0,LegacyRows)]){NSMutableArray* tracks=[NSMutableArray array];for(id cols in row){NSMutableArray* cell=[cols[0] mutableCopy];if([cell[3]intValue]>Colour){cell[3]=@0;cell[4]=@0;}[tracks addObject:cell];}[first addObject:tracks];}legacy[@"rows"]=first;
    NSMutableDictionary* result=[normalizeLegacyProject(legacy,allowPlaits,allowRings) mutableCopy];if(!result)return nil;[result removeObjectForKey:@"rows"];result[@"version"]=@8;result[@"patterns"]=bank;result[@"columns"]=counts;result[@"song"]=song;return result;
}

static NSDictionary* sampleEditDictionary(SampleEdit e){NSMutableArray* chops=[NSMutableArray array];for(int marker:e.chops)[chops addObject:@(marker)];return @{@"start":@(e.start),@"end":@(e.end),@"fadeIn":@(e.fadeIn),@"fadeOut":@(e.fadeOut),@"reverse":@(e.reverse),@"normalize":@(e.normalize),@"chops":chops};}
static SampleEdit sampleEditFromDictionary(NSDictionary* e){SampleEdit edit;edit.start=[e[@"start"]intValue];edit.end=[e[@"end"]intValue];edit.fadeIn=[e[@"fadeIn"]intValue];edit.fadeOut=[e[@"fadeOut"]intValue];edit.reverse=[e[@"reverse"]boolValue];edit.normalize=[e[@"normalize"]boolValue];id chops=e[@"chops"];if([chops isKindOfClass:NSArray.class])for(id marker in chops)edit.chops.push_back([marker intValue]);return edit;}
// Motions (version 24), as core/project/Project.hpp reads them: the ones in use by slot, then
// each pattern's track settings. NO if anything is damaged.
static BOOL motionsFromProject(NSDictionary* p,NSUInteger patternCount,std::array<Motion,Motions>& motions,std::vector<std::array<int,Tracks>>& byPattern){
    motions={};byPattern.assign(patternCount,[]{std::array<int,Tracks> a{};a.fill(-1);return a;}());
    id list=p[@"motions"];if(![list isKindOfClass:NSArray.class])return NO;
    for(id m in list){
        if(![m isKindOfClass:NSDictionary.class]||!projectInteger(m[@"slot"],0,Motions-1))return NO;
        Motion& mo=motions[size_t([m[@"slot"]intValue])];if(mo.used)return NO;
        const int engine=[m[@"engine"]isKindOfClass:NSString.class]?motionEngineFromKey([m[@"engine"]UTF8String]):-2;
        if(engine==-2||(engine<0&&engine!=MotionSamples))return NO;
        if(![m[@"name"]isKindOfClass:NSString.class]||[m[@"name"]length]>MaxNameLength||!projectInteger(m[@"length"],1,MotionSteps))return NO;
        mo.used=true;mo.engine=engine;mo.length=[m[@"length"]intValue];
        id lanes=m[@"lanes"];if(![lanes isKindOfClass:NSArray.class]||[lanes count]!=MotionLanes)return NO;
        for(int l=0;l<MotionLanes;l++){
            id lane=lanes[l];if(![lane isKindOfClass:NSDictionary.class]||![lane[@"target"]isKindOfClass:NSString.class])return NO;
            if([lane[@"target"]length]==0)continue;
            MotionLane& ml=mo.lanes[size_t(l)];ml.target=motionTargetFromKey(engine,[lane[@"target"]UTF8String]);if(ml.target<0)return NO;
            ml.glide=[lane[@"glide"]isEqual:@1];
            id values=lane[@"values"];if(![values isKindOfClass:NSArray.class]||[values count]>MotionSteps)return NO;
            for(NSUInteger s=0;s<[values count];s++){id v=values[s];if(v==NSNull.null)continue;if(!projectInteger(v,motionTargetMin(engine,ml.target),motionTargetMax(engine,ml.target)))return NO;ml.values[s]=[v intValue];}
        }
    }
    id settings=p[@"patternMotions"];if(![settings isKindOfClass:NSArray.class]||[settings count]!=patternCount)return NO;
    for(NSUInteger i=0;i<patternCount;i++){id row=settings[i];if(![row isKindOfClass:NSArray.class]||[row count]!=Tracks)return NO;
        for(int t=0;t<Tracks;t++){if(!projectInteger(row[t],-1,Motions-1))return NO;const int m=[row[t]intValue];if(m>=0&&!motions[size_t(m)].used)return NO;byPattern[i][size_t(t)]=m;}}
    return YES;
}
// The motions in use, as the project file holds them (core/project/ProjectWriter.hpp's shape).
static NSArray* motionDictionaries(const std::array<Motion,Motions>& motions,const std::array<std::string,Motions>& names){
    NSMutableArray* list=[NSMutableArray array];
    for(int m=0;m<Motions;m++){const Motion& mo=motions[size_t(m)];if(!mo.used)continue;
        NSMutableArray* lanes=[NSMutableArray array];
        for(const MotionLane& lane:mo.lanes){NSMutableArray* values=[NSMutableArray array];for(int s=0;s<mo.length;s++){const int v=lane.values[size_t(s)];[values addObject:v==MotionBlank?(id)NSNull.null:@(v)];}
            [lanes addObject:@{@"target":lane.target>=0?@(motionTargetKey(mo.engine,lane.target).c_str()):@"",@"glide":@(lane.glide?1:0),@"values":values}];}
        [list addObject:@{@"slot":@(m),@"name":@(names[size_t(m)].c_str()),@"engine":@(motionEngineKey(mo.engine)),@"length":@(mo.length),@"lanes":lanes}];}
    return list;
}
static NSDictionary* normalizeProject(id p){
    if(![p isKindOfClass:NSDictionary.class]||!projectInteger(p[@"version"],1,25))return nil;
    int version=[p[@"version"]intValue];
    BOOL edits=version>=9;NSMutableDictionary* input=[p mutableCopy];if(edits)input[@"version"]=@8;
    // Version 22: BSS and 03 instruments (their controls under "bass"); 23: FM Kit too, and
    // "controls". Their controls are checked here; the checks below then see a plain Braids
    // synth, and the instrument comes back at the end, its controls under "controls".
    NSMutableDictionary* basses=[NSMutableDictionary dictionary];
    if(version>=22&&[input[@"instruments"]isKindOfClass:NSArray.class]){
        NSMutableArray* bank=[input[@"instruments"] mutableCopy];
        for(NSUInteger i=0;i<bank.count;i++){id inst=bank[i];if(![inst isKindOfClass:NSDictionary.class]||![inst[@"type"]isKindOfClass:NSString.class])continue;
            const int engine=synthEngineOf([inst[@"type"]UTF8String]);if(!usesControls(engine))continue;if(ringsOut(engine)&&version<23)return nil;if(isMidiEngine(engine)&&version<25)return nil;
            id patch=inst[@"synth"];if(![patch isKindOfClass:NSDictionary.class]||![patch[@"engine"]isEqual:inst[@"type"]])return nil;
            id b=patch[version>=23?@"controls":@"bass"];if(![b isKindOfClass:NSDictionary.class])return nil;
            for(int k=0;k<engineControlCount(engine);k++){const auto& c=engineControls(engine)[k];if(b[@(c.id)]&&!projectInteger(b[@(c.id)],c.min,c.max))return nil;}
            NSMutableDictionary* kept=[patch mutableCopy];[kept removeObjectForKey:@"bass"];kept[@"controls"]=b;basses[@(i)]=@[inst[@"type"],kept];
            NSMutableDictionary* plain=[inst mutableCopy];NSMutableDictionary* plainPatch=[patch mutableCopy];[plainPatch removeObjectForKey:@"bass"];[plainPatch removeObjectForKey:@"controls"];plainPatch[@"engine"]=@"braids";plainPatch[@"model"]=@0;
            plain[@"type"]=@"braids";plain[@"synth"]=plainPatch;bank[i]=plain;}
        input[@"instruments"]=bank;}
    // Before version 19 a pattern stored 32 rows; the rest start empty. Version 19 stores 64.
    if(version>=8&&[input[@"patterns"]isKindOfClass:NSArray.class]){
        NSMutableArray* bank=[NSMutableArray array];const NSUInteger stored=version>=19?Rows:LegacyRows;
        NSMutableArray* empty=[NSMutableArray array];for(int t=0;t<Tracks;t++){NSMutableArray* cols=[NSMutableArray array];for(int c=0;c<NoteColumns;c++)[cols addObject:@[@(-1),@100,@(-1),@0,@0]];[empty addObject:cols];}
        for(id pattern in input[@"patterns"]){if(![pattern isKindOfClass:NSArray.class]||[pattern count]!=stored)return nil;NSMutableArray* rows=[pattern mutableCopy];while(rows.count<Rows)[rows addObject:empty];[bank addObject:rows];}
        input[@"patterns"]=bank;
    }
    // Before version 14 the tenth effect was SLC (pick a slice). Slices are now chosen by notes, and the
    // tenth effect is K (pitch), so old SLC steps lose their effect.
    if(version>=11&&version<14&&[input[@"patterns"]isKindOfClass:NSArray.class]){
        NSMutableArray* bank=[NSMutableArray array];
        for(id pattern in input[@"patterns"]){if(![pattern isKindOfClass:NSArray.class])return nil;NSMutableArray* rows=[NSMutableArray array];
            for(id row in pattern){if(![row isKindOfClass:NSArray.class])return nil;NSMutableArray* tracks=[NSMutableArray array];
                for(id columns in row){if(![columns isKindOfClass:NSArray.class])return nil;NSMutableArray* cols=[NSMutableArray array];
                    for(id c in columns){if([c isKindOfClass:NSArray.class]&&[c count]==5&&[c[3]isEqual:@9]&&projectInteger(c[4],0,MaxSlices)){NSMutableArray* cell=[c mutableCopy];cell[3]=@0;cell[4]=@0;[cols addObject:cell];}else [cols addObject:c];}
                    [tracks addObject:cols];}
                [rows addObject:tracks];}
            [bank addObject:rows];}
        input[@"patterns"]=bank;
    }
    NSMutableDictionary* result=[normalizePatternProject(input,version>=24?LastEffect:version>=22?int(Acid):version>=18?int(Chord):version>=17?int(ReverbSend):version>=11?int(Pitch):int(Colour),version>=12,version>=13) mutableCopy];if(!result)return nil;
    NSMutableArray* instruments=[NSMutableArray array];
    for(id instrument in result[@"instruments"]){NSMutableDictionary* inst=[instrument mutableCopy];id edit=inst[@"sampleEdit"];
        if(edits){
            if(![edit isKindOfClass:NSDictionary.class])return nil;
            for(NSString* field in @[@"start",@"fadeIn",@"fadeOut"])if(!projectInteger(edit[field],0,2884096))return nil;
            if(!projectInteger(edit[@"end"],-1,2884096)||!projectInteger(edit[@"reverse"],0,1)||!projectInteger(edit[@"normalize"],0,1))return nil;
            NSMutableDictionary* editDict=[edit mutableCopy];
            if(version>=11){id chops=editDict[@"chops"];if(![chops isKindOfClass:NSArray.class]||[chops count]>MaxChops)return nil;int previous=[editDict[@"start"]intValue],end=[editDict[@"end"]intValue];for(id marker in chops){if(!projectInteger(marker,previous+1,end==-1?2884096:end-1))return nil;previous=[marker intValue];}}
            else [editDict removeObjectForKey:@"chops"];
            inst[@"sampleEdit"]=editDict;SampleEdit e=sampleEditFromDictionary(editDict);
            if(e.end!=-1&&!validSampleEdit(e,e.end))return nil;
            if(([inst[@"type"]isEqual:@"braids"]||[inst[@"type"]isEqual:@"plaits"]||[inst[@"type"]isEqual:@"rings"]||(![inst[@"path"]length]&&[inst[@"demo"]intValue]<0))&&e!=SampleEdit{})return nil;
        }else inst[@"sampleEdit"]=sampleEditDictionary(SampleEdit{});
        // Version 14: slices on keys, and the whole sample's tune and fine.
        if(version>=14){
            if(!([inst[@"keys"]isEqual:@"pitch"]||[inst[@"keys"]isEqual:@"slices"])||!projectInteger(inst[@"tune"],-MaxTune,MaxTune)||!projectInteger(inst[@"fine"],-MaxFine,MaxFine))return nil;
            if(![inst[@"type"]isEqual:@"sample"]&&([inst[@"keys"]isEqual:@"slices"]||[inst[@"tune"]intValue]||[inst[@"fine"]intValue]))return nil;
        }else{inst[@"keys"]=@"pitch";inst[@"tune"]=@0;inst[@"fine"]=@0;}
        // Version 15: the loop's own tempo (0 if unknown), and Sync and Stretch.
        if(version>=15){
            id bpm=inst[@"bpm"];double value=[bpm isKindOfClass:NSNumber.class]?[bpm doubleValue]:-1;
            if(!(value==0||(value>=30&&value<=300))||!projectInteger(inst[@"sync"],0,1)||!projectInteger(inst[@"stretch"],0,1))return nil;
            if(![inst[@"type"]isEqual:@"sample"]&&(value!=0||[inst[@"sync"]intValue]||[inst[@"stretch"]intValue]))return nil;
        }else{inst[@"bpm"]=@0.;inst[@"sync"]=@0;inst[@"stretch"]=@0;}
        // Version 16: each instrument's level in dB.
        if(version>=16){if(!projectInteger(inst[@"level"],MinLevel,MaxLevel))return nil;}else inst[@"level"]=@0;
        // Version 17: drive, its type, the reverb send and the three-band EQ.
        if(version>=17){
            BOOL known=NO;for(int t=0;t<DriveTypes;t++)if([inst[@"driveType"]isEqual:@(driveTypeKey(t))])known=YES;
            if(!known||!projectInteger(inst[@"drive"],0,100)||!projectInteger(inst[@"reverb"],0,100)||!projectInteger(inst[@"eqFreq"],0,100))return nil;
            for(NSString* k in @[@"eqLow",@"eqMid",@"eqHigh"])if(!projectInteger(inst[k],-MaxEqGain,MaxEqGain))return nil;
        }else{inst[@"drive"]=@0;inst[@"driveType"]=@"soft";inst[@"reverb"]=@0;inst[@"eqLow"]=@0;inst[@"eqMid"]=@0;inst[@"eqFreq"]=@50;inst[@"eqHigh"]=@0;}
        // Version 18: each instrument's table.
        if(version>=18){if(!validTableDictionary(inst[@"table"]))return nil;}else inst[@"table"]=tableDictionary(InstrumentTable{});
        [instruments addObject:inst];
    }
    NSMutableArray* lengths=[NSMutableArray array];
    if([p[@"version"]intValue]>=10){id inputLengths=p[@"patternLengths"];if(![inputLengths isKindOfClass:NSArray.class]||[inputLengths count]!=[result[@"patterns"]count])return nil;for(id length in inputLengths){if(!projectInteger(length,1,version>=19?Rows:LegacyRows))return nil;[lengths addObject:length];}}
    else for(NSUInteger i=0;i<[result[@"patterns"]count];i++)[lengths addObject:@(LegacyRows)];
    // Version 19: the length new patterns start at.
    if(version>=19){if(!projectInteger(p[@"newPatternLength"],1,Rows))return nil;result[@"newPatternLength"]=p[@"newPatternLength"];}else result[@"newPatternLength"]=@(DefaultPatternLength);
    // Version 20: pattern and track names (printable, up to 16 characters; "" for none).
    auto validName=[](id n){if(![n isKindOfClass:NSString.class]||[n length]>MaxNameLength)return NO;for(NSUInteger i=0;i<[n length];i++){unichar c=[n characterAtIndex:i];if(c<0x20||c>0x7e)return NO;}return YES;};
    if(version>=20){id pn=p[@"patternNames"],tn=p[@"trackNames"];
        if(![pn isKindOfClass:NSArray.class]||[pn count]!=[result[@"patterns"]count]||![tn isKindOfClass:NSArray.class]||[tn count]!=Tracks)return nil;
        for(id n in pn)if(!validName(n))return nil;for(id n in tn)if(!validName(n))return nil;
        result[@"patternNames"]=pn;result[@"trackNames"]=tn;}
    else{NSMutableArray* pn=[NSMutableArray array];for(NSUInteger i=0;i<[result[@"patterns"]count];i++)[pn addObject:@""];NSMutableArray* tn=[NSMutableArray array];for(int t=0;t<Tracks;t++)[tn addObject:@""];result[@"patternNames"]=pn;result[@"trackNames"]=tn;}
    // Version 21: two effect slots a track, each [type, three settings].
    if(version>=21){id fx=p[@"trackFx"];if(![fx isKindOfClass:NSArray.class]||[fx count]!=Tracks)return nil;
        for(id slots in fx){if(![slots isKindOfClass:NSArray.class]||[slots count]!=TrackFxSlots)return nil;
            for(id e in slots){if(![e isKindOfClass:NSArray.class]||[e count]!=4||![e[0]isKindOfClass:NSString.class])return nil;int type=trackFxFromKey([e[0]UTF8String]);if(type<0)return nil;
                for(int n=0;n<3;n++)if(!projectInteger(e[n+1],0,trackFxMax(type,n)))return nil;}}
        result[@"trackFx"]=fx;}
    else{NSMutableArray* fx=[NSMutableArray array];for(int t=0;t<Tracks;t++)[fx addObject:@[@[@"off",@50,@50,@50],@[@"off",@50,@50,@50]]];result[@"trackFx"]=fx;}
    // Version 18: tables, checked per instrument below.
    // Version 17: the shared reverb. Older projects had none, so it starts silent.
    if(version>=17){id v=p[@"reverb"];if(![v isKindOfClass:NSDictionary.class]||!projectInteger(v[@"size"],0,100)||!projectInteger(v[@"tone"],0,100)||!projectInteger(v[@"mix"],0,100))return nil;
        result[@"reverb"]=@{@"size":v[@"size"],@"tone":v[@"tone"],@"mix":v[@"mix"]};}
    else result[@"reverb"]=@{@"size":@60,@"tone":@60,@"mix":@0};
    for(NSNumber* i in basses){NSMutableDictionary* inst=[instruments[i.unsignedIntegerValue] mutableCopy];inst[@"type"]=basses[i][0];inst[@"synth"]=basses[i][1];instruments[i.unsignedIntegerValue]=inst;}
    // Version 24: motions, kept as they are; older projects have none.
    const NSUInteger patternCount=[result[@"patterns"]count];
    if(version>=24){std::array<Motion,Motions> motions;std::vector<std::array<int,Tracks>> byPattern;if(!motionsFromProject(p,patternCount,motions,byPattern))return nil;result[@"motions"]=p[@"motions"];result[@"patternMotions"]=p[@"patternMotions"];}
    else{result[@"motions"]=@[];NSMutableArray* none=[NSMutableArray array];for(NSUInteger i=0;i<patternCount;i++){NSMutableArray* row=[NSMutableArray array];for(int t=0;t<Tracks;t++)[row addObject:@(-1)];[none addObject:row];}result[@"patternMotions"]=none;}
    result[@"patternLengths"]=lengths;result[@"instruments"]=instruments;result[@"version"]=@25;return result;
}

// A project's sample on this Mac: at its saved path; else relative to the project's folder (an
// export from the handheld says "Samples/Kick.wav"); else by its file name anywhere under the
// project's folder, then under ~/Music/SAMPLES_TO_GO (the handheld saves /userdata/samples
// paths). nil if it's nowhere.
static NSString* findSampleFile(NSString* path,NSURL* projectFolder){
    NSFileManager* fm=NSFileManager.defaultManager;BOOL dir=NO;
    if(!path.length)return nil;
    if(path.isAbsolutePath&&[fm fileExistsAtPath:path isDirectory:&dir]&&!dir)return path;
    if(!path.isAbsolutePath&&projectFolder){NSString* p=[projectFolder.path stringByAppendingPathComponent:path];if([fm fileExistsAtPath:p isDirectory:&dir]&&!dir)return p;}
    NSString* name=path.lastPathComponent;
    NSMutableArray<NSURL*>* folders=[NSMutableArray array];if(projectFolder)[folders addObject:projectFolder];
    [folders addObject:[NSURL fileURLWithPath:[NSHomeDirectory() stringByAppendingPathComponent:@"Music/SAMPLES_TO_GO"] isDirectory:YES]];
    for(NSURL* folder in folders){
        NSDirectoryEnumerator* e=[fm enumeratorAtURL:folder includingPropertiesForKeys:nil options:NSDirectoryEnumerationSkipsHiddenFiles errorHandler:nil];
        for(NSURL* url in e)if([url.lastPathComponent isEqualToString:name])return url.path;
    }
    return nil;
}
