// The Instrument area as on the handheld: the 48 slots down the left, the chosen one's settings as
// rows of LABEL value on the right, and a line of help for the row you're on.
//   ↑ ↓          choose a slot, or a row          ← →        between the list and the rows
//   ⌥ ← →, ⌥ ↑ ↓  change the value (by 1, by 10)  Return     open: the "what goes here?" menu on
//   [ ]          previous / next slot                         the list; SOUND, SHAPE, MOTION, EQ
//   Escape       back (menu, page), then Pattern  A W S E…   hear the instrument
// SOUND, SHAPE and MOTION open the Mac's own pages for them for now (Escape comes back).
enum InstField { IType, ISound, IChop, ILevel, IShape, IMotion, IKeys, IRoot, ITune, IFine, IOneShot, IFilter, ICutoff, IDrive, IDriveType, IEq, IEqLow, IEqMid, IEqFreq, IEqHigh, ISend, IReverb };
enum Choice { CEdit, CSample, CSynth, CBass, CDrums, CKeys, CPlaits, CBraids, CRings, CBss, CAcid, CMono, CFmKit, CRhodes, COrgan, CPiano, CStab, CHard, CEmpty };
static constexpr CGFloat ScreenRow=22,ScreenListW=280,ScreenTop=14,CellWidth=7.83;   // a character of the 13 pt mono type
static NSColor* dimInk(){return pal(palDim);}static NSColor* faintInk(){return pal(palFaint);}static NSColor* selectFill(){return pal(palSelect);}
static NSString* slotBadge(BOOL synth,int kind,BOOL empty,BOOL slices){
    if(synth)return kind==PlaitsEngine?@"P":kind==BraidsEngine?@"B":kind==RingsEngine?@"R":kind==BssEngine?@"b":kind==AcidEngine?@"3":kind==FmKitEngine?@"F":kind==MonoEngine?@"M":@"K";
    return empty?@" ":slices?@"#":@"S";
}
#include "SynthPage.hpp"
#include "ShapePage.hpp"
#include "MotionPage.hpp"
-(BOOL)slotUsed {const Sample& s=engine.samples[selectedInstrument];return s.synth||!s.empty();}
-(std::vector<InstField>)screenFields {
    std::vector<InstField> f={IType,ISound};
    if(!engine.samples[selectedInstrument].synth)f.push_back(IChop);   // a sample: chopping, straight under it
    for(InstField x:{ILevel,IShape,IMotion})f.push_back(x);
    if(!engine.samples[selectedInstrument].synth)for(InstField x:{IKeys,IRoot,ITune,IFine,IOneShot})f.push_back(x);
    for(InstField x:{IFilter,ICutoff,IDrive,IDriveType,IEq})f.push_back(x);
    if(screenEqOpen)for(InstField x:{IEqLow,IEqMid,IEqFreq,IEqHigh})f.push_back(x);
    for(InstField x:{ISend,IReverb})f.push_back(x);
    return f;
}
static NSString* signedText(int v,NSString* unit){return v?[NSString stringWithFormat:@"%+d%@",v,unit]:@"0";}
static NSString* hzText(double hz){return hz>=1000?[NSString stringWithFormat:@"%.1f kHz",hz/1000]:[NSString stringWithFormat:@"%d Hz",int(hz)];}
-(int)motionsForSlot {int n=0;const int here=[self motionEngineHere];for(int m=0;m<Motions;m++)n+=motionData[size_t(m)].used&&motionData[size_t(m)].engine==here;return n;}
// A row's label, value and help.
-(NSArray<NSString*>*)screenRow:(InstField)f {
    const int i=selectedInstrument;const Sample& s=engine.samples[i];const InstrumentFX& fx=instrumentEffects[i];const SynthPatch& p=synthPatches[i];
    switch(f){
    case IType:return @[@"TYPE",s.synth?[engineName(p.engine) uppercaseString]:@"SAMPLE",@"Sample or a synth · ⌥← → changes it"];
    case ISound:
        if(s.synth)return @[@"MODEL",usesControls(p.engine)?[engineName(p.engine) uppercaseString]:[NSString stringWithFormat:@"%d %s",p.model+1,engineModelName(p.engine,p.model)],usesControls(p.engine)?@"Return edits its sound and presets":@"⌥← → one model, ⌥↑↓ ten · Return edits its sound and presets"];
        return @[@"SAMPLE",s.empty()?@"none":names[i],s.empty()?@"Return chooses a sample from the Library":@"Return trims and chops it (the sample editor)"];
    case IChop:{const int n=(int)s.slices.size();
        return @[@"CHOP",s.empty()?@"—":n?[NSString stringWithFormat:@"%d SLICES%@",n,s.sliceKeys?@" · NOTES PLAY THEM":@""]:@"NONE",s.empty()?@"Choose a sample first: Return on SAMPLE":@"Return opens the sample editor: trim, chop into slices, tune, fit to the tempo"];}
    case ILevel:return @[@"LEVEL",[NSString stringWithFormat:@"%@ dB",fx.level>0?[NSString stringWithFormat:@"+%d",fx.level]:@(fx.level).stringValue],@"Its loudness · Return matches it to the others · ⌥↑↓ by 6 dB"];
    case IShape:{const InstrumentTable& t=instrumentTables[i];const int at=t.on?shapePresetOf(t):-1;
        return @[@"SHAPE",!t.on?@"OFF":at>=0?[@(shapePresets()[size_t(at)].name) uppercaseString]:[NSString stringWithFormat:@"CUSTOM · %d %@ · %s",t.length,t.length==1?@"ROW":@"ROWS",tableSpeedName(t.speed)],@"Arps, gates, drops on every note · ⌥← → picks · Return edits the rows"];}
    case IMotion:{const int n=[self motionsForSlot];return @[@"MOTION",n?[NSString stringWithFormat:@"%d %@",n,n==1?@"MOTION":@"MOTIONS"]:@"NONE",@"Controls that move in time with the pattern · Return opens"];}
    case IKeys:return @[@"KEYS",s.sliceKeys?@"SLICES":@"PITCH",s.sliceKeys?@"Notes choose slices: C-4 is slice 1 (#01)":@"Notes play the sample higher or lower"];
    case IRoot:return @[@"ROOT",noteName(s.root),s.sliceKeys?@"Not used while notes choose slices":@"The note it really is · Return detects it · ⌥↑↓ an octave"];
    case ITune:return @[@"PITCH",s.tune?[NSString stringWithFormat:@"%+d semitones",s.tune]:@"0",@"The whole sample, turntable style · ⌥↑↓ an octave"];
    case IFine:return @[@"FINE",s.fine?[NSString stringWithFormat:@"%+d cents",s.fine]:@"0",@"Fine tuning, in hundredths of a semitone"];
    case IOneShot:return @[@"ONE-SHOT",s.oneShot?@"ON":@"OFF",s.oneShot?@"Plays to the end, ignoring note release":@"Fades out when the note is released"];
    case IFilter:return @[@"FILTER",fx.filter==1?@"LOW-PASS":fx.filter==2?@"HIGH-PASS":@"OFF",@"Off, low-pass or high-pass"];
    case ICutoff:return @[@"CUTOFF",[NSString stringWithFormat:@"%d  %@",fx.cutoff,hzText(cutoffHz(fx.cutoff))],@"⌥← → by 1, ⌥↑↓ by 10"];
    case IDrive:return @[@"DRIVE",fx.drive?@(fx.drive).stringValue:@"OFF",@"Dirt after the filter · ⌥↑↓ by 10"];
    case IDriveType:{static NSString* const why[]={@"Soft: warm, like tape",@"Hard: clipped and gritty",@"Fold: folds loud peaks back, metallic",@"Crush: fewer bits and a lower sample rate"};return @[@"DRIVE TYPE",@(driveTypeName(fx.driveType)),why[std::clamp(fx.driveType,0,DriveTypes-1)]];}
    case IEq:return @[@"EQ",!fx.eqLow&&!fx.eqMid&&!fx.eqHigh?@"FLAT":[NSString stringWithFormat:@"L%+d M%+d H%+d",fx.eqLow,fx.eqMid,fx.eqHigh],screenEqOpen?@"Return closes the bands":@"Low, mid and high bands · Return opens them"];
    case IEqLow:return @[@"  LOW",signedText(fx.eqLow,@" dB"),@"Below 120 Hz · ⌥↑↓ 6 dB"];
    case IEqMid:return @[@"  MID",signedText(fx.eqMid,@" dB"),@"Around MID AT · ⌥↑↓ 6 dB"];
    case IEqFreq:return @[@"  MID AT",hzText(eqMidHz(fx.eqFreq)),@"Where the middle band works, 200 Hz to 8 kHz"];
    case IEqHigh:return @[@"  HIGH",signedText(fx.eqHigh,@" dB"),@"Above 8 kHz · ⌥↑↓ 6 dB"];
    case ISend:return @[@"DELAY SEND",@(fx.send).stringValue,@"How much goes to the shared delay"];
    case IReverb:return @[@"REVERB SEND",@(fx.reverb).stringValue,@"How much goes to the shared reverb"];
    }
    return @[@"",@"",@""];
}
// ---- changing a value (the handheld's A+arrows) ----
// Empty: no sound in the slot; its effects and shape stay, as on the handheld.
-(void)emptySlot {
    const int i=selectedInstrument;[self pauseAudio];engine.samples[i]=Sample{};sampleGenerations[i]++;[self resumeAudio];
    names[i]=@"Empty";paths[i]=@"";demoIDs[i]=@(-1);[synthPresetOrigins removeObjectForKey:@(i)];[self markChanged];[self syncControls];
}
// The slot's type, straight away and without asking, as on the handheld: a sample slot starts empty.
-(void)setSlotType:(int)kind {   // -1: sample
    const int i=selectedInstrument;const Sample& s=engine.samples[i];
    if(kind<0){if(s.synth)[self emptySlot];return;}
    if(s.synth){[self useSynthEngine:kind];return;}
    const BOOL was=testMode;testMode=true;[self createSynthAtSlot:i engine:kind];testMode=was;   // no "replace?" question for each press
}
-(void)changeField:(InstField)f dx:(int)dx dy:(int)dy {
    const int i=selectedInstrument;Sample& s=engine.samples[i];InstrumentFX& fx=instrumentEffects[i];const int step=dx?dx:-dy;
    auto fxChanged=[&]{[self sendInstrumentEffects:i];[self markChanged];[self syncControls];};
    switch(f){
    case IType:{static const int kinds[]={-1,BraidsEngine,PlaitsEngine,RingsEngine,BssEngine,AcidEngine,FmKitEngine,RhodesEngine,OrganEngine,PianoEngine,StabEngine,HardEngine,MonoEngine};const int n=int(sizeof kinds/sizeof kinds[0]);
        int at=0;for(int k=0;k<n;k++)if(s.synth?kinds[k]==synthPatches[i].engine:kinds[k]<0)at=k;[self setSlotType:kinds[(at+step+n)%n]];break;}
    case ISound:if(s.synth&&!usesControls(synthPatches[i].engine)){SynthPatch& p=synthPatches[i];p.model=std::clamp(p.model+(dx?dx:-dy*10),0,engineModels(p.engine)-1);[synthPresetOrigins removeObjectForKey:@(i)];[self sendSynthPatch:i];names[i]=[self synthSlotName:p];[self markChanged];[self syncControls];}break;
    case ILevel:fx.level=std::clamp(fx.level+(dx?dx:-dy*6),MinLevel,MaxLevel);fxChanged();break;
    case IShape:{   // picks by name, as on the handheld: Off, the ready-made shapes, and Custom while the rows are your own
        InstrumentTable& t=instrumentTables[i];const int n=int(shapePresets().size()),at=t.on?shapePresetOf(t):-1;const bool custom=t.on&&at<0;
        int pos=t.on?(custom?n:at):-1;const int last=custom?n:n-1;pos+=step;if(pos>last)pos=-1;if(pos<-1)pos=last;
        if(pos<0)t.on=false;else if(pos<n)t=shapePresets()[size_t(pos)].table;
        [self sendTable:i];[self markChanged];[self syncControls];
        [self message:pos<0?@"No shape":pos<n?[NSString stringWithFormat:@"%s on every note · S on a step picks another",shapePresets()[size_t(pos)].name]:@"Your own shape"];break;}
    case IKeys:if(!s.empty()){sliceKeys.state=s.sliceKeys?NSControlStateValueOff:NSControlStateValueOn;[self sliceKeys:sliceKeys];}break;
    case IRoot:if(!s.empty()){[rootMenu selectItemAtIndex:std::clamp(s.root+(dx?dx:-dy*12),0,127)];[self root:rootMenu];[self syncControls];}break;
    case ITune:[self setSampleTune:std::clamp(s.tune+(dx?dx:-dy*12),-MaxTune,MaxTune) fine:s.fine bpm10:s.bpm10 sync:s.sync stretch:s.stretch slot:i];break;
    case IFine:[self setSampleTune:s.tune fine:std::clamp(s.fine+(dx?dx:-dy*10),-MaxFine,MaxFine) bpm10:s.bpm10 sync:s.sync stretch:s.stretch slot:i];break;
    case IOneShot:if(!s.empty()){oneShot.state=s.oneShot?NSControlStateValueOff:NSControlStateValueOn;[self oneShot:oneShot];[self syncControls];}break;
    case IFilter:fx.filter=(fx.filter+step+3)%3;fxChanged();break;
    case ICutoff:fx.cutoff=std::clamp(fx.cutoff+(dx?dx:-dy*10),0,100);fxChanged();break;
    case IDrive:fx.drive=std::clamp(fx.drive+(dx?dx:-dy*10),0,100);fxChanged();break;
    case IDriveType:fx.driveType=(fx.driveType+step+DriveTypes)%DriveTypes;fxChanged();break;
    case IEqLow:fx.eqLow=std::clamp(fx.eqLow+(dx?dx:-dy*6),-MaxEqGain,MaxEqGain);fxChanged();break;
    case IEqMid:fx.eqMid=std::clamp(fx.eqMid+(dx?dx:-dy*6),-MaxEqGain,MaxEqGain);fxChanged();break;
    case IEqFreq:fx.eqFreq=std::clamp(fx.eqFreq+(dx?dx:-dy*10),0,100);fxChanged();break;
    case IEqHigh:fx.eqHigh=std::clamp(fx.eqHigh+(dx?dx:-dy*6),-MaxEqGain,MaxEqGain);fxChanged();break;
    case ISend:fx.send=std::clamp(fx.send+(dx?dx:-dy*10),0,100);fxChanged();break;
    case IReverb:fx.reverb=std::clamp(fx.reverb+(dx?dx:-dy*10),0,100);fxChanged();break;
    case IMotion:case IEq:case IChop:break;   // opened, not changed
    }
    [instrumentScreen setNeedsDisplay:YES];
}
// ---- Return (the handheld's A) ----
-(void)openSubpage:(int)section {screenSubpage=YES;instrumentScreen.hidden=YES;[self showSection:section];[self.window makeFirstResponder:section==SectionMotion?motionGrid:instrumentTable];}
-(void)openInstrumentScreen {[self chooseTab:TabInstrument];chooserOpen=NO;motionListOpen=NO;screenPage=0;[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:instrumentScreen];}
-(void)closeSubpage {screenSubpage=NO;instrumentScreen.hidden=NO;[instrumentScreen setNeedsDisplay:YES];[self.window makeFirstResponder:instrumentScreen];}
-(void)openField:(InstField)f {
    const int i=selectedInstrument;const Sample& s=engine.samples[i];
    switch(f){
    case IChop:if(s.empty())[self browse:nil];else [self showSampleEditor:nil];break;
    case ISound:if(s.synth){screenPage=1;synthRow=0;controlPage=0;}else if(s.empty())[self browse:nil];else [self showSampleEditor:nil];break;
    case IShape:screenPage=2;if(!instrumentTables[i].on){shapeRow=-1;shapeCol=0;}break;   // off: start on its switch
    case IMotion:motionListOpen=YES;motionListItem=0;motionDeleteArmed=-1;break;
    case IEq:screenEqOpen=!screenEqOpen;break;
    case ILevel:[self matchLevel:i];[self markChanged];[self message:[NSString stringWithFormat:@"Level matched: %+d dB",instrumentEffects[i].level]];break;
    case IRoot:if(!s.empty()&&!s.synth){const double pitch=detectPitch(s.pcm);[rootMenu selectItemAtIndex:pitch<0?60:std::clamp(int(std::lround(pitch)),0,127)];[self root:rootMenu];[self message:pitch<0?@"No clear pitch: C-4 plays it as recorded":[NSString stringWithFormat:@"It's %@",noteName(engine.samples[i].root)]];}break;
    case IOneShot:case IKeys:[self changeField:f dx:1 dy:0];break;
    default:break;
    }
    [self syncControls];[instrumentScreen setNeedsDisplay:YES];
}
// ---- the "what goes here?" menu ----
static std::vector<Choice> familyOf(Choice c){
    if(c==CSynth)return {CPlaits,CBraids,CRings};if(c==CBass)return {CBss,CAcid,CMono};if(c==CDrums)return {CFmKit};if(c==CKeys)return {CRhodes,COrgan,CPiano,CStab,CHard};return {};
}
static int engineOfChoice(Choice c){
    return c==CPlaits?PlaitsEngine:c==CBraids?BraidsEngine:c==CRings?RingsEngine:c==CBss?BssEngine:c==CAcid?AcidEngine:c==CRhodes?RhodesEngine:c==COrgan?OrganEngine:c==CPiano?PianoEngine:c==CStab?StabEngine:c==CHard?HardEngine:c==CMono?MonoEngine:FmKitEngine;
}
-(std::vector<Choice>)choices {
    if(chooserFamily>=0)return familyOf(Choice(chooserFamily));
    if(![self slotUsed])return {CSample,CSynth,CBass,CDrums,CKeys};
    return {CEdit,CSample,CSynth,CBass,CDrums,CKeys,CEmpty};
}
static NSArray<NSString*>* choiceText(Choice c,BOOL synth,BOOL used){
    switch(c){
    case CEdit:return @[@"Edit",synth?@"its sound and presets":@"trim and chop it"];
    case CSample:return @[@"Sample…",used?@"replace with a sample":@"from the Library"];
    case CSynth:return @[@"Synth…",@"plaits, braids, rings"];case CBass:return @[@"Bass…",@"bss, 03, mono"];case CDrums:return @[@"Drums…",@"fm kit"];case CKeys:return @[@"Keys…",@"rhodes, organ, piano, stab"];
    case CPlaits:return @[@"Plaits",@"macro oscillator"];case CBraids:return @[@"Braids",@"macro oscillator"];case CRings:return @[@"Rings",@"resonator"];
    case CBss:return @[@"BSS",@"soft bass, mono"];case CAcid:return @[@"03",@"acid bass, mono"];case CMono:return @[@"Mono",@"10 basses and leads"];
    case CFmKit:return @[@"FM Kit",@"eight FM drums"];case CRhodes:return @[@"Rhodes",@"electric piano"];case COrgan:return @[@"Organ",@"house organ"];
    case CPiano:return @[@"Piano",@"house piano"];case CStab:return @[@"Stab",@"chord stab, pad"];case CHard:return @[@"Hard stab",@"hard stab, driven"];
    case CEmpty:return @[@"Empty",@"clear this slot"];
    }
    return @[@"",@""];
}
-(void)chooserPick {
    auto items=[self choices];if(items.empty())return;Choice picked=items[size_t(std::clamp(chooserItem,0,int(items.size())-1))];
    const auto members=familyOf(picked);
    if(members.size()>1){chooserFamily=picked;chooserItem=0;for(size_t k=0;k<members.size();k++)if(engine.samples[selectedInstrument].synth&&engineOfChoice(members[k])==synthPatches[selectedInstrument].engine)chooserItem=int(k);[instrumentScreen setNeedsDisplay:YES];return;}
    if(members.size()==1)picked=members[0];
    chooserOpen=NO;
    switch(picked){
    case CEdit:[self openField:ISound];break;
    case CSample:[self browse:nil];break;
    case CEmpty:[self emptySlot];[self message:[NSString stringWithFormat:@"Instrument %02d is empty",selectedInstrument+1]];break;
    case CSynth:case CBass:case CDrums:case CKeys:break;
    default:[self choosePreset:engineOfChoice(picked)];break;   // the slot becomes it for now, with its presets open
    }
    [instrumentScreen setNeedsDisplay:YES];
}
-(void)chooserBack {
    if(chooserFamily<0){chooserOpen=NO;}else{const Choice family=Choice(chooserFamily);chooserFamily=-1;auto top=[self choices];chooserItem=int(std::find(top.begin(),top.end(),family)-top.begin());}
    [instrumentScreen setNeedsDisplay:YES];
}
// Escape: the menu, then a page, then (not handled here) back to Pattern.
-(BOOL)instrumentEscape {
    if(chooserOpen){[self chooserBack];return YES;}
    if(motionListOpen){motionListOpen=NO;[instrumentScreen setNeedsDisplay:YES];return YES;}
    if(screenPage==3){screenPage=0;motionListOpen=YES;[instrumentScreen setNeedsDisplay:YES];return YES;}   // back to the list, as on the handheld
    if(screenPage>0){if(screenPage==1&&presetOpen)[self closePresets:YES];else{[self stopHeld];screenPage=0;}[instrumentScreen setNeedsDisplay:YES];return YES;}
    if(screenSubpage){[self closeSubpage];return YES;}
    return NO;
}
// ---- keys ----
-(void)screenMoveSlot:(int)to {to=std::clamp(to,0,Instruments-1);if(to!=selectedInstrument){[self chooseInstrumentSlot:to];screenEqOpen=NO;}[instrumentScreen setNeedsDisplay:YES];}
-(BOOL)instrumentScreenKey:(NSEvent*)event {
    if(currentTab==TabMixer)return [self mixerScreenKey:event];
    if(currentTab==TabSong)return [self songScreenKey:event];
    if(currentTab==TabProject)return [self projectScreenKey:event];
    const NSEventModifierFlags flags=event.modifierFlags;const BOOL option=(flags&NSEventModifierFlagOption)!=0,shift=(flags&NSEventModifierFlagShift)!=0;
    const unsigned short code=event.keyCode;const int dx=code==123?-1:code==124?1:0,dy=code==126?-1:code==125?1:0;
    if(flags&NSEventModifierFlagCommand)return NO;
    if(screenPage==1&&!engine.samples[selectedInstrument].synth)screenPage=0;
    if(screenPage==1&&!chooserOpen)return [self synthPageKey:event];
    if(screenPage==2&&!chooserOpen)return [self shapePageKey:event];
    if(screenPage==3)return [self motionPageKey:event];
    if(motionListOpen)return [self motionListKey:event];
    if(chooserOpen){
        const int n=(int)[self choices].size();
        if(dy){chooserItem=(chooserItem+dy+n)%n;[instrumentScreen setNeedsDisplay:YES];return YES;}
        if(code==36||code==76||dx>0){[self chooserPick];return YES;}
        if(dx<0||code==51){[self chooserBack];return YES;}
        return YES;
    }
    auto fields=[self screenFields];screenRow=std::clamp(screenRow,0,int(fields.size())-1);
    if(dx||dy){
        if(option&&!screenListFocus)[self changeField:fields[size_t(screenRow)] dx:dx dy:dy];
        else if(dx)screenListFocus=dx<0;
        else if(screenListFocus)[self screenMoveSlot:selectedInstrument+dy*(shift?16:1)];
        else screenRow=std::clamp(screenRow+dy,0,int(fields.size())-1);
        [instrumentScreen setNeedsDisplay:YES];return YES;
    }
    if(code==36||code==76){if(screenListFocus){chooserOpen=YES;chooserFamily=-1;chooserItem=0;}else [self openField:fields[size_t(screenRow)]];[instrumentScreen setNeedsDisplay:YES];return YES;}
    NSString* k=event.charactersIgnoringModifiers;
    if([k isEqual:@"["]){[self screenMoveSlot:selectedInstrument-1];return YES;}
    if([k isEqual:@"]"]){[self screenMoveSlot:selectedInstrument+1];return YES;}
    if([k isEqual:@" "]){if(engine.playing)[self stop:nil];else [self play:nil];[self.window makeFirstResponder:instrumentScreen];return YES;}
    const int note=[self keyNote:k.lowercaseString];
    if(note>=0){if(!event.isARepeat&&[self slotUsed]){engine.push({Command::On,selectedTrack,note,100,selectedInstrument});screenHeld[code]=note;}return YES;}
    return NO;
}
-(BOOL)instrumentScreenKeyUp:(NSEvent*)event {if(event.keyCode==7&&synthHeld){[self stopHeld];return YES;}auto it=screenHeld.find(event.keyCode);if(it==screenHeld.end())return NO;engine.push({Command::Off,0,it->second});screenHeld.erase(it);return YES;}
// ---- clicks: a slot, a row (again, or a double-click, opens it), the ‹ › beside the value, the menu ----
-(void)instrumentScreenClick:(NSPoint)p count:(NSInteger)count {
    const NSRect b=instrumentScreen.bounds;
    if(screenPage==1&&!chooserOpen){[self synthPageClick:p count:count];return;}
    if(screenPage==2&&!chooserOpen){[self shapePageClick:p count:count];return;}
    if(screenPage==3){[self motionPageClick:p count:count];return;}
    if(motionListOpen){const auto list=[self motionsHere];const int items=(int)list.size()+1,shown=std::min(items,12),topItem=std::clamp(motionListItem-shown+1,0,std::max(0,items-shown));
        const int at=int((p.y-(ScreenTop+ScreenRow+62))/30);if(p.x<ScreenListW+30||at<0||at>=shown){motionListOpen=NO;}else{motionListItem=topItem+at;if(count>1)[self motionListPick];}
        [instrumentScreen setNeedsDisplay:YES];return;}
    if(chooserOpen){
        const NSRect box=[self chooserBox:b];auto items=[self choices];
        if(!NSPointInRect(p,box)){chooserOpen=NO;[instrumentScreen setNeedsDisplay:YES];return;}
        const int at=int((p.y-(box.origin.y+64))/32);if(at>=0&&at<(int)items.size()){chooserItem=at;[self chooserPick];}
        return;
    }
    if(p.x<ScreenListW){
        const int row=int((p.y-ScreenTop)/ScreenRow);screenListFocus=YES;[self screenMoveSlot:screenListTop+row];
        if(count>1){chooserOpen=YES;chooserFamily=-1;chooserItem=0;}
        [instrumentScreen setNeedsDisplay:YES];return;
    }
    auto fields=[self screenFields];const int visible=[self visibleFields:b];
    const int row=int((p.y-(ScreenTop+ScreenRow*2))/(ScreenRow+2))+screenFieldTop;
    if(row<screenFieldTop||row>=std::min((int)fields.size(),screenFieldTop+visible))return;
    const CGFloat valX=ScreenListW+30+150;
    if(row==screenRow&&!screenListFocus&&p.x>=valX-24&&p.x<valX-4){[self changeField:fields[size_t(row)] dx:-1 dy:0];return;}
    if(row==screenRow&&!screenListFocus&&p.x>=valX+[self valueWidth]-4&&p.x<valX+[self valueWidth]+18){[self changeField:fields[size_t(row)] dx:1 dy:0];return;}
    const BOOL again=row==screenRow&&!screenListFocus;screenListFocus=NO;screenRow=row;
    if(again||count>1)[self openField:fields[size_t(row)]];
    [instrumentScreen setNeedsDisplay:YES];
}
-(CGFloat)valueWidth {return 260;}
-(int)visibleFields:(NSRect)b {return std::max(4,int((b.size.height-ScreenTop-ScreenRow*2-ScreenRow*5)/(ScreenRow+2)));}
-(NSRect)chooserBox:(NSRect)b {const int n=(int)[self choices].size();const CGFloat w=460,h=64+n*32+34;return NSMakeRect(ScreenListW+30,ScreenTop+ScreenRow,w,h);}
// ---- drawing ----
-(void)drawInstrumentScreen:(NSRect)b {
    if(screenPage==1&&!engine.samples[selectedInstrument].synth)screenPage=0;
    if(screenPage==1){[self drawSynthPage:b];if(chooserOpen)[self drawChooser:b];return;}
    if(screenPage==2){[self drawShapePage:b];return;}
    if(screenPage==3){[self drawMotionPage:b];return;}
    [pal(palBg) setFill];NSRectFill(b);
    // The slots.
    const int rows=std::max(1,int((b.size.height-ScreenTop-ScreenRow*2)/ScreenRow));
    screenListTop=std::clamp(screenListTop,std::max(0,selectedInstrument-rows+1),selectedInstrument);
    for(int r=0;r<rows&&screenListTop+r<Instruments;r++){
        const int n=screenListTop+r;const CGFloat y=ScreenTop+r*ScreenRow;const Sample& s=engine.samples[n];const BOOL cur=n==selectedInstrument;
        if(cur){[(screenListFocus?accent():selectFill()) setFill];NSRectFill(NSMakeRect(0,y,ScreenListW,ScreenRow));}
        NSColor* on=cur&&screenListFocus?pal(palBg):nil;
        text([NSString stringWithFormat:@"%02d",n+1],12,y+3,13,on?:faintInk(),true);
        NSString* badge=slotBadge(s.synth,synthPatches[n].engine,s.empty(),s.sliceKeys);
        text(badge,44,y+3,13,on?:[badge isEqual:@"P"]?pal(palBlue):[badge isEqual:@"B"]||[badge isEqual:@"#"]?pal(palGold):accent(),true);
        NSString* nm=!s.synth&&s.empty()?@"Empty":names[n];if(nm.length>24)nm=[[nm substringToIndex:23] stringByAppendingString:@"…"];
        text(nm,66,y+3,13,on?:!s.synth&&s.empty()?faintInk():ink(),true);
    }
    [pal(palLine) setFill];NSRectFill(NSMakeRect(ScreenListW+10,ScreenTop,1,rows*ScreenRow));
    // The chosen slot's rows.
    const CGFloat x=ScreenListW+30,valX=x+150;
    text([NSString stringWithFormat:@"%02d · %@",selectedInstrument+1,!engine.samples[selectedInstrument].synth&&engine.samples[selectedInstrument].empty()?@"Empty":names[selectedInstrument]],x,ScreenTop+3,14,accent(),true);
    auto fields=[self screenFields];screenRow=std::clamp(screenRow,0,int(fields.size())-1);const int visible=[self visibleFields:b];
    screenFieldTop=std::clamp(screenFieldTop,std::max(0,screenRow-visible+1),screenRow);screenFieldTop=std::min(screenFieldTop,std::max(0,int(fields.size())-visible));
    NSString* help=@"";CGFloat y=ScreenTop+ScreenRow*2;
    if(screenFieldTop>0)text(@"▲",valX+[self valueWidth]+30,y+3,11,faintInk(),true);
    for(int k=screenFieldTop;k<(int)fields.size()&&k<screenFieldTop+visible;k++){
        NSArray* r=[self screenRow:fields[size_t(k)]];const BOOL cur=!screenListFocus&&k==screenRow;
        text(r[0],x,y+3,13,dimInk(),true);
        NSString* v=r[1];if(v.length>30)v=[[v substringToIndex:29] stringByAppendingString:@"…"];
        if(cur){[accent() setFill];NSRectFill(NSMakeRect(valX-4,y,[self valueWidth],ScreenRow));text(@"‹",valX-20,y+2,15,accent(),true);text(@"›",valX+[self valueWidth]+2,y+2,15,accent(),true);}
        else if(k==screenRow){[selectFill() setFill];NSRectFill(NSMakeRect(valX-4,y,[self valueWidth],ScreenRow));}
        text(v,valX,y+3,13,cur?pal(palBg):ink(),true);
        if(k==screenRow)help=r[2];
        y+=ScreenRow+2;
    }
    if(screenFieldTop+visible<(int)fields.size())text(@"▼",valX+[self valueWidth]+30,y-ScreenRow,11,faintInk(),true);
    const int used=[self usesOfInstrument:selectedInstrument];
    const CGFloat foot=b.size.height-ScreenRow;
    if([self slotUsed])text([NSString stringWithFormat:@"A W S E D… PLAY IT · %@",engine.samples[selectedInstrument].sliceKeys&&!engine.samples[selectedInstrument].synth?@"C-4 IS #01":@"C-4 IS C-4"],x,foot-ScreenRow,11,pal(palSoft),true);
    text(used?[NSString stringWithFormat:@"Used on %d %@",used,used==1?@"step":@"steps"]:@"Not used in any pattern",x,foot,11,faintInk(),true);
    // The help line and the keys, as the handheld's bottom bar.
    [self setBarInfo:screenListFocus?[NSString stringWithFormat:@"INSTRUMENT %02d · %@",selectedInstrument+1,names[selectedInstrument]]:help
              hints:screenListFocus?@[@"↑↓",@"choose",@"Return",@"what goes here?",@"→",@"settings",@"A W S E…",@"hear",@"[ ]",@"previous / next"]:@[@"⌥← →",@"change",@"↑↓",@"row",@"Return",@"open",@"←",@"list",@"A W S E…",@"hear",@"Escape",@"Pattern"]];
    if(chooserOpen)[self drawChooser:b];
    if(motionListOpen)[self drawMotionList:b];
}
-(void)drawChooser:(NSRect)b {
    auto items=[self choices];const NSRect box=[self chooserBox:b];
    [pal(palBar) setFill];NSRectFill(NSInsetRect(box,-2,-2));[pal(palPanel) setFill];NSRectFill(box);[accent() setStroke];NSFrameRect(box);
    const CGFloat x=box.origin.x,y=box.origin.y;
    text([NSString stringWithFormat:@"%02d · %@",selectedInstrument+1,[self slotUsed]?names[selectedInstrument]:@"Empty"],x+16,y+12,13,accent(),true);
    static NSString* const families[]={@"",@"",@"Synths",@"Basses",@"Drums",@"Keys"};
    text(chooserFamily>=0?[families[chooserFamily] stringByAppendingString:@": pick one"]:[self slotUsed]?@"Change or edit this instrument":@"What goes here?",x+16,y+34,12,dimInk(),false);
    chooserItem=std::clamp(chooserItem,0,int(items.size())-1);
    for(size_t k=0;k<items.size();k++){
        const CGFloat ry=y+64+k*32;const BOOL cur=int(k)==chooserItem;
        if(cur){[accent() setFill];NSRectFill(NSMakeRect(x+8,ry,box.size.width-16,28));}
        NSArray* t=choiceText(items[k],engine.samples[selectedInstrument].synth,[self slotUsed]);
        text(t[0],x+20,ry+6,13,cur?pal(palBg):ink(),true);text(t[1],x+150,ry+6,12,cur?pal(palBg):dimInk(),false);
    }
    text(chooserFamily>=0?@"Return choose · Escape back":@"Return choose · Escape close",x+16,y+box.size.height-24,11,dimInk(),true);
}
