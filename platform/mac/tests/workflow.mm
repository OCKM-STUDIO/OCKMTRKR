#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include <cassert>
static id deepCopy(id value){NSData* data=[NSJSONSerialization dataWithJSONObject:value options:0 error:nil];return [NSJSONSerialization JSONObjectWithData:data options:NSJSONReadingMutableContainers error:nil];}
int main(){@autoreleasepool {
    [NSApplication sharedApplication];testMode=true;
    TrackerView* v=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];
    auto drain=[&]{float out[2];v->engine.render(out,0);};
    [v addColumn:nil];assert(v->selectedNoteColumn==1&&v->columnCounts[0]==2);[v addColumn:nil];assert([v totalColumns]==18);
    v->selectedNoteColumn=0;v->armed=true;v->entrySpacing=0;[v note:60 velocity:100];[v moveRow:0 column:5 extending:NO];[v note:64 velocity:100];[v moveRow:0 column:5 extending:NO];[v note:67 velocity:100];
    assert(v->selectedRow==0&&v->selectedTrack==0&&v->cells[0][0][0].note==60&&v->cells[0][0][1].note==64&&v->cells[0][0][2].note==67);drain();
    [v removeColumn:nil];assert(v->columnCounts[0]==3); // protects music from being hidden
    [v duplicatePattern:nil];drain();assert(v->patterns.size()==2&&v->selectedPattern==1&&v->cells[0][0][2].note==67);
    [v->patternUndo removeAllActions];[v->patternUndo beginUndoGrouping];[v note:70 velocity:100];[v->patternUndo endUndoGrouping];drain();
    [v selectPattern:0];assert(v->cells[0][0][2].note==67);[v->patternUndo undo];drain();assert(v->selectedPattern==1&&v->cells[0][0][2].note==67);[v->patternUndo redo];drain();assert(v->cells[0][0][2].note==70);
    // The Copy sheet: track 01 of pattern 01 (three note columns) to track 05 of pattern 02, undoable; then a whole pattern to a new one.
    {
        TrackCopy one;one.fromPattern=0;one.fromTrack=0;one.toPattern=1;one.toTrack=4;
        [v->patternUndo removeAllActions];assert([v copyTracks:one]);drain();
        assert(v->selectedPattern==1&&v->cells[0][4][0].note==60&&v->cells[0][4][2].note==67&&v->columnCounts[4]==3&&v->cells[0][0][2].note==70);
        [v->patternUndo undo];drain();assert(v->selectedPattern==1&&v->cells[0][4][0].note==-1);
        [v showCopy:nil];assert(v->copyToPattern.indexOfSelectedItem==2&&v->copyApply.enabled);[v cancelCopy:nil];
        TrackCopy all;all.fromPattern=1;all.toPattern=2;
        assert([v copyTracks:all]);drain();assert(v->patterns.size()==3&&v->selectedPattern==2&&v->cells[0][0][2].note==70&&v->patternLengths[2]==v->patternLengths[1]);
        [v selectPattern:1];v->patterns.pop_back();v->patternLengths.pop_back();
    }
    // Field clipboard crosses note columns before moving to the next track.
    v->selectedNoteColumn=0;v->selectedField=0;[v resetSelection];[v moveRow:0 column:14 extending:YES];[v copy:nil];v->selectedRow=4;v->selectedNoteColumn=0;v->selectedField=0;[v paste:nil];drain();assert(v->cells[4][0][1].note==64&&v->cells[4][0][2].note==70&&v->cells[4][1][0].note==-1);
    v->songOrder=[@[@0,@1,@0,@1]mutableCopy];[v sendSong];drain();NSDictionary* expected=[v project];assert(normalizeProject(expected));
    TrackerView* restored=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];assert([restored restoreProject:expected]);assert([[restored project]isEqual:expected]);assert(restored->columnCounts[0]==3&&restored->patterns[1][4][0][2].note==70);
    for(NSString* key in @[@"patterns",@"columns",@"song"]){NSMutableDictionary* bad=deepCopy(expected);bad[key]=@[];assert(![restored restoreProject:bad]);assert([[restored project]isEqual:expected]);}
    NSMutableDictionary* bad=deepCopy(expected);bad[@"song"]=@[@2];assert(![restored restoreProject:bad]);bad=deepCopy(expected);bad[@"columns"][0]=@1;assert(![restored restoreProject:bad]);bad=deepCopy(expected);bad[@"patterns"][1][4][0][2][0]=@128;assert(![restored restoreProject:bad]);
    // Removing an empty column is reversible by undoing an earlier clear: it reopens restored notes.
    v->selectedRow=0;v->selectedTrack=0;v->selectedNoteColumn=2;v->selectedField=0;v->anchorRow=31;v->anchorColumn=[v column]+4;
    [v->patternUndo removeAllActions];[v->patternUndo beginUndoGrouping];[v deleteSelection:nil];[v->patternUndo endUndoGrouping];drain();[v removeColumn:nil];assert(v->columnCounts[0]==3); // other pattern still uses it
    [v->patternUndo undo];drain();assert(v->cells[0][0][2].note==70);
    // Resizing anchors the bank and expands the grid; the bank can be hidden.
    [v setFrameSize:NSMakeSize(1440,940)];assert(v->instrumentMenu.frame.origin.x==1160&&v->gridScroll.frame.size.width==1112&&v->statusLabel.frame.origin.y==850);
    [v toggleBank:nil];assert(v->instrumentMenu.hidden&&v->gridScroll.frame.size.width==1392);[v toggleBank:nil];assert(!v->instrumentMenu.hidden&&v->gridScroll.frame.size.width==1112);
    [v shutdown];[restored shutdown];puts("PASS: keyboard chord entry, protected column removal, independent patterns, cross-pattern undo/redo, column clipboard, v8 round-trip/transactional rejection and resizable workspace");
}return 0;}
