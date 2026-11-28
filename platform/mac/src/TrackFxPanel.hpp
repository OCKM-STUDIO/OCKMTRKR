// TrackerView's Track Effects window: the selected track's two effect slots
// (core/engine/TrackEffects.hpp). They act on everything the track plays, in every pattern,
// after the instruments' own filter, drive and EQ and before the track's level and pan.
-(void)syncTrackFxControls {
    if(!trackFxWindow)return;
    [trackFxTrack removeAllItems];
    for(int t=0;t<Tracks;t++)[trackFxTrack addItemWithTitle:[trackNames[t] length]?[NSString stringWithFormat:@"Track %02d · %@",t+1,trackNames[t]]:[NSString stringWithFormat:@"Track %02d",t+1]];
    [trackFxTrack selectItemAtIndex:selectedTrack];
    for(int k=0;k<TrackFxSlots;k++){
        const TrackFxSlot& f=trackEffects[selectedTrack][k];NSArray* row=trackFxRows[k];
        [(NSPopUpButton*)row[0] selectItemAtIndex:f.type];
        for(int n=0;n<3;n++){
            NSTextField* name=row[1+n*3];NSSlider* s=row[2+n*3];NSTextField* value=row[3+n*3];
            const int v=n==0?f.a:n==1?f.b:f.c;const BOOL used=f.type!=TFOff;
            name.stringValue=used?@(trackFxParam(f.type,n)):@"";s.hidden=!used;value.hidden=!used;
            s.maxValue=trackFxMax(f.type,n);s.numberOfTickMarks=s.maxValue<=10?int(s.maxValue)+1:0;s.allowsTickMarkValuesOnly=s.maxValue<=10;s.integerValue=v;
            value.stringValue=used?@(trackFxValue(f.type,n,v).c_str()):@"";
        }
    }
}
-(void)trackFxTrackChanged:(id)sender {selectedTrack=(int)trackFxTrack.indexOfSelectedItem;selectedNoteColumn=0;[self syncControls];[self syncTrackFxControls];}
-(void)trackFxChanged:(id)sender {
    for(int k=0;k<TrackFxSlots;k++){
        NSArray* row=trackFxRows[k];TrackFxSlot& f=trackEffects[selectedTrack][k];
        const int type=(int)[(NSPopUpButton*)row[0] indexOfSelectedItem];
        if(type!=f.type)f=trackFxDefaults(type);   // a new effect starts at its usual settings
        else{f.a=(int)[(NSSlider*)row[2] integerValue];f.b=(int)[(NSSlider*)row[5] integerValue];f.c=(int)[(NSSlider*)row[8] integerValue];}
        [self sendTrackFx:selectedTrack slot:k];
    }
    [self markChanged];[self syncTrackFxControls];
}
-(void)trackFxDone:(id)sender {[self showTab:TabPattern];[self.window makeFirstResponder:self];}
-(void)buildTrackFxWindow {
    if(!trackFxWindow){
        trackFxWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,640,330) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
        trackFxWindow.trackerWindow=self.window;trackFxWindow.title=@"Track Effects";trackFxWindow.releasedWhenClosed=NO;trackFxWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        NSView* v=trackFxWindow.contentView;
        auto label=[&](NSString* s,NSRect f){NSTextField* l=[NSTextField labelWithString:s];l.frame=f;l.textColor=ink();l.font=[NSFont systemFontOfSize:13];[v addSubview:l];return l;};
        label(@"TRACK EFFECTS — on everything the track plays, in every pattern",NSMakeRect(20,294,600,22));
        trackFxTrack=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,258,600,30) pullsDown:NO];trackFxTrack.target=self;trackFxTrack.action=@selector(trackFxTrackChanged:);[v addSubview:trackFxTrack];
        NSMutableArray* types=[NSMutableArray array];for(int t=0;t<TrackFxTypes;t++)[types addObject:[@(trackFxName(t)) capitalizedString]];
        NSMutableArray* rows=[NSMutableArray array];NSMutableArray<NSView*>* order=[NSMutableArray arrayWithObject:trackFxTrack];
        for(int k=0;k<TrackFxSlots;k++){
            const double y=210-k*100;
            label([NSString stringWithFormat:@"FX %d",k+1],NSMakeRect(20,y+4,50,22));
            NSPopUpButton* type=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(70,y,150,30) pullsDown:NO];[type addItemsWithTitles:types];type.target=self;type.action=@selector(trackFxChanged:);[v addSubview:type];
            [type setAccessibilityLabel:[NSString stringWithFormat:@"Effect %d",k+1]];
            NSMutableArray* row=[NSMutableArray arrayWithObject:type];[order addObject:type];
            for(int n=0;n<3;n++){
                const double x=240+n*130;
                NSTextField* name=label(@"",NSMakeRect(x,y+20,125,18));name.font=[NSFont systemFontOfSize:11];
                NSSlider* s=[NSSlider sliderWithValue:50 minValue:0 maxValue:100 target:self action:@selector(trackFxChanged:)];s.frame=NSMakeRect(x,y-4,120,24);s.continuous=YES;[v addSubview:s];
                NSTextField* value=label(@"",NSMakeRect(x,y-26,125,18));value.font=[NSFont monospacedDigitSystemFontOfSize:11 weight:NSFontWeightRegular];
                [row addObjectsFromArray:@[name,s,value]];[order addObject:s];
            }
            [rows addObject:row];
        }
        trackFxRows=rows;
        label(@"The sends to the shared delay and reverb are taken before these effects.",NSMakeRect(20,62,600,20)).textColor=NSColor.secondaryLabelColor;
        NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(trackFxDone:)];done.frame=NSMakeRect(418,20,202,32);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";[v addSubview:done];
        [order addObject:done];
        for(NSUInteger i=0;i<order.count;i++)order[i].nextKeyView=order[(i+1)%order.count];
        trackFxWindow.effectControls=order;trackFxWindow.initialFirstResponder=trackFxTrack;[trackFxWindow center];
    }
}
// Track effects are part of the Project area: the chosen track's, under its tracks.
// Track Effects… (⇧⌘T): Project, the chosen track's FX 1, as on the handheld.
-(void)showTrackFx:(id)sender {[self chooseTab:TabProject];projOnStrip=NO;projLevel=2;projTrackRow=TRFx1;projFxField=0;[projectScreen setNeedsDisplay:YES];[self.window makeKeyAndOrderFront:nil];}
