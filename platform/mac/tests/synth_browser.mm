#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include <cassert>
int main(){@autoreleasepool {
    [NSApplication sharedApplication];testMode=true;
    TrackerView* v=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];
    assert([v createSynthAtSlot:4]);[v buildSynthWindow];[v syncSynthControls];
    auto category=[&](int c){[v->synthCategory selectItemAtIndex:c];[v synthCategoryChanged:v->synthCategory];};
    auto choose=[&](int model){NSInteger i=[v->synthModel indexOfItemWithRepresentedObject:@(model)];assert(i>=0);[v->synthModel selectItemAtIndex:i];[v synthChanged:v->synthModel];};
    NSDictionary* original=[v project];v->changed=NO;
    category(FMMetallic);assert([[v project]isEqual:original]&&!v->changed);assert(v->synthModel.selectedItem.representedObject==nil);
    // Moving a slider while browsing another family must keep the active model.
    int initial=v->synthPatches[4].model;v->synthSliders[0].integerValue=73;[v synthChanged:v->synthSliders[0]];assert(v->synthPatches[4].model==initial&&v->synthPatches[4].timbre==73);
    choose(25);assert(v->synthPatches[4].model==25);assert([v->synthTimbreHelp.stringValue containsString:@"Modulation amount"]);
    // Every filtered row resolves to its original saved DSP model ID.
    for(int model=0;model<SynthModels;model++){
        category(synthModelInfo[model].category);choose(model);assert(v->synthPatches[4].model==model);
        assert([v->synthTimbreHelp.stringValue isEqual:@(synthModelInfo[model].timbre)]);
        assert([v->synthColourHelp.stringValue isEqual:@(synthModelInfo[model].colour)]);
        assert([v->synthSliders[0].toolTip isEqual:v->synthTimbreHelp.stringValue]);
    }
    // Test preferences in an isolated disposable domain, never the user's favourites.
    NSString* domain=[@"local.ockm.synth-browser-test." stringByAppendingString:NSUUID.UUID.UUIDString];
    v->synthPreferences=[[NSUserDefaults alloc]initWithSuiteName:domain];[v loadSynthFavourites];assert(v->synthFavourites.count==0);
    NSDictionary* beforeStars=[v project];v->changed=NO;category(FavouriteModels);assert(!v->synthModel.enabled);
    [v toggleSynthFavourite:nil];assert(v->synthModel.enabled&&v->synthModel.numberOfItems==1);assert([v->synthModel.selectedItem.representedObject intValue]==46);
    assert([[v project]isEqual:beforeStars]&&!v->changed);
    TrackerView* other=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];other->synthPreferences=[[NSUserDefaults alloc]initWithSuiteName:domain];[other loadSynthFavourites];assert([other->synthFavourites containsIndex:46]);
    assert([other restoreProject:beforeStars]);assert([[other project]isEqual:beforeStars]);
    [v toggleSynthFavourite:nil];assert(v->synthFavourites.count==0&&!v->synthModel.enabled&&v->synthPatches[4].model==46);
    // Window shortcuts target the browser, not pattern/song commands.
    auto key=[&](NSString* text,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:v->synthWindow.windowNumber context:nil characters:text charactersIgnoringModifiers:text isARepeat:NO keyCode:0];};
    auto coded=[&](NSString* text,unsigned short code,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:v->synthWindow.windowNumber context:nil characters:text charactersIgnoringModifiers:text isARepeat:NO keyCode:code];};
    assert([v->synthWindow performKeyEquivalent:key(@"F",NSEventModifierFlagCommand|NSEventModifierFlagShift)]);assert([v->synthFavourites containsIndex:46]);
    assert([v->synthWindow performKeyEquivalent:coded(@"1",18,NSEventModifierFlagCommand|NSEventModifierFlagOption)]);assert(v->synthWindow.firstResponder==v->synthCategory);
    assert([v->synthWindow performKeyEquivalent:coded(@"2",19,NSEventModifierFlagCommand|NSEventModifierFlagOption)]);assert(v->synthWindow.firstResponder==v->synthModel);
    assert(![v->synthWindow performKeyEquivalent:coded(@"1",18,NSEventModifierFlagCommand)]);   // Command-1 is the Project area now
    [v->synthPreferences setObject:@[@(-1),@47,@3,@3,@"bad",@1.5,@46] forKey:@"braidsFavouriteModels"];
    [other loadSynthFavourites];assert(other->synthFavourites.count==2&&[other->synthFavourites containsIndex:3]&&[other->synthFavourites containsIndex:46]);
    // Source is what the slot plays: Option-Command-5 puts Plaits in it, and its models follow.
    int braidsModel=v->synthPatches[4].model;assert(braidsModel==46&&v->synthPatches[4].engine==BraidsEngine);
    assert([v->synthWindow performKeyEquivalent:coded(@"4",21,NSEventModifierFlagCommand|NSEventModifierFlagOption)]);assert(v->synthPage==BraidsEngine&&v->synthPatches[4].model==46);
    assert([v->synthWindow performKeyEquivalent:coded(@"5",23,NSEventModifierFlagCommand|NSEventModifierFlagOption)]);assert(v->synthPage==PlaitsEngine&&v->synthPatches[4].engine==PlaitsEngine&&v->synthEnginePage.indexOfSelectedItem==2);
    NSInteger plaitsRow=[v->synthModel indexOfItemWithRepresentedObject:@8];assert(plaitsRow>=0);[v->synthModel selectItemAtIndex:plaitsRow];[v synthChanged:v->synthModel];
    assert(v->synthPatches[4].engine==PlaitsEngine&&v->synthPatches[4].model==8);assert([v->names[4] containsString:@"Virtual analog"]);assert([v->synthSliders[0].accessibilityLabel isEqual:@"Harmonics"]);
    assert([v->synthWindow performKeyEquivalent:coded(@"$",21,NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagShift)]);assert(v->synthPatches[4].engine==BraidsEngine&&v->synthPatches[4].model==1);
    assert([v->synthWindow performKeyEquivalent:coded(@"%",23,NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagShift)]);assert(v->synthPatches[4].engine==PlaitsEngine&&v->synthPatches[4].model==0);
    assert([v->synthWindow performKeyEquivalent:key(@"p",NSEventModifierFlagCommand)]);assert(v->synthPage==PlaitsEngine&&v->synthPatches[4].model==0);
    [v->synthPreferences setObject:@[@(-1),@24,@8] forKey:@"plaitsFavouriteModels"];[other loadSynthFavourites];assert(other->plaitsFavourites.count==1&&[other->plaitsFavourites containsIndex:8]&&other->synthFavourites.count==2);
    [v->synthPreferences removePersistentDomainForName:domain];[v->synthWindow close];[v shutdown];[other shutdown];
    puts("PASS: all 47 stable model IDs, non-destructive category browsing, parameter help, isolated favourite persistence, empty favourites, project round-trip, keyboard focus/star shortcuts, Source and engine switching");
    // BSS and 03: their pages show a slider for every control instead of the model browser.
    {TrackerView* b=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];[b buildSynthWindow];b->selectedInstrument=6;
     [b useBssEngine:nil];assert(b->synthPatches[6].engine==BssEngine&&b->synthPage==BssEngine);
     int shown=0;for(NSSlider* s in b->bassSliders)shown+=!s.hidden;assert(shown==bssControlCount&&b->synthCategory.hidden&&b->synthModel.hidden&&b->synthSliders[0].hidden&&b->synthSliders[6].hidden);
     NSSlider* first=b->bassSliders[0];assert(first.tag==0&&[b->bassLabels[0].stringValue hasPrefix:@"Cutoff"]);   // MAIN's first: cutoff
     first.doubleValue=77;[b bassSliderChanged:first];assert(b->synthPatches[6].controls[0]==77&&[[b project][@"instruments"][6][@"synth"][@"controls"][@"cutoff"]intValue]==77);
     assert([b recallSynthPresetID:@"builtin:3:4"]&&b->synthPatches[6].controls==builtInPresets(BssEngine)[4].patch.controls);
     assert(!b->synthSavePreset.enabled);
     [b useAcidEngine:nil];assert(b->synthPatches[6].engine==AcidEngine);
     shown=0;for(NSSlider* s in b->bassSliders)shown+=!s.hidden;assert(shown==acidControlCount);
     NSSlider* wave=nil;for(NSSlider* s in b->bassSliders)if(!s.hidden&&s.tag==0)wave=s;assert(wave&&wave.maxValue==1&&[[b->bassLabels[[b->bassSliders indexOfObject:wave]] stringValue] hasSuffix:@"saw"]);
     [b useFmKitEngine:nil];assert(b->synthPatches[6].engine==FmKitEngine&&b->synthPage==FmKitEngine);
     shown=0;for(NSSlider* s in b->bassSliders)shown+=!s.hidden;assert(shown==fmControlCount&&b->synthCategory.hidden);
     NSSlider* drum=nil;for(NSSlider* s in b->bassSliders)if(!s.hidden&&s.tag==0)drum=s;assert(drum&&drum.maxValue==7&&[[b->bassLabels[[b->bassSliders indexOfObject:drum]] stringValue] hasSuffix:@"kick"]);
     assert([b recallSynthPresetID:@"builtin:5:19"]&&b->synthPatches[6].controls==builtInPresets(FmKitEngine)[19].patch.controls&&b->synthPatches[6].controls[0]==3);   // Warehouse Closed Hat
     assert(!b->synthSavePreset.enabled);
     // The keys: picked from Source, which puts the engine in the slot; four knobs and a level.
     [b->synthEnginePage selectItemAtIndex:9];[b synthEnginePageChanged:nil];assert(b->synthPage==PianoEngine&&b->synthPatches[6].engine==PianoEngine);
     shown=0;for(NSSlider* s in b->bassSliders)shown+=!s.hidden;assert(shown==KeysControlCount);
     assert([b recallSynthPresetID:@"builtin:8:2"]&&b->synthPatches[6].controls==builtInPresets(PianoEngine)[2].patch.controls);
     assert([[b project][@"instruments"][6][@"type"]isEqual:@"piano"]&&[[b project][@"instruments"][6][@"synth"][@"controls"][@"snap"]intValue]==60);
     // OCKM Mono: its knobs named for the engine it's set to; a new engine starts from its own knobs.
     [b->synthEnginePage selectItemAtIndex:12];[b synthEnginePageChanged:nil];assert(b->synthPage==MonoEngine&&b->synthPatches[6].engine==MonoEngine);
     NSSlider* type=nil;for(NSSlider* s in b->bassSliders)if(!s.hidden&&s.tag==0)type=s;assert(type&&type.maxValue==MonoModels-1);
     type.doubleValue=5;[b bassSliderChanged:type];assert(b->synthPatches[6].controls[0]==5&&b->synthPatches[6].controls[2]==monoDefaults[5][1]);
     BOOL named=NO;for(NSTextField* l in b->bassLabels)named=named||(!l.hidden&&[l.stringValue hasPrefix:@"Character"]);assert(named);
     assert([b recallSynthPresetID:@"builtin:11:27"]&&b->synthPatches[6].controls==builtInPresets(MonoEngine)[27].patch.controls);   // Hoover
     assert([[b project][@"instruments"][6][@"type"]isEqual:@"mono"]);
     [b useBraidsEngine:nil];assert(b->soundRows.count>SynthModels&&!b->synthSliders[0].hidden&&b->bassSliders[0].hidden);   // Braids: presets, then its models, in the list
     {NSUInteger row=0;for(;row<b->soundRows.count;row++)if([b->soundRows[row][@"model"]isEqual:@5])break;assert(row<b->soundRows.count);
      [b->soundList selectRowIndexes:[NSIndexSet indexSetWithIndex:row] byExtendingSelection:NO];assert(b->synthPatches[6].engine==BraidsEngine&&b->synthPatches[6].model==5);   // a model row plays that model
      NSUInteger preset=0;for(;preset<b->soundRows.count;preset++)if(b->soundRows[preset][@"id"])break;assert(preset<b->soundRows.count);
      [b->soundList selectRowIndexes:[NSIndexSet indexSetWithIndex:preset] byExtendingSelection:NO];assert([b->synthPresetOrigins[@6] isEqual:b->soundRows[preset][@"id"]]);   // a preset row recalls it
      b->soundModeBar.selectedSegment=0;[b soundModeChanged:nil];assert(!b->sampleSettingsView.hidden&&b->soundList.enclosingScrollView.hidden&&b->synthPatches[6].engine==BraidsEngine);}   // Sample side: nothing changes until a sample is chosen
     [b->synthWindow close];[b shutdown];
     puts("PASS: BSS and 03 pages: every control as a slider, presets, engine switching");}
}return 0;}
