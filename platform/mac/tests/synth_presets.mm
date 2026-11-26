#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include <cassert>
int main(){@autoreleasepool {
    [NSApplication sharedApplication];testMode=true;TrackerView* v=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];
    NSString* domain=[@"local.ockm.preset-test." stringByAppendingString:NSUUID.UUID.UUIDString];
    v->synthPreferences=[[NSUserDefaults alloc]initWithSuiteName:domain];[v loadSynthPresets];[v createSynthAtSlot:4];[v buildSynthWindow];
    v->synthPatches[4]={25,17,81,9,67,31,94};NSDictionary* originalPatch=synthDictionary(v->synthPatches[4]);NSDictionary* before=[v project];v->changed=NO;
    assert([v storeSynthPresetNamed:@"  Glass bass  " replacing:nil]);assert(v->synthPresets.count==1);NSDictionary* preset=v->synthPresets[0];NSString* identifier=preset[@"id"];
    assert([preset[@"name"]isEqual:@"Glass bass"]&&[preset[@"patch"]isEqual:originalPatch]);assert([[v project]isEqual:before]&&!v->changed);
    assert(![v storeSynthPresetNamed:@" " replacing:nil]&&![v storeSynthPresetNamed:@"GLASS BASS" replacing:nil]);assert(![v storeSynthPresetNamed:@"Other" replacing:@"missing"]);
    // Same model, different values are distinct sounds; copies do not share mutable state.
    v->synthPatches[4].colour=22;[v syncSynthControls];assert([v->synthPresetMenu.title containsString:@"(edited)"]);
    v->synthPatches[4].model=34;assert([v storeSynthPresetNamed:@"Soft glass" replacing:nil]);assert([v->synthPresets[0][@"patch"]isEqual:originalPatch]);
    assert([v recallSynthPresetID:identifier]);assert([synthDictionary(v->synthPatches[4])isEqual:originalPatch]);{int groups=0,last=-1;for(int i=0;i<braidsPresetCount;i++)if(braidsPresets[i].group!=last){last=braidsPresets[i].group;groups++;}
     assert(v->synthPresetMenu.numberOfItems==3+1+groups+braidsPresetCount);}   // current, two saved, separator, built-ins under group headings
    // A built-in preset recalls like a saved one, shows "(edited)" once changed, and can't be replaced.
    {NSString* builtIn=@"builtin:0:2";assert([v recallSynthPresetID:builtIn]);assert(samePatch(v->synthPatches[4],braidsPresets[2].patch));
     assert([v->synthPresetMenu.title containsString:@(braidsPresets[2].name)]&&![v->synthPresetMenu.title containsString:@"(edited)"]);
     v->synthPatches[4].timbre=(v->synthPatches[4].timbre+7)%100;[v syncSynthControls];assert([v->synthPresetMenu.title containsString:@"(edited)"]);
     assert(![v storeSynthPresetNamed:@"Overwrite" replacing:builtIn]);assert(![v recallSynthPresetID:@"builtin:1:999"]&&![v recallSynthPresetID:@"builtin:0:-1"]);
     assert([v recallSynthPresetID:@"builtin:1:0"]&&v->synthPatches[4].engine==PlaitsEngine&&samePatch(v->synthPatches[4],plaitsPresets[0].patch));
     assert([v recallSynthPresetID:identifier]);}
    // Recall through Favourites loads all seven fields and keeps that category active.
    [v->synthCategory selectItemAtIndex:FavouriteModels];[v synthCategoryChanged:v->synthCategory];assert(v->synthModel.numberOfItems==2);
    NSString* second=v->synthPresets[1][@"id"];[v->synthModel selectItemAtIndex:[v->synthModel indexOfItemWithRepresentedObject:second]];[v synthChanged:v->synthModel];assert(v->synthPatches[4].model==34&&v->synthPatches[4].colour==22&&v->synthPatches[4].timbre==17&&v->synthCategoryIndex==FavouriteModels);
    // Loading into an empty slot works; a sample slot is protected.
    v->selectedInstrument=5;[v syncSynthControls];assert(v->synthPresetMenu.enabled);assert([v recallSynthPresetID:identifier]);assert(v->engine.samples[5].synth&&[synthDictionary(v->synthPatches[5])isEqual:originalPatch]);
    v->selectedInstrument=0;before=[v project];assert(![v recallSynthPresetID:identifier]);assert([[v project]isEqual:before]);
    // Updating the library never changes another instrument or a saved project snapshot.
    v->selectedInstrument=4;v->synthPatches[4].attack=45;before=[v project];assert([v storeSynthPresetNamed:@"Glass bass" replacing:identifier]);assert([[v project]isEqual:before]);assert([synthDictionary(v->synthPatches[5])isEqual:originalPatch]);
    TrackerView* other=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];other->synthPreferences=[[NSUserDefaults alloc]initWithSuiteName:domain];[other loadSynthPresets];assert(other->synthPresets.count==2);other->selectedInstrument=4;assert([other recallSynthPresetID:identifier]);assert(other->synthPatches[4].attack==45&&other->synthPatches[4].release==94);
    NSDictionary* saved=[other project];[other->synthPresets removeAllObjects];assert([other restoreProject:saved]);assert([[other project]isEqual:saved]);
    // A Plaits preset lives in its own list. Recalling it cannot turn into a Braids model, and the reverse is true too.
    v->selectedInstrument=6;assert([v createSynthAtSlot:6 engine:PlaitsEngine]);v->synthPatches[6]={8,34,56,9,67,31,94,PlaitsEngine,12};
    assert([v storeSynthPresetNamed:@"Glass bass" replacing:nil]);assert(v->plaitsPresets.count==1&&v->synthPresets.count==2);
    NSString* plaitsID=v->plaitsPresets[0][@"id"];v->selectedInstrument=4;assert([v recallSynthPresetID:plaitsID]);
    assert(v->synthPatches[4].engine==PlaitsEngine&&v->synthPatches[4].model==8&&v->synthPatches[4].harmonics==12&&v->synthPatches[4].colour==56);
    assert([v recallSynthPresetID:identifier]);assert(v->synthPatches[4].engine==BraidsEngine&&v->synthPatches[4].model==34&&v->synthPatches[4].colour==22&&v->synthPatches[4].attack==45);
    // Ignore malformed entries and duplicate IDs/names without losing valid presets.
    NSMutableArray* records=[v->synthPresets mutableCopy];[records addObject:v->synthPresets[0]];[records addObject:@{@"name":@"Bad",@"id":NSUUID.UUID.UUIDString,@"patch":@{@"model":@999}}];[records addObject:@"not a patch"];
    [v->synthPreferences setObject:records forKey:@"braidsPresetsV1"];[other loadSynthPresets];assert(other->synthPresets.count==2);
    [v->synthPreferences removePersistentDomainForName:domain];[v shutdown];[other shutdown];puts("PASS: named full-patch snapshots, validation, duplicate protection, persistence, favourite recall, edits, isolated updates, empty/sample slot safety and library-independent songs");
}return 0;}
