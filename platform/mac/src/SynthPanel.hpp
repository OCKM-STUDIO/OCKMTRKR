#include "SynthPresets.hpp"
// Engines by number: Braids 0, Plaits 1, Rings 2. These keep the per-engine differences in one place.
static int validEngine(int kind){return kind==PlaitsEngine||kind==RingsEngine?kind:BraidsEngine;}
static int engineModels(int kind){return kind==PlaitsEngine?PlaitsModels:kind==RingsEngine?RingsModels:SynthModels;}
static NSString* engineName(int kind){return kind==PlaitsEngine?@"Plaits":kind==RingsEngine?@"Rings":@"Braids";}
static const char* engineModelName(int kind,int model){model=std::clamp(model,0,engineModels(kind)-1);return kind==PlaitsEngine?plaitsModelNames[model]:kind==RingsEngine?ringsModelNames[model]:synthModelNames[model];}
static int engineCategories(int kind){return kind==PlaitsEngine?PlaitsCategoryCount:kind==RingsEngine?2:SynthCategories;}
static int engineFavouriteCategory(int kind){return kind==PlaitsEngine?PlaitsFavourites:kind==RingsEngine?1:FavouriteModels;}
static NSString* engineCategoryName(int kind,int c){return kind==PlaitsEngine?@(plaitsCategoryNames[c]):kind==RingsEngine?(c==0?@"All models":@"Favourites"):@(synthCategoryNames[c]);}
static bool engineCategoryMatches(int kind,int c,int model,bool favourite){return kind==PlaitsEngine?plaitsCategoryMatches(c,model,favourite):kind==RingsEngine?(c==0||(c==1&&favourite)):synthCategoryMatches(c,model,favourite);}
static int engineModelCategory(int kind,int model){return kind==PlaitsEngine?plaitsModelInfo[model].category:kind==RingsEngine?0:synthModelInfo[model].category;}
-(NSString*)synthSlotName:(SynthPatch)p {return [NSString stringWithFormat:@"%@ · %s",engineName(p.engine),engineModelName(p.engine,p.model)];}
-(NSMutableIndexSet*)favouritesFor:(int)kind {return kind==PlaitsEngine?plaitsFavourites:kind==RingsEngine?ringsFavourites:synthFavourites;}
static NSString* favouritesKey(int kind){return kind==PlaitsEngine?@"plaitsFavouriteModels":kind==RingsEngine?@"ringsFavouriteModels":@"braidsFavouriteModels";}
// A slot is a sample, or a Braids, Plaits or Rings patch. Pattern steps still store only the slot number.
-(void)sendSynthPatch:(int)index {
    Command command{Command::SynthParameters,index};command.patch=synthPatches[index];engine.push(command);
}
-(BOOL)createSynthAtSlot:(int)slot {return [self createSynthAtSlot:slot engine:validEngine(synthPage)];}
-(BOOL)createSynthAtSlot:(int)slot engine:(int)kind {
    if(slot<0||slot>=Instruments)return NO;
    if(!self->engine.samples[slot].empty()&&!self->engine.samples[slot].synth&&!testMode){
        NSAlert* alert=[NSAlert new];alert.messageText=[NSString stringWithFormat:@"Replace instrument %02d with a synth?",slot+1];
        alert.informativeText=@"Every step using this slot will play the synth. The original sample file stays on disk. Choose an empty slot to keep the current sound in the bank.";
        [alert addButtonWithTitle:@"Replace"];[alert addButtonWithTitle:@"Cancel"];if([alert runModal]!=NSAlertFirstButtonReturn)return NO;
    }
    kind=validEngine(kind);
    [self pauseAudio];self->engine.samples[slot]=Sample{};sampleGenerations[slot]++;self->engine.samples[slot].synth=true;
    [synthPresetOrigins removeObjectForKey:@(slot)];
    SynthPatch patch=newSynthPatch(kind);if(kind==PlaitsEngine){patch.harmonics=50;patch.colour=50;}
    synthPatches[slot]=patch;[self sendSynthPatch:slot];paths[slot]=@"";demoIDs[slot]=@(-1);names[slot]=[self synthSlotName:patch];selectedInstrument=slot;synthPage=kind;
    [self resumeAudio];[self markChanged];[self syncControls];return YES;
}
-(void)createSynth:(id)sender {if([self createSynthAtSlot:selectedInstrument]){[synthWindow makeFirstResponder:synthCategory];[self message:@"Synth ready. Choose a category, then a model. Command-4, 5 and 6 are the Braids, Plaits and Rings pages. Command-P auditions."];}}
-(void)showBraidsPage:(id)sender {synthPage=BraidsEngine;synthCategoryIndex=0;[self syncSynthControls];}
-(void)showPlaitsPage:(id)sender {synthPage=PlaitsEngine;synthCategoryIndex=0;[self syncSynthControls];}
-(void)showRingsPage:(id)sender {synthPage=RingsEngine;synthCategoryIndex=0;[self syncSynthControls];}
-(void)synthEnginePageChanged:(id)sender {NSInteger i=synthEnginePage.indexOfSelectedItem;if(i==1)[self showPlaitsPage:sender];else if(i==2)[self showRingsPage:sender];else [self showBraidsPage:sender];}
-(void)useSynthEngine:(int)kind {
    kind=validEngine(kind);
    if(self->engine.samples[selectedInstrument].synth){
        synthPage=kind;synthCategoryIndex=0;
        if(synthPatches[selectedInstrument].engine!=kind){
            SynthPatch patch=synthPatches[selectedInstrument];
            if(kind==RingsEngine)patch=newSynthPatch(RingsEngine);   // its own envelope: a long ring
            else{patch.engine=kind;patch.model=kind==PlaitsEngine?0:1;patch.harmonics=50;patch.timbre=kind==PlaitsEngine?50:40;patch.colour=50;}
            synthPatches[selectedInstrument]=patch;[self sendSynthPatch:selectedInstrument];names[selectedInstrument]=[self synthSlotName:patch];[self markChanged];
        }
    }else if(![self createSynthAtSlot:selectedInstrument engine:kind])return;
    [self syncControls];
}
-(void)useBraidsEngine:(id)sender {[self useSynthEngine:BraidsEngine];}
-(void)usePlaitsEngine:(id)sender {[self useSynthEngine:PlaitsEngine];}
-(void)useRingsEngine:(id)sender {[self useSynthEngine:RingsEngine];}
-(void)synthInstrumentChanged:(id)sender {selectedInstrument=(int)synthInstrument.indexOfSelectedItem;[self syncControls];}
-(void)loadSynthFavourites {
    synthFavourites=[NSMutableIndexSet indexSet];plaitsFavourites=[NSMutableIndexSet indexSet];ringsFavourites=[NSMutableIndexSet indexSet];
    id saved=[synthPreferences objectForKey:@"braidsFavouriteModels"];
    if([saved isKindOfClass:NSArray.class])for(id model in saved)if(projectInteger(model,0,SynthModels-1))[synthFavourites addIndex:[model unsignedIntegerValue]];
    saved=[synthPreferences objectForKey:@"plaitsFavouriteModels"];
    if([saved isKindOfClass:NSArray.class])for(id model in saved)if(projectInteger(model,0,PlaitsModels-1))[plaitsFavourites addIndex:[model unsignedIntegerValue]];
    saved=[synthPreferences objectForKey:@"ringsFavouriteModels"];
    if([saved isKindOfClass:NSArray.class])for(id model in saved)if(projectInteger(model,0,RingsModels-1))[ringsFavourites addIndex:[model unsignedIntegerValue]];
}
-(NSArray<NSNumber*>*)synthFavouriteIDs:(NSMutableIndexSet*)stars {
    NSMutableArray* ids=[NSMutableArray array];[stars enumerateIndexesUsingBlock:^(NSUInteger index,BOOL*){[ids addObject:@(index)];}];return ids;
}
-(void)toggleSynthFavourite:(id)sender {
    if(!engine.samples[selectedInstrument].synth)return;auto patch=synthPatches[selectedInstrument];
    NSMutableIndexSet* stars=[self favouritesFor:patch.engine];
    if([stars containsIndex:patch.model])[stars removeIndex:patch.model];else [stars addIndex:patch.model];
    [synthPreferences setObject:[self synthFavouriteIDs:stars] forKey:favouritesKey(patch.engine)];[self syncSynthControls];
}
-(void)synthCategoryChanged:(id)sender {synthCategoryIndex=(int)synthCategory.indexOfSelectedItem;[self syncSynthControls];}
-(void)syncSynthControls {
    if(!synthWindow)return;[self syncSynthPresetMenu];
    [synthInstrument removeAllItems];[synthInstrument addItemsWithTitles:[self instrumentSlotTitles]];[synthInstrument selectItemAtIndex:selectedInstrument];
    BOOL enabled=engine.samples[selectedInstrument].synth;auto p=synthPatches[selectedInstrument];
    const int page=validEngine(synthPage),slotKind=enabled?validEngine(p.engine):BraidsEngine;BOOL onPage=enabled&&slotKind==page;
    NSMutableIndexSet* pageStars=[self favouritesFor:page];NSArray* pagePresets=[self presetList:page];
    BOOL favourite=enabled&&[[self favouritesFor:slotKind] containsIndex:p.model];
    BOOL savedSound=NO;if(onPage)for(NSDictionary* preset in pagePresets)if([preset[@"patch"]isEqual:synthDictionary(p)])savedSound=YES;
    int categories=engineCategories(page),favouriteCategory=engineFavouriteCategory(page);if(synthCategoryIndex<0||synthCategoryIndex>=categories)synthCategoryIndex=0;
    BOOL shown=engineCategoryMatches(page,synthCategoryIndex,p.model,favourite);
    if(onPage&&(synthBrowserInstrument!=selectedInstrument||(synthBrowserModel!=p.model&&!(shown||(synthCategoryIndex==favouriteCategory&&savedSound)))))
        synthCategoryIndex=engineModelCategory(page,p.model);
    synthBrowserInstrument=selectedInstrument;synthBrowserModel=enabled?p.model:-1;
    NSString* pageName=engineName(page);
    synthCreate.enabled=!enabled;synthCreate.title=enabled?[NSString stringWithFormat:@"%@ instrument ready",engineName(slotKind)]:engine.samples[selectedInstrument].empty()?[NSString stringWithFormat:@"Create %@ in this slot",pageName]:[NSString stringWithFormat:@"Replace this slot with %@…",pageName];
    [synthEnginePage selectItemAtIndex:page==PlaitsEngine?1:page==RingsEngine?2:0];
    [synthCategory removeAllItems];for(int c=0;c<categories;c++){NSString* title=engineCategoryName(page,c);if(c==favouriteCategory)title=[NSString stringWithFormat:@"Favourites (%lu)",pageStars.count+pagePresets.count];[synthCategory addItemWithTitle:title];}[synthCategory selectItemAtIndex:synthCategoryIndex];synthCategory.enabled=enabled;
    [synthModel removeAllItems];int selected=-1;
    for(int model=0;model<engineModels(page);model++){
        BOOL starred=[pageStars containsIndex:model];if(!engineCategoryMatches(page,synthCategoryIndex,model,starred))continue;
        [synthModel addItemWithTitle:[NSString stringWithFormat:@"%@%s",starred?@"★ ":@"",engineModelName(page,model)]];synthModel.lastItem.representedObject=@(model);
        if(onPage&&model==p.model)selected=(int)synthModel.numberOfItems-1;
    }
    if(synthCategoryIndex==favouriteCategory)for(NSDictionary* preset in pagePresets){NSMenuItem* item=[[NSMenuItem alloc]initWithTitle:[@"Preset · " stringByAppendingString:preset[@"name"]] action:nil keyEquivalent:@""];item.representedObject=preset[@"id"];[synthModel.menu addItem:item];if(onPage&&[preset[@"patch"]isEqual:synthDictionary(p)])selected=(int)synthModel.numberOfItems-1;}
    BOOL hasModels=synthModel.numberOfItems>0;
    if(selected<0){[synthModel insertItemWithTitle:hasModels?@"Choose a model…":@"No favourites yet — star the active model" atIndex:0];[synthModel itemAtIndex:0].enabled=NO;selected=0;}
    [synthModel selectItemAtIndex:selected];synthModel.enabled=hasModels;
    synthFavourite.enabled=onPage;synthFavourite.title=favourite&&onPage?@"★ Model":@"☆ Model";synthFavourite.toolTip=@"Star this model only (Command-Shift-F). Save preset (Command-Shift-P) remembers the full sound for this engine.";
    synthAuditionButton.enabled=enabled;
    // Tone controls by the slot's engine: Braids two, Plaits three, Rings four.
    const BOOL plaits=slotKind==PlaitsEngine,rings=slotKind==RingsEngine;
    int first=plaits||rings?p.harmonics:p.timbre,second=plaits||rings?p.timbre:p.colour;
    NSArray* titles=plaits?@[@"Harmonics",@"Timbre",@"Attack",@"Decay",@"Sustain",@"Release"]:rings?@[@"Structure",@"Brightness",@"Attack",@"Decay",@"Sustain",@"Release"]:@[@"Timbre",@"Colour",@"Attack",@"Decay",@"Sustain",@"Release"];
    int values[]={first,second,p.attack,p.decay,p.sustain,p.release};
    for(int i=0;i<6;i++){
        synthSliders[i].enabled=enabled;synthSliders[i].integerValue=values[i];[synthSliders[i] setAccessibilityLabel:titles[i]];
        synthLabels[i].stringValue=(i>=2&&i!=4)?[NSString stringWithFormat:@"%@  %.0f ms",titles[i],envelopeSeconds(values[i])*1000]:[NSString stringWithFormat:@"%@  %d%@",titles[i],values[i],i==4?@"%":@""];
    }
    NSString* thirdName=rings?@"Damping":@"Morph";
    synthSliders[6].hidden=synthLabels[6].hidden=!(plaits||rings);synthSliders[6].enabled=plaits||rings;synthSliders[6].integerValue=p.colour;[synthSliders[6] setAccessibilityLabel:thirdName];
    synthLabels[6].stringValue=[NSString stringWithFormat:@"%@  %d",thirdName,p.colour];
    synthSliders[7].hidden=synthLabels[7].hidden=!rings;synthSliders[7].enabled=rings;synthSliders[7].integerValue=p.position;
    synthLabels[7].stringValue=[NSString stringWithFormat:@"Position  %d",p.position];
    NSString* thirdHelp=@"",*fourthHelp=@"";
    if(plaits){const auto& info=plaitsModelInfo[p.model];
        synthModelHelp.stringValue=[NSString stringWithFormat:@"ACTIVE: %@\n%s",@(plaitsModelNames[p.model]),info.character];
        synthTimbreHelp.stringValue=@(info.harmonics);synthColourHelp.stringValue=[NSString stringWithFormat:@"%@\nMorph: %s",@(info.timbre),info.morph];thirdHelp=@(info.morph);
    }else if(rings){const auto& info=ringsModelInfo[p.model];
        synthModelHelp.stringValue=[NSString stringWithFormat:@"ACTIVE: %@\n%s",@(ringsModelNames[p.model]),info.character];
        synthTimbreHelp.stringValue=@(info.structure);synthColourHelp.stringValue=[NSString stringWithFormat:@"%@\n%s",@(info.brightness),info.damping];thirdHelp=@(info.damping);fourthHelp=@(info.position);
    }else if(enabled){const auto& info=synthModelInfo[p.model];
        synthModelHelp.stringValue=[NSString stringWithFormat:@"ACTIVE: %@\n%s",@(synthModelNames[p.model]),info.character];
        synthTimbreHelp.stringValue=@(info.timbre);synthColourHelp.stringValue=@(info.colour);
    }else{synthModelHelp.stringValue=@"Create a synth in this slot, or choose a model. Command-4 is Braids, Command-5 is Plaits, Command-6 is Rings.";synthTimbreHelp.stringValue=@"The selected model's first tone control will be explained here.";synthColourHelp.stringValue=@"The selected model's second tone control will be explained here.";}
    [synthSliders[0]setAccessibilityHelp:synthTimbreHelp.stringValue];[synthSliders[1]setAccessibilityHelp:synthColourHelp.stringValue];[synthSliders[6]setAccessibilityHelp:thirdHelp];[synthSliders[7]setAccessibilityHelp:fourthHelp];
    synthSliders[0].toolTip=synthTimbreHelp.stringValue;synthSliders[1].toolTip=synthColourHelp.stringValue;synthSliders[6].toolTip=thirdHelp;synthSliders[7].toolTip=fourthHelp;
    synthWindow.title=[NSString stringWithFormat:@"%@ · OCKM TRKR",pageName];
    synthDescription.stringValue=!enabled?@"Samples, Braids, Plaits and Rings share the same 48 slots. A pattern step stores only the slot number. Choosing a model fills this slot and keeps that engine.":!hasModels?@"No favourites on this page yet. Save a preset with Command-Shift-P, or star a model with Command-Shift-F. Browsing does not change the sound.":!onPage?@"This page is another engine. Choose a model to fill the slot with it. The current sound stays until you do.":@"Notes set pitch. OFF releases the envelope. TIM and COL automate the second and third tone controls. Each engine keeps its own patches.";
}
-(void)synthChanged:(id)sender {
    int chosenModel=-1;
    if(sender==synthModel){id value=synthModel.selectedItem.representedObject;if([value isKindOfClass:NSString.class]){[self recallSynthPresetID:value];return;}if(!projectInteger(value,0,engineModels(validEngine(synthPage))-1))return;chosenModel=[value intValue];if(!engine.samples[selectedInstrument].synth&&![self createSynthAtSlot:selectedInstrument engine:synthPage])return;}
    else if(!engine.samples[selectedInstrument].synth)return;
    SynthPatch patch=synthPatches[selectedInstrument];
    if(sender==synthModel){
        if(validEngine(synthPage)!=patch.engine){
            const int kind=validEngine(synthPage);
            if(kind==RingsEngine)patch=newSynthPatch(RingsEngine);
            else{patch.engine=kind;patch.harmonics=50;patch.timbre=kind==PlaitsEngine?50:40;patch.colour=50;}
        }
        patch.model=chosenModel;
    }else{
        if(patch.engine==PlaitsEngine||patch.engine==RingsEngine){patch.harmonics=(int)synthSliders[0].integerValue;patch.timbre=(int)synthSliders[1].integerValue;patch.colour=(int)synthSliders[6].integerValue;}
        else{patch.timbre=(int)synthSliders[0].integerValue;patch.colour=(int)synthSliders[1].integerValue;}
        if(patch.engine==RingsEngine)patch.position=(int)synthSliders[7].integerValue;
        patch.attack=(int)synthSliders[2].integerValue;patch.decay=(int)synthSliders[3].integerValue;patch.sustain=(int)synthSliders[4].integerValue;patch.release=(int)synthSliders[5].integerValue;
    }
    synthPatches[selectedInstrument]=patch;
    [self sendSynthPatch:selectedInstrument];names[selectedInstrument]=[self synthSlotName:synthPatches[selectedInstrument]];[self markChanged];[self syncControls];
}
-(void)synthAudition:(id)sender {if(engine.samples[selectedInstrument].synth)engine.push({Command::Audition,selectedTrack,60,100,selectedInstrument});}
-(void)synthDone:(id)sender {[synthWindow orderOut:nil];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self];}
-(void)buildSynthWindow {
    if(synthWindow)return;
    synthBrowserInstrument=-1;synthBrowserModel=-1;
    synthWindow=[[SynthWindow alloc]initWithContentRect:NSMakeRect(0,0,720,900) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
    synthWindow.title=@"Braids · OCKM TRKR";synthWindow.releasedWhenClosed=NO;synthWindow.trackerWindow=self.window;synthWindow.cancelTarget=self;synthWindow.cancelAction=@selector(synthDone:);synthWindow.synthTarget=self;synthWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];NSView* content=synthWindow.contentView;
    auto label=[&](NSString* title,NSRect rect){NSTextField* l=[NSTextField labelWithString:title];l.frame=rect;l.maximumNumberOfLines=3;l.lineBreakMode=NSLineBreakByWordWrapping;l.cell.wraps=YES;l.cell.scrollable=NO;[content addSubview:l];return l;};
    synthEnginePage=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,856,250,32) pullsDown:NO];[synthEnginePage addItemsWithTitles:@[@"Braids page  ⌘4",@"Plaits page  ⌘5",@"Rings page  ⌘6"]];synthEnginePage.target=self;synthEnginePage.action=@selector(synthEnginePageChanged:);[synthEnginePage setAccessibilityLabel:@"Synth engine page"];[content addSubview:synthEnginePage];
    synthCreate=[NSButton buttonWithTitle:@"Create synth in this slot" target:self action:@selector(createSynth:)];synthCreate.frame=NSMakeRect(280,856,420,32);synthCreate.bezelStyle=NSBezelStyleRounded;[content addSubview:synthCreate];
    synthInstrument=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,818,680,30) pullsDown:NO];synthInstrument.target=self;synthInstrument.action=@selector(synthInstrumentChanged:);[content addSubview:synthInstrument];
    label(@"Presets · ⌘3",NSMakeRect(20,784,130,24));synthPresetMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,780,350,30) pullsDown:NO];synthPresetMenu.target=self;synthPresetMenu.action=@selector(synthPresetChanged:);[synthPresetMenu setAccessibilityLabel:@"Synth presets, saved and built-in"];[content addSubview:synthPresetMenu];synthWindow.presetControl=synthPresetMenu;
    synthSavePreset=[NSButton buttonWithTitle:@"Save… ⇧⌘P" target:self action:@selector(saveSynthPreset:)];synthSavePreset.frame=NSMakeRect(520,780,180,30);synthSavePreset.bezelStyle=NSBezelStyleRounded;[content addSubview:synthSavePreset];
    label(@"Category · ⌘1",NSMakeRect(20,740,130,24));synthCategory=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,736,540,30) pullsDown:NO];synthCategory.target=self;synthCategory.action=@selector(synthCategoryChanged:);[synthCategory setAccessibilityLabel:@"Synth category"];[content addSubview:synthCategory];synthWindow.categoryControl=synthCategory;
    label(@"Model · ⌘2",NSMakeRect(20,698,130,24));synthModel=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,694,390,30) pullsDown:NO];synthModel.target=self;synthModel.action=@selector(synthChanged:);[synthModel setAccessibilityLabel:@"Synth model"];[content addSubview:synthModel];synthWindow.modelControl=synthModel;
    synthFavourite=[NSButton buttonWithTitle:@"☆ Favourite" target:self action:@selector(toggleSynthFavourite:)];synthFavourite.frame=NSMakeRect(560,694,140,30);synthFavourite.bezelStyle=NSBezelStyleRounded;[content addSubview:synthFavourite];
    synthModelHelp=label(@"",NSMakeRect(20,634,680,48));
    NSMutableArray* sliders=[NSMutableArray array];NSMutableArray* labels=[NSMutableArray array];NSArray* titles=@[@"Timbre",@"Colour",@"Attack",@"Decay",@"Sustain",@"Release"];int yPositions[]={588,506,350,312,274,236};
    for(int i=0;i<6;i++){
        CGFloat y=yPositions[i];[labels addObject:label(titles[i],NSMakeRect(20,y,155,25))];NSSlider* slider=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,y,520,25)];slider.minValue=0;slider.maxValue=100;slider.continuous=YES;slider.target=self;slider.action=@selector(synthChanged:);[slider setAccessibilityLabel:titles[i]];[content addSubview:slider];[sliders addObject:slider];
    }
    [labels addObject:label(@"Morph",NSMakeRect(20,428,155,25))];NSSlider* morph=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,428,520,25)];morph.minValue=0;morph.maxValue=100;morph.continuous=YES;morph.target=self;morph.action=@selector(synthChanged:);[morph setAccessibilityLabel:@"Morph"];morph.hidden=YES;[content addSubview:morph];[sliders addObject:morph];
    // Rings' fourth control.
    [labels addObject:label(@"Position",NSMakeRect(20,390,155,25))];NSSlider* position=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,390,520,25)];position.minValue=0;position.maxValue=100;position.continuous=YES;position.target=self;position.action=@selector(synthChanged:);[position setAccessibilityLabel:@"Position"];position.hidden=YES;[content addSubview:position];[sliders addObject:position];
    synthSliders=sliders;synthLabels=labels;
    synthTimbreHelp=label(@"",NSMakeRect(180,548,520,36));synthColourHelp=label(@"",NSMakeRect(180,466,520,36));
    synthDescription=label(@"",NSMakeRect(20,160,680,62));
    label(@"⌘4 / ⌘5 / ⌘6: Braids, Plaits, Rings page · ⇧ with it: use that engine in this slot\n⌘1: category · ⌘2: model · ⌘3: presets · ⇧⌘P: save preset\nTab / Shift-Tab: controls · Arrows: ±1 · Shift-arrows: ±10 · ⌘P: audition\n⇧⌘F: star model · Return / Escape: back to pattern",NSMakeRect(20,68,680,88)).maximumNumberOfLines=4;
    synthAuditionButton=[NSButton buttonWithTitle:@"Audition C4 · ⌘P" target:self action:@selector(synthAudition:)];synthAuditionButton.frame=NSMakeRect(20,20,200,32);synthAuditionButton.bezelStyle=NSBezelStyleRounded;[content addSubview:synthAuditionButton];
    NSButton* silence=[NSButton buttonWithTitle:@"Silence" target:self action:@selector(panic:)];silence.frame=NSMakeRect(235,20,140,32);silence.bezelStyle=NSBezelStyleRounded;[content addSubview:silence];
    NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(synthDone:)];done.frame=NSMakeRect(390,20,310,32);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";[content addSubview:done];
    NSMutableArray* order=[NSMutableArray arrayWithObjects:synthEnginePage,synthInstrument,synthCreate,synthPresetMenu,synthSavePreset,synthCategory,synthModel,synthFavourite,synthSliders[0],synthSliders[1],synthSliders[6],synthSliders[7],nil];
    for(int i=2;i<6;i++)[order addObject:synthSliders[i]];[order addObjectsFromArray:@[synthAuditionButton,silence,done]];synthWindow.effectControls=order;[synthWindow center];
}
-(void)showSynth:(id)sender {
    if(!engine.samples[selectedInstrument].synth&&!engine.samples[selectedInstrument].empty()){NSInteger empty=[self freeInstrument];if(empty>=0)selectedInstrument=(int)empty;}
    if(engine.samples[selectedInstrument].synth)synthPage=synthPatches[selectedInstrument].engine;
    [self buildSynthWindow];[self syncControls];[synthWindow makeKeyAndOrderFront:nil];[synthWindow makeFirstResponder:engine.samples[selectedInstrument].synth?synthCategory:synthCreate];
}
