// The handheld's Motion pages on the Instrument screen. MOTION opens the list of this engine's
// motions (and + New motion); one opens the editor: NAME and LENGTH, the four lanes' controls,
// then a value (or ---) a step.
//   arrows move · ⌥ with arrows changes · Return: NAME names it, a lane's head glides, a blank step
//   writes where the lane is · ⌫ clears (a lane head clears the lane) · X hears · Escape back
// In the list: ↑↓ choose · Return opens · ⌫ twice deletes.
-(std::vector<int>)motionsHere {std::vector<int> list;const int here=[self motionEngineHere];for(int m=0;m<Motions;m++)if(motionData[size_t(m)].used&&motionData[size_t(m)].engine==here)list.push_back(m);return list;}
-(NSString*)motionLabel:(int)m {if(m<0)return @"NONE";const std::string& n=motionNameData[size_t(m)];return n.empty()?[NSString stringWithFormat:@"M%02d",m+1]:[NSString stringWithFormat:@"M%02d %s",m+1,n.c_str()];}
static NSString* motionEngineTitle(int kind){return kind==MotionSamples?@"SAMPLE":[@(synthEngineName(kind)) uppercaseString];}
-(void)openMotionEditor:(int)m {motionEditing=m;mRow=-1;mCol=0;mTop=0;motionListOpen=NO;screenPage=3;[instrumentScreen setNeedsDisplay:YES];}
-(void)motionListPick {
    const auto list=[self motionsHere];const BOOL isNew=motionListItem==(int)list.size();
    if(isNew){int m=0;while(m<Motions&&motionData[size_t(m)].used)m++;if(m>=Motions){[self message:@"32 motions is the most"];return;}
        motionData[size_t(m)]=newMotion([self motionEngineHere]);motionNameData[size_t(m)].clear();[self sendMotion:m];[self markChanged];[self openMotionEditor:m];
        [self message:[NSString stringWithFormat:@"New motion M%02d: pick its controls, then write steps",m+1]];return;}
    [self openMotionEditor:list[size_t(motionListItem)]];
}
-(BOOL)motionListKey:(NSEvent*)event {
    const auto list=[self motionsHere];const int items=(int)list.size()+1;motionListItem=std::clamp(motionListItem,0,items-1);const unsigned short code=event.keyCode;
    if(code==126||code==125){motionListItem=std::clamp(motionListItem+(code==125?1:-1),0,items-1);motionDeleteArmed=-1;}
    else if(code==36||code==76)[self motionListPick];
    else if(code==51||code==117){if(motionListItem<(int)list.size()){const int m=list[size_t(motionListItem)];
        if(motionDeleteArmed!=m){motionDeleteArmed=m;[self message:[NSString stringWithFormat:@"⌫ again deletes %@",[self motionLabel:m]]];}
        else{motionDeleteArmed=-1;[self deleteMotionNow:m];[self markChanged];[self message:@"Motion deleted"];}}}
    else if([event.charactersIgnoringModifiers.lowercaseString isEqual:@"x"]){if(!event.isARepeat)engine.push({Command::Audition,selectedTrack,60,100,selectedInstrument});}
    [instrumentScreen setNeedsDisplay:YES];return YES;
}
// A lane's value before this step: the last one written, or the control as the instrument has it.
-(int)laneStart:(const Motion&)mo lane:(int)l step:(int)step {return [self motionStartValue:mo lane:l step:step];}
-(void)askMotionName {
    if(testMode||motionEditing<0)return;NSAlert* a=[NSAlert new];a.messageText=[NSString stringWithFormat:@"Name motion M%02d",motionEditing+1];
    NSTextField* f=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,240,24)];f.stringValue=@(motionNameData[size_t(motionEditing)].c_str());a.accessoryView=f;[a addButtonWithTitle:@"Name"];[a addButtonWithTitle:@"Cancel"];
    [a beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r){if(r!=NSAlertFirstButtonReturn)return;
        std::string n=[[f.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet] UTF8String];if(n.size()>12)n.resize(12);
        self->motionNameData[size_t(self->motionEditing)]=n;[self markChanged];[self->instrumentScreen setNeedsDisplay:YES];[self.window makeFirstResponder:self->instrumentScreen];}];
    dispatch_async(dispatch_get_main_queue(),^{[a.window makeFirstResponder:f];});
}
-(void)editMotionDx:(int)dx dy:(int)dy {
    Motion& mo=motionData[size_t(motionEditing)];
    if(mRow==-2){if(mCol==1){mo.length=std::clamp(mo.length+(dx?dx:-dy*4),1,MotionSteps);[self sendMotionSettings:motionEditing];[self markChanged];}return;}
    MotionLane& lane=mo.lanes[size_t(mCol)];
    if(mRow==-1){const int n=motionTargetCount(mo.engine);int at=-1;for(int i=0;i<n;i++)if(motionTargetAt(mo.engine,i)==lane.target)at=i;
        at=(at+1+(dx?dx:-dy)+n+1)%(n+1)-1;lane.target=at<0?-1:motionTargetAt(mo.engine,at);
        for(int& v:lane.values)if(v!=MotionBlank)v=lane.target<0?MotionBlank:std::clamp(v,motionTargetMin(mo.engine,lane.target),motionTargetMax(mo.engine,lane.target));
        [self sendMotionLane:motionEditing lane:mCol];[self markChanged];return;}
    if(lane.target<0){[self message:@"Pick a control for this lane first: ↑ to its head, then ⌥← →"];return;}
    int& v=lane.values[size_t(mRow)];const int low=motionTargetMin(mo.engine,lane.target),high=motionTargetMax(mo.engine,lane.target);
    if(v==MotionBlank)v=[self laneStart:mo lane:mCol step:mRow];v=std::clamp(v+(dx?dx:-dy*(high-low>20?10:1)),low,high);
    engine.push({Command::MotionStepEdit,motionEditing,mCol,mRow,v});[self markChanged];
}
-(BOOL)motionPageKey:(NSEvent*)event {
    Motion& mo=motionData[size_t(motionEditing)];if(!mo.used){screenPage=0;[instrumentScreen setNeedsDisplay:YES];return YES;}
    const BOOL option=(event.modifierFlags&NSEventModifierFlagOption)!=0;const unsigned short code=event.keyCode;const int dx=code==123?-1:code==124?1:0,dy=code==126?-1:code==125?1:0;
    NSString* k=event.charactersIgnoringModifiers.lowercaseString;
    if(dx||dy){
        if(option)[self editMotionDx:dx dy:dy];
        else if(dy){mRow=std::clamp(mRow+dy,-2,mo.length-1);if(mRow==-2)mCol=std::min(mCol,1);}
        else{const int cols=mRow==-2?2:MotionLanes;mCol=(mCol+dx+cols)%cols;}
        [instrumentScreen setNeedsDisplay:YES];return YES;
    }
    if(code==36||code==76){
        if(mRow==-2&&mCol==0)[self askMotionName];
        else if(mRow==-1){MotionLane& lane=mo.lanes[size_t(mCol)];if(lane.target<0)[self message:@"Pick a control for this lane first: ⌥← →"];else{lane.glide=!lane.glide;[self sendMotionLane:motionEditing lane:mCol];[self markChanged];[self message:lane.glide?@"Glide: it slides into each value":@"Glide off: it jumps at each step"];}}
        else if(mRow>=0){MotionLane& lane=mo.lanes[size_t(mCol)];if(lane.target<0)[self message:@"Pick a control for this lane first: ↑ to its head, then ⌥← →"];
            else if(lane.values[size_t(mRow)]==MotionBlank){lane.values[size_t(mRow)]=[self laneStart:mo lane:mCol step:mRow];engine.push({Command::MotionStepEdit,motionEditing,mCol,mRow,lane.values[size_t(mRow)]});[self markChanged];}}
        [instrumentScreen setNeedsDisplay:YES];return YES;
    }
    if(code==51||code==117){
        if(mRow==-1){mo.lanes[size_t(mCol)]=MotionLane{};[self sendMotionLane:motionEditing lane:mCol];[self message:@"Lane cleared"];}
        else if(mRow>=0){mo.lanes[size_t(mCol)].values[size_t(mRow)]=MotionBlank;engine.push({Command::MotionStepEdit,motionEditing,mCol,mRow,MotionBlank});}
        [self markChanged];[instrumentScreen setNeedsDisplay:YES];return YES;
    }
    if([k isEqual:@"x"]){if(!event.isARepeat)engine.push({Command::Audition,selectedTrack,60,100,selectedInstrument});return YES;}
    const int note=[self keyNote:k];
    if(note>=0){if(!event.isARepeat){engine.push({Command::On,selectedTrack,note,100,selectedInstrument});screenHeld[code]=note;}return YES;}
    return NO;
}
static CGFloat motionLaneX(int l){return 16+4*CellWidth+l*14*CellWidth;}
-(void)motionPageClick:(NSPoint)p count:(NSInteger)count {
    const Motion& mo=motionData[size_t(motionEditing)];const CGFloat y0=ScreenTop+ScreenRow+8,gy=y0+ScreenRow+10;
    if(p.y<gy){mRow=-2;mCol=p.x<16+20*CellWidth?0:1;if(count>1&&mCol==0)[self askMotionName];}
    else{int l=0;for(int k=0;k<MotionLanes;k++)if(p.x>=motionLaneX(k)-4)l=k;mCol=l;
        if(p.y<gy+ScreenRow)mRow=-1;else{const int r=int((p.y-(gy+ScreenRow+4))/(ScreenRow-1))+mTop;if(r>=0&&r<mo.length)mRow=r;}}
    [instrumentScreen setNeedsDisplay:YES];
}
-(void)drawMotionList:(NSRect)b {
    const auto list=[self motionsHere];const int items=(int)list.size()+1,shown=std::min(items,12);motionListItem=std::clamp(motionListItem,0,items-1);
    const int topItem=std::clamp(motionListItem-shown+1,0,std::max(0,items-shown));
    const NSRect box=NSMakeRect(ScreenListW+30,ScreenTop+ScreenRow,560,70+shown*30+10);
    [color(.03,.04,.05) setFill];NSRectFill(NSInsetRect(box,-2,-2));[color(.09,.12,.14) setFill];NSRectFill(box);[accent() setStroke];NSFrameRect(box);
    const CGFloat x=box.origin.x,y=box.origin.y;NSColor* dark=color(.05,.08,.08);
    text([NSString stringWithFormat:@"%02d · %@",selectedInstrument+1,names[selectedInstrument]],x+16,y+12,13,accent(),true);
    NSString* kind=motionEngineTitle([self motionEngineHere]);text([NSString stringWithFormat:@"%@ MOTIONS: ANY %@ CAN USE THEM",kind,kind],x+16,y+36,12,dimInk(),true);
    for(int i=0;i<shown;i++){
        const int item=topItem+i;const CGFloat ry=y+64+i*30;const BOOL cur=item==motionListItem;
        if(cur){[(motionDeleteArmed>=0&&item<(int)list.size()&&list[size_t(item)]==motionDeleteArmed?color(.79,.34,.29):accent()) setFill];NSRectFill(NSMakeRect(x+8,ry-2,box.size.width-16,26));}
        if(item==(int)list.size()){text(@"+ New motion",x+16,ry+3,13,cur?dark:accent(),true);continue;}
        const int m=list[size_t(item)];const Motion& mo=motionData[size_t(m)];NSMutableArray* lanes=[NSMutableArray array];
        for(const auto& lane:mo.lanes)if(lane.target>=0)[lanes addObject:@(motionTargetName(mo.engine,lane.target))];
        text([self motionLabel:m],x+16,ry+3,13,cur?dark:ink(),true);
        text([NSString stringWithFormat:@"%d · %@",mo.length,lanes.count?[lanes componentsJoinedByString:@", "]:@"no controls"],x+16+21*CellWidth,ry+3,12,cur?dark:faintInk(),true);
    }
    [self setBarInfo:@"Return opens one · ⌫ twice deletes it" hints:@[@"↑↓",@"choose",@"Return",@"open",@"⌫ ⌫",@"delete",@"X",@"hear",@"Escape",@"close"]];
}
-(void)drawMotionPage:(NSRect)b {
    [color(.045,.06,.075) setFill];NSRectFill(b);
    const Motion& mo=motionData[size_t(motionEditing)];mRow=std::min(mRow,mo.length-1);NSColor* dark=color(.05,.08,.08);NSColor* gold=color(.95,.76,.48);
    text([NSString stringWithFormat:@"%@ · %@ MOTION",[self motionLabel:motionEditing],motionEngineTitle(mo.engine)],16,ScreenTop+3,14,accent(),true);
    const std::string& nm=motionNameData[size_t(motionEditing)];
    NSString* settings[]={[NSString stringWithFormat:@"NAME %@",nm.empty()?@"-":@(nm.c_str())],[NSString stringWithFormat:@"LENGTH %02d",mo.length]};
    CGFloat x=16;const CGFloat y0=ScreenTop+ScreenRow+8;
    for(int c=0;c<2;c++){const BOOL cur=mRow==-2&&mCol==c;if(cur){[accent() setFill];NSRectFill(NSMakeRect(x-3,y0,settings[c].length*CellWidth+6,ScreenRow));}text(settings[c],x,y0+3,13,cur?dark:ink(),true);x+=(settings[c].length+3)*CellWidth;}
    const CGFloat gy=y0+ScreenRow+10;text(@"STP",16,gy+3,13,faintInk(),true);
    for(int l=0;l<MotionLanes;l++){const MotionLane& lane=mo.lanes[size_t(l)];NSString* head=lane.target<0?@"-":[NSString stringWithFormat:@"%@%@",@(motionTargetName(mo.engine,lane.target)),lane.glide?@"~":@""];if(head.length>13)head=[head substringToIndex:13];
        const BOOL cur=mRow==-1&&mCol==l;if(cur){[accent() setFill];NSRectFill(NSMakeRect(motionLaneX(l)-3,gy,head.length*CellWidth+6,ScreenRow));}text(head,motionLaneX(l),gy+3,13,cur?dark:lane.target<0?faintInk():gold,true);}
    const int rows=std::max(4,int((b.size.height-gy-ScreenRow*2)/(ScreenRow-1)));
    if(mRow>=0)mTop=std::clamp(mTop,std::max(0,mRow-rows+1),mRow);else mTop=0;mTop=std::clamp(mTop,0,std::max(0,mo.length-rows));
    const int playing=engine.playing?engine.row.load()%mo.length:-1;
    for(int i=0;i<rows&&mTop+i<mo.length;i++){
        const int st=mTop+i;const CGFloat y=gy+ScreenRow+4+i*(ScreenRow-1);
        text([NSString stringWithFormat:@"%@%02d",st==playing?@"▸":@" ",st+1],16,y+3,13,st==playing?accent():st%4==0?color(.75,.78,.82):dimInk(),true);
        for(int l=0;l<MotionLanes;l++){const MotionLane& lane=mo.lanes[size_t(l)];const int v=lane.values[size_t(st)];NSString* t=lane.target<0?@"":v==MotionBlank?@"---":motionValueText(mo,l,v);
            const BOOL cur=st==mRow&&l==mCol;if(cur){[accent() setFill];NSRectFill(NSMakeRect(motionLaneX(l)-3,y,std::max<NSUInteger>(t.length,1)*CellWidth+6,ScreenRow-2));}
            text(t,motionLaneX(l),y+3,13,cur?dark:v==MotionBlank?faintInk():ink(),true);}
    }
    NSString* help;
    if(mRow==-2)help=mCol==0?@"Return names it":@"How many steps before it loops · ⌥↑↓ by 4";
    else if(mRow==-1){const MotionLane& lane=mo.lanes[size_t(mCol)];help=lane.target<0?@"⌥← → picks what this lane moves":[NSString stringWithFormat:@"%s%@ · Return glide on / off · ⌥← → another",motionTargetName(mo.engine,lane.target),lane.glide?@" · glides":@" · jumps"];}
    else{const MotionLane& lane=mo.lanes[size_t(mCol)];help=lane.target<0?@"Pick this lane's control first, at the top":lane.values[size_t(mRow)]==MotionBlank?@"Blank: no change · Return writes one":@"⌥← → by 1, ⌥↑↓ by 10 · ⌫ blanks it";}
    [self setBarInfo:help hints:@[@"⌥ arrows",@"change",@"Return",mRow==-1?@"glide":mRow==-2?@"name":@"write",@"⌫",@"clear",@"X",@"hear",@"Escape",@"back"]];
}
