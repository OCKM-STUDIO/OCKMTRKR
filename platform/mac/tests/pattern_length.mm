#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include <cassert>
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
    for(id lengths in @[@[],@[@8],@[@8,@0,@32],@[@8,@33,@32],@[@8,@1.5,@32],@[@8,@"3",@32]]){NSMutableDictionary* bad=[saved mutableCopy];bad[@"patternLengths"]=lengths;assert(![other restoreProject:bad]);assert([[other project]isEqual:saved]);}
    NSMutableDictionary* old=[saved mutableCopy];old[@"version"]=@9;[old removeObjectForKey:@"patternLengths"];assert([other restoreProject:old]);for(int n:other->patternLengths)assert(n==32);assert(other->cells[31][0][0].note==77);
    // Undo is attached to the affected pattern, even after switching away.
    [v->patternUndo removeAllActions];[v->patternUndo beginUndoGrouping];[v setPatternLength:4];[v->patternUndo endUndoGrouping];[v selectPattern:1];[v->patternUndo undo];drain();assert(v->selectedPattern==0&&[v patternLength]==8&&v->patternLengths[1]==3);
    [v shutdown];[other shutdown];puts("PASS: per-pattern length, preserved rows, undo/redo, editor bounds, note wrap, paste/fill/clear boundaries, copy/new defaults, v10 round-trip and v9 migration");
}return 0;}
