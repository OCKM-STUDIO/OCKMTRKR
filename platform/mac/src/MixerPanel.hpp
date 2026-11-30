-(void)sendTrackMix:(int)t {
    const auto& m=trackMix[t];engine.push({Command::TrackMixer,t,m.level,m.pan,int(m.mute),int(m.solo)});
}
-(void)refreshMixerMeters {
    if(currentTab!=TabMixer)return;
    for(int t=0;t<Tracks;t++){TrackMeter* meter=mixerMeters[t];meter.level=std::max(engine.trackPeaks[t].load(std::memory_order_relaxed),meter.level*.82f);[meter setNeedsDisplay:YES];}
}
-(void)syncMixerControls {
    if(!mixerWindow)return;
    bool solo=std::any_of(trackMix.begin(),trackMix.end(),[](const auto& m){return m.solo;});
    for(int t=0;t<Tracks;t++){
        const auto& m=trackMix[t];mixerLevels[t].integerValue=m.level;mixerPans[t].integerValue=m.pan;
        mixerMutes[t].state=m.mute?NSControlStateValueOn:NSControlStateValueOff;mixerSolos[t].state=m.solo?NSControlStateValueOn:NSControlStateValueOff;
        mixerLevelLabels[t].stringValue=[NSString stringWithFormat:@"%d%%",m.level];
        mixerPanLabels[t].stringValue=m.pan==50?@"Centre":[NSString stringWithFormat:@"%@ %d",m.pan<50?@"L":@"R",std::abs(m.pan-50)*2];
        mixerHeaders[t].textColor=m.mute||(solo&&!m.solo)?NSColor.secondaryLabelColor:accent();
    }
    mixerMaster.integerValue=volume.integerValue;mixerMasterLabel.stringValue=[NSString stringWithFormat:@"Master %ld%%",(long)volume.integerValue];
    mixerStatus.stringValue=solo?@"SOLO ACTIVE · Only soloed tracks sound. Mute takes priority. Old delay echoes fade naturally.":@"Track levels apply to samples and synths, including live notes. Old delay echoes fade naturally.";
}
-(void)mixerChanged:(NSControl*)sender {
    int t=(int)sender.tag;if(t<0||t>=Tracks)return;
    trackMix[t]={(int)mixerLevels[t].integerValue,(int)mixerPans[t].integerValue,mixerMutes[t].state==NSControlStateValueOn,mixerSolos[t].state==NSControlStateValueOn};
    mixerWindow.activeTrack=t;selectedTrack=t;[self sendTrackMix:t];[self markChanged];[self syncControls];
}
-(void)mixerMasterChanged:(id)sender {volume.integerValue=mixerMaster.integerValue;[self volume:nil];}
-(void)mixerHearAll:(id)sender {
    for(int t=0;t<Tracks;t++){trackMix[t].mute=false;trackMix[t].solo=false;[self sendTrackMix:t];}
    [self markChanged];[self syncMixerControls];
}
-(void)mixerKey:(NSString*)key track:(int)t {
    t=std::clamp(t,0,Tracks-1);
    if([key isEqual:@" "]){if(engine.playing)[self stop:nil];else if(songPlayback)[self playSong:nil];else [self play:nil];return;}
    if([key isEqual:@"["]||[key isEqual:@"]"]){t=std::clamp(t+([key isEqual:@"]"]?1:-1),0,Tracks-1);mixerWindow.activeTrack=t;selectedTrack=t;[self.window makeFirstResponder:mixerLevels[t]];[self syncControls];return;}
    if([key isEqual:@"m"])trackMix[t].mute=!trackMix[t].mute;
    else if([key isEqual:@"s"])trackMix[t].solo=!trackMix[t].solo;
    else return;
    mixerWindow.activeTrack=t;selectedTrack=t;[self sendTrackMix:t];[self markChanged];[self syncControls];
}
-(void)mixerDone:(id)sender {[self showTab:TabPattern];[self.window makeFirstResponder:self];}
-(void)showMixer:(id)sender {
    if(!mixerWindow){
        mixerWindow=[[MixerWindow alloc]initWithContentRect:NSMakeRect(0,0,1064,530) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
        mixerWindow.title=@"Track Mixer · OCKM TRKR";mixerWindow.releasedWhenClosed=NO;mixerWindow.trackerWindow=self.window;mixerWindow.cancelTarget=self;mixerWindow.cancelAction=@selector(mixerDone:);mixerWindow.mixerTarget=self;mixerWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        NSView* view=mixerWindow.contentView;
        auto label=[&](NSString* title,NSRect rect){NSTextField* l=[NSTextField labelWithString:title];l.frame=rect;l.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightMedium];[view addSubview:l];return l;};
        label(@"TRACK MIXER / 16 LANES",NSMakeRect(20,494,300,22));
        label(@"100% = original level · 200% = +6 dB · 400% = +12 dB",NSMakeRect(390,494,654,22));
        NSMutableArray *levels=[NSMutableArray array],*pans=[NSMutableArray array],*mutes=[NSMutableArray array],*solos=[NSMutableArray array],*headers=[NSMutableArray array],*levelLabels=[NSMutableArray array],*panLabels=[NSMutableArray array],*meters=[NSMutableArray array],*order=[NSMutableArray array];
        for(int t=0;t<Tracks;t++){
            CGFloat x=20+t*60;   // sixteen strips across the main window's 1000 points
            NSTextField* head=label([NSString stringWithFormat:@"%02d",t+1],NSMakeRect(x,459,56,24));head.alignment=NSTextAlignmentCenter;head.font=[NSFont monospacedSystemFontOfSize:18 weight:NSFontWeightBold];[headers addObject:head];
            NSTextField* value=label(@"100%",NSMakeRect(x,432,56,22));value.alignment=NSTextAlignmentCenter;[levelLabels addObject:value];
            KeyboardSlider* level=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(x+7,236,24,190)];level.minValue=0;level.maxValue=MaxTrackLevel;level.numberOfTickMarks=5;level.allowsTickMarkValuesOnly=NO;level.tickMarkPosition=NSTickMarkPositionTrailing;level.integerValue=100;level.continuous=YES;level.tag=t;level.target=self;level.action=@selector(mixerChanged:);[level setAccessibilityLabel:[NSString stringWithFormat:@"Track %02d volume (0–400%%, 100%% is original level)",t+1]];[view addSubview:level];[levels addObject:level];[order addObject:level];
            TrackMeter* meter=[[TrackMeter alloc]initWithFrame:NSMakeRect(x+38,242,7,179)];[view addSubview:meter];[meters addObject:meter];
            NSTextField* panLabel=label(@"Centre",NSMakeRect(x,208,56,22));panLabel.alignment=NSTextAlignmentCenter;[panLabels addObject:panLabel];
            KeyboardSlider* pan=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(x,180,56,24)];pan.minValue=0;pan.maxValue=100;pan.integerValue=50;pan.continuous=YES;pan.tag=t;pan.target=self;pan.action=@selector(mixerChanged:);[pan setAccessibilityLabel:[NSString stringWithFormat:@"Track %02d pan (50 is centre)",t+1]];[view addSubview:pan];[pans addObject:pan];[order addObject:pan];
            for(int b=0;b<2;b++){
                NSButton* button=[NSButton buttonWithTitle:b?@"Solo":@"Mute" target:self action:@selector(mixerChanged:)];button.buttonType=NSButtonTypePushOnPushOff;button.bezelStyle=NSBezelStyleRounded;button.frame=NSMakeRect(x,143-b*32,56,28);button.tag=t;[button setAccessibilityLabel:[NSString stringWithFormat:@"Track %02d %@",t+1,b?@"solo":@"mute"]];[view addSubview:button];[(b?solos:mutes)addObject:button];[order addObject:button];
            }
        }
        mixerLevels=levels;mixerPans=pans;mixerMutes=mutes;mixerSolos=solos;mixerHeaders=headers;mixerLevelLabels=levelLabels;mixerPanLabels=panLabels;mixerMeters=meters;
        mixerStatus=label(@"",NSMakeRect(20,78,1024,22));mixerStatus.font=[NSFont systemFontOfSize:12];
        label(@"[ / ] track · Tab control · Arrows ±1 · Shift-arrows ±10 · M mute · S solo · Space play/stop · Escape: Pattern",NSMakeRect(20,54,1024,22));
        mixerMasterLabel=label(@"Master",NSMakeRect(20,20,110,22));
        mixerMaster=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(132,17,220,26)];mixerMaster.minValue=0;mixerMaster.maxValue=100;mixerMaster.tag=-1;mixerMaster.continuous=YES;mixerMaster.target=self;mixerMaster.action=@selector(mixerMasterChanged:);[mixerMaster setAccessibilityLabel:@"Master volume"];[view addSubview:mixerMaster];[order addObject:mixerMaster];
        NSButton* hear=[NSButton buttonWithTitle:@"Clear mute / solo" target:self action:@selector(mixerHearAll:)];hear.frame=NSMakeRect(390,15,185,30);hear.bezelStyle=NSBezelStyleRounded;hear.tag=-1;[view addSubview:hear];[order addObject:hear];
        NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(mixerDone:)];done.frame=NSMakeRect(786,15,190,30);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";done.tag=-1;[view addSubview:done];[order addObject:done];
        mixerWindow.effectControls=order;[mixerWindow center];
    }
    [self adoptTab:TabMixer from:mixerWindow];
    // The handheld's mixer, drawn, in front of the old panel (which goes in the last step).
    if(!mixerScreen){mixerScreen=[[InstrumentScreen alloc]initWithFrame:tabHost.bounds];mixerScreen.tracker=self;mixerScreen.area=TabMixer;mixerScreen.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[mixerScreen setAccessibilityLabel:@"Mixer"];[tabHost addSubview:mixerScreen];tabViews[@(TabMixer)]=mixerScreen;mixStrip=selectedTrack;}
    mixerWindow.activeTrack=selectedTrack;[self syncMixerControls];[self showTab:TabMixer];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:mixerScreen];
}
