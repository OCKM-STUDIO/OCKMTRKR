#include "SynthPresets.hpp"
-(NSString*)synthSlotName:(SynthPatch)p {return [NSString stringWithFormat:@"%@ · %s",p.engine==PlaitsEngine?@"Plaits":@"Braids",p.engine==PlaitsEngine?plaitsModelNames[std::clamp(p.model,0,PlaitsModels-1)]:synthModelNames[std::clamp(p.model,0,SynthModels-1)]];}
// A slot is a sample, a Braids patch, or a Plaits patch. Pattern steps still store only the slot number.
-(void)sendSynthPatch:(int)index {
    Command command{Command::SynthParameters,index};command.patch=synthPatches[index];engine.push(command);
}
-(BOOL)createSynthAtSlot:(int)slot {return [self createSynthAtSlot:slot engine:synthPage==PlaitsEngine?PlaitsEngine:BraidsEngine];}
-(BOOL)createSynthAtSlot:(int)slot engine:(int)kind {
    if(slot<0||slot>=Instruments)return NO;
    if(!self->engine.samples[slot].empty()&&!self->engine.samples[slot].synth&&!testMode){
        NSAlert* alert=[NSAlert new];alert.messageText=[NSString stringWithFormat:@"Replace instrument %02d with a synth?",slot+1];
        alert.informativeText=@"Every step using this slot will play the synth. The original sample file stays on disk. Choose an empty slot to keep the current sound in the bank.";
        [alert addButtonWithTitle:@"Replace"];[alert addButtonWithTitle:@"Cancel"];if([alert runModal]!=NSAlertFirstButtonReturn)return NO;
    }
    kind=kind==PlaitsEngine?PlaitsEngine:BraidsEngine;
    [self pauseAudio];self->engine.samples[slot]=Sample{};sampleGenerations[slot]++;self->engine.samples[slot].synth=true;
    [synthPresetOrigins removeObjectForKey:@(slot)];
    SynthPatch patch;patch.engine=kind;if(kind==PlaitsEngine){patch.model=0;patch.harmonics=50;patch.timbre=50;patch.colour=50;}
    synthPatches[slot]=patch;[self sendSynthPatch:slot];paths[slot]=@"";demoIDs[slot]=@(-1);names[slot]=[self synthSlotName:patch];selectedInstrument=slot;synthPage=kind;
    [self resumeAudio];[self markChanged];[self syncControls];return YES;
}
-(void)createSynth:(id)sender {if([self createSynthAtSlot:selectedInstrument]){[synthWindow makeFirstResponder:synthCategory];[self message:@"Synth ready. Choose a category, then a model. Command-4 is the Braids page, Command-5 the Plaits page. Command-P auditions."];}}
-(void)showBraidsPage:(id)sender {synthPage=BraidsEngine;synthCategoryIndex=0;[self syncSynthControls];}
-(void)showPlaitsPage:(id)sender {synthPage=PlaitsEngine;synthCategoryIndex=0;[self syncSynthControls];}
-(void)synthEnginePageChanged:(id)sender {if(synthEnginePage.indexOfSelectedItem==1)[self showPlaitsPage:sender];else [self showBraidsPage:sender];}
-(void)useSynthEngine:(int)kind {
    kind=kind==PlaitsEngine?PlaitsEngine:BraidsEngine;
    if(self->engine.samples[selectedInstrument].synth){
        synthPage=kind;synthCategoryIndex=0;
        if(synthPatches[selectedInstrument].engine!=kind){
            SynthPatch patch=synthPatches[selectedInstrument];patch.engine=kind;patch.model=kind==PlaitsEngine?0:1;patch.harmonics=50;patch.timbre=kind==PlaitsEngine?50:40;patch.colour=50;
            synthPatches[selectedInstrument]=patch;[self sendSynthPatch:selectedInstrument];names[selectedInstrument]=[self synthSlotName:patch];[self markChanged];
        }
    }else if(![self createSynthAtSlot:selectedInstrument engine:kind])return;
    [self syncControls];
}
-(void)useBraidsEngine:(id)sender {[self useSynthEngine:BraidsEngine];}
-(void)usePlaitsEngine:(id)sender {[self useSynthEngine:PlaitsEngine];}
-(void)synthInstrumentChanged:(id)sender {selectedInstrument=(int)synthInstrument.indexOfSelectedItem;[self syncControls];}
-(void)loadSynthFavourites {
    synthFavourites=[NSMutableIndexSet indexSet];plaitsFavourites=[NSMutableIndexSet indexSet];
    id saved=[synthPreferences objectForKey:@"braidsFavouriteModels"];
    if([saved isKindOfClass:NSArray.class])for(id model in saved)if(projectInteger(model,0,SynthModels-1))[synthFavourites addIndex:[model unsignedIntegerValue]];
    saved=[synthPreferences objectForKey:@"plaitsFavouriteModels"];
    if([saved isKindOfClass:NSArray.class])for(id model in saved)if(projectInteger(model,0,PlaitsModels-1))[plaitsFavourites addIndex:[model unsignedIntegerValue]];
}
-(NSArray<NSNumber*>*)synthFavouriteIDs:(NSMutableIndexSet*)stars {
    NSMutableArray* ids=[NSMutableArray array];[stars enumerateIndexesUsingBlock:^(NSUInteger index,BOOL*){[ids addObject:@(index)];}];return ids;
}
-(void)toggleSynthFavourite:(id)sender {
    if(!engine.samples[selectedInstrument].synth)return;auto patch=synthPatches[selectedInstrument];BOOL plaits=patch.engine==PlaitsEngine;
    NSMutableIndexSet* stars=plaits?plaitsFavourites:synthFavourites;
    if([stars containsIndex:patch.model])[stars removeIndex:patch.model];else [stars addIndex:patch.model];
    [synthPreferences setObject:[self synthFavouriteIDs:stars] forKey:plaits?@"plaitsFavouriteModels":@"braidsFavouriteModels"];[self syncSynthControls];
}
-(void)synthCategoryChanged:(id)sender {synthCategoryIndex=(int)synthCategory.indexOfSelectedItem;[self syncSynthControls];}
-(void)syncSynthControls {
    if(!synthWindow)return;[self syncSynthPresetMenu];
    [synthInstrument removeAllItems];[synthInstrument addItemsWithTitles:[self instrumentSlotTitles]];[synthInstrument selectItemAtIndex:selectedInstrument];
    BOOL enabled=engine.samples[selectedInstrument].synth;auto p=synthPatches[selectedInstrument];BOOL plaitsPage=synthPage==PlaitsEngine;BOOL plaitsSlot=enabled&&p.engine==PlaitsEngine;
    NSMutableIndexSet* pageStars=plaitsPage?plaitsFavourites:synthFavourites;NSArray* pagePresets=plaitsPage?plaitsPresets:synthPresets;
    BOOL favourite=plaitsSlot?[plaitsFavourites containsIndex:p.model]:enabled&&[synthFavourites containsIndex:p.model];
    BOOL savedSound=NO;if(enabled&&p.engine==(plaitsPage?PlaitsEngine:BraidsEngine))for(NSDictionary* preset in pagePresets)if([preset[@"patch"]isEqual:synthDictionary(p)])savedSound=YES;
    int categories=plaitsPage?PlaitsCategoryCount:SynthCategories;if(synthCategoryIndex<0||synthCategoryIndex>=categories)synthCategoryIndex=0;
    BOOL shown=plaitsPage?plaitsCategoryMatches(synthCategoryIndex,p.model,favourite):synthCategoryMatches(synthCategoryIndex,p.model,favourite);
    if(plaitsSlot==plaitsPage&&enabled&&(synthBrowserInstrument!=selectedInstrument||(synthBrowserModel!=p.model&&!(shown||(synthCategoryIndex==(plaitsPage?PlaitsFavourites:FavouriteModels)&&savedSound)))))
        synthCategoryIndex=plaitsPage?plaitsModelInfo[p.model].category:synthModelInfo[p.model].category;
    synthBrowserInstrument=selectedInstrument;synthBrowserModel=enabled?p.model:-1;
    NSString* pageName=plaitsPage?@"Plaits":@"Braids";
    synthCreate.enabled=!enabled;synthCreate.title=enabled?(plaitsSlot?@"Plaits instrument ready":@"Braids instrument ready"):engine.samples[selectedInstrument].empty()?[NSString stringWithFormat:@"Create %@ in this slot",pageName]:[NSString stringWithFormat:@"Replace this slot with %@…",pageName];
    [synthEnginePage selectItemAtIndex:plaitsPage?1:0];
    [synthCategory removeAllItems];for(int c=0;c<categories;c++){NSString* title=plaitsPage?@(plaitsCategoryNames[c]):@(synthCategoryNames[c]);if(c==(plaitsPage?PlaitsFavourites:FavouriteModels))title=[NSString stringWithFormat:@"Favourites (%lu)",pageStars.count+pagePresets.count];[synthCategory addItemWithTitle:title];}[synthCategory selectItemAtIndex:synthCategoryIndex];synthCategory.enabled=enabled;
    [synthModel removeAllItems];int selected=-1;int modelCount=plaitsPage?PlaitsModels:SynthModels;
    for(int model=0;model<modelCount;model++){
        BOOL starred=[pageStars containsIndex:model];BOOL match=plaitsPage?plaitsCategoryMatches(synthCategoryIndex,model,starred):synthCategoryMatches(synthCategoryIndex,model,starred);if(!match)continue;
        NSString* label=plaitsPage?@(plaitsModelNames[model]):@(synthModelNames[model]);
        [synthModel addItemWithTitle:[NSString stringWithFormat:@"%@%@",starred?@"★ ":@"",label]];synthModel.lastItem.representedObject=@(model);
        if(plaitsSlot==plaitsPage&&model==p.model)selected=(int)synthModel.numberOfItems-1;
    }
    int favouriteCategory=plaitsPage?PlaitsFavourites:FavouriteModels;
    if(synthCategoryIndex==favouriteCategory)for(NSDictionary* preset in pagePresets){NSMenuItem* item=[[NSMenuItem alloc]initWithTitle:[@"Preset · " stringByAppendingString:preset[@"name"]] action:nil keyEquivalent:@""];item.representedObject=preset[@"id"];[synthModel.menu addItem:item];if(plaitsSlot==plaitsPage&&[preset[@"patch"]isEqual:synthDictionary(p)])selected=(int)synthModel.numberOfItems-1;}
    BOOL hasModels=synthModel.numberOfItems>0;
    if(selected<0){[synthModel insertItemWithTitle:hasModels?@"Choose a model…":@"No favourites yet — star the active model" atIndex:0];[synthModel itemAtIndex:0].enabled=NO;selected=0;}
    [synthModel selectItemAtIndex:selected];synthModel.enabled=hasModels;
    BOOL starEnabled=enabled&&plaitsSlot==plaitsPage;synthFavourite.enabled=starEnabled;synthFavourite.title=favourite&&starEnabled?@"★ Model":@"☆ Model";synthFavourite.toolTip=@"Star this model only (Command-Shift-F). Save preset (Command-Shift-P) remembers the full sound for this engine.";
    synthAuditionButton.enabled=enabled;
    int attack=p.attack,decay=p.decay,sustain=p.sustain,release=p.release;
    int first=plaitsSlot?p.harmonics:p.timbre,second=plaitsSlot?p.timbre:p.colour;
    NSArray* titles=plaitsSlot?@[@"Harmonics",@"Timbre",@"Attack",@"Decay",@"Sustain",@"Release"]:@[@"Timbre",@"Colour",@"Attack",@"Decay",@"Sustain",@"Release"];
    int values[]={first,second,attack,decay,sustain,release};
    for(int i=0;i<6;i++){
        synthSliders[i].enabled=enabled;synthSliders[i].integerValue=values[i];[synthSliders[i] setAccessibilityLabel:titles[i]];
        synthLabels[i].stringValue=(i>=2&&i!=4)?[NSString stringWithFormat:@"%@  %.0f ms",titles[i],envelopeSeconds(values[i])*1000]:[NSString stringWithFormat:@"%@  %d%@",titles[i],values[i],i==4?@"%":@""];
    }
    synthSliders[6].hidden=synthLabels[6].hidden=!plaitsSlot;synthSliders[6].enabled=plaitsSlot;synthSliders[6].integerValue=p.colour;
    synthLabels[6].stringValue=[NSString stringWithFormat:@"Morph  %d",p.colour];
    if(plaitsSlot){const auto& info=plaitsModelInfo[p.model];
        synthModelHelp.stringValue=[NSString stringWithFormat:@"ACTIVE: %@\n%s",@(plaitsModelNames[p.model]),info.character];
        synthTimbreHelp.stringValue=@(info.harmonics);synthColourHelp.stringValue=[NSString stringWithFormat:@"%@\nMorph: %s",@(info.timbre),info.morph];
    }else if(enabled){const auto& info=synthModelInfo[p.model];
        synthModelHelp.stringValue=[NSString stringWithFormat:@"ACTIVE: %@\n%s",@(synthModelNames[p.model]),info.character];
        synthTimbreHelp.stringValue=@(info.timbre);synthColourHelp.stringValue=@(info.colour);
    }else{synthModelHelp.stringValue=@"Create a synth in this slot, or choose a model. Command-4 is Braids, Command-5 is Plaits.";synthTimbreHelp.stringValue=@"The selected model's first tone control will be explained here.";synthColourHelp.stringValue=@"The selected model's second tone control will be explained here.";}
    [synthSliders[0]setAccessibilityHelp:synthTimbreHelp.stringValue];[synthSliders[1]setAccessibilityHelp:synthColourHelp.stringValue];[synthSliders[6]setAccessibilityHelp:plaitsSlot?@(plaitsModelInfo[p.model].morph):@""];
    synthSliders[0].toolTip=synthTimbreHelp.stringValue;synthSliders[1].toolTip=synthColourHelp.stringValue;synthSliders[6].toolTip=plaitsSlot?@(plaitsModelInfo[p.model].morph):@"";
    synthWindow.title=plaitsPage?@"Plaits · OCKM TRKR":@"Braids · OCKM TRKR";
    synthDescription.stringValue=!enabled?@"Samples, Braids and Plaits share the same 48 slots. A pattern step stores only the slot number. Choosing a model fills this slot and keeps that engine.":!hasModels?@"No favourites on this page yet. Save a preset with Command-Shift-P, or star a model with Command-Shift-F. Browsing does not change the sound.":plaitsSlot!=plaitsPage?@"This page is the other engine. Choose a model to fill the slot with it. The current sound stays until you do.":@"Notes set pitch. OFF releases the envelope. TIM and COL automate the second and third tone controls. Braids patches never open as Plaits.";
}
-(void)synthChanged:(id)sender {
    int chosenModel=-1;
    if(sender==synthModel){id value=synthModel.selectedItem.representedObject;if([value isKindOfClass:NSString.class]){[self recallSynthPresetID:value];return;}if(!projectInteger(value,0,(synthPage==PlaitsEngine?PlaitsModels:SynthModels)-1))return;chosenModel=[value intValue];if(!engine.samples[selectedInstrument].synth&&![self createSynthAtSlot:selectedInstrument engine:synthPage])return;}
    else if(!engine.samples[selectedInstrument].synth)return;
    SynthPatch current=synthPatches[selectedInstrument];int kind=current.engine,model=current.model,harmonics=current.harmonics,timbre=current.timbre,colour=current.colour;
    if(sender==synthModel){model=chosenModel;if(synthPage!=current.engine){kind=synthPage;harmonics=50;timbre=kind==PlaitsEngine?50:40;colour=50;}}
    else if(current.engine==PlaitsEngine){harmonics=(int)synthSliders[0].integerValue;timbre=(int)synthSliders[1].integerValue;colour=(int)synthSliders[6].integerValue;}
    else {timbre=(int)synthSliders[0].integerValue;colour=(int)synthSliders[1].integerValue;}
    synthPatches[selectedInstrument]={model,timbre,colour,(int)synthSliders[2].integerValue,(int)synthSliders[3].integerValue,(int)synthSliders[4].integerValue,(int)synthSliders[5].integerValue,kind,harmonics};
    [self sendSynthPatch:selectedInstrument];names[selectedInstrument]=[self synthSlotName:synthPatches[selectedInstrument]];[self markChanged];[self syncControls];
}
-(void)synthAudition:(id)sender {if(engine.samples[selectedInstrument].synth)engine.push({Command::Audition,selectedTrack,60,100,selectedInstrument});}
-(void)synthDone:(id)sender {[synthWindow orderOut:nil];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self];}
-(void)buildSynthWindow {
    if(synthWindow)return;
    synthBrowserInstrument=-1;synthBrowserModel=-1;
    synthWindow=[[SynthWindow alloc]initWithContentRect:NSMakeRect(0,0,720,860) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
    synthWindow.title=@"Braids · OCKM TRKR";synthWindow.releasedWhenClosed=NO;synthWindow.trackerWindow=self.window;synthWindow.cancelTarget=self;synthWindow.cancelAction=@selector(synthDone:);synthWindow.synthTarget=self;synthWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];NSView* content=synthWindow.contentView;
    auto label=[&](NSString* title,NSRect rect){NSTextField* l=[NSTextField labelWithString:title];l.frame=rect;l.maximumNumberOfLines=3;l.lineBreakMode=NSLineBreakByWordWrapping;l.cell.wraps=YES;l.cell.scrollable=NO;[content addSubview:l];return l;};
    synthEnginePage=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,816,250,32) pullsDown:NO];[synthEnginePage addItemsWithTitles:@[@"Braids page  ⌘4",@"Plaits page  ⌘5"]];synthEnginePage.target=self;synthEnginePage.action=@selector(synthEnginePageChanged:);[synthEnginePage setAccessibilityLabel:@"Synth engine page"];[content addSubview:synthEnginePage];
    synthCreate=[NSButton buttonWithTitle:@"Create synth in this slot" target:self action:@selector(createSynth:)];synthCreate.frame=NSMakeRect(280,816,420,32);synthCreate.bezelStyle=NSBezelStyleRounded;[content addSubview:synthCreate];
    synthInstrument=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,778,680,30) pullsDown:NO];synthInstrument.target=self;synthInstrument.action=@selector(synthInstrumentChanged:);[content addSubview:synthInstrument];
    label(@"Presets · ⌘3",NSMakeRect(20,744,130,24));synthPresetMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,740,350,30) pullsDown:NO];synthPresetMenu.target=self;synthPresetMenu.action=@selector(synthPresetChanged:);[synthPresetMenu setAccessibilityLabel:@"Synth presets, saved and built-in"];[content addSubview:synthPresetMenu];synthWindow.presetControl=synthPresetMenu;
    synthSavePreset=[NSButton buttonWithTitle:@"Save… ⇧⌘P" target:self action:@selector(saveSynthPreset:)];synthSavePreset.frame=NSMakeRect(520,740,180,30);synthSavePreset.bezelStyle=NSBezelStyleRounded;[content addSubview:synthSavePreset];
    label(@"Category · ⌘1",NSMakeRect(20,700,130,24));synthCategory=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,696,540,30) pullsDown:NO];synthCategory.target=self;synthCategory.action=@selector(synthCategoryChanged:);[synthCategory setAccessibilityLabel:@"Synth category"];[content addSubview:synthCategory];synthWindow.categoryControl=synthCategory;
    label(@"Model · ⌘2",NSMakeRect(20,658,130,24));synthModel=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,654,390,30) pullsDown:NO];synthModel.target=self;synthModel.action=@selector(synthChanged:);[synthModel setAccessibilityLabel:@"Synth model"];[content addSubview:synthModel];synthWindow.modelControl=synthModel;
    synthFavourite=[NSButton buttonWithTitle:@"☆ Favourite" target:self action:@selector(toggleSynthFavourite:)];synthFavourite.frame=NSMakeRect(560,654,140,30);synthFavourite.bezelStyle=NSBezelStyleRounded;[content addSubview:synthFavourite];
    synthModelHelp=label(@"",NSMakeRect(20,594,680,48));
    NSMutableArray* sliders=[NSMutableArray array];NSMutableArray* labels=[NSMutableArray array];NSArray* titles=@[@"Timbre",@"Colour",@"Attack",@"Decay",@"Sustain",@"Release"];int yPositions[]={548,466,350,312,274,236};
    for(int i=0;i<6;i++){
        CGFloat y=yPositions[i];[labels addObject:label(titles[i],NSMakeRect(20,y,155,25))];NSSlider* slider=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,y,520,25)];slider.minValue=0;slider.maxValue=100;slider.continuous=YES;slider.target=self;slider.action=@selector(synthChanged:);[slider setAccessibilityLabel:titles[i]];[content addSubview:slider];[sliders addObject:slider];
    }
    [labels addObject:label(@"Morph",NSMakeRect(20,388,155,25))];NSSlider* morph=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,388,520,25)];morph.minValue=0;morph.maxValue=100;morph.continuous=YES;morph.target=self;morph.action=@selector(synthChanged:);[morph setAccessibilityLabel:@"Morph"];morph.hidden=YES;[content addSubview:morph];[sliders addObject:morph];
    synthSliders=sliders;synthLabels=labels;
    synthTimbreHelp=label(@"",NSMakeRect(180,508,520,36));synthColourHelp=label(@"",NSMakeRect(180,426,520,36));
    synthDescription=label(@"",NSMakeRect(20,160,680,62));
    label(@"⌘4: Braids page · ⌘5: Plaits page · ⇧⌘4 / ⇧⌘5: use that engine in this slot\n⌘1: category · ⌘2: model · ⌘3: presets · ⇧⌘P: save preset\nTab / Shift-Tab: controls · Arrows: ±1 · Shift-arrows: ±10 · ⌘P: audition\n⇧⌘F: star model · Return / Escape: back to pattern",NSMakeRect(20,68,680,88)).maximumNumberOfLines=4;
    synthAuditionButton=[NSButton buttonWithTitle:@"Audition C4 · ⌘P" target:self action:@selector(synthAudition:)];synthAuditionButton.frame=NSMakeRect(20,20,200,32);synthAuditionButton.bezelStyle=NSBezelStyleRounded;[content addSubview:synthAuditionButton];
    NSButton* silence=[NSButton buttonWithTitle:@"Silence" target:self action:@selector(panic:)];silence.frame=NSMakeRect(235,20,140,32);silence.bezelStyle=NSBezelStyleRounded;[content addSubview:silence];
    NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(synthDone:)];done.frame=NSMakeRect(390,20,310,32);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";[content addSubview:done];
    NSMutableArray* order=[NSMutableArray arrayWithObjects:synthEnginePage,synthInstrument,synthCreate,synthPresetMenu,synthSavePreset,synthCategory,synthModel,synthFavourite,synthSliders[0],synthSliders[1],synthSliders[6],nil];
    for(int i=2;i<6;i++)[order addObject:synthSliders[i]];[order addObjectsFromArray:@[synthAuditionButton,silence,done]];synthWindow.effectControls=order;[synthWindow center];
}
-(void)showSynth:(id)sender {
    if(!engine.samples[selectedInstrument].synth&&!engine.samples[selectedInstrument].empty()){NSInteger empty=[self freeInstrument];if(empty>=0)selectedInstrument=(int)empty;}
    if(engine.samples[selectedInstrument].synth)synthPage=synthPatches[selectedInstrument].engine;
    [self buildSynthWindow];[self syncControls];[synthWindow makeKeyAndOrderFront:nil];[synthWindow makeFirstResponder:engine.samples[selectedInstrument].synth?synthCategory:synthCreate];
}
