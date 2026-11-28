// TrackerView's Motion section (Instrument area): the motions made for this instrument's engine.
// Pick one, make one, name it, set its length and what its four lanes move, then write a value a
// step: type it, nudge it with Option-arrows, or drag across a lane to draw it. A blank step
// changes nothing. The same motions and edits as the handheld's Motion editor.
-(int)motionEngineHere {return engine.samples[selectedInstrument].synth?synthPatches[selectedInstrument].engine:MotionSamples;}
-(void)sendMotionSettings:(int)m {const Motion& mo=motionData[size_t(m)];engine.push({Command::MotionSettings,m,int(mo.used),mo.engine,mo.length});}
-(void)sendMotionLane:(int)m lane:(int)l {
    const MotionLane& lane=motionData[size_t(m)].lanes[size_t(l)];engine.push({Command::MotionLaneSet,m,l,lane.target,int(lane.glide)});
    for(int s=0;s<MotionSteps;s++)engine.push({Command::MotionStepEdit,m,l,s,lane.values[size_t(s)]});
}
-(void)sendMotion:(int)m {[self sendMotionSettings:m];for(int l=0;l<MotionLanes;l++)[self sendMotionLane:m lane:l];}
-(BOOL)motionShown {return motionSlot>=0&&motionSlot<Motions&&motionData[size_t(motionSlot)].used&&motionData[size_t(motionSlot)].engine==[self motionEngineHere];}
// What a control is on this instrument now: where a lane's first value starts.
-(int)motionStartValue:(const Motion&)mo lane:(int)l step:(int)step {
    for(int s=step-1;s>=0;s--)if(mo.lanes[size_t(l)].values[size_t(s)]!=MotionBlank)return mo.lanes[size_t(l)].values[size_t(s)];
    const int target=mo.lanes[size_t(l)].target;const SynthPatch& p=synthPatches[selectedInstrument];const InstrumentFX& fx=instrumentEffects[selectedInstrument];
    if(target>=0&&target<EngineControlCount)return p.controls[size_t(target)];
    switch(target){
    case MotionTimbre:return p.timbre;case MotionColour:return p.colour;case MotionHarmonics:return p.harmonics;case MotionPosition:return p.position;
    case MotionLowPass:return fx.filter==1?fx.cutoff:100;case MotionHighPass:return fx.filter==2?fx.cutoff:0;
    case MotionDelay:return fx.send;case MotionReverb:return fx.reverb;case MotionVolume:return 100;default:return 50;
    }
}
static NSString* motionValueText(const Motion& mo,int l,int v){
    if(v==MotionBlank)return @"—";
    const int target=mo.lanes[size_t(l)].target;
    if(target>=0&&target<EngineControlCount&&mo.engine>=0&&engineControls(mo.engine)[target].options[0]){
        NSArray* names=[@(engineControls(mo.engine)[target].options) componentsSeparatedByString:@"|"];const int at=v-engineControls(mo.engine)[target].min;
        return at>=0&&at<(int)names.count?names[at]:@"?";
    }
    if(target==MotionPan)return v==50?@"Centre":v<50?[NSString stringWithFormat:@"L %d",(50-v)*2]:[NSString stringWithFormat:@"R %d",(v-50)*2];
    return [NSString stringWithFormat:@"%d",v];
}
-(NSView*)buildMotionSection {
    MotionView* v=[[MotionView alloc]initWithFrame:NSMakeRect(0,0,720,600)];
    auto label=[&](NSString* s,NSRect f){NSTextField* l=[NSTextField labelWithString:s];l.frame=f;l.textColor=ink();l.font=[NSFont systemFontOfSize:12];[v addSubview:l];return l;};
    auto button=[&](NSString* title,NSRect f,SEL action){NSButton* b=[NSButton buttonWithTitle:title target:self action:action];b.bezelStyle=NSBezelStyleRounded;b.frame=f;[v addSubview:b];return b;};
    motionMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(0,8,380,30) pullsDown:NO];motionMenu.target=self;motionMenu.action=@selector(motionMenuChanged:);[motionMenu setAccessibilityLabel:@"Motion"];[v addSubview:motionMenu];
    NSButton* add=button(@"+ New motion",NSMakeRect(390,8,130,32),@selector(newMotionHere:));
    motionDelete=button(@"Delete…",NSMakeRect(525,8,100,32),@selector(deleteMotionHere:));
    label(@"Name",NSMakeRect(0,52,45,20));
    motionName=[[NSTextField alloc]initWithFrame:NSMakeRect(48,48,180,26)];motionName.placeholderString=@"no name";motionName.target=self;motionName.action=@selector(motionNameChanged:);[motionName setAccessibilityLabel:@"Motion name"];[v addSubview:motionName];
    label(@"Length",NSMakeRect(245,52,50,20));
    motionLength=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(298,46,130,30) pullsDown:NO];for(int i=1;i<=MotionSteps;i++)[motionLength addItemWithTitle:[NSString stringWithFormat:@"%d %@",i,i==1?@"step":@"steps"]];
    motionLength.target=self;motionLength.action=@selector(motionLengthChanged:);[motionLength setAccessibilityLabel:@"Motion length"];[v addSubview:motionLength];
    motionNote=label(@"",NSMakeRect(440,52,280,20));motionNote.textColor=NSColor.secondaryLabelColor;motionNote.font=[NSFont systemFontOfSize:11];
    NSMutableArray* targets=[NSMutableArray array];NSMutableArray* glides=[NSMutableArray array];
    for(int l=0;l<MotionLanes;l++){
        const CGFloat x=MotionGridLeft+l*MotionLaneWidth;
        NSPopUpButton* t=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(x,86,MotionLaneWidth-8,28) pullsDown:NO];t.tag=l;t.target=self;t.action=@selector(motionTargetChanged:);[t setAccessibilityLabel:[NSString stringWithFormat:@"Lane %d moves",l+1]];[v addSubview:t];[targets addObject:t];
        NSButton* g=[NSButton checkboxWithTitle:@"Glide" target:self action:@selector(motionGlideChanged:)];g.frame=NSMakeRect(x,116,MotionLaneWidth-8,20);g.tag=l;[g setAccessibilityLabel:[NSString stringWithFormat:@"Lane %d glides",l+1]];[v addSubview:g];[glides addObject:g];
    }
    motionTargets=targets;motionGlides=glides;
    motionGrid=[[MotionGrid alloc]initWithFrame:NSMakeRect(0,MotionGridTop,720,100)];motionGrid.tracker=self;[motionGrid setAccessibilityLabel:@"Motion steps: a row a step, a column a lane"];[v addSubview:motionGrid];
    NSMutableArray* order=[NSMutableArray arrayWithObjects:motionMenu,add,motionDelete,motionName,motionLength,nil];
    for(int l=0;l<MotionLanes;l++){[order addObject:targets[l]];[order addObject:glides[l]];}
    [order addObject:motionGrid];motionControls=order;
    motionView=v;[self syncMotionSection];return v;
}
// After the instrument or the motions change: a motion for this engine, and the controls showing it.
-(void)syncMotionSection {
    if(!motionView)return;
    const int here=[self motionEngineHere];
    if(![self motionShown]){motionSlot=-1;for(int m=0;m<Motions;m++)if(motionData[size_t(m)].used&&motionData[size_t(m)].engine==here){motionSlot=m;break;}}
    [motionMenu removeAllItems];
    for(int m=0;m<Motions;m++)if(motionData[size_t(m)].used&&motionData[size_t(m)].engine==here){[motionMenu addItemWithTitle:[NSString stringWithFormat:@"%@ · %d steps",[self motionTitle:m],motionData[size_t(m)].length]];motionMenu.lastItem.tag=m;}
    const BOOL shown=[self motionShown];
    if(!shown)[motionMenu addItemWithTitle:[NSString stringWithFormat:@"No motions for %s yet",here==MotionSamples?"samples":synthEngineName(here)]];else [motionMenu selectItemWithTag:motionSlot];
    motionMenu.enabled=shown;motionDelete.enabled=shown;motionName.enabled=shown;motionLength.enabled=shown;motionGrid.hidden=!shown;
    for(int l=0;l<MotionLanes;l++){
        NSPopUpButton* t=motionTargets[l];NSButton* g=motionGlides[l];[t removeAllItems];[t addItemWithTitle:@"—"];t.lastItem.tag=-1;
        for(int i=0;i<motionTargetCount(here);i++){const int target=motionTargetAt(here,i);[t addItemWithTitle:@(motionTargetName(here,target))];t.lastItem.tag=target;}
        t.enabled=shown;g.enabled=shown;
        if(shown){const MotionLane& lane=motionData[size_t(motionSlot)].lanes[size_t(l)];[t selectItemWithTag:lane.target];g.state=lane.glide?NSControlStateValueOn:NSControlStateValueOff;g.enabled=lane.target>=0;}
    }
    if(shown){
        const Motion& mo=motionData[size_t(motionSlot)];
        if(motionName.currentEditor==nil)motionName.stringValue=@(motionNameData[size_t(motionSlot)].c_str());
        [motionLength selectItemAtIndex:mo.length-1];motionRow=std::clamp(motionRow,0,mo.length-1);
        int runs=0;for(NSArray* row in patternMotionList)for(NSNumber* n in row)runs+=n.intValue==motionSlot;
        motionNote.stringValue=runs?[NSString stringWithFormat:@"Runs on %d %@ (Project area)",runs,runs==1?@"track":@"tracks"]:@"No track runs it yet: Project › a track › Motion";
    }else motionNote.stringValue=@"+ New motion makes one for this instrument's engine.";
    const int rows=shown?motionData[size_t(motionSlot)].length:0;
    motionGrid.frame=NSMakeRect(0,MotionGridTop,720,rows*MotionRowHeight+6);
    // Its place on the Instrument page is the page's to set; only its height is Motion's.
    const CGFloat height=std::max(560.,MotionGridTop+rows*MotionRowHeight+20.);
    if(motionView.frame.size.height!=height){[motionView setFrameSize:NSMakeSize(720,height)];if(sectionHeads)[self layoutInstrumentPage];}
    [motionGrid setNeedsDisplay:YES];
}
-(void)motionMenuChanged:(id)sender {motionSlot=(int)motionMenu.selectedTag;motionRow=0;motionLane=0;[self syncMotionSection];}
-(void)newMotionHere:(id)sender {
    int m=0;while(m<Motions&&motionData[size_t(m)].used)m++;
    if(m==Motions){[self message:@"A project holds up to 32 motions."];return;}
    motionData[size_t(m)]=newMotion([self motionEngineHere]);motionNameData[size_t(m)].clear();[self sendMotion:m];
    motionSlot=m;motionRow=0;motionLane=0;[self markChanged];[self syncControls];[self syncMotionSection];[self.window makeFirstResponder:motionGrid];
    [self message:[NSString stringWithFormat:@"New motion M%02d. Pick what its lanes move, then write steps; a track runs it from the Project area.",m+1]];
}
// Gone: every track that ran it runs none; M steps that named it do nothing.
-(void)deleteMotionNow:(int)m {
    if(m<0||m>=Motions)return;
    for(int p=0;p<(int)patterns.size();p++)for(int t=0;t<Tracks;t++)if([self motionOfPattern:p track:t]==m)[self setMotion:-1 pattern:p track:t];
    motionData[size_t(m)]=Motion{};motionNameData[size_t(m)].clear();[self sendMotion:m];[self markChanged];[self syncControls];[self syncMotionSection];
}
-(void)deleteMotionHere:(id)sender {
    if(![self motionShown])return;const int m=motionSlot;
    if(!self.window){[self deleteMotionNow:m];return;}
    NSAlert* a=[NSAlert new];a.messageText=[NSString stringWithFormat:@"Delete %@?",[self motionTitle:m]];a.informativeText=@"Tracks that run it will run none. This can't be undone.";
    [a addButtonWithTitle:@"Delete"];[a addButtonWithTitle:@"Cancel"];
    [a beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r){if(r==NSAlertFirstButtonReturn){[self deleteMotionNow:m];[self message:@"Motion deleted."];}}];
}
-(void)motionNameChanged:(id)sender {
    if(![self motionShown])return;std::string n=[[motionName.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet] UTF8String];
    BOOL ok=n.size()<=size_t(MaxNameLength);for(unsigned char c:n)ok=ok&&c>=0x20&&c<=0x7e;
    if(!ok){[self message:@"Names are up to 16 letters, numbers and symbols."];return;}
    motionNameData[size_t(motionSlot)]=n;[self markChanged];[self syncControls];[self syncMotionSection];
}
-(void)motionLengthChanged:(id)sender {if(![self motionShown])return;motionData[size_t(motionSlot)].length=(int)motionLength.indexOfSelectedItem+1;[self sendMotionSettings:motionSlot];[self markChanged];[self syncMotionSection];}
-(void)motionTargetChanged:(NSPopUpButton*)sender {
    if(![self motionShown])return;Motion& mo=motionData[size_t(motionSlot)];MotionLane& lane=mo.lanes[size_t(sender.tag)];
    lane.target=(int)sender.selectedTag;
    for(int& v:lane.values)if(v!=MotionBlank)v=lane.target<0?MotionBlank:std::clamp(v,motionTargetMin(mo.engine,lane.target),motionTargetMax(mo.engine,lane.target));
    if(lane.target<0)lane.glide=false;
    [self sendMotionLane:motionSlot lane:(int)sender.tag];[self markChanged];[self syncMotionSection];
}
-(void)motionGlideChanged:(NSButton*)sender {
    if(![self motionShown])return;MotionLane& lane=motionData[size_t(motionSlot)].lanes[size_t(sender.tag)];
    lane.glide=sender.state==NSControlStateValueOn;[self sendMotionLane:motionSlot lane:(int)sender.tag];[self markChanged];
}
// One step's value (MotionBlank clears it).
-(void)setMotionStep:(int)s lane:(int)l value:(int)v {
    if(![self motionShown])return;Motion& mo=motionData[size_t(motionSlot)];MotionLane& lane=mo.lanes[size_t(l)];
    if(lane.target<0){[self message:@"Pick what this lane moves first, in the menu above it."];return;}
    if(v!=MotionBlank)v=std::clamp(v,motionTargetMin(mo.engine,lane.target),motionTargetMax(mo.engine,lane.target));
    if(lane.values[size_t(s)]==v)return;
    lane.values[size_t(s)]=v;engine.push({Command::MotionStepEdit,motionSlot,l,s,v});[self markChanged];[motionGrid setNeedsDisplay:YES];
}
-(void)drawMotionGrid:(NSRect)bounds {
    [color(.06,.08,.1)setFill];NSRectFill(bounds);
    if(![self motionShown])return;
    const Motion& mo=motionData[size_t(motionSlot)];const int playing=engine.playing?engine.row.load()%mo.length:-1;
    for(int s=0;s<mo.length;s++){
        const CGFloat y=3+s*MotionRowHeight;
        if(s%4==0){[color(.09,.12,.14)setFill];NSRectFill(NSMakeRect(0,y,bounds.size.width,MotionRowHeight));}
        text([NSString stringWithFormat:@"%@%02d",s==playing?@"▶":@" ",s+1],4,y+1,11,s==playing?accent():color(.5,.58,.64),true);
        for(int l=0;l<MotionLanes;l++){
            const MotionLane& lane=mo.lanes[size_t(l)];const CGFloat x=MotionGridLeft+l*MotionLaneWidth,w=MotionLaneWidth-8;
            if(lane.target<0)continue;
            const int v=lane.values[size_t(s)];
            if(v!=MotionBlank){const int lo=motionTargetMin(mo.engine,lane.target),hi=motionTargetMax(mo.engine,lane.target);
                [color(.2,.42,.3)setFill];NSRectFill(NSMakeRect(x,y+2,w*double(v-lo)/std::max(1,hi-lo),MotionRowHeight-4));}
            text(motionValueText(mo,l,v),x+4,y+1,11,v==MotionBlank?color(.35,.4,.45):ink(),true);
            if(s==motionRow&&l==motionLane){[(motionGrid.window.firstResponder==motionGrid?NSColor.systemOrangeColor:color(.5,.4,.2))setStroke];NSFrameRect(NSMakeRect(x-2,y,w+4,MotionRowHeight));}
        }
    }
}
-(void)motionPick:(NSPoint)p {
    if(![self motionShown])return;const Motion& mo=motionData[size_t(motionSlot)];
    motionRow=std::clamp(int((p.y-3)/MotionRowHeight),0,mo.length-1);motionLane=std::clamp(int((p.x-MotionGridLeft)/MotionLaneWidth),0,MotionLanes-1);motionEntry=nil;[motionGrid setNeedsDisplay:YES];
}
// Dragging across a lane draws its values: across is the value, down is the steps.
-(void)motionDraw:(NSPoint)p {
    if(![self motionShown])return;const Motion& mo=motionData[size_t(motionSlot)];const MotionLane& lane=mo.lanes[size_t(motionLane)];if(lane.target<0)return;
    const int s=std::clamp(int((p.y-3)/MotionRowHeight),0,mo.length-1);const CGFloat x=MotionGridLeft+motionLane*MotionLaneWidth,w=MotionLaneWidth-8;
    const int lo=motionTargetMin(mo.engine,lane.target),hi=motionTargetMax(mo.engine,lane.target);
    motionRow=s;[self setMotionStep:s lane:motionLane value:lo+int(std::lround(std::clamp((p.x-x)/w,0.,1.)*(hi-lo)))];
}
-(BOOL)motionKey:(NSEvent*)event {
    if(![self motionShown])return NO;
    const NSEventModifierFlags f=event.modifierFlags;if(f&NSEventModifierFlagCommand)return NO;
    const BOOL option=(f&NSEventModifierFlagOption)!=0,shift=(f&NSEventModifierFlagShift)!=0;
    Motion& mo=motionData[size_t(motionSlot)];const MotionLane& lane=mo.lanes[size_t(motionLane)];
    NSString* k=event.charactersIgnoringModifiers;
    switch(event.keyCode){
    case 126:case 125:
        if(option){if(lane.target<0)break;const int v=lane.values[size_t(motionRow)];const int big=motionTargetMax(mo.engine,lane.target)-motionTargetMin(mo.engine,lane.target)>20?10:1;
            [self setMotionStep:motionRow lane:motionLane value:(v==MotionBlank?[self motionStartValue:mo lane:motionLane step:motionRow]:v)+(event.keyCode==126?1:-1)*(shift?big:1)];}
        else motionRow=std::clamp(motionRow+(event.keyCode==125?1:-1),0,mo.length-1);
        motionEntry=nil;break;
    case 123:case 124:motionLane=std::clamp(motionLane+(event.keyCode==124?1:-1),0,MotionLanes-1);motionEntry=nil;break;
    case 36:case 76:if(lane.target>=0&&lane.values[size_t(motionRow)]==MotionBlank)[self setMotionStep:motionRow lane:motionLane value:[self motionStartValue:mo lane:motionLane step:motionRow]];motionRow=std::min(motionRow+1,mo.length-1);motionEntry=nil;break;
    case 51:case 117:[self setMotionStep:motionRow lane:motionLane value:MotionBlank];motionEntry=nil;break;
    default:
        if(k.length==1&&([k characterAtIndex:0]>='0'&&[k characterAtIndex:0]<='9'||([k isEqual:@"-"]&&!motionEntry.length))){
            motionEntry=[(motionEntry?:@"") stringByAppendingString:k];if(motionEntry.length>4)motionEntry=k;
            if(![motionEntry isEqual:@"-"])[self setMotionStep:motionRow lane:motionLane value:motionEntry.intValue];
            break;
        }
        if([k.lowercaseString isEqual:@"g"]&&lane.target>=0){mo.lanes[size_t(motionLane)].glide=!lane.glide;[self sendMotionLane:motionSlot lane:motionLane];[self markChanged];[self syncMotionSection];break;}
        return NO;
    }
    [motionGrid setNeedsDisplay:YES];return YES;
}
