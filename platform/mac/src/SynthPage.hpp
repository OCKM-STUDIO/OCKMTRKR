// The handheld's Sound page for a synth, on the Instrument screen: PRESET, MODEL, the tone controls
// and the envelope as rows with bars (BSS, 03, FM Kit, the keys and Mono: their controls in pages),
// what the model and the row do underneath, and the presets list over it.
//   ↑ ↓ row · ⌥← → by 1, ⌥↑↓ by 10 (PRESET: the next preset, the next group) · ← → page (controls)
//   Return on PRESET: the list · ⌫ resets a control · X held: hear it · [ ] instrument · Escape back
// In the list: ↑ ↓ hears each preset, ⇧↑↓ a group, Return keeps it, Escape puts yours back.
enum SynthField { SPreset, SModel, SHarmonics, STimbre, SColour, SPosition, SAttack, SDecay, SSustain, SRelease, SControl };
-(std::vector<int>)synthFields {
    const int kind=synthPatches[selectedInstrument].engine;
    if(usesControls(kind)){const EnginePage& pg=enginePages(kind)[std::clamp(controlPage,0,enginePageCount(kind)-1)];std::vector<int> f{SPreset};for(int k=0;k<pg.count;k++)f.push_back(SControl+pg.controls[k]);return f;}
    if(kind==RingsEngine)return {SPreset,SModel,SHarmonics,STimbre,SColour,SPosition,SAttack,SDecay,SSustain,SRelease};
    if(kind==PlaitsEngine)return {SPreset,SModel,SHarmonics,STimbre,SColour,SAttack,SDecay,SSustain,SRelease};
    return {SPreset,SModel,STimbre,SColour,SAttack,SDecay,SSustain,SRelease};
}
static int& synthValue(SynthPatch& p,int f){
    if(f>=SControl)return p.controls[size_t(std::clamp(f-SControl,0,EngineControlCount-1))];
    switch(f){case SHarmonics:return p.harmonics;case STimbre:return p.timbre;case SColour:return p.colour;case SPosition:return p.position;case SAttack:return p.attack;case SDecay:return p.decay;case SSustain:return p.sustain;case SRelease:return p.release;default:return p.model;}
}
static NSString* synthFieldLabel(int f,const SynthPatch& p){
    if(f>=SControl)return [@(engineControlName(p.engine,p.controls.data(),f-SControl)) uppercaseString];
    const bool rings=p.engine==RingsEngine,plaits=p.engine==PlaitsEngine;
    switch(f){case SPreset:return @"PRESET";case SModel:return @"MODEL";case SHarmonics:return rings?@"STRUCTURE":@"HARMONICS";case STimbre:return rings?@"BRIGHTNESS":@"TIMBRE";
    case SColour:return rings?@"DAMPING":plaits?@"MORPH":@"COLOUR";case SPosition:return @"POSITION";case SAttack:return @"ATTACK";case SDecay:return @"DECAY";case SSustain:return @"SUSTAIN";case SRelease:return @"RELEASE";}
    return @"";
}
-(NSString*)synthFieldHelp:(int)f {
    const SynthPatch& p=synthPatches[selectedInstrument];
    if(isKeysEngine(p.engine)){if(f>=SControl)return @(engineHelp(p.engine,f-SControl));if(f==SPreset)return @"OCKM GENERATOR's sounds. ⌥← → steps through them, Return opens the list.";return @"Each note rings out by itself; a chord goes across the note columns.";}
    if(isDrumEngine(p.engine)){if(f>=SControl)return @(engineHelp(p.engine,f-SControl));if(f==SPreset)return @"OCKM FM Kit's eight kits, a preset for each drum. ⌥← → steps through them, Return opens the list.";return @"FM Kit: one drum, ringing out by itself. The note tunes it from C-4.";}
    if(p.engine==MonoEngine){if(f>=SControl)return @(engineHelp(p.engine,f-SControl));if(f==SPreset)return @"OCKM GENERATOR's sounds for each engine. ⌥← → steps through them, Return opens the list.";return @(monoDescriptions[std::clamp(p.controls[0],0,MonoModels-1)]);}
    if(isBassEngine(p.engine)){if(f>=SControl)return @(engineHelp(p.engine,f-SControl));if(f==SPreset)return [NSString stringWithFormat:@"Built-in sounds from the OCKM %@ app. ⌥← → steps through them, Return opens the list.",p.engine==BssEngine?@"BSS":@"03"];
        return [NSString stringWithFormat:@"%@, one note at a time per track.",p.engine==BssEngine?@"BSS soft bass":@"03 acid bass"];}
    const bool plaits=p.engine==PlaitsEngine;
    if(p.engine==RingsEngine&&f!=SPreset&&f<SAttack){const RingsModelInfo& r=ringsModelInfo[std::clamp(p.model,0,RingsModels-1)];
        switch(f){case SModel:return @(r.character);case SHarmonics:return @(r.structure);case STimbre:return @(r.brightness);case SColour:return @(r.damping);case SPosition:return @(r.position);default:return @"";}}
    switch(f){
    case SPreset:return @"Built-in sounds. ⌥← → steps through them, ⌥↑↓ jumps a group, Return opens the list. Each sets the model, controls and envelope.";
    case SModel:return @(plaits?plaitsModelInfo[p.model].character:synthModelInfo[p.model].character);
    case SHarmonics:return plaits?@(plaitsModelInfo[p.model].harmonics):@"";
    case STimbre:return @(plaits?plaitsModelInfo[p.model].timbre:synthModelInfo[p.model].timbre);
    case SColour:return @(plaits?plaitsModelInfo[p.model].morph:synthModelInfo[p.model].colour);
    case SAttack:return @"Attack: how long the note takes to reach full level.";case SDecay:return @"Decay: how long it takes to fall to the sustain level.";
    case SSustain:return @"Sustain: the level held while the note is on.";case SRelease:return @"Release: how long it fades after the note ends.";
    }
    return @"";
}
// The built-in preset the slot came from (-1: none, or one of your own).
-(int)presetOf {
    id origin=synthPresetOrigins[@(selectedInstrument)];if(![origin isKindOfClass:NSString.class])return -1;
    NSArray* parts=[origin componentsSeparatedByString:@":"];if(parts.count!=3||![parts[0]isEqual:@"builtin"]||[parts[1]intValue]!=synthPatches[selectedInstrument].engine)return -1;
    return [parts[2]intValue];
}
-(int)hearNote {const int at=[self presetOf];const int kind=synthPatches[selectedInstrument].engine;return at>=0&&at<builtInPresetCount(kind)?builtInPresets(kind)[at].note:60;}
-(void)startHeld {[self stopHeld];heldNote=[self hearNote];engine.push({Command::On,selectedTrack,heldNote,100,selectedInstrument});synthHeld=YES;[instrumentScreen setNeedsDisplay:YES];}
-(void)stopHeld {if(synthHeld)engine.push({Command::Off,selectedTrack,heldNote});synthHeld=NO;[instrumentScreen setNeedsDisplay:YES];}
-(void)synthPatchChanged {const int i=selectedInstrument;[self sendSynthPatch:i];names[i]=[self synthSlotName:synthPatches[i]];[self markChanged];[self syncControls];}
-(void)loadPreset:(int)at hear:(BOOL)hear {
    const int i=selectedInstrument,kind=synthPatches[i].engine,count=builtInPresetCount(kind);
    if(at<0){synthPatches[i]=newSynthPatch(kind);[synthPresetOrigins removeObjectForKey:@(i)];[self synthPatchChanged];[self matchLevel:i];if(synthHeld)[self startHeld];else if(hear)engine.push({Command::Audition,selectedTrack,60,100,i});return;}
    at=std::clamp(at,0,count-1);[self recallSynthPresetID:[NSString stringWithFormat:@"builtin:%d:%d",kind,at]];
    if(synthHeld)[self startHeld];else if(hear)engine.push({Command::Audition,selectedTrack,builtInPresets(kind)[at].note,100,i});
}
-(int)groupStep:(int)at dir:(int)dir {
    const int kind=synthPatches[selectedInstrument].engine,count=builtInPresetCount(kind);const BuiltInPreset* list=builtInPresets(kind);
    if(at<0)return dir>0?0:count-1;int g=list[at].group;
    if(dir>0){int k=at;while(k<count&&list[k].group==g)k++;return k<count?k:at;}
    int k=at;while(k>0&&list[k-1].group==g)k--;if(k==at&&k>0){g=list[k-1].group;while(k>0&&list[k-1].group==g)k--;}return k;
}
-(void)editSynth:(int)f delta:(int)delta {
    if(f==SPreset){const int at=[self presetOf];if(delta==1||delta==-1)[self loadPreset:at<0?(delta>0?0:builtInPresetCount(synthPatches[selectedInstrument].engine)-1):at+delta hear:YES];else [self loadPreset:[self groupStep:at dir:delta>0?1:-1] hear:YES];return;}
    SynthPatch& p=synthPatches[selectedInstrument];
    if(f==SModel)p.model=std::clamp(p.model+delta,0,engineModels(p.engine)-1);
    else if(f>=SControl){const EngineControl& c=engineControls(p.engine)[f-SControl];synthValue(p,f)=std::clamp(synthValue(p,f)+(c.options[0]?(delta>0?1:-1):delta),c.min,c.max);
        if(isDrumEngine(p.engine)&&f==SControl)for(int k=0;k<5;k++)p.controls[size_t(1+k)]=fmKits[0][p.controls[0]][k];
        if(p.engine==MonoEngine&&f==SControl)for(int k=0;k<4;k++)p.controls[size_t(1+k)]=monoDefaults[p.controls[0]][k];}
    else synthValue(p,f)=std::clamp(synthValue(p,f)+delta,0,100);
    [self synthPatchChanged];if(f==SModel&&synthHeld)[self startHeld];
}
-(void)resetSynthField:(int)f {if(f==SModel||f==SPreset)return;SynthPatch fresh=newSynthPatch(synthPatches[selectedInstrument].engine);synthValue(synthPatches[selectedInstrument],f)=synthValue(fresh,f);[self synthPatchChanged];}
-(void)openPresets {presetBefore=synthPatches[selectedInstrument];presetBeforeOrigin=synthPresetOrigins[@(selectedInstrument)];presetRow=[self presetOf];presetOpen=YES;[instrumentScreen setNeedsDisplay:YES];}
-(void)closePresets:(BOOL)putBack {
    const int i=selectedInstrument;
    if(putBack&&presetsFromChooser){[self restoreBackup];presetsFromChooser=NO;presetOpen=NO;screenPage=0;screenListFocus=YES;chooserOpen=YES;[instrumentScreen setNeedsDisplay:YES];return;}
    presetsFromChooser=NO;
    if(putBack){synthPatches[i]=presetBefore;if(presetBeforeOrigin)synthPresetOrigins[@(i)]=presetBeforeOrigin;else [synthPresetOrigins removeObjectForKey:@(i)];[self synthPatchChanged];if(synthHeld)[self startHeld];[self message:@"Back to the sound you had"];}
    presetOpen=NO;[instrumentScreen setNeedsDisplay:YES];
}
// From the menu: the slot becomes that synth for now, on its first preset, with the list open;
// Escape puts the slot back as it was.
-(void)choosePreset:(int)kind {
    const int i=selectedInstrument;backupSample=std::make_shared<Sample>(engine.samples[i]);backupPatch=synthPatches[i];backupName=names[i];backupPath=paths[i];backupDemo=demoIDs[i];backupOrigin=synthPresetOrigins[@(i)];
    const BOOL same=engine.samples[i].synth&&synthPatches[i].engine==kind;
    if(!same)[self setSlotType:kind];
    presetsFromChooser=YES;screenPage=1;synthRow=0;controlPage=0;[self openPresets];
    if(!same){presetRow=0;[self loadPreset:0 hear:YES];}
}
-(void)restoreBackup {
    const int i=selectedInstrument;if(!backupSample)return;[self stopHeld];
    [self pauseAudio];engine.samples[i]=*backupSample;sampleGenerations[i]++;[self resumeAudio];
    synthPatches[i]=backupPatch;names[i]=backupName;paths[i]=backupPath;demoIDs[i]=backupDemo;if(backupOrigin)synthPresetOrigins[@(i)]=backupOrigin;else [synthPresetOrigins removeObjectForKey:@(i)];
    if(engine.samples[i].synth)[self sendSynthPatch:i];[self markChanged];[self syncControls];backupSample=nullptr;
}
// ---- keys ----
-(BOOL)synthPageKey:(NSEvent*)event {
    const NSEventModifierFlags flags=event.modifierFlags;const BOOL option=(flags&NSEventModifierFlagOption)!=0,shift=(flags&NSEventModifierFlagShift)!=0;
    const unsigned short code=event.keyCode;const int dx=code==123?-1:code==124?1:0,dy=code==126?-1:code==125?1:0;NSString* k=event.charactersIgnoringModifiers.lowercaseString;
    if([k isEqual:@"x"]){if(!event.isARepeat)[self startHeld];return YES;}
    if(presetOpen){
        const int count=builtInPresetCount(synthPatches[selectedInstrument].engine);
        if(dy){presetRow=shift?(presetRow<0?(dy>0?0:-1):(dy<0&&[self groupStep:presetRow dir:-1]==presetRow?-1:[self groupStep:presetRow dir:dy])):std::clamp(presetRow+dy,-1,count-1);[self loadPreset:presetRow hear:YES];[instrumentScreen setNeedsDisplay:YES];return YES;}
        if(code==36||code==76){if([self presetOf]!=presetRow)[self loadPreset:presetRow hear:NO];[self closePresets:NO];
            [self message:[NSString stringWithFormat:@"Instrument %02d: %@",selectedInstrument+1,presetRow<0?@"Init":@(builtInPresets(synthPatches[selectedInstrument].engine)[presetRow].name)]];return YES;}
        return YES;
    }
    if([k isEqual:@"["]||[k isEqual:@"]"]){[self stopHeld];[self screenMoveSlot:selectedInstrument+([k isEqual:@"["]?-1:1)];if(!engine.samples[selectedInstrument].synth)screenPage=0;return YES;}
    auto fields=[self synthFields];synthRow=std::clamp(synthRow,0,int(fields.size())-1);const int f=fields[size_t(synthRow)];
    if(dx||dy){
        if(option)[self editSynth:f delta:dx?dx:-dy*10];
        else if(dy)synthRow=std::clamp(synthRow+dy,0,int(fields.size())-1);
        else if(usesControls(synthPatches[selectedInstrument].engine)){const int n=enginePageCount(synthPatches[selectedInstrument].engine);controlPage=(std::clamp(controlPage,0,n-1)+dx+n)%n;synthRow=std::min(synthRow,int([self synthFields].size())-1);}
        [instrumentScreen setNeedsDisplay:YES];return YES;
    }
    if(code==36||code==76){if(f==SPreset)[self openPresets];return YES;}
    if(code==51||code==117){[self resetSynthField:f];[instrumentScreen setNeedsDisplay:YES];return YES;}
    const int note=[self keyNote:k];
    if(note>=0){if(!event.isARepeat){engine.push({Command::On,selectedTrack,note,100,selectedInstrument});screenHeld[code]=note;}return YES;}
    return NO;
}
// ---- clicks: a row; on a bar, its value where you click (and drag) ----
-(void)synthPageClick:(NSPoint)p count:(NSInteger)count {
    const NSRect b=instrumentScreen.bounds;
    if(presetOpen){const int r=int((p.y-(ScreenTop+ScreenRow*2+6))/ScreenRow)+presetTop-1;const int count2=builtInPresetCount(synthPatches[selectedInstrument].engine);
        if(r>=-1&&r<count2){presetRow=r;[self loadPreset:r hear:YES];if(count>1)[self closePresets:NO];}[instrumentScreen setNeedsDisplay:YES];return;}
    auto fields=[self synthFields];
    for(size_t k=0;k<fields.size();k++){const NSRect row=[self synthRowRect:(int)k bounds:b];if(!NSPointInRect(p,NSMakeRect(0,row.origin.y,b.size.width,row.size.height)))continue;
        synthRow=(int)k;const int f=fields[k];const NSRect bar=[self synthBarRect:row];
        if(f==SPreset&&count>1)[self openPresets];
        else if(f!=SPreset&&f!=SModel&&NSPointInRect(p,NSInsetRect(bar,-4,-6)))[self synthBarDrag:p];
        break;}
    [instrumentScreen setNeedsDisplay:YES];
}
-(void)synthBarDrag:(NSPoint)p {
    if(screenPage!=1||presetOpen)return;auto fields=[self synthFields];if(synthRow<0||synthRow>=(int)fields.size())return;const int f=fields[size_t(synthRow)];if(f==SPreset||f==SModel)return;
    SynthPatch& patch=synthPatches[selectedInstrument];const NSRect bar=[self synthBarRect:[self synthRowRect:synthRow bounds:instrumentScreen.bounds]];
    const int low=f>=SControl?engineControls(patch.engine)[f-SControl].min:0,high=f>=SControl?engineControls(patch.engine)[f-SControl].max:100;
    const int v=std::clamp(int(std::lround(low+(p.x-bar.origin.x)/bar.size.width*(high-low))),low,high);if(v==synthValue(patch,f))return;
    synthValue(patch,f)=v;[self synthPatchChanged];[instrumentScreen setNeedsDisplay:YES];
}
-(NSRect)synthRowRect:(int)k bounds:(NSRect)b {
    const BOOL pages=usesControls(synthPatches[selectedInstrument].engine);auto fields=[self synthFields];
    CGFloat y=ScreenTop+ScreenRow+16;for(int i=0;i<k;i++){if(fields[size_t(i+1)]==SAttack)y+=12;if(pages&&i==0)y+=ScreenRow+18;y+=ScreenRow+6;}
    if(fields[size_t(k)]==SAttack&&k>0)y+=0;
    return NSMakeRect(16,y,b.size.width-32,ScreenRow);
}
-(NSRect)synthBarRect:(NSRect)row {return NSMakeRect(row.origin.x+150,row.origin.y+8,320,6);}
// ---- drawing ----
static NSString* envelopeText(int v){const double s=envelopeSeconds(v);return s<1?[NSString stringWithFormat:@"%d ms",int(s*1000+.5)]:[NSString stringWithFormat:@"%.1f s",s];}
-(void)drawSynthPage:(NSRect)b {
    [color(.045,.06,.075) setFill];NSRectFill(b);
    if(presetOpen){[self drawPresetsPage:b];return;}
    const SynthPatch& p=synthPatches[selectedInstrument];
    text([NSString stringWithFormat:@"%02d · %@",selectedInstrument+1,[engineName(p.engine) uppercaseString]],16,ScreenTop+3,14,accent(),true);
    NSString* playing=synthHeld?[NSString stringWithFormat:@"● PLAYING %@",noteName(heldNote)]:[NSString stringWithFormat:@"X PLAYS %@",noteName([self hearNote])];
    text(playing,b.size.width-16-playing.length*8.2,ScreenTop+3,13,synthHeld?accent():dimInk(),true);
    auto fields=[self synthFields];synthRow=std::clamp(synthRow,0,int(fields.size())-1);
    const BOOL pages=usesControls(p.engine);
    for(size_t k=0;k<fields.size();k++){
        const int f=fields[k];const BOOL cur=int(k)==synthRow;const NSRect row=[self synthRowRect:(int)k bounds:b];const CGFloat y=row.origin.y;
        if(pages&&k==1){CGFloat x=16;const CGFloat py=y-ScreenRow-14;
            for(int g=0;g<enginePageCount(p.engine);g++){NSString* n=[NSString stringWithFormat:@" %s ",enginePages(p.engine)[g].name];const CGFloat w=n.length*8.2;
                if(g==controlPage){[color(.95,.76,.48) setFill];NSRectFill(NSMakeRect(x,py,w,ScreenRow-2));}text(n,x,py+3,13,g==controlPage?color(.05,.08,.08):dimInk(),true);x+=w+8;}
            text(@"← → page",x+8,py+3,11,faintInk(),true);}
        if(cur){[accent() setFill];NSRectFill(NSMakeRect(12,y,140,ScreenRow));}
        text(synthFieldLabel(f,p),16,y+3,13,cur?color(.05,.08,.08):dimInk(),true);
        const NSRect bar=[self synthBarRect:row];
        if(f==SPreset){const int at=[self presetOf];
            if(at<0)text(synthPresetOrigins[@(selectedInstrument)]?@"one of yours":@"none",bar.origin.x,y+3,13,faintInk(),true);
            else{const BuiltInPreset& bp=builtInPresets(p.engine)[at];text(@(bp.name),bar.origin.x,y+3,13,ink(),true);text(samePatch(p,bp.patch)?@(presetGroupNames[bp.group]):@"edited",bar.origin.x+(strlen(bp.name)+1)*8.2,y+3,13,samePatch(p,bp.patch)?faintInk():color(.95,.64,.23),true);}
        }else if(f==SModel)text([NSString stringWithFormat:@"%d %s",p.model+1,engineModelName(p.engine,p.model)],bar.origin.x,y+3,13,ink(),true);
        else if(f>=SControl&&engineControls(p.engine)[f-SControl].options[0]){
            const EngineControl& c=engineControls(p.engine)[f-SControl];NSArray* opts=[@(c.options) componentsSeparatedByString:@"|"];const int v=synthValue(synthPatches[selectedInstrument],f)-c.min;
            if(c.max-c.min>2){NSString* o=[NSString stringWithFormat:@" %@ ",[opts[(NSUInteger)std::clamp(v,0,(int)opts.count-1)] uppercaseString]];[(cur?accent():color(.56,.72,1)) setFill];NSRectFill(NSMakeRect(bar.origin.x,y,o.length*8.2,ScreenRow-2));text(o,bar.origin.x,y+3,13,color(.05,.08,.08),true);text([NSString stringWithFormat:@"%d/%d",v+1,c.max-c.min+1],bar.origin.x+o.length*8.2+10,y+3,12,faintInk(),true);}
            else{CGFloat x=bar.origin.x;for(NSUInteger o=0;o<opts.count;o++){NSString* s=[NSString stringWithFormat:@" %@ ",[opts[o] uppercaseString]];if((int)o==v){[(cur?accent():color(.56,.72,1)) setFill];NSRectFill(NSMakeRect(x,y,s.length*8.2,ScreenRow-2));}text(s,x,y+3,13,(int)o==v?color(.05,.08,.08):faintInk(),true);x+=s.length*8.2+8;}}
        }else{
            const int v=synthValue(synthPatches[selectedInstrument],f),low=f>=SControl?engineControls(p.engine)[f-SControl].min:0,high=f>=SControl?engineControls(p.engine)[f-SControl].max:100;
            [color(.16,.2,.24) setFill];NSRectFill(bar);[(cur?accent():color(.56,.72,1)) setFill];NSRectFill(NSMakeRect(bar.origin.x,bar.origin.y,bar.size.width*(v-low)/std::max(1,high-low),bar.size.height));
            NSString* value=low<0&&v>0?[NSString stringWithFormat:@"+%d",v]:@(v).stringValue;if(f==SAttack||f==SDecay||f==SRelease)value=[NSString stringWithFormat:@"%-5@%@",value,envelopeText(v)];
            text(value,NSMaxX(bar)+14,y+3,13,cur?ink():color(.75,.78,.82),true);
        }
    }
    // What the model is, and what this row does on it.
    const int f=fields[size_t(synthRow)];CGFloat ty=NSMaxY([self synthRowRect:(int)fields.size()-1 bounds:b])+18;
    NSDictionary* soft=@{NSFontAttributeName:[NSFont systemFontOfSize:12],NSForegroundColorAttributeName:faintInk()};NSDictionary* main=@{NSFontAttributeName:[NSFont systemFontOfSize:13],NSForegroundColorAttributeName:color(.75,.78,.82)};
    const CGFloat w=std::min(640.,b.size.width-32);
    if(f!=SModel&&f!=SPreset){NSString* m=[self synthFieldHelp:SModel];if(m.length){NSRect r=[m boundingRectWithSize:NSMakeSize(w,200) options:NSStringDrawingUsesLineFragmentOrigin attributes:soft];[m drawWithRect:NSMakeRect(16,ty,w,r.size.height) options:NSStringDrawingUsesLineFragmentOrigin attributes:soft];ty+=r.size.height+8;}}
    NSString* h=[self synthFieldHelp:f];[h drawWithRect:NSMakeRect(16,ty,w,120) options:NSStringDrawingUsesLineFragmentOrigin attributes:main];
    [color(.07,.09,.11) setFill];NSRectFill(NSMakeRect(0,b.size.height-ScreenRow*2,b.size.width,ScreenRow*2));
    text(@"⇧⌘P saves this sound as one of yours",12,b.size.height-ScreenRow*2+3,12,ink(),false);
    text(f==SPreset?@"Return list · ⌥← → next · X play · [ ] instrument · Escape back":@"⌥← → by 1 · ⌥↑↓ by 10 · click or drag a bar · ⌫ reset · X play · Escape back",12,b.size.height-ScreenRow+2,11,dimInk(),true);
}
-(void)drawPresetsPage:(NSRect)b {
    const SynthPatch& p=synthPatches[selectedInstrument];const BuiltInPreset* list=builtInPresets(p.engine);const int count=builtInPresetCount(p.engine);
    presetRow=std::clamp(presetRow,-1,count-1);
    [color(.09,.12,.14) setFill];NSRectFill(NSMakeRect(0,ScreenTop,b.size.width,ScreenRow+4));
    text([NSString stringWithFormat:@"%02d · %@ PRESETS",selectedInstrument+1,[engineName(p.engine) uppercaseString]],8,ScreenTop+4,13,ink(),true);
    NSString* pos=presetRow<0?@"INIT":[NSString stringWithFormat:@"%d / %d",presetRow+1,count];text(pos,b.size.width-8-pos.length*8.2,ScreenTop+4,13,dimInk(),true);
    const CGFloat listY=ScreenTop+ScreenRow*2+6;const int rows=std::max(1,int((b.size.height-listY-ScreenRow*2)/ScreenRow)),shown=presetRow+1;
    presetTop=std::clamp(presetTop,std::max(0,shown-rows+1),shown);
    for(int r=0;r<rows&&presetTop+r<=count;r++){
        const int n=presetTop+r-1;const CGFloat y=listY+r*ScreenRow;const BOOL cur=n==presetRow;NSColor* on=cur?color(.05,.08,.08):nil;
        if(cur){[accent() setFill];NSRectFill(NSMakeRect(0,y,b.size.width,ScreenRow));}
        if(n<0){text(@"Init",8+7*8.2,y+3,13,on?:ink(),true);text(@"a blank sound to start from",8+25*8.2,y+3,13,on?:faintInk(),true);continue;}
        const BuiltInPreset& bp=list[n];const BOOL first=n==0||list[n-1].group!=bp.group;
        if(first&&!cur){[color(.14,.18,.2) setFill];NSRectFill(NSMakeRect(8,y,b.size.width-16,1));}
        if(first||cur)text(@(presetGroupNames[bp.group]),8,y+3,13,on?:dimInk(),true);
        text(@(bp.name),8+7*8.2,y+3,13,on?:ink(),true);text(@(engineModelName(p.engine,bp.patch.model)),8+25*8.2,y+3,13,on?:faintInk(),true);
    }
    [color(.07,.09,.11) setFill];NSRectFill(NSMakeRect(0,b.size.height-ScreenRow*2,b.size.width,ScreenRow*2));
    text([NSString stringWithFormat:@"Plays on %@ · Return keeps it · Escape %@",presetRow>=0?noteName(list[presetRow].note):@"C-4",presetsFromChooser?@"goes back":@"puts yours back"],12,b.size.height-ScreenRow*2+3,12,ink(),false);
    text(@"↑↓ hear · ⇧↑↓ group · Return keep · Escape cancel · X play · click hears, double-click keeps",12,b.size.height-ScreenRow+2,11,dimInk(),true);
}
