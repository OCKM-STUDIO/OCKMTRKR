// TrackerView effects panel and project-owned settings. No sample-file changes.
-(void)sendInstrumentEffects:(int)index {
    auto fx=instrumentEffects[index];engine.push({Command::InstrumentEffects,index,fx.filter,fx.cutoff,fx.send});engine.push({Command::InstrumentLevel,index,fx.level});
    engine.push({Command::InstrumentDrive,index,fx.drive,fx.driveType,fx.reverb});engine.push({Command::InstrumentEQ,index,fx.eqLow,fx.eqMid,fx.eqFreq,fx.eqHigh});
}
-(void)sendReverbEffects {engine.push({Command::ReverbEffects,reverbSettings.size,reverbSettings.tone,reverbSettings.mix});}
-(NSSlider*)effectsSlider:(double)min max:(double)max frame:(NSRect)frame action:(SEL)action label:(NSString*)label {NSSlider* s=[self effectsSlider:max frame:frame action:action label:label];s.minValue=min;return s;}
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
    auto fx=instrumentEffects[selectedInstrument];[filterMenu selectItemAtIndex:fx.filter];cutoffControl.integerValue=fx.cutoff;sendControl.integerValue=fx.send;levelControl.integerValue=fx.level;levelLabel.stringValue=[NSString stringWithFormat:@"Level: %+d dB",fx.level];
    [delayTime selectItemAtIndex:delaySettings.division];feedbackControl.integerValue=delaySettings.feedback;returnControl.integerValue=delaySettings.mix;
    cutoffLabel.stringValue=[NSString stringWithFormat:@"Cutoff: %.0f Hz (%d)",cutoffHz(fx.cutoff),fx.cutoff];sendLabel.stringValue=[NSString stringWithFormat:@"Delay send: %d%%",fx.send];
    feedbackLabel.stringValue=[NSString stringWithFormat:@"Feedback: %d%%",delaySettings.feedback];returnLabel.stringValue=[NSString stringWithFormat:@"Delay return: %d%%",delaySettings.mix];
    [driveMenu selectItemAtIndex:fx.driveType];driveControl.integerValue=fx.drive;reverbSendControl.integerValue=fx.reverb;
    eqLowControl.integerValue=fx.eqLow;eqMidControl.integerValue=fx.eqMid;eqFreqControl.integerValue=fx.eqFreq;eqHighControl.integerValue=fx.eqHigh;
    driveLabel.stringValue=fx.drive?[NSString stringWithFormat:@"Drive: %d",fx.drive]:@"Drive: off";reverbSendLabel.stringValue=[NSString stringWithFormat:@"Reverb send: %d%%",fx.reverb];
    eqLowLabel.stringValue=[NSString stringWithFormat:@"Low (120 Hz): %+d dB",fx.eqLow];eqMidLabel.stringValue=[NSString stringWithFormat:@"Mid: %+d dB",fx.eqMid];
    const double hz=eqMidHz(fx.eqFreq);eqFreqLabel.stringValue=hz>=1000?[NSString stringWithFormat:@"Mid at %.1f kHz",hz/1000]:[NSString stringWithFormat:@"Mid at %.0f Hz",hz];
    eqHighLabel.stringValue=[NSString stringWithFormat:@"High (8 kHz): %+d dB",fx.eqHigh];
    reverbSizeControl.integerValue=reverbSettings.size;reverbToneControl.integerValue=reverbSettings.tone;reverbMixControl.integerValue=reverbSettings.mix;
    reverbSizeLabel.stringValue=[NSString stringWithFormat:@"Size: %d",reverbSettings.size];reverbToneLabel.stringValue=[NSString stringWithFormat:@"Tone: %d",reverbSettings.tone];reverbMixLabel.stringValue=[NSString stringWithFormat:@"Reverb level: %d%%",reverbSettings.mix];
}
-(void)effectsInstrumentChanged:(id)sender {selectedInstrument=(int)effectsInstrument.indexOfSelectedItem;[self syncControls];}
-(void)instrumentEffectsChanged:(id)sender {
    InstrumentFX& fx=instrumentEffects[selectedInstrument];
    fx.filter=(int)filterMenu.indexOfSelectedItem;fx.cutoff=(int)cutoffControl.integerValue;fx.send=(int)sendControl.integerValue;fx.level=(int)levelControl.integerValue;
    fx.driveType=(int)driveMenu.indexOfSelectedItem;fx.drive=(int)driveControl.integerValue;fx.reverb=(int)reverbSendControl.integerValue;
    fx.eqLow=(int)eqLowControl.integerValue;fx.eqMid=(int)eqMidControl.integerValue;fx.eqFreq=(int)eqFreqControl.integerValue;fx.eqHigh=(int)eqHighControl.integerValue;
    [self sendInstrumentEffects:selectedInstrument];[self markChanged];[self syncEffectsControls];
}
-(void)reverbEffectsChanged:(id)sender {
    reverbSettings={(int)reverbSizeControl.integerValue,(int)reverbToneControl.integerValue,(int)reverbMixControl.integerValue};[self sendReverbEffects];[self markChanged];[self syncEffectsControls];
}
-(void)delayEffectsChanged:(id)sender {
    delaySettings={(int)delayTime.indexOfSelectedItem,(int)feedbackControl.integerValue,(int)returnControl.integerValue};[self sendDelayEffects];[self markChanged];[self syncEffectsControls];
}
// LEVEL that brings this instrument to the common loudness (Loudness.hpp): on load, on a preset, or Match.
-(void)matchLevel:(int)i {
    if(i<0||i>=Instruments||engine.samples[i].empty())return;
    const double loudness=engine.samples[i].synth?synthLoudness(synthPatches[i],60):sampleLoudness(engine.samples[i]);
    instrumentEffects[i].level=matchedLevel(loudness);[self sendInstrumentEffects:i];[self syncEffectsControls];
}
-(void)matchLevelButton:(id)sender {[self matchLevel:selectedInstrument];[self markChanged];[self message:[NSString stringWithFormat:@"Instrument %02d level matched: %+d dB",selectedInstrument+1,instrumentEffects[selectedInstrument].level]];}
-(void)effectsAudition:(id)sender {engine.push({engine.samples[selectedInstrument].synth?Command::Audition:Command::On,selectedTrack,60,100,selectedInstrument});}
-(void)effectsDone:(id)sender {[self showTab:TabPattern];[self.window makeFirstResponder:self];}
-(void)buildEffectsWindow {
    if(!effectsWindow){
        effectsWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,1120,550) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
        effectsWindow.trackerWindow=self.window;effectsWindow.title=@"Effects";effectsWindow.releasedWhenClosed=NO;effectsWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        [self effectsLabel:@"INSTRUMENT — applies to every note using this slot" frame:NSMakeRect(20,510,520,22)];
        effectsInstrument=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,472,520,30) pullsDown:NO];effectsInstrument.target=self;effectsInstrument.action=@selector(effectsInstrumentChanged:);[effectsWindow.contentView addSubview:effectsInstrument];
        [self effectsLabel:@"Filter" frame:NSMakeRect(20,429,120,22)];filterMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(180,425,360,28) pullsDown:NO];[filterMenu addItemsWithTitles:@[@"Off — original sound",@"Low-pass — soften the highs",@"High-pass — remove the lows"]];filterMenu.target=self;filterMenu.action=@selector(instrumentEffectsChanged:);[effectsWindow.contentView addSubview:filterMenu];
        cutoffLabel=[self effectsLabel:@"Cutoff" frame:NSMakeRect(20,384,170,25)];cutoffControl=[self effectsSlider:100 frame:NSMakeRect(200,385,340,24) action:@selector(instrumentEffectsChanged:) label:@"Filter cutoff"];
        sendLabel=[self effectsLabel:@"Delay send" frame:NSMakeRect(20,343,170,25)];sendControl=[self effectsSlider:100 frame:NSMakeRect(200,344,340,24) action:@selector(instrumentEffectsChanged:) label:@"Instrument delay send"];
        levelLabel=[self effectsLabel:@"Level" frame:NSMakeRect(20,303,170,25)];levelControl=[self effectsSlider:MaxLevel frame:NSMakeRect(200,304,255,24) action:@selector(instrumentEffectsChanged:) label:@"Instrument level, dB"];levelControl.minValue=MinLevel;
        NSButton* match=[NSButton buttonWithTitle:@"Match" target:self action:@selector(matchLevelButton:)];match.frame=NSMakeRect(462,300,78,30);match.bezelStyle=NSBezelStyleRounded;match.toolTip=@"Set the level that brings this sound to the same loudness as the others.";[effectsWindow.contentView addSubview:match];
        [self effectsLabel:@"SHARED DELAY — tempo-synced stereo echoes" frame:NSMakeRect(20,252,520,24)];
        [self effectsLabel:@"Echo spacing" frame:NSMakeRect(20,211,150,24)];delayTime=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(200,209,340,28) pullsDown:NO];[delayTime addItemsWithTitles:@[@"1/16 note",@"1/8 note",@"Dotted 1/8 note",@"1/4 note",@"1/2 note"]];delayTime.target=self;delayTime.action=@selector(delayEffectsChanged:);[effectsWindow.contentView addSubview:delayTime];
        feedbackLabel=[self effectsLabel:@"Feedback" frame:NSMakeRect(20,169,170,25)];feedbackControl=[self effectsSlider:85 frame:NSMakeRect(200,170,340,24) action:@selector(delayEffectsChanged:) label:@"Delay feedback"];
        returnLabel=[self effectsLabel:@"Delay return" frame:NSMakeRect(20,128,170,25)];returnControl=[self effectsSlider:100 frame:NSMakeRect(200,129,340,24) action:@selector(delayEffectsChanged:) label:@"Delay return level"];
        NSTextField* tip=[self effectsLabel:@"Tab moves between controls; arrows adjust them. LPF / HPF / DLY / REV also work on rows without notes. Stop or Panic clears echoes." frame:NSMakeRect(20,68,520,45)];tip.maximumNumberOfLines=2;tip.lineBreakMode=NSLineBreakByWordWrapping;tip.cell.wraps=YES;tip.cell.scrollable=NO;
        NSButton* audition=[NSButton buttonWithTitle:@"Audition C4" target:self action:@selector(effectsAudition:)];audition.frame=NSMakeRect(20,20,145,32);audition.bezelStyle=NSBezelStyleRounded;[effectsWindow.contentView addSubview:audition];
        NSButton* stop=[NSButton buttonWithTitle:@"Silence" target:self action:@selector(panic:)];stop.frame=NSMakeRect(178,20,145,32);stop.bezelStyle=NSBezelStyleRounded;[effectsWindow.contentView addSubview:stop];
        NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(effectsDone:)];done.frame=NSMakeRect(338,20,202,32);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";[effectsWindow.contentView addSubview:done];
        // The right-hand column: drive, EQ and the reverb.
        const double X=580;
        [self effectsLabel:@"DRIVE & EQ — after the filter, on every note" frame:NSMakeRect(X,510,520,22)];
        [self effectsLabel:@"Drive type" frame:NSMakeRect(X,470,120,22)];driveMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(X+180,466,340,28) pullsDown:NO];
        [driveMenu addItemsWithTitles:@[@"Soft — warm, tape-like",@"Hard — clipped, gritty",@"Fold — folds peaks back, metallic",@"Crush — fewer bits, lower rate"]];driveMenu.target=self;driveMenu.action=@selector(instrumentEffectsChanged:);[effectsWindow.contentView addSubview:driveMenu];
        driveLabel=[self effectsLabel:@"Drive" frame:NSMakeRect(X,425,170,25)];driveControl=[self effectsSlider:100 frame:NSMakeRect(X+180,426,340,24) action:@selector(instrumentEffectsChanged:) label:@"Drive amount"];
        eqLowLabel=[self effectsLabel:@"Low" frame:NSMakeRect(X,384,175,25)];eqLowControl=[self effectsSlider:-MaxEqGain max:MaxEqGain frame:NSMakeRect(X+180,385,340,24) action:@selector(instrumentEffectsChanged:) label:@"EQ low shelf, dB"];
        eqMidLabel=[self effectsLabel:@"Mid" frame:NSMakeRect(X,343,175,25)];eqMidControl=[self effectsSlider:-MaxEqGain max:MaxEqGain frame:NSMakeRect(X+180,344,340,24) action:@selector(instrumentEffectsChanged:) label:@"EQ mid, dB"];
        eqFreqLabel=[self effectsLabel:@"Mid at" frame:NSMakeRect(X,303,175,25)];eqFreqControl=[self effectsSlider:100 frame:NSMakeRect(X+180,304,340,24) action:@selector(instrumentEffectsChanged:) label:@"EQ mid frequency"];
        eqHighLabel=[self effectsLabel:@"High" frame:NSMakeRect(X,262,175,25)];eqHighControl=[self effectsSlider:-MaxEqGain max:MaxEqGain frame:NSMakeRect(X+180,263,340,24) action:@selector(instrumentEffectsChanged:) label:@"EQ high shelf, dB"];
        reverbSendLabel=[self effectsLabel:@"Reverb send" frame:NSMakeRect(X,221,175,25)];reverbSendControl=[self effectsSlider:100 frame:NSMakeRect(X+180,222,340,24) action:@selector(instrumentEffectsChanged:) label:@"Instrument reverb send"];
        [self effectsLabel:@"SHARED REVERB — every instrument can send to it" frame:NSMakeRect(X,180,520,24)];
        reverbSizeLabel=[self effectsLabel:@"Size" frame:NSMakeRect(X,140,170,25)];reverbSizeControl=[self effectsSlider:100 frame:NSMakeRect(X+180,141,340,24) action:@selector(reverbEffectsChanged:) label:@"Reverb size"];
        reverbToneLabel=[self effectsLabel:@"Tone" frame:NSMakeRect(X,100,170,25)];reverbToneControl=[self effectsSlider:100 frame:NSMakeRect(X+180,101,340,24) action:@selector(reverbEffectsChanged:) label:@"Reverb tone, dark to bright"];
        reverbMixLabel=[self effectsLabel:@"Reverb level" frame:NSMakeRect(X,60,170,25)];reverbMixControl=[self effectsSlider:100 frame:NSMakeRect(X+180,61,340,24) action:@selector(reverbEffectsChanged:) label:@"Reverb return level"];
        NSArray<NSView*>* order=@[effectsInstrument,filterMenu,cutoffControl,sendControl,levelControl,match,delayTime,feedbackControl,returnControl,driveMenu,driveControl,eqLowControl,eqMidControl,eqFreqControl,eqHighControl,reverbSendControl,reverbSizeControl,reverbToneControl,reverbMixControl,audition,stop,done];
        for(NSUInteger i=0;i<order.count;i++)order[i].nextKeyView=order[(i+1)%order.count];
        effectsWindow.effectControls=order;effectsWindow.initialFirstResponder=effectsInstrument;[effectsWindow center];
    }
}
// Effects… (⌘E): the Instrument screen, on its FILTER row (the effects are rows there, as on the handheld).
-(void)showEffects:(id)sender {[self openInstrumentScreen];screenListFocus=NO;auto f=[self screenFields];screenRow=int(std::find(f.begin(),f.end(),IFilter)-f.begin());[instrumentScreen setNeedsDisplay:YES];}
