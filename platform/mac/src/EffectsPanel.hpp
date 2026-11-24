// TrackerView effects panel and project-owned settings. No sample-file changes.
-(void)sendInstrumentEffects:(int)index {
    auto fx=instrumentEffects[index];engine.push({Command::InstrumentEffects,index,fx.filter,fx.cutoff,fx.send});
}
-(void)sendDelayEffects {engine.push({Command::DelayEffects,delaySettings.division,delaySettings.feedback,delaySettings.mix});}
-(NSTextField*)effectsLabel:(NSString*)title frame:(NSRect)frame {
    NSTextField* label=[NSTextField labelWithString:title];label.frame=frame;label.textColor=ink();label.font=[NSFont systemFontOfSize:13];[effectsWindow.contentView addSubview:label];return label;
}
-(NSSlider*)effectsSlider:(double)max frame:(NSRect)frame action:(SEL)action label:(NSString*)label {
    NSSlider* slider=[[NSSlider alloc]initWithFrame:frame];slider.minValue=0;slider.maxValue=max;slider.continuous=YES;slider.target=self;slider.action=action;[slider setAccessibilityLabel:label];[effectsWindow.contentView addSubview:slider];return slider;
}
-(void)syncEffectsControls {
    if(!effectsWindow)return;
    [effectsInstrument removeAllItems];[effectsInstrument addItemsWithTitles:[self instrumentSlotTitles]];[effectsInstrument selectItemAtIndex:selectedInstrument];
    auto fx=instrumentEffects[selectedInstrument];[filterMenu selectItemAtIndex:fx.filter];cutoffControl.integerValue=fx.cutoff;sendControl.integerValue=fx.send;
    [delayTime selectItemAtIndex:delaySettings.division];feedbackControl.integerValue=delaySettings.feedback;returnControl.integerValue=delaySettings.mix;
    cutoffLabel.stringValue=[NSString stringWithFormat:@"Cutoff: %.0f Hz (%d)",cutoffHz(fx.cutoff),fx.cutoff];sendLabel.stringValue=[NSString stringWithFormat:@"Delay send: %d%%",fx.send];
    feedbackLabel.stringValue=[NSString stringWithFormat:@"Feedback: %d%%",delaySettings.feedback];returnLabel.stringValue=[NSString stringWithFormat:@"Delay return: %d%%",delaySettings.mix];
}
-(void)effectsInstrumentChanged:(id)sender {selectedInstrument=(int)effectsInstrument.indexOfSelectedItem;[self syncControls];}
-(void)instrumentEffectsChanged:(id)sender {
    instrumentEffects[selectedInstrument]={(int)filterMenu.indexOfSelectedItem,(int)cutoffControl.integerValue,(int)sendControl.integerValue};
    [self sendInstrumentEffects:selectedInstrument];[self markChanged];[self syncEffectsControls];
}
-(void)delayEffectsChanged:(id)sender {
    delaySettings={(int)delayTime.indexOfSelectedItem,(int)feedbackControl.integerValue,(int)returnControl.integerValue};[self sendDelayEffects];[self markChanged];[self syncEffectsControls];
}
-(void)effectsAudition:(id)sender {engine.push({engine.samples[selectedInstrument].synth?Command::Audition:Command::On,selectedTrack,60,100,selectedInstrument});}
-(void)effectsDone:(id)sender {[effectsWindow orderOut:nil];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self];}
-(void)showEffects:(id)sender {
    if(!effectsWindow){
        effectsWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,560,510) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
        effectsWindow.trackerWindow=self.window;effectsWindow.title=@"Filters & Delay";effectsWindow.releasedWhenClosed=NO;effectsWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        [self effectsLabel:@"INSTRUMENT — applies to every note using this slot" frame:NSMakeRect(20,470,520,22)];
        effectsInstrument=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,432,520,30) pullsDown:NO];effectsInstrument.target=self;effectsInstrument.action=@selector(effectsInstrumentChanged:);[effectsWindow.contentView addSubview:effectsInstrument];
        [self effectsLabel:@"Filter" frame:NSMakeRect(20,389,120,22)];filterMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(180,385,360,28) pullsDown:NO];[filterMenu addItemsWithTitles:@[@"Off — original sound",@"Low-pass — soften the highs",@"High-pass — remove the lows"]];filterMenu.target=self;filterMenu.action=@selector(instrumentEffectsChanged:);[effectsWindow.contentView addSubview:filterMenu];
        cutoffLabel=[self effectsLabel:@"Cutoff" frame:NSMakeRect(20,344,170,25)];cutoffControl=[self effectsSlider:100 frame:NSMakeRect(200,345,340,24) action:@selector(instrumentEffectsChanged:) label:@"Filter cutoff"];
        sendLabel=[self effectsLabel:@"Delay send" frame:NSMakeRect(20,303,170,25)];sendControl=[self effectsSlider:100 frame:NSMakeRect(200,304,340,24) action:@selector(instrumentEffectsChanged:) label:@"Instrument delay send"];
        [self effectsLabel:@"SHARED DELAY — tempo-synced stereo echoes" frame:NSMakeRect(20,252,520,24)];
        [self effectsLabel:@"Echo spacing" frame:NSMakeRect(20,211,150,24)];delayTime=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(200,209,340,28) pullsDown:NO];[delayTime addItemsWithTitles:@[@"1/16 note",@"1/8 note",@"Dotted 1/8 note",@"1/4 note",@"1/2 note"]];delayTime.target=self;delayTime.action=@selector(delayEffectsChanged:);[effectsWindow.contentView addSubview:delayTime];
        feedbackLabel=[self effectsLabel:@"Feedback" frame:NSMakeRect(20,169,170,25)];feedbackControl=[self effectsSlider:85 frame:NSMakeRect(200,170,340,24) action:@selector(delayEffectsChanged:) label:@"Delay feedback"];
        returnLabel=[self effectsLabel:@"Delay return" frame:NSMakeRect(20,128,170,25)];returnControl=[self effectsSlider:100 frame:NSMakeRect(200,129,340,24) action:@selector(delayEffectsChanged:) label:@"Delay return level"];
        NSTextField* tip=[self effectsLabel:@"Tab moves between controls; arrows adjust them. LPF / HPF / DLY also work on rows without notes. Stop or Panic clears echoes." frame:NSMakeRect(20,68,520,45)];tip.maximumNumberOfLines=2;tip.lineBreakMode=NSLineBreakByWordWrapping;tip.cell.wraps=YES;tip.cell.scrollable=NO;
        NSButton* audition=[NSButton buttonWithTitle:@"Audition C4" target:self action:@selector(effectsAudition:)];audition.frame=NSMakeRect(20,20,145,32);audition.bezelStyle=NSBezelStyleRounded;[effectsWindow.contentView addSubview:audition];
        NSButton* stop=[NSButton buttonWithTitle:@"Silence" target:self action:@selector(panic:)];stop.frame=NSMakeRect(178,20,145,32);stop.bezelStyle=NSBezelStyleRounded;[effectsWindow.contentView addSubview:stop];
        NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(effectsDone:)];done.frame=NSMakeRect(338,20,202,32);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";[effectsWindow.contentView addSubview:done];
        NSArray<NSView*>* order=@[effectsInstrument,filterMenu,cutoffControl,sendControl,delayTime,feedbackControl,returnControl,audition,stop,done];
        for(NSUInteger i=0;i<order.count;i++)order[i].nextKeyView=order[(i+1)%order.count];
        effectsWindow.effectControls=order;effectsWindow.initialFirstResponder=effectsInstrument;[effectsWindow center];
    }
    [self syncEffectsControls];[effectsWindow makeKeyAndOrderFront:nil];[effectsWindow makeFirstResponder:effectsInstrument];
}
