// The Project area as on the handheld: the project's strip (tempo, swing, master, the length new
// patterns start at), then PATTERNS › a pattern › a track, one level at a time.
//   ↑↓ choose (↑ from the top: the strip) · Return goes in (or does: name, copy, clear) · Escape out
//   ⌥ with arrows changes (a pattern's length; a track's columns, motion, effects) · X edits it in Pattern
//   on the strip: ← → picks, ⌥ with arrows changes · Space plays
enum ProjStrip { STempo, SSwing, SMaster, SNewLength, StripItems };
enum PatternRow { PRName, PRLength, PRTracks };
enum TrackRow { TRName, TRColumns, TRMotion, TRFx1, TRFx2, TRCopy, TRClear, TrackRows };
-(int)projListRows {return (int)patterns.size()+((int)patterns.size()<MaxPatterns?1:0);}
-(int)songUses:(int)p {int n=0;for(NSNumber* e in songOrder)n+=e.intValue==p;return n;}
-(int)mainInstrumentIn:(int)p track:(int)t {
    std::array<int,Instruments> n{};const PatternData& data=p==selectedPattern?cells:patterns[size_t(p)];
    for(int r=0;r<patternLengths[size_t(p)];r++)for(const auto& c:data[size_t(r)][size_t(t)])if(c.note>=0&&c.instrument>=0)n[size_t(c.instrument)]++;
    const auto most=std::max_element(n.begin(),n.end());return *most?int(most-n.begin()):-1;
}
-(NSString*)patternTag:(int)p {NSString* n=p<(int)patternNames.count?patternNames[(NSUInteger)p]:@"";return n;}
-(void)changeStrip:(int)dx dy:(int)dy {
    switch(projStripItem){
    case STempo:tempo.integerValue=std::clamp((int)tempo.integerValue+(dx?dx:-dy*10),40,240);[self tempo:tempo];break;
    case SSwing:swingControl.integerValue=std::clamp((int)swingControl.integerValue+(dx?dx:-dy*5),50,75);[self swingChanged:swingControl];break;
    case SMaster:[self setMaster:(int)volume.integerValue+(dx?dx:-dy*5)];break;
    case SNewLength:{int& n=newPatternLength;if(dx)n=std::clamp(n+dx,1,Rows);else{static const int usual[]={8,16,32,48,64};if(dy<0){for(int u:usual)if(u>n){n=u;break;}}else{for(int i=4;i>=0;i--)if(usual[i]<n){n=usual[i];break;}}}
        n=std::min(n,Rows);[self markChanged];[self syncControls];break;}
    }
}
-(void)changeLengthOf:(int)p dx:(int)dx dy:(int)dy {
    int len=patternLengths[size_t(p)];len=std::clamp(dx?len+dx:(dy<0?(len/16+1)*16:((len-1)/16)*16),1,Rows);
    if(p==selectedPattern){[self setPatternLength:len];return;}
    patternLengths[size_t(p)]=len;engine.push({Command::PatternLength,p,len});[self markChanged];[self syncControls];
}
-(void)changeTrackFx:(int)t slot:(int)k dx:(int)dx dy:(int)dy {
    TrackFxSlot& f=trackEffects[size_t(t)][size_t(k)];if(f.type==TFOff)projFxField=0;
    if(projFxField==0){const int step=dx?dx:-dy;f=trackFxDefaults((f.type+step+TrackFxTypes)%TrackFxTypes);}
    else{const int n=projFxField-1,max=trackFxMax(f.type,n);int& v=n==0?f.a:n==1?f.b:f.c;v=std::clamp(v+(dx?dx:-dy*(max>10?10:1)),0,max);}
    [self sendTrackFx:t slot:k];[self markChanged];[self syncControls];
}
-(void)editFromProject {
    if(projLevel==0){if(projListRow<(int)patterns.size())[self selectPattern:projListRow];}
    else if(projLevel==1&&projPatRow>=PRTracks){selectedTrack=projPatRow-PRTracks;selectedNoteColumn=0;}
    [self chooseTab:TabPattern];[self syncControls];
}
-(BOOL)projectScreenKey:(NSEvent*)event {
    const NSEventModifierFlags flags=event.modifierFlags;if(flags&NSEventModifierFlagCommand)return NO;
    const BOOL option=(flags&NSEventModifierFlagOption)!=0;const unsigned short code=event.keyCode;
    const int dx=code==123?-1:code==124?1:0,dy=code==126?-1:code==125?1:0;NSString* k=event.charactersIgnoringModifiers.lowercaseString;
    const BOOL enter=code==36||code==76;
    if(!enter)projClearArmed=NO;
    if([k isEqual:@"x"]){[self editFromProject];return YES;}
    if([k isEqual:@" "]){if(engine.playing)[self stop:nil];else [self play:nil];[self.window makeFirstResponder:projectScreen];return YES;}
    if(projOnStrip){
        if(option&&(dx||dy))[self changeStrip:dx dy:dy];else if(dx)projStripItem=std::clamp(projStripItem+dx,0,StripItems-1);else if(dy>0)projOnStrip=NO;
        [projectScreen setNeedsDisplay:YES];return YES;
    }
    if(projLevel==0){
        projListRow=std::clamp(projListRow,0,[self projListRows]-1);const BOOL onNew=projListRow>=(int)patterns.size();
        if(dx||dy){if(option){if(!onNew)[self changeLengthOf:projListRow dx:dx dy:dy];}else if(dy<0&&projListRow==0)projOnStrip=YES;else if(dy)projListRow=std::clamp(projListRow+dy,0,[self projListRows]-1);}
        else if(enter){if(onNew){const int keep=selectedPattern;[self newPattern:nil];projListRow=(int)patterns.size()-1;[self selectPattern:keep];[self message:[NSString stringWithFormat:@"Pattern %02d: %d steps · Return then NAME names it",projListRow+1,newPatternLength]];}
            else{[self selectPattern:projListRow];projLevel=1;projPatRow=PRTracks;projPatTop=0;}}
        else if([k isEqual:@"c"]&&!onNew){[self selectPattern:projListRow];[self showCopy:nil];}
        else return NO;
        [projectScreen setNeedsDisplay:YES];return YES;
    }
    if(projLevel==1){
        const int rows=PRTracks+Tracks;
        if(dx||dy){if(option){if(projPatRow==PRLength)[self changeLengthOf:selectedPattern dx:dx dy:dy];}else if(dy<0&&projPatRow==0)projOnStrip=YES;else if(dy)projPatRow=std::clamp(projPatRow+dy,0,rows-1);}
        else if(enter){if(projPatRow==PRName)[self askName:NO];else if(projPatRow>=PRTracks){selectedTrack=projPatRow-PRTracks;selectedNoteColumn=0;projLevel=2;projTrackRow=TRName;[self syncControls];}}
        else return NO;
        [projectScreen setNeedsDisplay:YES];return YES;
    }
    const int t=selectedTrack;const BOOL onFx=projTrackRow==TRFx1||projTrackRow==TRFx2;
    if(dx||dy){
        if(option){
            if(projTrackRow==TRColumns){if((dx?dx:-dy)>0)[self addColumn:nil];else [self removeColumn:nil];[self.window makeFirstResponder:projectScreen];}
            else if(projTrackRow==TRMotion){std::vector<int> options{-1};for(int m=0;m<Motions;m++)if(motionData[size_t(m)].used)options.push_back(m);
                const int setting=[self motionOfPattern:selectedPattern track:t];int at=0;for(size_t i=0;i<options.size();i++)if(options[i]==setting)at=int(i);
                [self setMotion:options[size_t((at+(dx?dx:-dy)+int(options.size()))%int(options.size()))] pattern:selectedPattern track:t];}
            else if(onFx)[self changeTrackFx:t slot:projTrackRow-TRFx1 dx:dx dy:dy];
        }
        else if(dy<0&&projTrackRow==0)projOnStrip=YES;
        else if(dy){projTrackRow=std::clamp(projTrackRow+dy,0,TrackRows-1);if((projTrackRow==TRFx1||projTrackRow==TRFx2)&&trackEffects[size_t(t)][size_t(projTrackRow-TRFx1)].type==TFOff)projFxField=0;}
        else if(onFx){const TrackFxSlot& f=trackEffects[size_t(t)][size_t(projTrackRow-TRFx1)];projFxField=std::clamp(projFxField+dx,0,f.type==TFOff?0:3);}
        [projectScreen setNeedsDisplay:YES];return YES;
    }
    if((code==51||code==117)&&onFx){trackEffects[size_t(t)][size_t(projTrackRow-TRFx1)]={};[self sendTrackFx:t slot:projTrackRow-TRFx1];projFxField=0;[self markChanged];[self syncControls];[projectScreen setNeedsDisplay:YES];return YES;}
    if(!enter)return NO;
    switch(projTrackRow){
    case TRName:[self askName:YES];break;
    case TRMotion:{const int m=[self motionOfPattern:selectedPattern track:t];if(m<0)[self message:@"No motion: ⌥← → picks one"];
        else{const int keep=selectedInstrument;(void)keep;[self chooseTab:TabInstrument];[self openMotionEditor:m];}break;}
    case TRCopy:[self showCopy:nil];break;
    case TRClear:if(!projClearArmed){projClearArmed=YES;[self message:[NSString stringWithFormat:@"Return again clears track %02d in pattern %02d",t+1,selectedPattern+1]];}else{projClearArmed=NO;[self clear:nil];[self.window makeFirstResponder:projectScreen];}break;
    default:break;
    }
    [projectScreen setNeedsDisplay:YES];return YES;
}
// Escape: out a level (then, from the patterns, to Pattern).
-(BOOL)projectEscape {if(projOnStrip){projOnStrip=NO;}else if(projLevel>0){projLevel--;if(projLevel==0)projListRow=selectedPattern;}else return NO;[projectScreen setNeedsDisplay:YES];return YES;}
-(void)projectScreenClick:(NSPoint)p count:(NSInteger)count {
    const CGFloat sy=ScreenTop+ScreenRow+6,ty=sy+ScreenRow+10,ly=ty+ScreenRow+6;
    if(p.y>=sy&&p.y<sy+ScreenRow){projOnStrip=YES;CGFloat x=8;for(int i=0;i<StripItems;i++){const CGFloat w=([self stripText:i].length+3)*CellWidth;if(p.x>=x&&p.x<x+w)projStripItem=i;x+=w;}}
    else if(p.y>=ty&&p.y<ty+ScreenRow){[self projectEscape];}
    else if(p.y>=ly){projOnStrip=NO;const int r=int((p.y-ly)/ScreenRow);
        if(projLevel==0){const int row=projListTop+r;if(row<[self projListRows]){projListRow=row;if(count>1){NSEvent* e=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:36];[self projectScreenKey:e];}}}
        else if(projLevel==1){const int row=projPatTop+r;if(row<PRTracks+Tracks){projPatRow=row;if(count>1){NSEvent* e=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:@"\r" charactersIgnoringModifiers:@"\r" isARepeat:NO keyCode:36];[self projectScreenKey:e];}}}
        else{CGFloat y=ly;for(int row=0;row<TrackRows;row++){const CGFloat h=row==TRFx1||row==TRFx2?2*ScreenRow+4:ScreenRow+4;if(p.y>=y-2&&p.y<y-2+h){projTrackRow=row;break;}y+=h;}}}
    [projectScreen setNeedsDisplay:YES];
}
-(NSString*)stripText:(int)i {
    switch(i){case STempo:return [NSString stringWithFormat:@"%ld BPM",(long)tempo.integerValue];case SSwing:return swingControl.integerValue==50?@"SWING OFF":[NSString stringWithFormat:@"SWING %ld%%",(long)swingControl.integerValue];
    case SMaster:return [NSString stringWithFormat:@"MASTER %ld%%",(long)volume.integerValue];default:return [NSString stringWithFormat:@"NEW %d STEPS",newPatternLength];}
}
-(void)drawProjectScreen:(NSRect)b {
    [color(.045,.06,.075) setFill];NSRectFill(b);NSColor* dark=color(.05,.08,.08);NSColor* gold=color(.95,.76,.48);NSColor* blue=color(.56,.72,1);NSColor* soft=color(.75,.78,.82);
    text(projectURL?projectURL.lastPathComponent.stringByDeletingPathExtension:@"New project",8,ScreenTop+3,14,accent(),true);
    text(@"File menu: save, open, export",8+30*CellWidth,ScreenTop+3,13,faintInk(),true);
    CGFloat x=8;const CGFloat sy=ScreenTop+ScreenRow+6;
    for(int i=0;i<StripItems;i++){NSString* s=[self stripText:i];const BOOL cur=projOnStrip&&projStripItem==i;
        if(cur){[accent() setFill];NSRectFill(NSMakeRect(x,sy,(s.length+2)*CellWidth,ScreenRow));}text(s,x+CellWidth,sy+3,13,cur?dark:ink(),true);x+=(s.length+3)*CellWidth;}
    [color(.14,.18,.2) setFill];NSRectFill(NSMakeRect(0,sy+ScreenRow+4,b.size.width,1));
    const CGFloat ty=sy+ScreenRow+10;
    NSString* crumb=@"PATTERNS";
    if(projLevel>=1)crumb=[crumb stringByAppendingFormat:@" › %02d%@",selectedPattern+1,[self patternTag:selectedPattern].length?[@" " stringByAppendingString:[self patternTag:selectedPattern]]:@""];
    if(projLevel>=2)crumb=[crumb stringByAppendingFormat:@" › TRACK %02d%@",selectedTrack+1,[trackNames[(NSUInteger)selectedTrack] length]?[@" " stringByAppendingString:trackNames[(NSUInteger)selectedTrack]]:@""];
    [accent() setFill];NSRectFill(NSMakeRect(8,ty,(crumb.length+2)*CellWidth,ScreenRow));text(crumb,8+CellWidth,ty+3,13,dark,true);
    const CGFloat ly=ty+ScreenRow+6;const int rows=std::max(4,int((b.size.height-ly-ScreenRow)/ScreenRow));
    NSString* help=@"";NSArray* hints=@[];
    if(projLevel==0){
        projListRow=std::clamp(projListRow,0,[self projListRows]-1);projListTop=std::clamp(projListTop,std::max(0,projListRow-rows+1),projListRow);
        for(int i=0;i<rows&&projListTop+i<[self projListRows];i++){
            const int r=projListTop+i;const CGFloat y=ly+i*ScreenRow;const BOOL cur=!projOnStrip&&r==projListRow;
            if(cur){[selectFill() setFill];NSRectFill(NSMakeRect(0,y,b.size.width,ScreenRow));}
            if(r>=(int)patterns.size()){text([NSString stringWithFormat:@"+ NEW PATTERN (%d STEPS)",newPatternLength],8+3*CellWidth,y+3,13,cur?accent():faintInk(),true);if(cur)help=@"Return adds a pattern at the NEW length above";continue;}
            NSString* nm=[self patternTag:r];const int len=patternLengths[size_t(r)],uses=[self songUses:r];
            text([NSString stringWithFormat:@"%02d",r+1],8,y+3,13,r==selectedPattern?accent():cur?ink():faintInk(),true);
            text(nm.length?nm:@"-",8+3*CellWidth,y+3,13,!nm.length?faintInk():cur?accent():gold,true);
            text([NSString stringWithFormat:@"%02d%@",len,len%16==0?[NSString stringWithFormat:@" · %dB",len/16]:@""],8+20*CellWidth,y+3,13,cur?soft:dimInk(),true);
            const auto used=[self tracksUsed:r];for(int t=0;t<Tracks;t++){[(used[size_t(t)]?(cur?accent():blue):color(.16,.2,.24)) setFill];NSRectFill(NSMakeRect(8+29*CellWidth+t*14,y+6,11,10));}
            text(uses?[NSString stringWithFormat:@"x%d",uses]:@"--",8+29*CellWidth+Tracks*14+12,y+3,13,uses?soft:faintInk(),true);
            if(cur)help=@"Return goes in · ⌥← → length (⌥↑↓ a bar) · C copies · X edits";
        }
        hints=@[@"Return",@"go in",@"X",@"edit",@"⌥← →",@"length",@"C",@"copy",@"Space",@"play"];
    }else if(projLevel==1){
        const int all=PRTracks+Tracks;projPatRow=std::clamp(projPatRow,0,all-1);projPatTop=std::clamp(projPatTop,std::max(0,projPatRow-rows+1),projPatRow);
        for(int i=0;i<rows&&projPatTop+i<all;i++){
            const int r=projPatTop+i;const CGFloat y=ly+i*ScreenRow;const BOOL cur=!projOnStrip&&r==projPatRow;
            if(cur){[selectFill() setFill];NSRectFill(NSMakeRect(0,y,b.size.width,ScreenRow));}
            if(r==PRName){text(@"NAME",8,y+3,13,cur?ink():dimInk(),true);NSString* nm=[self patternTag:selectedPattern];text(nm.length?nm:@"-",8+9*CellWidth,y+3,13,cur?accent():gold,true);if(cur)help=@"Return names this pattern";}
            else if(r==PRLength){const int len=patternLengths[size_t(selectedPattern)];text(@"LENGTH",8,y+3,13,cur?ink():dimInk(),true);
                text([NSString stringWithFormat:@"%d STEPS%@",len,len%16==0?[NSString stringWithFormat:@" · %d %@",len/16,len==16?@"BAR":@"BARS"]:@""],8+9*CellWidth,y+3,13,cur?ink():soft,true);if(cur)help=@"⌥← → by a step · ⌥↑↓ by a bar";}
            else{const int t=r-PRTracks,notes=[self notesInPattern:selectedPattern track:t],mi=[self mainInstrumentIn:selectedPattern track:t];NSString* tn=trackNames[(NSUInteger)t];
                text([NSString stringWithFormat:@"%02d",t+1],8,y+3,13,cur?ink():faintInk(),true);text(tn.length?tn:@"-",8+3*CellWidth,y+3,13,!tn.length?faintInk():cur?accent():gold,true);
                text(notes?[NSString stringWithFormat:@"%d %@",notes,notes==1?@"NOTE":@"NOTES"]:@"empty",8+20*CellWidth,y+3,13,notes?(cur?soft:dimInk()):faintInk(),true);
                if(mi>=0)text([NSString stringWithFormat:@"%02d %@",mi+1,names[(NSUInteger)mi]],8+30*CellWidth,y+3,13,cur?ink():soft,true);
                if(cur)help=[NSString stringWithFormat:@"Return goes into track %02d · X edits it",t+1];}
        }
        hints=@[@"Return",@"go in",@"X",@"edit",@"Escape",@"back",@"Space",@"play"];
    }else{
        const int t=selectedTrack;NSString* tn=trackNames[(NSUInteger)t];const int notes=[self notesInPattern:selectedPattern track:t],mi=[self mainInstrumentIn:selectedPattern track:t];
        static NSString* const labels[]={@"NAME",@"NOTE COLUMNS",@"MOTION",@"FX 1",@"FX 2",@"COPY",@"CLEAR"};CGFloat y=ly;
        for(int r=0;r<TrackRows;r++){
            const BOOL cur=!projOnStrip&&r==projTrackRow,fx=r==TRFx1||r==TRFx2;const CGFloat h=fx?2*ScreenRow+4:ScreenRow+4;
            if(cur){[selectFill() setFill];NSRectFill(NSMakeRect(0,y-2,b.size.width,h));}
            text(labels[r],8,y+3,13,cur?ink():dimInk(),true);const CGFloat vx=8+14*CellWidth;
            if(fx){const TrackFxSlot& f=trackEffects[size_t(t)][size_t(r-TRFx1)];NSString* type=@(trackFxName(f.type));
                if(cur&&projFxField==0){[accent() setFill];NSRectFill(NSMakeRect(vx-CellWidth,y,(type.length+2)*CellWidth,ScreenRow));text(type,vx,y+3,13,dark,true);}else text(type,vx,y+3,13,f.type?gold:faintInk(),true);
                if(f.type){CGFloat px=vx;for(int k=0;k<3;k++){const int v=k==0?f.a:k==1?f.b:f.c;NSString* part=[NSString stringWithFormat:@"%s %s",trackFxParam(f.type,k),trackFxValue(f.type,k,v).c_str()];
                    if(cur&&projFxField==k+1){[accent() setFill];NSRectFill(NSMakeRect(px-4,y+ScreenRow,part.length*CellWidth+8,ScreenRow));text(part,px,y+ScreenRow+3,13,dark,true);}else text(part,px,y+ScreenRow+3,13,cur?ink():soft,true);
                    px+=(part.length+2)*CellWidth;}}}
            else{const int tm=[self motionOfPattern:selectedPattern track:t];
                NSString* value=r==TRName?(tn.length?tn:@"-"):r==TRColumns?@(columnCounts[size_t(t)]).stringValue:r==TRMotion?(tm<0?@"NONE":[self motionTitle:tm]):r==TRCopy?@"…":projClearArmed?@"RETURN AGAIN":@"…";
                text(value,vx,y+3,13,r==TRClear&&projClearArmed?color(.79,.34,.29):r==TRName&&tn.length?gold:cur?ink():soft,true);}
            y+=h;
        }
        text([NSString stringWithFormat:@"IN PATTERN %02d: %@%@",selectedPattern+1,notes?[NSString stringWithFormat:@"%d %@",notes,notes==1?@"note":@"notes"]:@"no notes",mi>=0?[NSString stringWithFormat:@", mostly %02d %@",mi+1,names[(NSUInteger)mi]]:@""],8,y+9,13,soft,false);
        text(@"Name, columns, effects: the same in every pattern.",8,y+9+ScreenRow+2,13,faintInk(),false);
        static NSString* const trackHelp[]={@"Return names this track (in every pattern)",@"⌥← → adds or takes off a note column",@"Runs from step 1, this pattern · ⌥← → picks · Return edits",@"",@"",@"Return opens Copy, from this track",@"Return twice clears this track in this pattern"};
        help=trackHelp[std::clamp(projTrackRow,0,TrackRows-1)];const BOOL onFx=projTrackRow==TRFx1||projTrackRow==TRFx2;
        if(onFx&&trackEffects[size_t(t)][size_t(projTrackRow-TRFx1)].type==TFOff)projFxField=0;
        if(onFx)help=projFxField==0?@"⌥← → picks the effect · ← → its settings · ⌫ off":@"⌥← → by 1, ⌥↑↓ by 10 · ← → the next setting";
        hints=onFx?@[@"← →",@"part",@"⌥← →",@"change",@"⌫",@"off",@"X",@"edit",@"Escape",@"back"]:@[@"Return",@"do it",@"⌥← →",@"change",@"X",@"edit",@"Escape",@"back"];
    }
    if(projOnStrip){static NSString* const stripHelp[]={@"Tempo · ⌥← → by 1, ⌥↑↓ by 10",@"Delays every other step: off is straight, 66% a triplet feel",@"The whole mix · ⌥↑↓ by 5",@"Where new patterns start · ⌥↑↓ 8, 16, 32, 48, 64"};
        help=stripHelp[projStripItem];hints=@[@"← →",@"choose",@"⌥ arrows",@"change",@"↓",@"back down",@"Space",@"play"];}
    [self setBarInfo:help hints:hints];
}
