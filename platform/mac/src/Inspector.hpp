// The Pattern area's inspector, down the right of the grid: what's on the step under the cursor,
// and its instrument with that instrument's main controls, live, so you can play with the sound
// while the pattern runs. On an empty step it shows the instrument the next note will use.
static NSString* effectHelp(int effect){
    static NSString* const help[]={@"No effect on this step.",@"Pan: 000 left · 050 centre · 100 right.",@"Offset: start the sample this far in, 000–099%.",
        @"Chance: the note plays this often, 000–100%.",@"Low-pass filter: lower closes it.",@"High-pass filter: higher thins it.",@"Delay send: how much goes to the shared delay.",
        @"Timbre: the synth's first tone control.",@"Colour: the synth's second tone control.",@"Pitch: semitones up or down from the note.",@"Reverb send: how much goes to the shared reverb.",
        @"Chord: plays the note as this chord shape.",@"Acid: accent, slide or both, on the 03.",@"Motion: runs motion Mxx on this track from here."};
    return help[std::clamp(effect,0,int(sizeof help/sizeof help[0])-1)];
}
-(void)buildInspector {
    auto heading=[&](NSString* s,CGFloat y){NSTextField* l=[NSTextField labelWithString:s];l.frame=NSMakeRect(720,y,255,16);l.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightBold];l.textColor=accent();[self addSubview:l];return l;};
    auto words=[&](CGFloat y,CGFloat h){NSTextField* l=[NSTextField wrappingLabelWithString:@""];l.frame=NSMakeRect(720,y,255,h);l.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];l.textColor=ink();[self addSubview:l];return l;};
    inspectorStepHead=heading(@"STEP",140);
    inspectorStep=words(158,58);
    inspectorEffect=words(216,30);inspectorEffect.textColor=NSColor.secondaryLabelColor;inspectorEffect.font=[NSFont systemFontOfSize:11];
    inspectorInstrumentHead=heading(@"INSTRUMENT",256);
    instrumentMenu.frame=NSMakeRect(720,274,255,28);[instrumentMenu setAccessibilityLabel:@"Instrument"];
    inspectorKind=words(304,30);inspectorKind.textColor=NSColor.secondaryLabelColor;inspectorKind.font=[NSFont systemFontOfSize:11];
    NSMutableArray* sliders=[NSMutableArray array];NSMutableArray* labels=[NSMutableArray array];
    for(int k=0;k<4;k++){
        NSTextField* l=words(336+k*44,16);l.font=[NSFont systemFontOfSize:11];[labels addObject:l];
        KeyboardSlider* s=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(718,352+k*44,259,22)];s.continuous=YES;s.target=self;s.action=@selector(inspectorSliderChanged:);s.tag=k;
        s.refusesFirstResponder=YES;   // the keyboard stays on the pattern
        [self addSubview:s];[sliders addObject:s];
    }
    inspectorSliders=sliders;inspectorLabels=labels;
    [self button:@"Use on step" x:720 y:512 width:125 action:@selector(useInstrument:)];
    [self button:@"Note off" x:850 y:512 width:125 action:@selector(noteOffStep:)];
    inspectorEdit=[self button:@"Edit in Instrument ⌘3" x:720 y:546 width:255 action:@selector(editInspectorInstrument:)];
    heading(@"ENTRY",592);
    spacingMenu.frame=NSMakeRect(717,608,261,26);[spacingMenu setAccessibilityLabel:@"Entry spacing"];[self addSubview:spacingMenu];
    inspectorEntry=words(640,46);inspectorEntry.font=[NSFont systemFontOfSize:11];inspectorEntry.textColor=NSColor.secondaryLabelColor;
}
// The step's instrument's main controls: the Sound section's own sliders, which do the work.
-(NSArray<NSSlider*>*)inspectorSources {
    const int i=selectedInstrument;if(!engine.samples[i].synth)return @[];
    if(!synthWindow){[self buildSynthWindow];[self syncSynthControls];}
    const int kind=synthPatches[i].engine;
    if(usesControls(kind)){NSMutableArray* list=[NSMutableArray array];for(NSSlider* s in bassSliders)if(!s.hidden&&list.count<4)[list addObject:s];return list;}
    if(kind==RingsEngine)return @[synthSliders[0],synthSliders[1],synthSliders[6],synthSliders[7]];
    if(kind==PlaitsEngine)return @[synthSliders[0],synthSliders[1],synthSliders[6]];
    return @[synthSliders[0],synthSliders[1]];
}
-(void)inspectorSliderChanged:(NSSlider*)sender {
    NSArray<NSSlider*>* sources=[self inspectorSources];if(sender.tag<0||sender.tag>=(NSInteger)sources.count)return;
    NSSlider* source=sources[(NSUInteger)sender.tag];source.doubleValue=sender.doubleValue;
    if([bassSliders containsObject:source])[self bassSliderChanged:source];else [self synthChanged:source];
}
-(void)editInspectorInstrument:(id)sender {[self chooseTab:TabInstrument];[self showSection:SectionSound];}
-(void)syncInspector {
    if(!inspectorStep)return;
    const Cell& c=cells[selectedRow][selectedTrack][selectedNoteColumn];
    NSArray<NSString*>* t=[self cellTexts:c];
    inspectorStepHead.stringValue=[NSString stringWithFormat:@"ROW %02d · TRACK %02d%@",selectedRow+1,selectedTrack+1,columnCounts[selectedTrack]>1?[NSString stringWithFormat:@".%d",selectedNoteColumn+1]:@""];
    inspectorStep.stringValue=c.note==-1&&c.effect==NoEffect?@"Empty step.":[NSString stringWithFormat:@"Note        %@\nInstrument  %@\nVelocity    %@\nEffect      %@ %@",t[0],t[1],t[2],t[3],t[4]];
    inspectorEffect.stringValue=selectedField>=3||c.effect?effectHelp(c.effect):@"";
    const int i=selectedInstrument;const bool onStep=c.instrument==i;
    inspectorInstrumentHead.stringValue=onStep?@"INSTRUMENT ON THIS STEP":@"INSTRUMENT FOR NEW NOTES";
    const Sample& s=engine.samples[i];
    inspectorKind.stringValue=s.empty()?@"An empty slot. Edit in Instrument to give it a sample or a synth.":[NSString stringWithFormat:@"%@ · used in %d %@",s.synth?[self synthSlotName:synthPatches[i]]:[NSString stringWithFormat:@"Sample · %.2f s",s.pcm.size()/2/Rate],[self usesOfInstrument:i],[self usesOfInstrument:i]==1?@"step":@"steps"];
    NSArray<NSSlider*>* sources=[self inspectorSources];
    const BOOL showing=currentTab==TabPattern&&!bankHidden;
    for(NSUInteger k=0;k<inspectorSliders.count;k++){
        const BOOL used=k<sources.count;inspectorSliders[k].hidden=inspectorLabels[k].hidden=!showing||!used;if(!used)continue;
        NSSlider* from=sources[k];NSSlider* to=inspectorSliders[k];
        to.minValue=from.minValue;to.maxValue=from.maxValue;to.numberOfTickMarks=from.numberOfTickMarks;to.allowsTickMarkValuesOnly=from.allowsTickMarkValuesOnly;to.doubleValue=from.doubleValue;to.enabled=from.enabled;
        NSUInteger at=[synthSliders indexOfObjectIdenticalTo:from];NSTextField* label=at!=NSNotFound?synthLabels[at]:bassLabels[[bassSliders indexOfObjectIdenticalTo:from]];
        inspectorLabels[k].stringValue=label.stringValue;[to setAccessibilityLabel:from.accessibilityLabel];to.toolTip=from.toolTip;
    }
    inspectorEntry.stringValue=[NSString stringWithFormat:@"Octave %d · %@\nReturn writes · Space plays · ? all keys",octave,armed?@"writing notes":@"audition only"];
}
