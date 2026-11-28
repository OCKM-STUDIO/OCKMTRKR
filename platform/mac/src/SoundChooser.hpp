// Instrument › Sound, top down: a Sample | Synth switch, then that side's steps.
//   Sample: 1 the sample, 2 chop and edit it, 3 how it plays (root, one-shot, slices on keys).
//   Synth:  1 the instrument (engine), 2 a preset (or a model to start from), 3 its controls.
// The switch shows what the slot plays; flipping it only changes the slot when you then choose
// a sample or an instrument. The older Source, Category, Model and Preset menus stay underneath,
// hidden, so their keys and the tests keep working.
static NSArray<NSString*>* chooserEngineTitles(){return @[@"Braids",@"Plaits",@"Rings",@"BSS",@"03",@"FM Kit",@"Rhodes",@"Organ",@"Piano",@"Stab",@"Hard stab",@"Mono"];}
-(NSTextField*)chooserHeading:(NSString*)title frame:(NSRect)f in:(NSView*)v {
    NSTextField* l=[NSTextField labelWithString:title];l.frame=f;l.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightBold];l.textColor=accent();[v addSubview:l];return l;
}
-(void)buildSoundChooser:(NSView*)content {
    soundModeBar=[NSSegmentedControl segmentedControlWithLabels:@[@"Sample",@"Synth"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(soundModeChanged:)];
    soundModeBar.frame=NSMakeRect(20,958,220,28);soundModeBar.segmentDistribution=NSSegmentDistributionFillEqually;[soundModeBar setAccessibilityLabel:@"Sample or synth"];[content addSubview:soundModeBar];
    soundSlotLabel=[NSTextField labelWithString:@""];soundSlotLabel.frame=NSMakeRect(256,962,444,20);soundSlotLabel.textColor=NSColor.secondaryLabelColor;[content addSubview:soundSlotLabel];
    // Synth: 1 the instrument, as buttons; 2 its presets and models, as one list.
    NSMutableArray* synthSide=[NSMutableArray array];
    [synthSide addObject:[self chooserHeading:@"1  INSTRUMENT" frame:NSMakeRect(20,926,300,16) in:content]];
    NSMutableArray* buttons=[NSMutableArray array];NSArray* titles=chooserEngineTitles();
    for(NSUInteger i=0;i<titles.count;i++){
        NSButton* b=[NSButton buttonWithTitle:titles[i] target:self action:@selector(engineButtonClicked:)];[b setButtonType:NSButtonTypePushOnPushOff];b.bezelStyle=NSBezelStyleRounded;
        b.frame=NSMakeRect(16+(i%6)*114,890-(i/6)*32,112,30);b.tag=enginePageOrder[i];b.toolTip=[NSString stringWithFormat:@"Play %@ in this slot",titles[i]];[content addSubview:b];[buttons addObject:b];[synthSide addObject:b];
    }
    engineButtons=buttons;
    [synthSide addObject:[self chooserHeading:@"2  PRESET" frame:NSMakeRect(20,826,300,16) in:content]];
    [synthSavePreset removeFromSuperview];synthSavePreset.frame=NSMakeRect(520,820,180,28);synthSavePreset.title=@"Save preset… ⇧⌘P";[content addSubview:synthSavePreset];
    NSScrollView* scroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(20,660,680,154)];scroll.hasVerticalScroller=YES;scroll.borderType=NSBezelBorder;
    soundList=[[NSTableView alloc]initWithFrame:scroll.bounds];soundList.headerView=nil;soundList.rowHeight=20;soundList.allowsEmptySelection=YES;soundList.dataSource=self;soundList.delegate=self;[soundList setAccessibilityLabel:@"Presets and models"];
    NSTableColumn* column=[[NSTableColumn alloc]initWithIdentifier:@"sound"];column.width=650;[soundList addTableColumn:column];scroll.documentView=soundList;[content addSubview:scroll];[synthSide addObject:scroll];
    soundSettingsHead=[self chooserHeading:@"3  SETTINGS" frame:NSMakeRect(20,638,300,16) in:content];[synthSide addObject:soundSettingsHead];
    synthSideViews=synthSide;
    // The engine's own controls start under the list (BSS, 03, FM Kit, the keys and Mono).
    for(NSUInteger k=0;k<bassSliders.count;k++){[bassSliders[k] setFrameOrigin:NSMakePoint(180,600-k*31)];[bassLabels[k] setFrameOrigin:NSMakePoint(20,600-k*31)];}
    [synthModelHelp setFrameOrigin:NSMakePoint(20,600)];synthModelHelp.hidden=YES;
    // Sample: 1 the sample, 2 chop and edit, 3 how it plays.
    sampleSettingsView=[[NSView alloc]initWithFrame:NSMakeRect(0,690,720,250)];
    [self chooserHeading:@"1  SAMPLE" frame:NSMakeRect(20,226,300,16) in:sampleSettingsView];
    sampleName=[NSTextField labelWithString:@""];sampleName.frame=NSMakeRect(20,196,480,22);sampleName.font=[NSFont systemFontOfSize:14 weight:NSFontWeightSemibold];sampleName.textColor=ink();[sampleSettingsView addSubview:sampleName];
    NSButton* choose=[NSButton buttonWithTitle:@"Choose sample… ⌘B" target:self action:@selector(browse:)];choose.bezelStyle=NSBezelStyleRounded;choose.frame=NSMakeRect(516,190,184,32);[sampleSettingsView addSubview:choose];
    [self chooserHeading:@"2  CHOP AND EDIT" frame:NSMakeRect(20,160,300,16) in:sampleSettingsView];
    sampleChopButton=[NSButton buttonWithTitle:@"Chop and edit… ⇧⌘E" target:self action:@selector(showSampleEditor:)];sampleChopButton.bezelStyle=NSBezelStyleRounded;sampleChopButton.frame=NSMakeRect(16,122,200,32);[sampleSettingsView addSubview:sampleChopButton];
    sampleChopInfo=[NSTextField labelWithString:@""];sampleChopInfo.frame=NSMakeRect(226,129,474,20);sampleChopInfo.textColor=NSColor.secondaryLabelColor;[sampleSettingsView addSubview:sampleChopInfo];
    [self chooserHeading:@"3  HOW IT PLAYS" frame:NSMakeRect(20,92,300,16) in:sampleSettingsView];
    NSTextField* root=[NSTextField labelWithString:@"Root note"];root.frame=NSMakeRect(20,62,90,22);[sampleSettingsView addSubview:root];
    for(NSView* moved in @[rootMenu,oneShot,sliceKeys])[moved removeFromSuperview];
    NSMutableArray* area=[patternTabViews mutableCopy];[area removeObjectsInArray:@[rootMenu,oneShot,sliceKeys]];patternTabViews=area;
    rootMenu.frame=NSMakeRect(106,58,170,30);oneShot.frame=NSMakeRect(300,60,120,26);sliceKeys.frame=NSMakeRect(430,60,200,26);
    for(NSView* moved in @[rootMenu,oneShot,sliceKeys]){moved.hidden=NO;[sampleSettingsView addSubview:moved];}
    sampleInfo=[NSTextField wrappingLabelWithString:@""];sampleInfo.frame=NSMakeRect(20,6,680,40);sampleInfo.textColor=NSColor.secondaryLabelColor;sampleInfo.font=[NSFont systemFontOfSize:11];[sampleSettingsView addSubview:sampleInfo];
    [content addSubview:sampleSettingsView];
    soundMode=-1;soundModeSlot=-1;
}
-(void)soundModeChanged:(id)sender {soundMode=(int)soundModeBar.selectedSegment;[self syncSynthControls];}
-(void)engineButtonClicked:(NSButton*)sender {
    const int kind=(int)sender.tag;NSInteger at=0;for(int i=0;i<(int)(sizeof enginePageOrder/sizeof enginePageOrder[0]);i++)if(enginePageOrder[i]==kind)at=i+1;
    [synthEnginePage selectItemAtIndex:at];[self synthEnginePageChanged:synthEnginePage];
}
// The list's rows: saved presets, the built-in ones by group, then the engine's models.
-(void)rebuildSoundRows {
    NSMutableArray* rows=[NSMutableArray array];
    if(!engine.samples[selectedInstrument].synth){soundRows=rows;return;}
    const int kind=synthPatches[selectedInstrument].engine;
    NSArray* saved=[self presetList:kind];
    if(saved.count){[rows addObject:@{@"title":@"Your presets",@"header":@YES}];for(NSDictionary* p in saved)[rows addObject:@{@"title":p[@"name"],@"id":p[@"id"]}];}
    int lastGroup=-1;
    for(int i=0;i<builtInPresetCount(kind);i++){const BuiltInPreset& b=builtInPresets(kind)[i];
        if(b.group!=lastGroup){lastGroup=b.group;[rows addObject:@{@"title":[NSString stringWithFormat:@"Built-in · %s",presetGroupNames[b.group]],@"header":@YES}];}
        [rows addObject:@{@"title":@(b.name),@"id":[NSString stringWithFormat:@"builtin:%d:%d",kind,i]}];}
    if(!usesControls(kind)){
        [rows addObject:@{@"title":@"Models · a plain start",@"header":@YES}];NSMutableIndexSet* stars=[self favouritesFor:kind];
        for(int m=0;m<engineModels(kind);m++)[rows addObject:@{@"title":[NSString stringWithFormat:@"%@%s",[stars containsIndex:m]?@"★ ":@"",engineModelName(kind,m)],@"model":@(m)}];
    }
    soundRows=rows;
}
-(NSInteger)soundRowCount{return (NSInteger)soundRows.count;}
-(id)soundRowValue:(NSInteger)row{if(row<0||row>=(NSInteger)soundRows.count)return @"";NSDictionary* r=soundRows[(NSUInteger)row];return r[@"header"]?[r[@"title"] uppercaseString]:[@"   " stringByAppendingString:r[@"title"]];}
-(BOOL)tableView:(NSTableView*)table shouldSelectRow:(NSInteger)row {return table!=soundList||(row>=0&&row<(NSInteger)soundRows.count&&!soundRows[(NSUInteger)row][@"header"]);}
-(BOOL)tableView:(NSTableView*)table isGroupRow:(NSInteger)row {return table==soundList&&row>=0&&row<(NSInteger)soundRows.count&&soundRows[(NSUInteger)row][@"header"]!=nil;}
-(void)soundListChose {
    if(syncingSoundList)return;NSInteger row=soundList.selectedRow;if(row<0||row>=(NSInteger)soundRows.count)return;NSDictionary* r=soundRows[(NSUInteger)row];
    if(r[@"id"]){[self recallSynthPresetID:r[@"id"]];return;}
    if(r[@"model"]){
        const int model=[r[@"model"]intValue];synthCategoryIndex=0;[self syncSynthControls];
        NSInteger at=[synthModel indexOfItemWithRepresentedObject:@(model)];if(at<0)return;[synthModel selectItemAtIndex:at];[self synthChanged:synthModel];
    }
}
-(void)syncSoundChooser {
    if(!soundModeBar)return;
    const Sample& s=engine.samples[selectedInstrument];const BOOL synth=s.synth;
    if(soundModeSlot!=selectedInstrument||soundMode<0){soundMode=synth?1:0;soundModeSlot=selectedInstrument;}
    soundModeBar.selectedSegment=soundMode;const BOOL sampleSide=soundMode==0;
    soundSlotLabel.stringValue=[NSString stringWithFormat:@"Slot %02d plays %@",selectedInstrument+1,s.empty()?@"nothing yet":synth?[self synthSlotName:synthPatches[selectedInstrument]]:[NSString stringWithFormat:@"the sample %@",names[selectedInstrument]]];
    // What steps aside: on the Sample side everything but the sample's steps; on the Synth side
    // the old menus always, and the settings until the slot plays a synth.
    NSMutableSet* keep=[NSMutableSet setWithObjects:soundModeBar,soundSlotLabel,nil];
    NSMutableArray* hide=[NSMutableArray array];
    NSArray* oldRows=@[synthEnginePage,synthCategory,synthModel,synthFavourite,synthPresetLabel,synthPresetMenu,synthCreate,synthInstrument,synthModelHelp];
    for(NSView* v in sampleSettingsView.superview.subviews){
        if([keep containsObject:v])continue;
        BOOL away=NO;
        if(sampleSide)away=v!=sampleSettingsView;
        else if(v==sampleSettingsView||[oldRows containsObject:v])away=YES;
        else if(!synth&&![synthSideViews containsObject:v])away=YES;
        else if([v isKindOfClass:NSTextField.class]&&(v.frame.origin.y==784||v.frame.origin.y==822||v.frame.origin.y==860))away=YES;   // the old menus' labels
        if(away&&!v.hidden){v.hidden=YES;[hide addObject:v];}
    }
    sampleModeHidden=hide;
    if(!sampleSide){
        for(NSButton* b in engineButtons){const BOOL on=synth&&b.tag==synthPatches[selectedInstrument].engine;b.state=on?NSControlStateValueOn:NSControlStateValueOff;b.bezelColor=on?color(.16,.5,.3):nil;}
        soundSettingsHead.hidden=!synth;
        [self rebuildSoundRows];syncingSoundList=YES;[soundList reloadData];
        NSInteger pick=-1;if(synth){id origin=synthPresetOrigins[@(selectedInstrument)];NSDictionary* preset=origin?[self synthPresetWithID:origin engine:synthPatches[selectedInstrument].engine]:nil;
            BOOL clean=preset&&[preset[@"patch"]isEqual:synthDictionary(synthPatches[selectedInstrument])];
            for(NSUInteger i=0;i<soundRows.count&&pick<0;i++){NSDictionary* r=soundRows[i];if(clean?[r[@"id"]isEqual:origin]:(!usesControls(synthPatches[selectedInstrument].engine)&&[r[@"model"]isEqual:@(synthPatches[selectedInstrument].model)]))pick=(NSInteger)i;}}
        if(pick>=0){[soundList selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)pick] byExtendingSelection:NO];[soundList scrollRowToVisible:pick];}else [soundList deselectAll:nil];
        syncingSoundList=NO;
    }else{
        sampleName.stringValue=s.empty()?@"No sample in this slot yet":synth?[NSString stringWithFormat:@"This slot plays %@. Choose a sample to replace it.",[self synthSlotName:synthPatches[selectedInstrument]]]:names[selectedInstrument];
        const BOOL hasSample=!synth&&!s.empty();sampleChopButton.enabled=rootMenu.enabled=oneShot.enabled=sliceKeys.enabled=hasSample;
        const int slices=hasSample?(int)s.slices.size():0;
        sampleChopInfo.stringValue=!hasSample?@"":slices?[NSString stringWithFormat:@"%d slices%@",slices,s.sliceKeys?@" · notes choose them: C-4 is #01":@""]:@"Trim, chop into slices, tune and fit to the tempo.";
        sampleInfo.stringValue=hasSample?[NSString stringWithFormat:@"%.2f s · used in %d %@ · the file on disk is never changed.",s.pcm.size()/2/Rate,[self usesOfInstrument:selectedInstrument],[self usesOfInstrument:selectedInstrument]==1?@"step":@"steps"]:@"";
    }
    // Sound's height follows: the sample side is shorter than a synth's controls.
    if(sampleSide!=soundShort){soundShort=sampleSide;if(sectionHeads)[self layoutInstrumentPage];}
}
