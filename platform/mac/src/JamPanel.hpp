// TrackerView's Jam area, as on the handheld: every track plays its own pattern as a clip,
// launched on the beat or bar. The grid has the tracks across and the patterns down; a cell is
// that track's part in that pattern. Live effects are held keys: Z low-pass, X high-pass,
// C tape stop, V reverb throw, B repeat, on the tracks marked for them (L).
static constexpr int JamQuantiseSteps[]={0,4,16,32,64,128};
static NSString* const JamQuantiseNames[]={@"Now",@"1 beat",@"1 bar",@"2 bars",@"4 bars",@"8 bars"};
-(int)jamQuantiseSteps {return JamQuantiseSteps[std::clamp(jamQuantise,0,5)];}
-(void)jamLaunchTrack:(int)track pattern:(int)pattern steps:(int)steps {
    patterns[selectedPattern]=cells;   // what's being edited plays as it is
    engine.push({Command::JamLaunch,track,pattern,steps});
}
-(NSView*)buildJamTab {
    const CGFloat width=std::max(1000.,tabHost.bounds.size.width);
    const CGFloat height=tabHost.bounds.size.height;
    NSView* v=[[NSView alloc]initWithFrame:NSMakeRect(0,0,width,605)];v.autoresizingMask=NSViewWidthSizable|NSViewMinYMargin;
    auto label=[&](NSString* s,NSRect f){NSTextField* l=[NSTextField labelWithString:s];l.frame=f;l.textColor=ink();l.font=[NSFont monospacedSystemFontOfSize:13 weight:NSFontWeightMedium];[v addSubview:l];return l;};
    auto button=[&](NSString* title,NSRect f,SEL action){NSButton* b=[NSButton buttonWithTitle:title target:self action:action];b.bezelStyle=NSBezelStyleRounded;b.frame=f;[v addSubview:b];return b;};
    label(@"JAM",NSMakeRect(20,576,60,18)).textColor=accent();
    label(@"Launch on",NSMakeRect(70,576,80,18));
    jamQuantiseMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(150,570,140,30) pullsDown:NO];for(NSString* n:JamQuantiseNames)[jamQuantiseMenu addItemWithTitle:n];
    [jamQuantiseMenu selectItemAtIndex:jamQuantise];jamQuantiseMenu.target=self;jamQuantiseMenu.action=@selector(jamQuantiseChanged:);[jamQuantiseMenu setAccessibilityLabel:@"Launch clips on"];[v addSubview:jamQuantiseMenu];
    NSButton* row=button(@"Launch row ⇧↩",NSMakeRect(300,568,150,32),@selector(jamLaunchRow:));
    NSButton* stop=button(@"Stop all ⇧⌫",NSMakeRect(455,568,130,32),@selector(jamStopAll:));
    NSButton* grab=button(@"Capture as pattern",NSMakeRect(590,568,170,32),@selector(jamCapture:));
    jamGrid=[[JamGrid alloc]initWithFrame:NSMakeRect(20,90,width-40,470)];jamGrid.tracker=self;jamGrid.autoresizingMask=NSViewWidthSizable;[jamGrid setAccessibilityLabel:@"Clips: tracks across, patterns down"];[v addSubview:jamGrid];
    jamInfo=label(@"",NSMakeRect(20,60,width-40,20));jamInfo.font=[NSFont monospacedSystemFontOfSize:12 weight:NSFontWeightMedium];jamInfo.textColor=accent();
    NSTextField* keys=[NSTextField wrappingLabelWithString:@"Arrows: move · Return: launch on the quantise · ⌥Return: now · ⇧Return: the whole row · ⌫: stop the track · ⇧⌫: stop all · [ ]: quantise · Space: play/stop\nHold for live effects: Z low-pass · X high-pass · C tape stop · V reverb throw · B repeat · L: this track in or out of them · Click: launch, ⌥-click now, ⌃-click stop"];
    keys.frame=NSMakeRect(20,8,width-40,48);keys.textColor=NSColor.secondaryLabelColor;keys.font=[NSFont systemFontOfSize:11];[v addSubview:keys];
    jamControls=@[jamGrid,jamQuantiseMenu,row,stop,grab];
    // As on the handheld: JAM, when clips launch and where the clock is on one line; the grid
    // below it; the keys do what the buttons did (Y captures), and the words go to the bottom bar.
    for(NSView* c in @[jamQuantiseMenu,row,stop,grab,keys,jamInfo])c.hidden=YES;
    v.frame=NSMakeRect(0,0,width,height);v.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    for(NSView* c in v.subviews)if([c isKindOfClass:NSTextField.class]&&!c.hidden){NSTextField* l=(NSTextField*)c;if([l.stringValue isEqual:@"Launch on"])jamWhen=l;[c setFrameOrigin:NSMakePoint(c.frame.origin.x,height-24)];c.autoresizingMask=NSViewMinYMargin;}
    jamWhen.frame=NSMakeRect(70,height-24,400,18);jamClockLabel=label(@"",NSMakeRect(width-240,height-24,220,18));jamClockLabel.alignment=NSTextAlignmentRight;jamClockLabel.autoresizingMask=NSViewMinXMargin|NSViewMinYMargin;
    jamGrid.frame=NSMakeRect(20,8,width-40,height-40);jamGrid.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;jamControls=@[jamGrid];
    tabViews[@(TabJam)]=v;v.frame=NSMakeRect(0,tabHost.bounds.size.height-v.frame.size.height,v.frame.size.width,v.frame.size.height);[tabHost addSubview:v];
    return v;
}
-(void)jamQuantiseChanged:(id)sender {jamQuantise=(int)jamQuantiseMenu.indexOfSelectedItem;[self.window makeFirstResponder:jamGrid];}
-(void)jamLaunchRow:(id)sender {[self jamLaunchTrack:-1 pattern:jamRow steps:[self jamQuantiseSteps]];[self.window makeFirstResponder:jamGrid];}
-(void)jamStopAll:(id)sender {engine.push({Command::Stop});[self.window makeFirstResponder:jamGrid];}
-(void)setLive:(int)held {
    if(held==liveHeld)return;liveHeld=held;engine.push({Command::Live,held,liveTracks});
}
-(void)refreshJam {
    if(currentTab!=TabJam||!jamGrid)return;
    [jamGrid setNeedsDisplay:YES];
    const BOOL active=engine.jamActive.load();const int clip=active?engine.jamClip[jamTrack].load():-1;
    NSString* where=active?[NSString stringWithFormat:@"BAR %ld.%ld",engine.jamClock.load()/16+1,engine.jamClock.load()%16/4+1]:engine.playing?@"PLAYING THE PATTERN OR SONG":@"STOPPED";
    jamWhen.stringValue=[NSString stringWithFormat:@"LAUNCH ON %@",[JamQuantiseNames[(NSUInteger)jamQuantise] uppercaseString]];jamClockLabel.stringValue=where;jamClockLabel.textColor=active?accent():faintInk();
    [self setBarInfo:liveHeld?@"Live effects held":[NSString stringWithFormat:@"TRACK %02d · %@%@",jamTrack+1,[self patternTitle:jamRow].uppercaseString,clip==jamRow?@" · PLAYING":clip>=0?[NSString stringWithFormat:@" · NOW %02d",clip+1]:@""] hints:@[@"Return",@"launch",@"⌥Return",@"now",@"⇧Return",@"row",@"⌫",@"stop",@"⇧⌫",@"stop all",@"[ ]",@"when",@"Y",@"grab",@"L",@"live in/out",@"Z X C V B",@"live effects"]];
    jamInfo.stringValue=liveHeld?@"LIVE EFFECTS HELD":[NSString stringWithFormat:@"TRACK %02d · %@%@   ·   %@",jamTrack+1,[self patternTitle:jamRow].uppercaseString,clip==jamRow?@" · PLAYING":clip>=0?[NSString stringWithFormat:@" · NOW %02d",clip+1]:@"",where];
}
// What's playing becomes a new pattern, each track from its clip; shorter clips repeat to the
// longest one's length; stopped tracks stay empty.
-(void)jamCapture:(id)sender {
    if(!engine.jamActive){[self message:@"Nothing is jamming to capture."];return;}
    if(patterns.size()>=MaxPatterns){[self message:@"This project already has 32 patterns."];return;}
    patterns[selectedPattern]=cells;
    int len=0;std::array<int,Tracks> from{};
    for(int t=0;t<Tracks;t++){from[t]=engine.jamClip[t].load();if(from[t]>=0&&from[t]<(int)patterns.size())len=std::max(len,patternLengths[from[t]]);else from[t]=-1;}
    if(!len){[self message:@"Every track is stopped."];return;}
    PatternData made{};
    for(int t=0;t<Tracks;t++){const int p=from[t];if(p<0)continue;const int pl=patternLengths[p];for(int r=0;r<len;r++)made[r][t]=patterns[p][r%pl][t];}
    patterns.push_back(made);patternLengths.push_back(len);[self appendMotionRow:-1];
    const int n=(int)patterns.size()-1;engine.push({Command::PatternLength,n,len});
    const int was=selectedPattern;selectedPattern=n;cells=made;
    for(int r=0;r<Rows;r++)for(int t=0;t<Tracks;t++)[self sendCell:r track:t];
    selectedPattern=was;cells=patterns[was];
    [self setPatternName:[NSString stringWithFormat:@"Jam %02d",n+1] index:n];[self markChanged];[self syncControls];
    [self message:[NSString stringWithFormat:@"Captured as pattern %02d, %d rows.",n+1,len]];
}
-(void)drawJam:(NSRect)bounds {
    const int n=(int)patterns.size();jamRow=std::clamp(jamRow,0,n-1);
    const BOOL active=engine.jamActive.load(),blink=int(NSDate.timeIntervalSinceReferenceDate*5)%2;
    const CGFloat left=44,head=22,cw=std::floor((bounds.size.width-left)/Tracks),ch=std::min(14.,std::floor((bounds.size.height-head)/std::max(n,1)));
    [color(.06,.08,.1)setFill];NSRectFill(bounds);
    for(int t=0;t<Tracks;t++){
        const CGFloat x=left+t*cw;const BOOL stopping=active&&engine.jamCued[t].load()==-1;
        text([NSString stringWithFormat:@"%02d",t+1],x+cw/2-8,3,11,stopping&&blink?NSColor.systemRedColor:t==jamTrack?NSColor.systemOrangeColor:color(.55,.63,.69),true);
        if(liveTracks>>t&1&&liveHeld){[NSColor.systemOrangeColor setFill];NSRectFill(NSMakeRect(x+4,head-4,cw-8,2));}
        else if(!(liveTracks>>t&1)){[color(.3,.3,.3)setFill];NSRectFill(NSMakeRect(x+4,head-4,cw-8,1));}
    }
    for(int p=0;p<n;p++){
        const CGFloat y=head+p*ch;
        text([NSString stringWithFormat:@"%02d",p+1],8,y,10,p==jamRow?NSColor.systemOrangeColor:color(.45,.53,.61),true);
        for(int t=0;t<Tracks;t++){
            const CGFloat x=left+t*cw;
            const BOOL here=active&&engine.jamClip[t].load()==p,cued=active&&engine.jamCued[t].load()==p,used=[self notesInPattern:p track:t]>0;
            NSColor* c=here?accent():cued?(blink?NSColor.systemOrangeColor:color(.25,.3,.35)):used?color(.25,.45,.75):color(.12,.16,.19);
            [c setFill];NSRectFill(NSMakeRect(x+2,y+2,cw-4,ch-4));
            if(here){const int pl=patternLengths[p],pos=engine.jamPosition[t].load();[ink()setFill];NSRectFill(NSMakeRect(x+2,y+ch-4,(cw-4)*std::clamp(pos,0,pl)/std::max(1,pl),2));}
            if(p==jamRow&&t==jamTrack){[NSColor.systemOrangeColor setStroke];NSFrameRect(NSMakeRect(x,y,cw,ch));}
        }
    }
}
-(void)jamClickAt:(NSPoint)point flags:(NSEventModifierFlags)flags {
    const CGFloat left=44,head=22,cw=std::floor((jamGrid.bounds.size.width-left)/Tracks),ch=std::min(14.,std::floor((jamGrid.bounds.size.height-head)/std::max((int)patterns.size(),1)));
    const int t=int((point.x-left)/cw),p=int((point.y-head)/ch);
    if(t<0||t>=Tracks)return;jamTrack=t;
    if(point.y<head){[jamGrid setNeedsDisplay:YES];return;}
    if(p<0||p>=(int)patterns.size())return;jamRow=p;
    if(flags&NSEventModifierFlagControl)[self jamLaunchTrack:t pattern:-1 steps:[self jamQuantiseSteps]];
    else [self jamLaunchTrack:t pattern:p steps:flags&NSEventModifierFlagOption?0:[self jamQuantiseSteps]];
    [self refreshJam];
}
-(int)liveEffectForKey:(NSString*)k {return [k isEqual:@"z"]?LiveFilter:[k isEqual:@"x"]?LiveHighPass:[k isEqual:@"c"]?LiveTapeStop:[k isEqual:@"v"]?LiveReverb:[k isEqual:@"b"]?LiveRepeat:0;}
-(BOOL)jamKey:(NSEvent*)event {
    const NSEventModifierFlags f=event.modifierFlags;const BOOL shift=(f&NSEventModifierFlagShift)!=0,option=(f&NSEventModifierFlagOption)!=0;
    NSString* k=event.charactersIgnoringModifiers.lowercaseString;const int n=(int)patterns.size();
    if(f&NSEventModifierFlagCommand)return NO;
    switch(event.keyCode){
    case 123:jamTrack=std::max(0,jamTrack-1);break;
    case 124:jamTrack=std::min(Tracks-1,jamTrack+1);break;
    case 126:jamRow=std::max(0,jamRow-1);break;
    case 125:jamRow=std::min(n-1,jamRow+1);break;
    case 36:case 76:
        if(shift)[self jamLaunchTrack:-1 pattern:jamRow steps:[self jamQuantiseSteps]];
        else [self jamLaunchTrack:jamTrack pattern:jamRow steps:option?0:[self jamQuantiseSteps]];
        break;
    case 51:case 117:if(shift)engine.push({Command::Stop});else [self jamLaunchTrack:jamTrack pattern:-1 steps:[self jamQuantiseSteps]];break;
    default:
        if([k isEqual:@" "]){if(engine.jamActive)engine.push({Command::Stop});else [self jamLaunchTrack:-1 pattern:jamRow steps:0];break;}
        if([k isEqual:@"["]||[k isEqual:@"]"]){jamQuantise=std::clamp(jamQuantise+([k isEqual:@"]"]?1:-1),0,5);[jamQuantiseMenu selectItemAtIndex:jamQuantise];[self message:[NSString stringWithFormat:@"Clips launch on: %@.",JamQuantiseNames[jamQuantise]]];break;}
        if([k isEqual:@"y"]){[self jamCapture:nil];break;}   // the handheld's grab
        if([k isEqual:@"l"]){liveTracks^=1<<jamTrack;engine.push({Command::Live,liveHeld,liveTracks});[self message:liveTracks>>jamTrack&1?[NSString stringWithFormat:@"Live effects take track %02d.",jamTrack+1]:[NSString stringWithFormat:@"Track %02d is left out of live effects.",jamTrack+1]];break;}
        if(const int e=[self liveEffectForKey:k]){if(!event.isARepeat)[self setLive:liveHeld|e];break;}
        return NO;
    }
    [self refreshJam];return YES;
}
-(BOOL)jamKeyUp:(NSEvent*)event {
    if(const int e=[self liveEffectForKey:event.charactersIgnoringModifiers.lowercaseString]){[self setLive:liveHeld&~e];[self refreshJam];return YES;}
    return NO;
}
