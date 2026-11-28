// Personal patches are independent of songs. Braids and Plaits each keep their own list.
// BSS and 03 have their built-in presets only, for now: saving your own is for the other engines.
-(NSMutableArray<NSDictionary*>*)presetList:(int)kind {static NSMutableArray* none=[NSMutableArray array];[none removeAllObjects];return usesControls(kind)?none:kind==PlaitsEngine?plaitsPresets:kind==RingsEngine?ringsPresets:synthPresets;}
static NSString* presetsKey(int kind){return kind==PlaitsEngine?@"plaitsPresetsV1":kind==RingsEngine?@"ringsPresetsV1":@"braidsPresetsV1";}
// Built-in presets (core/synth/BuiltInPresets.hpp) have ids "builtin:<engine>:<index>"; they can be
// recalled like saved ones but never replaced or deleted.
-(NSDictionary*)builtInPreset:(int)index engine:(int)kind {
    if(index<0||index>=builtInPresetCount(kind))return nil;const BuiltInPreset& b=builtInPresets(kind)[index];
    return @{@"id":[NSString stringWithFormat:@"builtin:%d:%d",kind,index],@"name":@(b.name),@"group":@(presetGroupNames[b.group]),@"patch":synthDictionary(b.patch),@"builtin":@YES};
}
-(NSDictionary*)synthPresetWithID:(id)identifier engine:(int)kind {
    if(![identifier isKindOfClass:NSString.class])return nil;
    if([identifier hasPrefix:@"builtin:"]){NSArray* parts=[identifier componentsSeparatedByString:@":"];if(parts.count!=3||[parts[1]intValue]!=kind)return nil;return [self builtInPreset:[parts[2]intValue] engine:kind];}
    for(NSDictionary* preset in [self presetList:kind])if([preset[@"id"]isEqual:identifier])return preset;return nil;
}
-(void)loadPresetList:(NSMutableArray*)list key:(NSString*)key engine:(int)kind modelMax:(int)modelMax {
    id saved=[synthPreferences objectForKey:key];if(![saved isKindOfClass:NSArray.class])return;
    NSMutableSet* ids=[NSMutableSet set];NSMutableSet* namesSeen=[NSMutableSet set];
    for(id item in saved){
        if(![item isKindOfClass:NSDictionary.class])continue;
        id name=item[@"name"],identifier=item[@"id"],patch=item[@"patch"];
        if(![name isKindOfClass:NSString.class]||![identifier isKindOfClass:NSString.class]||![[NSUUID alloc]initWithUUIDString:identifier]||![patch isKindOfClass:NSDictionary.class])continue;
        name=[name stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        if(![name length]||[name length]>80||[ids containsObject:identifier]||[namesSeen containsObject:[name lowercaseString]]||!projectInteger(patch[@"model"],0,modelMax))continue;
        BOOL valid=YES;for(NSString* field in @[@"timbre",@"colour",@"attack",@"decay",@"sustain",@"release"])if(!projectInteger(patch[field],0,100))valid=NO;
        if(kind!=BraidsEngine&&!projectInteger(patch[@"harmonics"],0,100))valid=NO;
        if(kind==RingsEngine&&!projectInteger(patch[@"position"],0,100))valid=NO;
        if(patch[@"engine"]&&![patch[@"engine"]isEqual:kind==PlaitsEngine?@"plaits":kind==RingsEngine?@"rings":@"braids"])valid=NO;
        if(!valid)continue;
        SynthPatch sound=synthFromDictionary(patch);sound.engine=kind;[list addObject:@{@"id":identifier,@"name":name,@"patch":synthDictionary(sound)}];[ids addObject:identifier];[namesSeen addObject:[name lowercaseString]];
    }
}
-(void)loadSynthPresets {
    synthPresets=[NSMutableArray array];plaitsPresets=[NSMutableArray array];ringsPresets=[NSMutableArray array];synthPresetOrigins=[NSMutableDictionary dictionary];
    [self loadPresetList:synthPresets key:@"braidsPresetsV1" engine:BraidsEngine modelMax:SynthModels-1];
    [self loadPresetList:plaitsPresets key:@"plaitsPresetsV1" engine:PlaitsEngine modelMax:PlaitsModels-1];
    [self loadPresetList:ringsPresets key:@"ringsPresetsV1" engine:RingsEngine modelMax:RingsModels-1];
}
-(BOOL)storeSynthPresetNamed:(NSString*)input replacing:(NSString*)identifier {
    if(!engine.samples[selectedInstrument].synth)return NO;
    int soundEngine=synthPatches[selectedInstrument].engine;NSMutableArray* list=[self presetList:soundEngine];
    NSString* name=[input stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    if(!name.length||name.length>80)return NO;
    if([identifier isKindOfClass:NSString.class]&&[identifier hasPrefix:@"builtin:"])return NO;   // built-ins stay as they are
    NSDictionary* previous=[self synthPresetWithID:identifier engine:soundEngine];if(identifier&&!previous)return NO;
    for(NSDictionary* preset in list)if([preset[@"name"]caseInsensitiveCompare:name]==NSOrderedSame&&preset!=previous)return NO;
    SynthPatch sound=synthPatches[selectedInstrument];sound.engine=soundEngine;
    NSDictionary* preset=@{@"id":identifier?:NSUUID.UUID.UUIDString,@"name":name,@"patch":synthDictionary(sound)};
    if(previous)[list replaceObjectAtIndex:[list indexOfObjectIdenticalTo:previous] withObject:preset];else [list addObject:preset];
    [synthPreferences setObject:list forKey:presetsKey(soundEngine)];synthPresetOrigins[@(selectedInstrument)]=preset[@"id"];[self syncSynthControls];return YES;
}
-(void)saveSynthPreset:(id)sender {
    if(!engine.samples[selectedInstrument].synth)return;
    int soundEngine=synthPatches[selectedInstrument].engine;
    NSDictionary* origin=[self synthPresetWithID:synthPresetOrigins[@(selectedInstrument)] engine:soundEngine];
    NSAlert* alert=[NSAlert new];alert.messageText=soundEngine==PlaitsEngine?@"Save Plaits preset":soundEngine==RingsEngine?@"Save Rings preset":@"Save Braids preset";
    alert.informativeText=soundEngine==PlaitsEngine?@"Saves this Plaits model, Harmonics, Timbre, Morph and the envelope. It stays in the Plaits list and will not open as another engine.":soundEngine==RingsEngine?@"Saves this Rings model, Structure, Brightness, Damping, Position and the envelope. It stays in the Rings list and will not open as another engine.":@"Saves this Braids model, Timbre, Colour and the envelope. It stays in the Braids list and will not open as another engine.";
    NSTextField* name=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,360,26)];name.stringValue=origin?origin[@"name"]:@(soundEngine==PlaitsEngine?plaitsModelNames[synthPatches[selectedInstrument].model]:soundEngine==RingsEngine?ringsModelNames[synthPatches[selectedInstrument].model]:synthModelNames[synthPatches[selectedInstrument].model]);[name setAccessibilityLabel:@"Preset name"];alert.accessoryView=name;
    [alert addButtonWithTitle:@"Save preset"];[alert addButtonWithTitle:@"Cancel"];alert.window.initialFirstResponder=name;
    while([alert runModal]==NSAlertFirstButtonReturn){
        NSString* title=[name.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
        if(!title.length||title.length>80){alert.informativeText=@"Please use a name between 1 and 80 characters.";continue;}
        NSDictionary* existing=nil;for(NSDictionary* preset in [self presetList:soundEngine])if([preset[@"name"]caseInsensitiveCompare:title]==NSOrderedSame){existing=preset;break;}
        if(existing){NSAlert* replace=[NSAlert new];replace.messageText=[NSString stringWithFormat:@"Replace “%@”?",existing[@"name"]];replace.informativeText=@"This updates the saved preset. Sounds already used in other projects keep their own settings.";[replace addButtonWithTitle:@"Replace preset"];[replace addButtonWithTitle:@"Choose another name"];if([replace runModal]!=NSAlertFirstButtonReturn)continue;}
        [self storeSynthPresetNamed:title replacing:existing[@"id"]];break;
    }
    [synthWindow makeKeyAndOrderFront:nil];[synthWindow makeFirstResponder:synthPresetMenu];
}
-(BOOL)recallSynthPresetID:(id)identifier {
    NSDictionary* preset=nil;int soundEngine=BraidsEngine;
    for(int kind:{BraidsEngine,PlaitsEngine,RingsEngine,BssEngine,AcidEngine,FmKitEngine,RhodesEngine,OrganEngine,PianoEngine,StabEngine,HardEngine,MonoEngine})if(!preset){preset=[self synthPresetWithID:identifier engine:kind];soundEngine=kind;}
    if(!preset)return NO;
    if(!engine.samples[selectedInstrument].synth){if(!engine.samples[selectedInstrument].empty())return NO;if(![self createSynthAtSlot:selectedInstrument engine:soundEngine])return NO;}
    SynthPatch sound=synthFromDictionary(preset[@"patch"]);sound.engine=soundEngine;synthPatches[selectedInstrument]=clampPatch(sound);synthPresetOrigins[@(selectedInstrument)]=preset[@"id"];synthPage=soundEngine;
    [self sendSynthPatch:selectedInstrument];names[selectedInstrument]=[self synthSlotName:synthPatches[selectedInstrument]];[self matchLevel:selectedInstrument];[self markChanged];[self syncControls];return YES;
}
-(void)synthPresetChanged:(id)sender {[self recallSynthPresetID:synthPresetMenu.selectedItem.representedObject];}
-(void)syncSynthPresetMenu {
    int page=knownEngine(synthPage)?synthPage:BraidsEngine;NSArray* list=[self presetList:page];
    BOOL same=engine.samples[selectedInstrument].synth&&synthPatches[selectedInstrument].engine==page;
    NSDictionary* origin=same?[self synthPresetWithID:synthPresetOrigins[@(selectedInstrument)] engine:page]:nil;
    NSString* current=origin?[NSString stringWithFormat:@"Current: %@%@",origin[@"name"],[origin[@"patch"]isEqual:synthDictionary(synthPatches[selectedInstrument])]?@"":@" (edited)"]:@"Choose a saved preset…";
    [synthPresetMenu removeAllItems];[synthPresetMenu addItemWithTitle:current];
    synthPresetMenu.lastItem.enabled=NO;
    for(NSDictionary* preset in list){NSMenuItem* item=[[NSMenuItem alloc]initWithTitle:preset[@"name"] action:nil keyEquivalent:@""];item.representedObject=preset[@"id"];[synthPresetMenu.menu addItem:item];}
    // Then the built-in presets, under their groups.
    [synthPresetMenu.menu addItem:NSMenuItem.separatorItem];
    int lastGroup=-1;
    for(int i=0;i<builtInPresetCount(page);i++){
        const BuiltInPreset& b=builtInPresets(page)[i];
        if(b.group!=lastGroup){lastGroup=b.group;NSMenuItem* header=[[NSMenuItem alloc]initWithTitle:[NSString stringWithFormat:@"Built-in · %s",presetGroupNames[b.group]] action:nil keyEquivalent:@""];header.enabled=NO;[synthPresetMenu.menu addItem:header];}
        NSMenuItem* item=[[NSMenuItem alloc]initWithTitle:@(b.name) action:nil keyEquivalent:@""];item.indentationLevel=1;item.representedObject=[NSString stringWithFormat:@"builtin:%d:%d",page,i];[synthPresetMenu.menu addItem:item];
    }
    [synthPresetMenu selectItemAtIndex:0];synthPresetMenu.enabled=engine.samples[selectedInstrument].synth||engine.samples[selectedInstrument].empty();synthSavePreset.enabled=engine.samples[selectedInstrument].synth&&!usesControls(synthPatches[selectedInstrument].engine);
}
