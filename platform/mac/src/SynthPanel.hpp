#include "SynthPresets.hpp"
// Engines by number: Braids 0, Plaits 1, Rings 2, BSS 3, 03 4. These keep the per-engine differences in one place.
// BSS and 03 have no models to browse: their pages show a slider for every control instead.
static int validEngine(int kind){return knownEngine(kind)?kind:BraidsEngine;}
// The engine pages, in the order the page menu lists them.
static const int enginePageOrder[]={BraidsEngine,PlaitsEngine,RingsEngine,BssEngine,AcidEngine,FmKitEngine,RhodesEngine,OrganEngine,PianoEngine,StabEngine,HardEngine,MonoEngine};
static int engineModels(int kind){return kind==PlaitsEngine?PlaitsModels:kind==RingsEngine?RingsModels:usesControls(kind)?1:SynthModels;}
static NSString* engineName(int kind){return @(synthEngineName(kind));}
static const char* engineModelName(int kind,int model){if(kind==BssEngine)return "Soft bass";if(kind==AcidEngine)return "Acid bass";if(kind==FmKitEngine)return "FM drums";if(isKeysEngine(kind))return "Keys";if(kind==MonoEngine)return "Basses and leads";model=std::clamp(model,0,engineModels(kind)-1);return kind==PlaitsEngine?plaitsModelNames[model]:kind==RingsEngine?ringsModelNames[model]:synthModelNames[model];}
static int engineCategories(int kind){return kind==PlaitsEngine?PlaitsCategoryCount:kind==RingsEngine||usesControls(kind)?2:SynthCategories;}
static int engineFavouriteCategory(int kind){return kind==PlaitsEngine?PlaitsFavourites:kind==RingsEngine||usesControls(kind)?1:FavouriteModels;}
static NSString* engineCategoryName(int kind,int c){return kind==PlaitsEngine?@(plaitsCategoryNames[c]):kind==RingsEngine||usesControls(kind)?(c==0?@"All models":@"Favourites"):@(synthCategoryNames[c]);}
static bool engineCategoryMatches(int kind,int c,int model,bool favourite){return kind==PlaitsEngine?plaitsCategoryMatches(c,model,favourite):kind==RingsEngine||usesControls(kind)?(c==0||(c==1&&favourite)):synthCategoryMatches(c,model,favourite);}
static int engineModelCategory(int kind,int model){return kind==PlaitsEngine?plaitsModelInfo[model].category:kind==RingsEngine||usesControls(kind)?0:synthModelInfo[model].category;}
-(NSString*)synthSlotName:(SynthPatch)p {return usesControls(p.engine)?engineName(p.engine):[NSString stringWithFormat:@"%@ · %s",engineName(p.engine),engineModelName(p.engine,p.model)];}
-(NSMutableIndexSet*)favouritesFor:(int)kind {static NSMutableIndexSet* none=[NSMutableIndexSet indexSet];[none removeAllIndexes];return usesControls(kind)?none:kind==PlaitsEngine?plaitsFavourites:kind==RingsEngine?ringsFavourites:synthFavourites;}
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
-(void)createSynth:(id)sender {if([self createSynthAtSlot:selectedInstrument]){[self.window makeFirstResponder:synthCategory];[self message:@"Synth ready. Choose a category, then a model. Command-4, 5 and 6 are the Braids, Plaits and Rings pages. Command-P auditions."];}}
// Source: what the slot plays. Item 0 is the sample (or Empty), which opens the Library; an engine
// puts that engine in the slot straight away (asking first if steps use a different sound).
-(void)synthEnginePageChanged:(id)sender {
    const NSInteger i=synthEnginePage.indexOfSelectedItem;
    if(i<=0){[self syncSynthControls];[self browse:nil];return;}
    const int kind=enginePageOrder[std::clamp((int)i-1,0,(int)(sizeof enginePageOrder/sizeof enginePageOrder[0])-1)];
    const BOOL synth=engine.samples[selectedInstrument].synth;const int uses=[self usesOfInstrument:selectedInstrument];
    if(synth&&synthPatches[selectedInstrument].engine!=kind&&uses&&!testMode){
        NSAlert* alert=[NSAlert new];alert.messageText=[NSString stringWithFormat:@"Change instrument %02d to %@?",selectedInstrument+1,engineName(kind)];
        alert.informativeText=[NSString stringWithFormat:@"%d steps use this instrument. They will all play the new sound. Choose an empty slot to keep this one.",uses];
        [alert addButtonWithTitle:@"Change"];[alert addButtonWithTitle:@"Cancel"];if([alert runModal]!=NSAlertFirstButtonReturn){[self syncSynthControls];return;}
    }
    [self useSynthEngine:kind];[self syncSynthControls];
}
-(void)useSynthEngine:(int)kind {
    kind=validEngine(kind);
    if(self->engine.samples[selectedInstrument].synth){
        synthPage=kind;synthCategoryIndex=0;
        if(synthPatches[selectedInstrument].engine!=kind){
            SynthPatch patch=synthPatches[selectedInstrument];
            if(kind==RingsEngine||usesControls(kind)||usesControls(patch.engine))patch=newSynthPatch(kind);   // Rings: its own envelope, a long ring; BSS, 03 and FM Kit: their own controls
            else{patch.engine=kind;patch.model=kind==PlaitsEngine?0:1;patch.harmonics=50;patch.timbre=kind==PlaitsEngine?50:40;patch.colour=50;}
            synthPatches[selectedInstrument]=patch;[self sendSynthPatch:selectedInstrument];names[selectedInstrument]=[self synthSlotName:patch];[self markChanged];
        }
    }else if(![self createSynthAtSlot:selectedInstrument engine:kind])return;
    [self syncControls];
}
-(void)useBraidsEngine:(id)sender {[self useSynthEngine:BraidsEngine];}
-(void)usePlaitsEngine:(id)sender {[self useSynthEngine:PlaitsEngine];}
-(void)useRingsEngine:(id)sender {[self useSynthEngine:RingsEngine];}
-(void)useBssEngine:(id)sender {[self useSynthEngine:BssEngine];}
-(void)useAcidEngine:(id)sender {[self useSynthEngine:AcidEngine];}
-(void)useFmKitEngine:(id)sender {[self useSynthEngine:FmKitEngine];}
// A BSS, 03 or FM Kit slider: its control, by the slider's tag.
-(void)bassSliderChanged:(NSSlider*)sender {
    if(!engine.samples[selectedInstrument].synth||!usesControls(synthPatches[selectedInstrument].engine))return;
    SynthPatch& patch=synthPatches[selectedInstrument];const int k=(int)sender.tag;if(k<0||k>=engineControlCount(patch.engine))return;
    const auto& c=engineControls(patch.engine)[k];patch.controls[size_t(k)]=std::clamp((int)lround(sender.doubleValue),c.min,c.max);
    // A new drum or Mono engine starts from its own settings, as on FM Kit and in OCKM GENERATOR.
    if(k==0&&isDrumEngine(patch.engine))for(int i=0;i<5;i++)patch.controls[size_t(1+i)]=fmKits[0][patch.controls[0]][i];
    if(k==0&&patch.engine==MonoEngine)for(int i=0;i<4;i++)patch.controls[size_t(1+i)]=monoDefaults[patch.controls[0]][i];
    [self sendSynthPatch:selectedInstrument];[self markChanged];[self syncControls];
}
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
    if(!synthWindow)return;
    for(NSView* v in sampleModeHidden)v.hidden=NO;sampleModeHidden=nil;   // the engine's own rows decide again below
    [self syncSynthPresetMenu];
    [synthInstrument removeAllItems];[synthInstrument addItemsWithTitles:[self instrumentSlotTitles]];[synthInstrument selectItemAtIndex:selectedInstrument];
    BOOL enabled=engine.samples[selectedInstrument].synth;auto p=synthPatches[selectedInstrument];
    if(enabled&&synthPage!=p.engine){synthPage=validEngine(p.engine);synthCategoryIndex=0;}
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
    [synthEnginePage itemAtIndex:0].title=engine.samples[selectedInstrument].empty()?@"Empty · choose a sample or an engine":[NSString stringWithFormat:@"Sample · %@",names[selectedInstrument]];
    {int at=0;if(enabled)for(int i=0;i<(int)(sizeof enginePageOrder/sizeof enginePageOrder[0]);i++)if(enginePageOrder[i]==slotKind)at=i+1;[synthEnginePage selectItemAtIndex:at];}
    // Engines with their own controls: Preset sits under Source, the controls under it.
    {const CGFloat y=usesControls(page)?818:742;[synthPresetLabel setFrameOrigin:NSMakePoint(20,y+4)];[synthPresetMenu setFrameOrigin:NSMakePoint(160,y)];[synthSavePreset setFrameOrigin:NSMakePoint(520,y)];}
    // BSS, 03 and FM Kit: their controls in place of the model browser and tone sliders.
    const BOOL controlPage=usesControls(page);
    for(NSView* v in browserViews)v.hidden=controlPage;
    for(int i=0;i<8;i++){if(i<6||!controlPage){synthSliders[i].hidden=controlPage;synthLabels[i].hidden=controlPage;}}
    synthTimbreHelp.hidden=synthColourHelp.hidden=synthModelHelp.hidden=controlPage;
    for(int k=0;k<EngineControlCount;k++){
        const BOOL here=controlPage&&k<engineControlCount(page);bassSliders[k].hidden=bassLabels[k].hidden=!here;if(!here)continue;
        const int control=engineControlInPageOrder(page,k);
        const auto& c=engineControls(page)[control];const BOOL live=onPage;const int v=live?p.controls[size_t(control)]:c.def;
        bassSliders[k].tag=control;bassSliders[k].minValue=c.min;bassSliders[k].maxValue=c.max;bassSliders[k].numberOfTickMarks=c.options[0]?c.max-c.min+1:0;bassSliders[k].allowsTickMarkValuesOnly=c.options[0]!=0;
        bassSliders[k].integerValue=v;bassSliders[k].enabled=live;[bassSliders[k] setAccessibilityLabel:@(c.name)];bassSliders[k].toolTip=@(engineHelp(page,control));
        NSString* shown=@(std::to_string(v).c_str());
        if(c.options[0]){NSArray* names=[@(c.options) componentsSeparatedByString:@"|"];shown=names[(NSUInteger)std::clamp(v-c.min,0,(int)names.count-1)];}
        const char* name=live?engineControlName(page,p.controls.data(),control):c.name;   // OCKM Mono's knobs are named for its engine
        bassLabels[k].stringValue=[NSString stringWithFormat:@"%s  %@",name,shown];[bassSliders[k] setAccessibilityLabel:@(name)];
    }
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
    if(controlPage){synthSliders[6].hidden=synthLabels[6].hidden=synthSliders[7].hidden=synthLabels[7].hidden=YES;synthDescription.stringValue=!enabled?(page==MonoEngine?@"Create OCKM Mono in the slot, or pick one of OCKM GENERATOR's basses and leads. It plays one note at a time on each track.":isKeysEngine(page)?@"Create these keys in the slot, or pick one of OCKM GENERATOR's sounds. Each note rings out by itself; a chord goes across the note columns.":page==FmKitEngine?@"Create a drum in the slot, or pick one of OCKM FM Kit's: eight kits, a preset for each drum.":@"Create this bass in the slot, or pick a built-in preset. BSS and 03 play one note at a time on each track."):!onPage?@"This page is another engine. Use it in this slot with Shift and its number (⇧⌘7, ⇧⌘8, ⇧⌘9), or pick one of its presets.":page==MonoEngine?[NSString stringWithFormat:@"OCKM Mono · %s One note at a time on each track. A on a step: ACC accent, SLD slide, BTH both. TIM and COL move the first two knobs.",monoDescriptions[std::clamp(p.controls[0],0,MonoModels-1)]]:isKeysEngine(page)?[NSString stringWithFormat:@"OCKM GENERATOR's %@: each note rings out by itself, and a chord goes across the note columns. TIM moves %s, COL %s.",engineName(page),engineControls(page)[0].name,engineControls(page)[1].name]:page==FmKitEngine?@"OCKM FM Kit: one drum, ringing out by itself. The note tunes it from C4. TIM moves Tone, COL Morph.":page==BssEngine?@"OCKM BSS's soft bass, one note at a time on each track. A on a step: ACC accent, SLD slide from the note before, BTH both. TIM moves the cutoff, COL the env amount.":@"OCKM-03's acid bass, one note at a time on each track. A on a step: ACC accent, SLD slide from the note before, BTH both. TIM moves the cutoff, COL the env mod.";return;}
    synthDescription.stringValue=!enabled?@"Samples, Braids, Plaits and Rings share the same 48 slots. A pattern step stores only the slot number. Choosing a model fills this slot and keeps that engine.":!hasModels?@"No favourites on this page yet. Save a preset with Command-Shift-P, or star a model with Command-Shift-F. Browsing does not change the sound.":!onPage?@"This page is another engine. Choose a model to fill the slot with it. The current sound stays until you do.":@"Notes set pitch. OFF releases the envelope. TIM and COL automate the second and third tone controls. Each engine keeps its own patches.";
    // A sample or an empty slot: Source, and the sample's settings. The synth's rows step aside.
    const BOOL sample=!engine.samples[selectedInstrument].synth;sampleSettingsView.hidden=!sample||engine.samples[selectedInstrument].empty();
    if(sample){NSMutableArray* hidden=[NSMutableArray array];for(NSView* v in sampleSettingsView.superview.subviews)if(!v.hidden&&![sourceViews containsObject:v]){v.hidden=YES;[hidden addObject:v];}sampleModeHidden=hidden;
        const auto& smp=engine.samples[selectedInstrument];
        sampleInfo.stringValue=smp.empty()?@"":[NSString stringWithFormat:@"%@ · %.2f s · %@ · used in %d steps.\nEdit Sample (⇧⌘E) trims, chops and tunes it; the file on disk is never changed.",names[selectedInstrument],smp.pcm.size()/2/Rate,@"stereo",[self usesOfInstrument:selectedInstrument]];}
    // Sound's height follows: a sample's settings are shorter than a synth's.
    if((sampleModeHidden!=nil)!=soundShort){soundShort=sampleModeHidden!=nil;if(sectionHeads)[self layoutInstrumentPage];}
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
-(void)synthDone:(id)sender {[self showTab:TabPattern];[self.window makeFirstResponder:self];}
-(void)buildSynthWindow {
    if(synthWindow)return;
    synthBrowserInstrument=-1;synthBrowserModel=-1;
    synthWindow=[[SynthWindow alloc]initWithContentRect:NSMakeRect(0,0,720,900) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
    synthWindow.title=@"Braids · OCKM TRKR";synthWindow.releasedWhenClosed=NO;synthWindow.trackerWindow=self.window;synthWindow.cancelTarget=self;synthWindow.cancelAction=@selector(synthDone:);synthWindow.synthTarget=self;synthWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];NSView* content=synthWindow.contentView;
    auto label=[&](NSString* title,NSRect rect){NSTextField* l=[NSTextField labelWithString:title];l.frame=rect;l.maximumNumberOfLines=3;l.lineBreakMode=NSLineBreakByWordWrapping;l.cell.wraps=YES;l.cell.scrollable=NO;[content addSubview:l];return l;};
    NSTextField* sourceLabel=label(@"Source",NSMakeRect(20,860,130,24));
    synthEnginePage=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,856,540,32) pullsDown:NO];[synthEnginePage addItemsWithTitles:@[@"Sample",@"Braids  ⌥⌘4",@"Plaits  ⌥⌘5",@"Rings  ⌥⌘6",@"BSS  ⌥⌘7",@"03  ⌥⌘8",@"FM Kit  ⌥⌘9",@"Rhodes",@"Organ",@"Piano",@"Stab",@"Hard stab",@"Mono"]];synthEnginePage.target=self;synthEnginePage.action=@selector(synthEnginePageChanged:);[synthEnginePage setAccessibilityLabel:@"Source: what this slot plays"];[content addSubview:synthEnginePage];
    synthCreate=[NSButton buttonWithTitle:@"Create synth in this slot" target:self action:@selector(createSynth:)];synthCreate.frame=NSMakeRect(280,856,420,32);synthCreate.bezelStyle=NSBezelStyleRounded;synthCreate.hidden=YES;[content addSubview:synthCreate];   // Source does this now
    synthInstrument=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,818,680,30) pullsDown:NO];synthInstrument.target=self;synthInstrument.action=@selector(synthInstrumentChanged:);[content addSubview:synthInstrument];
    synthPresetLabel=label(@"Preset · ⌥⌘3",NSMakeRect(20,746,130,24));synthPresetMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,742,350,30) pullsDown:NO];synthPresetMenu.target=self;synthPresetMenu.action=@selector(synthPresetChanged:);[synthPresetMenu setAccessibilityLabel:@"Synth presets, saved and built-in"];[content addSubview:synthPresetMenu];synthWindow.presetControl=synthPresetMenu;
    synthSavePreset=[NSButton buttonWithTitle:@"Save… ⇧⌘P" target:self action:@selector(saveSynthPreset:)];synthSavePreset.frame=NSMakeRect(520,742,180,30);synthSavePreset.bezelStyle=NSBezelStyleRounded;[content addSubview:synthSavePreset];
    NSTextField* categoryLabel=label(@"Category · ⌥⌘1",NSMakeRect(20,822,130,24));synthCategory=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,818,540,30) pullsDown:NO];synthCategory.target=self;synthCategory.action=@selector(synthCategoryChanged:);[synthCategory setAccessibilityLabel:@"Synth category"];[content addSubview:synthCategory];synthWindow.categoryControl=synthCategory;
    NSTextField* modelLabel=label(@"Model · ⌥⌘2",NSMakeRect(20,784,130,24));synthModel=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(160,780,390,30) pullsDown:NO];synthModel.target=self;synthModel.action=@selector(synthChanged:);[synthModel setAccessibilityLabel:@"Synth model"];[content addSubview:synthModel];synthWindow.modelControl=synthModel;
    synthFavourite=[NSButton buttonWithTitle:@"☆ Favourite" target:self action:@selector(toggleSynthFavourite:)];synthFavourite.frame=NSMakeRect(560,780,140,30);synthFavourite.bezelStyle=NSBezelStyleRounded;[content addSubview:synthFavourite];
    synthModelHelp=label(@"",NSMakeRect(20,634,680,48));
    NSMutableArray* sliders=[NSMutableArray array];NSMutableArray* labels=[NSMutableArray array];NSArray* titles=@[@"Timbre",@"Colour",@"Attack",@"Decay",@"Sustain",@"Release"];int yPositions[]={588,506,350,312,274,236};
    for(int i=0;i<6;i++){
        CGFloat y=yPositions[i];[labels addObject:label(titles[i],NSMakeRect(20,y,155,25))];NSSlider* slider=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,y,520,25)];slider.minValue=0;slider.maxValue=100;slider.continuous=YES;slider.target=self;slider.action=@selector(synthChanged:);[slider setAccessibilityLabel:titles[i]];[content addSubview:slider];[sliders addObject:slider];
    }
    [labels addObject:label(@"Morph",NSMakeRect(20,428,155,25))];NSSlider* morph=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,428,520,25)];morph.minValue=0;morph.maxValue=100;morph.continuous=YES;morph.target=self;morph.action=@selector(synthChanged:);[morph setAccessibilityLabel:@"Morph"];morph.hidden=YES;[content addSubview:morph];[sliders addObject:morph];
    // Rings' fourth control.
    [labels addObject:label(@"Position",NSMakeRect(20,390,155,25))];NSSlider* position=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,390,520,25)];position.minValue=0;position.maxValue=100;position.continuous=YES;position.target=self;position.action=@selector(synthChanged:);[position setAccessibilityLabel:@"Position"];position.hidden=YES;[content addSubview:position];[sliders addObject:position];
    synthSliders=sliders;synthLabels=labels;
    // BSS, 03 and FM Kit: one slider a control, in their pages' order, from just under the presets.
    NSMutableArray* bSliders=[NSMutableArray array];NSMutableArray* bLabels=[NSMutableArray array];
    for(int k=0;k<EngineControlCount;k++){
        CGFloat y=780-k*31;[bLabels addObject:label(@"",NSMakeRect(20,y,155,25))];
        NSSlider* slider=[[KeyboardSlider alloc]initWithFrame:NSMakeRect(180,y,520,25)];slider.minValue=0;slider.maxValue=100;slider.continuous=YES;slider.target=self;slider.action=@selector(bassSliderChanged:);slider.hidden=YES;[content addSubview:slider];[bSliders addObject:slider];
        ((NSTextField*)bLabels.lastObject).hidden=YES;
    }
    bassSliders=bSliders;bassLabels=bLabels;
    synthTimbreHelp=label(@"",NSMakeRect(180,548,520,36));synthColourHelp=label(@"",NSMakeRect(180,466,520,36));
    browserViews=@[categoryLabel,synthCategory,modelLabel,synthModel,synthFavourite];
    // A sample's settings take the synth's place: root note, one-shot, slices on keys (from the
    // Pattern area's old bank), and what the sample is.
    {sampleSettingsView=[[NSView alloc]initWithFrame:NSMakeRect(0,560,720,290)];sampleSettingsView.hidden=YES;
     NSTextField* root=[NSTextField labelWithString:@"Root note"];root.frame=NSMakeRect(20,256,130,24);[sampleSettingsView addSubview:root];
     for(NSView* moved in @[rootMenu,oneShot,sliceKeys])[moved removeFromSuperview];
     NSMutableArray* area=[patternTabViews mutableCopy];[area removeObjectsInArray:@[rootMenu,oneShot,sliceKeys]];patternTabViews=area;
     rootMenu.frame=NSMakeRect(160,252,200,30);oneShot.frame=NSMakeRect(158,214,200,26);sliceKeys.frame=NSMakeRect(158,184,300,26);
     for(NSView* moved in @[rootMenu,oneShot,sliceKeys]){moved.hidden=NO;[sampleSettingsView addSubview:moved];}
     sampleInfo=[NSTextField wrappingLabelWithString:@""];sampleInfo.frame=NSMakeRect(20,100,680,60);sampleInfo.textColor=NSColor.secondaryLabelColor;[sampleSettingsView addSubview:sampleInfo];
     [content addSubview:sampleSettingsView];}
    sourceViews=@[sourceLabel,synthEnginePage,sampleSettingsView];
    synthDescription=label(@"",NSMakeRect(20,160,680,62));
    label(@"⌥⌘4–⌥⌘9: play Braids, Plaits, Rings, BSS, 03 or FM Kit in this slot\n⌥⌘1: category · ⌥⌘2: model · ⌥⌘3: presets · ⇧⌘P: save preset\nTab / Shift-Tab: controls · Arrows: ±1 · Shift-arrows: ±10 · ⌘P: audition\n⇧⌘F: star model · Escape: Pattern",NSMakeRect(20,68,680,88)).maximumNumberOfLines=4;
    synthAuditionButton=[NSButton buttonWithTitle:@"Audition C4 · ⌘P" target:self action:@selector(synthAudition:)];synthAuditionButton.frame=NSMakeRect(20,20,200,32);synthAuditionButton.bezelStyle=NSBezelStyleRounded;[content addSubview:synthAuditionButton];
    NSButton* silence=[NSButton buttonWithTitle:@"Silence" target:self action:@selector(panic:)];silence.frame=NSMakeRect(235,20,140,32);silence.bezelStyle=NSBezelStyleRounded;[content addSubview:silence];
    NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(synthDone:)];done.frame=NSMakeRect(390,20,310,32);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";[content addSubview:done];
    NSMutableArray* order=[NSMutableArray arrayWithObjects:synthEnginePage,rootMenu,oneShot,sliceKeys,synthCategory,synthModel,synthFavourite,synthPresetMenu,synthSavePreset,synthSliders[0],synthSliders[1],synthSliders[6],synthSliders[7],nil];
    for(int i=2;i<6;i++)[order addObject:synthSliders[i]];[order addObjectsFromArray:bassSliders];[order addObjectsFromArray:@[synthAuditionButton,silence,done]];synthWindow.effectControls=order;[synthWindow center];
}
-(void)showSynth:(id)sender {
    if(!engine.samples[selectedInstrument].synth&&!engine.samples[selectedInstrument].empty()){NSInteger empty=[self freeInstrument];if(empty>=0)selectedInstrument=(int)empty;}
    if(engine.samples[selectedInstrument].synth)synthPage=synthPatches[selectedInstrument].engine;
    [self buildSynthWindow];[self syncControls];[self showInstrumentSection:SectionSound];[self.window makeFirstResponder:engine.samples[selectedInstrument].synth?synthCategory:synthCreate];
}
