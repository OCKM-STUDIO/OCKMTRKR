#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include <cassert>
// Projects before version 19 stored 32 rows a pattern and no new-pattern length.
static void olderShape(NSMutableDictionary* d){NSMutableArray* bank=[NSMutableArray array];for(NSArray* pattern in d[@"patterns"])[bank addObject:[pattern count]>LegacyRows?[pattern subarrayWithRange:NSMakeRange(0,LegacyRows)]:pattern];if(d[@"patterns"])d[@"patterns"]=bank;[d removeObjectsForKeys:@[@"newPatternLength",@"patternNames",@"trackNames",@"trackFx"]];}
int main(){@autoreleasepool {
    [NSApplication sharedApplication];testMode=true;TrackerView* v=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];
    auto drain=[&]{float out[2];v->engine.render(out,0);};
    v->cells[31][0][0]={77,100,0};v->selectedRow=31;
    [v->patternUndo removeAllActions];[v->patternUndo beginUndoGrouping];[v setPatternLength:8];[v->patternUndo endUndoGrouping];drain();assert([v patternLength]==8&&v->selectedRow==7&&v->cells[31][0][0].note==77);assert(v->grid.frame.size.height==176);
    [v->patternUndo undo];drain();assert([v patternLength]==32&&v->cells[31][0][0].note==77);[v->patternUndo redo];drain();assert([v patternLength]==8);
    [v selectAll:nil];assert(v->selectedRow==7&&v->anchorRow==0);[v resetSelection];[v moveRow:100 column:0 extending:NO];assert(v->selectedRow==7);
    v->selectedField=0;v->selectedInstrument=0;v->armed=YES;v->entrySpacing=1;[v note:60 velocity:100];drain();assert(v->selectedRow==0);
    // Paste/fill/clear cannot touch preserved rows beyond the active end.
    v->cells[8][0][0]={66,100,0};v->selectedRow=7;v->blockClipboard=@[@[@61],@[@62]];v->clipboardColumn=0;[v paste:nil];drain();assert(v->cells[7][0][0].note==61&&v->cells[8][0][0].note==66);
    assert(![v fillAutomation:LowPass from:0 to:100 rowStart:0 rowEnd:8 trackStart:0 trackEnd:0]);[v clear:nil];drain();assert(v->cells[8][0][0].note==66&&v->cells[31][0][0].note==77);
    [v duplicatePattern:nil];drain();assert([v patternLength]==8);[v setPatternLength:3];drain();[v newPattern:nil];drain();assert([v patternLength]==32);[v selectPattern:0];assert([v patternLength]==8);
    v->songOrder=[@[@0,@1,@0,@2]mutableCopy];[v sendSong];drain();NSDictionary* saved=[v project];assert(([saved[@"patternLengths"]isEqual:@[@8,@3,@32]]));
    TrackerView* other=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];assert([other restoreProject:saved]);assert([[other project]isEqual:saved]&&other->cells[31][0][0].note==77);
    for(id lengths in @[@[],@[@8],@[@8,@0,@32],@[@8,@65,@32],@[@8,@1.5,@32],@[@8,@"3",@32]]){NSMutableDictionary* bad=[saved mutableCopy];bad[@"patternLengths"]=lengths;assert(![other restoreProject:bad]);assert([[other project]isEqual:saved]);}
    NSMutableDictionary* old=[saved mutableCopy];old[@"version"]=@9;olderShape(old);[old removeObjectForKey:@"patternLengths"];[old removeObjectsForKeys:@[@"newPatternLength",@"patternNames",@"trackNames",@"trackFx"]];{NSMutableArray* short32=[NSMutableArray array];for(NSArray* pattern in saved[@"patterns"])[short32 addObject:[pattern subarrayWithRange:NSMakeRange(0,LegacyRows)]];old[@"patterns"]=short32;}assert([other restoreProject:old]);for(int n:other->patternLengths)assert(n==32);assert(other->cells[31][0][0].note==77);
    // Undo is attached to the affected pattern, even after switching away.
    [v->patternUndo removeAllActions];[v->patternUndo beginUndoGrouping];[v setPatternLength:4];[v->patternUndo endUndoGrouping];[v selectPattern:1];[v->patternUndo undo];drain();assert(v->selectedPattern==0&&[v patternLength]==8&&v->patternLengths[1]==3);
    // Version 19: new patterns start at the project's length, up to 64 rows, and it's saved.
    {TrackerView* n=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];assert(n->newPatternLength==32);n->newPatternLength=16;[n newPattern:nil];assert([n patternLength]==16);
     [n setPatternLength:64];assert([n patternLength]==64);n->cells[63][0][0]={60,100,0,0,0};NSDictionary* s19=[n project];assert([s19[@"version"]intValue]==25&&[s19[@"newPatternLength"]intValue]==16);
     TrackerView* m=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];assert([m restoreProject:s19]&&m->newPatternLength==16&&m->patternLengths[1]==64&&m->patterns[1][63][0][0].note==60);
     NSMutableDictionary* bad=[s19 mutableCopy];bad[@"newPatternLength"]=@65;assert(![m restoreProject:bad]);
     // Version 20: names come back, and a name that's too long is refused.
     n->patternNames=[@[@"INTRO",@"DROP"]mutableCopy];n->trackNames[0]=@"KICK";NSDictionary* s20=[n project];assert([s20[@"patternNames"]isEqual:(@[@"INTRO",@"DROP"])]);
     assert([m restoreProject:s20]&&[m->patternNames[1]isEqual:@"DROP"]&&[m->trackNames[0]isEqual:@"KICK"]&&[[m patternTitle:1]isEqual:@"Pattern 02 · DROP"]);
     assert([m setPatternName:@"  BREAK " index:0]&&[[m patternNameList][0]isEqual:@"BREAK"]&&![m setPatternName:@"THIS NAME IS TOO LONG" index:0]&&![m setTrackName:@"TAB\tNAME" index:1]&&[m setTrackName:@"BASS" index:1]&&[m->trackNames[1]isEqual:@"BASS"]);
     // Version 21: track effects from the Track Effects window, saved and loaded.
     n->selectedTrack=2;[n showTrackFx:nil];[(NSPopUpButton*)n->trackFxRows[0][0] selectItemAtIndex:TFDelay];[n trackFxChanged:nil];
     assert(n->trackEffects[2][0]==trackFxDefaults(TFDelay));[(NSSlider*)n->trackFxRows[0][5] setIntegerValue:70];[n trackFxChanged:nil];assert(n->trackEffects[2][0].b==70);
     {NSDictionary* s21=[n project];assert([s21[@"trackFx"][2][0] isEqual:(@[@"delay",@(trackFxDefaults(TFDelay).a),@70,@(trackFxDefaults(TFDelay).c)])]);
      assert([m restoreProject:s21]&&m->trackEffects[2][0].type==TFDelay&&m->trackEffects[2][0].b==70&&m->trackEffects[2][1].type==TFOff);
      NSMutableDictionary* badFx=[s21 mutableCopy];NSMutableArray* all=[s21[@"trackFx"] mutableCopy];all[0]=@[@[@"wobble",@0,@0,@0],@[@"off",@50,@50,@50]];badFx[@"trackFx"]=all;assert(![m restoreProject:badFx]);}
     [n->trackFxWindow orderOut:nil];
     bad=[s20 mutableCopy];bad[@"trackNames"]=[@[@"THIS NAME IS FAR TOO LONG"] arrayByAddingObjectsFromArray:[s20[@"trackNames"] subarrayWithRange:NSMakeRange(1,Tracks-1)]];assert(![m restoreProject:bad]);[n shutdown];[m shutdown];}
    [v shutdown];[other shutdown];puts("PASS: per-pattern length, preserved rows, undo/redo, editor bounds, note wrap, paste/fill/clear boundaries, copy/new defaults, v10 round-trip and v9 migration");
}return 0;}
