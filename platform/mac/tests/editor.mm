#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include <cassert>
#include <fstream>
#include <sstream>
#include "project/Project.hpp"
#include "project/ProjectWriter.hpp"
int main(){@autoreleasepool {
    [NSApplication sharedApplication];testMode=true;
    TrackerView* v=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];
    assert(v->entrySpacing==1&&v->anchorRow==-1);
    // Traverse fields and tracks, including page transitions; selection stays anchored.
    [v moveRow:0 column:19 extending:NO];assert(v->selectedTrack==3&&v->selectedField==4);
    [v moveRow:2 column:1 extending:YES];assert(v->selectedTrack==4&&v->trackPage==1&&v->anchorRow==0&&v->anchorColumn==19);
    [v moveRow:100 column:100 extending:NO];assert(v->selectedTrack==15&&v->selectedRow==31&&v->selectedField==4&&v->anchorRow==-1);
    // Entry spacing wraps and 0 holds position; note entry preserves the row's effect.
    v->selectedTrack=0;v->selectedRow=30;v->selectedField=0;v->entrySpacing=4;v->armed=true;
    v->cells[30][0][0].effect=Pan;v->cells[30][0][0].value=12;
    [v note:60 velocity:90];assert(v->selectedRow==2&&v->cells[30][0][0].note==60&&v->cells[30][0][0].value==12);
    v->entrySpacing=0;[v note:64 velocity:100];assert(v->selectedRow==2);
    // Decimal instrument numbers are one based, and values stay in range.
    v->selectedField=1;[v enterNumber:@"4"];[v enterNumber:@"8"];assert(v->cells[2][0][0].instrument==47);
    v->numberEntry=nil;v->selectedField=2;[v enterNumber:@"1"];[v enterNumber:@"2"];[v enterNumber:@"7"];assert(v->cells[2][0][0].velocity==127);
    // Copy complete rows across tracks; paste at final track/row clips safely.
    v->cells[0][0][0]={60,88,0,Pan,0};v->cells[0][1][0]={67,70,2,Chance,100};v->cells[1][0][0]={-2,100,-1};
    v->anchorRow=0;v->anchorColumn=0;v->selectedRow=1;v->selectedTrack=1;v->selectedField=4;[v copy:nil];
    v->selectedRow=31;v->selectedTrack=15;v->selectedField=0;
    [v->patternUndo removeAllActions];[v->patternUndo beginUndoGrouping];[v paste:nil];[v->patternUndo endUndoGrouping];
    assert(v->cells[31][15][0].note==60&&v->cells[31][15][0].effect==Pan&&v->cells[31][15][0].value==0);
    [v->patternUndo undo];assert(v->cells[31][15][0].note==-1);[v->patternUndo redo];assert(v->cells[31][15][0].note==60);
    // Pasting only notes uses the current instrument for an empty destination.
    v->selectedTrack=0;v->selectedRow=0;v->selectedField=0;[v resetSelection];[v copy:nil];v->selectedRow=10;v->selectedInstrument=3;[v paste:nil];assert(v->cells[10][0][0].note==60&&v->cells[10][0][0].instrument==3);
    // Block transposition only changes notes, preserves OFF and all other fields.
    v->anchorRow=0;v->anchorColumn=0;v->selectedRow=1;v->selectedTrack=1;v->selectedField=0;[v adjust:12];
    assert(v->cells[0][0][0].note==72&&v->cells[0][1][0].note==79&&v->cells[1][0][0].note==-2&&v->cells[0][0][0].velocity==88);
    // Field deletion clears only those fields; removing an instrument cannot leave an invalid note.
    [v resetSelection];v->selectedTrack=0;v->selectedRow=0;v->selectedField=3;[v deleteSelection:nil];assert(v->cells[0][0][0].effect==0&&v->cells[0][0][0].note==72);
    v->selectedField=1;[v deleteSelection:nil];assert(v->cells[0][0][0].note==-1&&v->cells[0][0][0].instrument==-1);
    // Duplicate two rows, including effects and note-off, without overwriting source.
    v->cells[0][0][0]={60,90,0,Offset,75};v->cells[1][0][0]={-2,100,-1};v->anchorRow=0;v->anchorColumn=0;v->selectedRow=1;v->selectedField=4;
    [v duplicate:nil];assert(v->cells[2][0][0].note==60&&v->cells[2][0][0].value==75&&v->cells[3][0][0].note==-2&&v->cells[0][0][0].value==75);
    // New effect selectors and clipboard retain their full range.
    Cell fx;[v setField:3 value:DelaySend cell:fx];assert(fx.effect==DelaySend&&fx.value==50);[v setField:3 value:LowPass cell:fx];assert(fx.value==70);[v setField:3 value:HighPass cell:fx];assert(fx.value==30);
    v->cells[0][0][0]={60,100,0,DelaySend,80};v->selectedTrack=0;v->selectedRow=0;v->selectedField=3;[v resetSelection];[v moveRow:0 column:1 extending:YES];[v copy:nil];v->selectedRow=15;v->selectedField=3;[v paste:nil];assert(v->cells[15][0][0].effect==DelaySend&&v->cells[15][0][0].value==80);
    // Fill is one reversible edit, includes blank/OFF rows and preserves all note fields.
    auto beforeCells=v->cells;NSDictionary* beforeFill=[v project];[v->patternUndo removeAllActions];
    assert([v fillAutomation:LowPass from:20 to:80 rowStart:0 rowEnd:3 trackStart:0 trackEnd:1]);
    for(int r=0;r<Rows;r++)for(int t=0;t<Tracks;t++){
        Cell c=v->cells[r][t][0],old=beforeCells[r][t][0];assert(c.note==old.note&&c.instrument==old.instrument&&c.velocity==old.velocity);
        if(r<4&&t<2)assert(c.effect==LowPass&&c.value==20+r*20);else assert(c.effect==old.effect&&c.value==old.value);
    }
    [v->patternUndo undo];assert([[v project]isEqual:beforeFill]);[v->patternUndo redo];assert(v->cells[2][1][0].effect==LowPass&&v->cells[2][1][0].value==60);
    assert([v fillAutomation:Pan from:100 to:0 rowStart:28 rowEnd:31 trackStart:15 trackEnd:15]);
    assert(v->cells[28][15][0].value==100&&v->cells[29][15][0].value==67&&v->cells[30][15][0].value==33&&v->cells[31][15][0].value==0);
    assert([v fillAutomation:DelaySend from:35 to:90 rowStart:31 rowEnd:31 trackStart:15 trackEnd:15]);assert(v->cells[31][15][0].value==35);
    NSDictionary* validFill=[v project];assert(![v fillAutomation:Offset from:0 to:80 rowStart:0 rowEnd:31 trackStart:0 trackEnd:15]);
    assert(![v fillAutomation:Pan from:0 to:101 rowStart:0 rowEnd:31 trackStart:0 trackEnd:15]);assert(![v fillAutomation:Pan from:0 to:100 rowStart:0 rowEnd:32 trackStart:0 trackEnd:15]);assert([[v project]isEqual:validFill]);
    NSTextField* input=[NSTextField new];int number=0;for(NSString* bad in @[@"",@"abc",@"1.5",@"-1",@"101",@"1e2"]){input.stringValue=bad;assert(![v readFillNumber:input value:&number]);}input.stringValue=@"080";assert([v readFillNumber:input value:&number]&&number==80);
    TrackerView* restored=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];assert([restored restoreProject:validFill]);assert([[restored project]isEqual:validFill]);[restored shutdown];
    // Synth entry uses the same armed keyboard path; filling blank rows is undoable.
    assert([v createSynthAtSlot:4]);assert([v freeInstrument]==5);v->selectedTrack=14;v->selectedRow=10;v->entrySpacing=1;v->armed=true;[v note:65 velocity:90];assert(v->cells[10][14][0].instrument==4&&v->selectedRow==11);
    auto key=[&](NSString* text){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:text charactersIgnoringModifiers:text isARepeat:NO keyCode:17];};
    v->selectedField=3;[v keyDown:key(@"t")];assert(v->cells[11][14][0].effect==Timbre);[v keyDown:key(@"b")];assert(v->cells[11][14][0].effect==Colour);
    [v->patternUndo removeAllActions];
    assert([v fillAutomation:Timbre from:0 to:100 rowStart:10 rowEnd:14 trackStart:14 trackEnd:14]);assert(v->cells[12][14][0].note==-1&&v->cells[12][14][0].value==50);[v->patternUndo undo];assert(v->cells[11][14][0].effect==Colour);
    assert([v fillAutomation:Colour from:80 to:20 rowStart:12 rowEnd:14 trackStart:14 trackEnd:14]);assert(v->cells[14][14][0].value==20);
    v->selectedRow=11;v->selectedTrack=14;v->selectedField=3;[v keyDown:key(@"k")];assert(v->cells[11][14][0].effect==Pitch&&v->cells[11][14][0].value==PitchCentre);
    v->selectedRow=5;v->selectedTrack=3;v->selectedField=0;v->cells[5][3][0]={64,90,1,Pan,20};
    NSEvent* commandK=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:NSEventModifierFlagCommand timestamp:0 windowNumber:0 context:nil characters:@"k" charactersIgnoringModifiers:@"k" isARepeat:NO keyCode:40];
    [v keyDown:commandK];assert(v->cells[5][3][0].note==64&&v->cells[5][3][0].effect==Pitch&&v->cells[5][3][0].value==PitchCentre&&v->selectedField==4);
    v->cells[5][3][0].value=PitchCentre+4;[v keyDown:commandK];assert(v->cells[5][3][0].value==PitchCentre+4); // choosing K again keeps the pitch already on the step
    // Typing K's value: semitones 00-24, and minus flips it down.
    v->numberEntry=nil;[v enterNumber:@"0"];[v enterNumber:@"7"];assert(v->cells[5][3][0].value==PitchCentre+7);
    [v keyDown:key(@"-")];assert(v->cells[5][3][0].value==PitchCentre-7);v->numberEntry=nil;[v enterNumber:@"1"];[v enterNumber:@"2"];assert(v->cells[5][3][0].value==PitchCentre-12);
    // Q chooses a chord; typed numbers pick the shape (0..16), and it survives a save.
    v->selectedRow=6;v->selectedTrack=2;v->selectedNoteColumn=0;v->cells[6][2][0]={60,100,0,NoEffect,0};v->selectedField=3;[v keyDown:key(@"q")];
    assert(v->cells[6][2][0].effect==Chord&&v->cells[6][2][0].value==0);v->selectedField=4;v->numberEntry=nil;[v enterNumber:@"4"];assert(v->cells[6][2][0].value==4);
    v->numberEntry=nil;[v enterNumber:@"9"];[v enterNumber:@"9"];assert(v->cells[6][2][0].value<=ChordCount-1);
    {NSDictionary* saved=[v project];assert(normalizeProject(saved));TrackerView* back=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];assert([back restoreProject:saved]);assert(back->patterns[0][6][2][0].effect==Chord||back->cells[6][2][0].effect==Chord);[back shutdown];}
    // Arrow keys must be consumed by the swing control, not move the pattern cursor.
    int oldField=v->selectedField;[v->swingControl keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil characters:@"" charactersIgnoringModifiers:@"" isARepeat:NO keyCode:124]];
    assert(v->swingControl.integerValue==51&&v->selectedField==oldField);
    // Mixer keyboard commands affect only the chosen track and do not edit notes.
    auto patternBeforeMix=v->cells;[v mixerKey:@"m" track:15];assert(v->trackMix[15].mute&&!v->trackMix[0].mute);[v mixerKey:@"s" track:15];assert(v->trackMix[15].solo);[v mixerKey:@"s" track:0];assert(v->trackMix[0].solo&&v->trackMix[15].solo);
    [v mixerHearAll:nil];for(auto m:v->trackMix)assert(!m.mute&&!m.solo);for(int r=0;r<Rows;r++)for(int t=0;t<Tracks;t++)assert(v->cells[r][t][0].note==patternBeforeMix[r][t][0].note);
    assert(normalizeProject([v project]));[v shutdown];
    puts("PASS: field navigation, track pages, selection anchors, note spacing, decimal entry, clipped block paste, undo/redo, note-only paste, transpose, field deletion, duplication, fill ramps, one-step undo/redo, preserved notes, edge bounds, input validation, automation persistence");
    // The six areas: Mixer and Song open in their tabs; Pattern's controls hide while another
    // shows and come back as they were (one hidden before stays hidden).
    {TrackerView* t=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];
     assert(t->currentTab==TabPattern&&t->tabHost.hidden&&!t->gridScroll.hidden);
     NSArray* bank=@[];assert([t->patternTabViews containsObject:t->gridScroll]);   // Pattern is the grid alone now
     [t showMixer:nil];assert(t->currentTab==TabMixer&&!t->tabHost.hidden&&t->gridScroll.hidden&&[t->mixerScreen isDescendantOf:t->tabHost]&&!t->mixerScreen.hidden);   // the handheld's mixer, drawn
     for(NSView* c in t->patternTabViews)assert(c.hidden);
     [t showSong:nil];assert(t->currentTab==TabSong&&[t->songScreen isDescendantOf:t->tabHost]&&!t->mixerLevels[0].window.isVisible);
     for(NSView* c in t->tabHost.subviews)assert(c.hidden==![t->songScreen isDescendantOf:c]);
     {auto k=[&](unsigned short code,NSString* chars,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:0 context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code];};
      const NSUInteger entries=t->songOrder.count;t->songRow=0;[t songScreenKey:k(7,@"x",0)];assert(t->songOrder.count==entries+1&&t->songRow==1&&[t->songOrder[1] isEqual:t->songOrder[0]]);   // X: another below
      const NSUInteger patternsBefore=t->patterns.size();for(NSUInteger n=0;n<patternsBefore;n++)[t songScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->patterns.size()==patternsBefore+1&&[t->songOrder[1]intValue]==(int)patternsBefore);   // past the last: a new pattern
      [t songScreenKey:k(51,@"",0)];assert(t->songOrder.count==entries);}
     for(int a=0;a<TrackerTabs;a++){[t chooseTab:a];assert(t->currentTab==a&&t->tabBar.selectedSegment==a);}
     [t showTab:TabPattern];assert(!t->gridScroll.hidden);for(NSView* c in t->patternTabViews)assert(c.hidden==[bank containsObject:c]);
     {auto k=[&](unsigned short code,NSString* chars,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:0 context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code];};
      [t showMixer:nil];t->mixStrip=3;[t mixerScreenKey:k(126,@"",NSEventModifierFlagOption)];assert(t->trackMix[3].level==105);   // ⌥↑: louder by 5%
      [t mixerScreenKey:k(46,@"m",0)];assert(t->trackMix[3].mute);[t mixerScreenKey:k(46,@"m",0)];assert(!t->trackMix[3].mute);
      [t mixerScreenKey:k(1,@"s",0)];assert(t->trackMix[3].solo);[t mixerScreenKey:k(1,@"s",0)];assert(!t->trackMix[3].solo);   // alone, then all back
      t->mixStrip=DelayStrip;t->returnParam=2;const int fb=t->delaySettings.feedback;[t mixerScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->delaySettings.feedback==fb+1);   // the delay's feedback
      [t mixerScreenKey:k(51,@"",0)];assert(t->delaySettings.feedback==DelaySettings{}.feedback);t->trackMix[3]=TrackMix{};[t sendTrackMix:3];}
     {ensureScheme();assert(!strcmp(ui::Schemes[macSchemeIndex].name,"NEON"));   // NEON unless you pick another
      [t buildSettingsWindow];[t->colourMenu selectItemWithTitle:@"AMBER"];[t colourChanged:nil];assert(!strcmp(ui::Schemes[macSchemeIndex].name,"AMBER")&&[accent() isEqual:palAmber]);useMacScheme(defaultScheme());}
     [t mixerKey:@"m" track:2];assert(t->trackMix[2].mute);
     // The Instrument area: Effects, Table and the synth are its sections; the list picks the instrument.
     [t showEffects:nil];assert(t->currentTab==TabInstrument&&!t->instrumentScreen.hidden&&!t->screenListFocus&&[t screenFields][size_t(t->screenRow)]==IFilter&&!t->effectsWindow.isVisible);   // Effects…: the FILTER row
     [t showTable:nil];assert(t->screenPage==2);   // Shape…: the Shape page
     [t showSynth:nil];assert(t->screenPage==1||t->chooserFamily==CSynth);t->chooserOpen=NO;t->screenPage=0;   // Synth…: the Sound page, or the synths to choose from
     [t->instrumentTable selectRowIndexes:[NSIndexSet indexSetWithIndex:9] byExtendingSelection:NO];assert(t->selectedInstrument==9);
     [t->instrumentMenu selectItemAtIndex:2];[t instrument:t->instrumentMenu];assert(t->instrumentTable.selectedRow==2);
     {TrackerWindow* w=[[TrackerWindow alloc]initWithContentRect:NSMakeRect(0,0,1000,840) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:YES];w.contentView=t;w.tracker=t;
      [t useBraidsEngine:nil];[t showSynth:nil];
      NSEvent* model=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:NSEventModifierFlagCommand|NSEventModifierFlagOption timestamp:0 windowNumber:w.windowNumber context:nil characters:@"2" charactersIgnoringModifiers:@"2" isARepeat:NO keyCode:19];
      assert([w performKeyEquivalent:model]&&w.firstResponder==t->synthModel);
      [t showTab:TabPattern];assert(![w performKeyEquivalent:model]);   // only while the synth shows
      w.contentView=[NSView new];}
     // The Project area: patterns and tracks chosen there are the pattern's; names, length, a track's
     // motion in this pattern, and the track's effects underneath.
     {Project core;std::string why;std::ifstream in("tests/fixtures/demo-v18.trkr");std::stringstream text;text<<in.rdbuf();assert(parseProject(text.str(),core,why));
      core.motions[2]=newMotion(AcidEngine);core.motionNames[2]="SWEEP";core.motions[5]=newMotion(MotionSamples);
      const std::string written=writeProject(core);NSDictionary* d=[NSJSONSerialization JSONObjectWithData:[NSData dataWithBytes:written.data() length:written.size()] options:0 error:nil];assert([t restoreProject:d]);}
     [t chooseTab:TabProject];assert(t->currentTab==TabProject&&t->patternsTable&&[t->tracksTable isDescendantOf:t->tabHost]&&[t->trackFxRows[0][0] isDescendantOf:t->tabHost]);
     assert(t->patternsTable.numberOfRows==(NSInteger)t->patterns.size()&&t->tracksTable.numberOfRows==Tracks);
     [t newPattern:nil];const int fresh=(int)t->patterns.size()-1;[t chooseTab:TabProject];assert(t->selectedPattern==fresh&&t->patternsTable.selectedRow==fresh);
     [t->patternsTable selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];assert(t->selectedPattern==0);
     [t->tracksTable selectRowIndexes:[NSIndexSet indexSetWithIndex:5] byExtendingSelection:NO];assert(t->selectedTrack==5&&[t->projectTrackLabel.stringValue isEqual:@"TRACK 06"]);
     t->projectTrackName.stringValue=@"Acid";[t projectNameChanged:t->projectTrackName];assert([t->trackNames[5] isEqual:@"Acid"]);
     t->projectPatternName.stringValue=@"Verse";[t projectNameChanged:t->projectPatternName];assert([[t patternNameList][0] isEqual:@"Verse"]);
     [t->projectPatternLength selectItemAtIndex:15];[t projectLengthChanged:nil];assert(t->patternLengths[0]==16);
     assert(t->projectTrackMotion.numberOfItems==3);[t->projectTrackMotion selectItemWithTag:2];[t projectMotionChanged:nil];
     assert([t motionOfPattern:0 track:5]==2&&[[t project][@"patternMotions"][0][5]intValue]==2);
     [t duplicatePattern:nil];assert([t motionOfPattern:(int)t->patterns.size()-1 track:5]==2&&[[t project][@"patternMotions"]count]==t->patterns.size());
     {Project back;std::string why;NSData* saved=[NSJSONSerialization dataWithJSONObject:[t project] options:0 error:nil];assert(parseProject(std::string((const char*)saved.bytes,saved.length),back,why));assert(back.patternMotions[0][5]==2&&back.motionNames[2]=="SWEEP");}
     [t showTab:TabPattern];[t showTrackFx:nil];assert(t->currentTab==TabProject);
     {auto k=[&](unsigned short code,NSString* chars,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:0 context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code];};
      [t chooseTab:TabProject];t->projLevel=0;t->projOnStrip=NO;t->projListRow=0;
      const int len=t->patternLengths[0];[t projectScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->patternLengths[0]==std::min(Rows,len+1));[t projectScreenKey:k(123,@"",NSEventModifierFlagOption)];   // ⌥→: a step longer
      [t projectScreenKey:k(36,@"\r",0)];assert(t->projLevel==1&&t->selectedPattern==0);t->projPatRow=PRTracks+2;[t projectScreenKey:k(36,@"\r",0)];assert(t->projLevel==2&&t->selectedTrack==2);   // into track 03
      t->projTrackRow=TRFx1;t->projFxField=0;[t projectScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->trackEffects[2][0].type!=TFOff);[t projectScreenKey:k(51,@"",0)];assert(t->trackEffects[2][0].type==TFOff);
      assert([t projectEscape]&&t->projLevel==1);assert([t projectEscape]&&t->projLevel==0);assert(![t projectEscape]);
      t->projOnStrip=YES;t->projStripItem=STempo;const NSInteger bpm=t->tempo.integerValue;[t projectScreenKey:k(126,@"",NSEventModifierFlagOption)];assert(t->tempo.integerValue==bpm+10);t->tempo.integerValue=bpm;[t tempo:nil];t->projOnStrip=NO;t->selectedTrack=0;}
     // The Instrument area, as on the handheld: the slot list, its rows, the "what goes here?" menu.
     {auto k=[&](unsigned short code,NSString* chars,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:0 context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code];};
      [t chooseTab:TabInstrument];assert(!t->screenSubpage&&!t->instrumentScreen.hidden&&t->screenListFocus);
      [t screenMoveSlot:9];assert(t->selectedInstrument==9&&!t->engine.samples[9].synth&&t->engine.samples[9].empty());
      [t instrumentScreenKey:k(36,@"\r",0)];assert(t->chooserOpen&&[t choices].front()==CSample);   // an empty slot: what goes here?
      [t instrumentScreenKey:k(125,@"",0)];[t instrumentScreenKey:k(36,@"\r",0)];assert(t->chooserOpen&&t->chooserFamily==CSynth);   // Synth… lists its engines
      [t instrumentScreenKey:k(36,@"\r",0)];assert(!t->chooserOpen&&t->engine.samples[9].synth&&t->synthPatches[9].engine==PlaitsEngine&&t->screenPage==1&&t->presetOpen&&[t presetOf]==0);   // Plaits, its presets open, on the first
      assert([t instrumentEscape]&&t->chooserOpen&&!t->engine.samples[9].synth&&t->engine.samples[9].empty());   // Escape: the slot as it was, back in the menu
      [t instrumentScreenKey:k(36,@"\r",0)];[t instrumentScreenKey:k(125,@"",0)];[t instrumentScreenKey:k(125,@"",0)];assert([t presetOf]==2);   // again; ↓↓ hears the third
      [t instrumentScreenKey:k(36,@"\r",0)];assert(!t->presetOpen&&t->screenPage==1&&[t presetOf]==2);   // Return keeps it: the Sound page
      t->synthRow=2;const int harmonics=t->synthPatches[9].harmonics;[t instrumentScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->synthPatches[9].harmonics==std::min(100,harmonics+1));   // ⌥→ on HARMONICS
      assert([t instrumentEscape]&&t->screenPage==0&&!t->instrumentScreen.hidden);   // Escape: back to the rows
      [t instrumentScreenKey:k(124,@"",0)];assert(!t->screenListFocus);
      auto fields=[t screenFields];const int cutoff=int(std::find(fields.begin(),fields.end(),ICutoff)-fields.begin());t->screenRow=cutoff;
      const int before=t->instrumentEffects[9].cutoff;[t instrumentScreenKey:k(126,@"",NSEventModifierFlagOption)];assert(t->instrumentEffects[9].cutoff==std::min(100,before+10));   // ⌥↑: by 10
      t->screenRow=int(std::find(fields.begin(),fields.end(),IEq)-fields.begin());[t instrumentScreenKey:k(36,@"\r",0)];assert([t screenFields].size()==fields.size()+4);   // EQ opens its bands
      t->screenRow=0;[t instrumentScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->synthPatches[9].engine==RingsEngine);   // TYPE: Plaits → Rings
      [t instrumentScreenKey:k(123,@"",NSEventModifierFlagOption)];[t instrumentScreenKey:k(123,@"",NSEventModifierFlagOption)];[t instrumentScreenKey:k(123,@"",NSEventModifierFlagOption)];assert(!t->engine.samples[9].synth);   // … back past Braids to Sample
      // SHAPE: the handheld's page; ⌥→ on PRESET picks the first ready-made shape. MOTION: the list, + New, its editor.
      [t setSlotType:PlaitsEngine];fields=[t screenFields];t->screenRow=int(std::find(fields.begin(),fields.end(),IShape)-fields.begin());
      [t instrumentScreenKey:k(36,@"\r",0)];assert(t->screenPage==2&&t->shapeRow==-1);t->shapeCol=4;[t instrumentScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->instrumentTables[9].on&&shapePresetOf(t->instrumentTables[9])==0);
      assert([t instrumentEscape]&&t->screenPage==0);
      t->screenRow=int(std::find(fields.begin(),fields.end(),IMotion)-fields.begin());[t instrumentScreenKey:k(36,@"\r",0)];assert(t->motionListOpen&&[t motionsHere].empty());
      [t instrumentScreenKey:k(36,@"\r",0)];assert(t->screenPage==3&&t->motionData[size_t(t->motionEditing)].used&&t->motionData[size_t(t->motionEditing)].engine==PlaitsEngine);
      t->mRow=-1;t->mCol=0;[t instrumentScreenKey:k(124,@"",NSEventModifierFlagOption)];assert(t->motionData[size_t(t->motionEditing)].lanes[0].target>=0);   // a control for lane 1
      t->mRow=3;[t instrumentScreenKey:k(36,@"\r",0)];assert(t->motionData[size_t(t->motionEditing)].lanes[0].values[3]!=MotionBlank);   // Return writes a step
      assert([t instrumentEscape]&&t->screenPage==0&&t->motionListOpen&&[t motionsHere].size()==1);assert([t instrumentEscape]&&!t->motionListOpen);
      [t deleteMotionNow:t->motionEditing];
      [t emptySlot];[t screenMoveSlot:0];[t showTab:TabPattern];}
     // The Motion section: this engine's motions; a new one; its lanes; steps typed, nudged, drawn and
     // blanked; it saves as the handheld reads it.
     {t->selectedInstrument=0;[t syncControls];[t showInstrumentSection:SectionMotion];assert(t->currentSection==SectionMotion&&t->motionView&&[t->motionGrid isDescendantOf:t->tabHost]);
      [t syncControls];assert(t->motionView.frame.origin.y==NSMaxY(t->sectionHeads[@(SectionMotion)].frame));   // Motion stays under its heading on the page, not on top of Sound
      assert(t->motionSlot==5&&[t motionShown]);   // the samples motion from the project
      [t newMotionHere:nil];const int m=t->motionSlot;assert(m==0&&t->motionData[0].used&&t->motionData[0].engine==MotionSamples&&t->motionData[0].lanes[0].target==MotionLowPass);
      [t->motionTargets[0] selectItemWithTag:MotionVolume];[t motionTargetChanged:t->motionTargets[0]];assert(t->motionData[0].lanes[0].target==MotionVolume);
      auto press=[&](unsigned short code,NSString* chars,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:0 context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code];};
      t->motionRow=0;t->motionLane=0;[t motionKey:press(26,@"7",0)];[t motionKey:press(23,@"5",0)];assert(t->motionData[0].lanes[0].values[0]==75);
      [t motionKey:press(126,@"",NSEventModifierFlagOption)];assert(t->motionData[0].lanes[0].values[0]==76);
      [t motionKey:press(126,@"",NSEventModifierFlagOption|NSEventModifierFlagShift)];assert(t->motionData[0].lanes[0].values[0]==86);
      [t motionKey:press(51,@"\x7f",0)];assert(t->motionData[0].lanes[0].values[0]==MotionBlank);
      [t motionKey:press(36,@"\r",0)];assert(t->motionData[0].lanes[0].values[0]==100&&t->motionRow==1);   // where the lane is: full volume
      [t motionPick:NSMakePoint(MotionGridLeft+10,3+3*MotionRowHeight+5)];assert(t->motionRow==3&&t->motionLane==0);
      [t motionDraw:NSMakePoint(MotionGridLeft+(MotionLaneWidth-8)/2,3+3*MotionRowHeight+5)];assert(std::abs(t->motionData[0].lanes[0].values[3]-50)<=1);
      [t motionKey:press(5,@"g",0)];assert(t->motionData[0].lanes[0].glide);
      [t->motionLength selectItemAtIndex:7];[t motionLengthChanged:nil];assert(t->motionData[0].length==8&&t->motionGrid.frame.size.height>=8*MotionRowHeight);
      t->motionName.stringValue=@"Pump";[t motionNameChanged:nil];assert(t->motionNameData[0]=="Pump");
      [t setMotion:0 pattern:0 track:1];
      {Project back;std::string why;NSData* saved=[NSJSONSerialization dataWithJSONObject:[t project] options:0 error:nil];assert(parseProject(std::string((const char*)saved.bytes,saved.length),back,why));
       assert(back.motions==t->motionData&&back.motionNames[0]=="Pump"&&back.patternMotions[0][1]==0);}
      [t deleteMotionNow:0];assert(!t->motionData[0].used&&[t motionOfPattern:0 track:1]==-1&&t->motionSlot==5);
      t->cells[0][0][0]={-1,100,-1,MotionFx,6};}   // an M step, for the pattern's snapshot
     // Export Audio: this pattern twice, the mix and a stem a track with notes, as WAV and as FLAC;
     // the FLAC reads back as the WAV, to 24 bits.
     {Project p;std::array<Sample,Instruments> samples;assert([t exportSnapshot:p samples:samples]);
      BounceSettings b;b.song=NO;b.pattern=t->selectedPattern;b.loops=2;
      NSArray* wavPlan=[t exportPlan:p settings:b mix:YES stems:YES flac:NO base:@"Test"];NSArray* flacPlan=[t exportPlan:p settings:b mix:YES stems:NO flac:YES base:@"Test"];
      assert(wavPlan.count==1+bounceTracks(p,b).size()&&[wavPlan[0][0] isEqual:@"Test – Mix.wav"]&&flacPlan.count==1);
      NSURL* folder=[NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:NSUUID.UUID.UUIDString] isDirectory:YES];[NSFileManager.defaultManager createDirectoryAtURL:folder withIntermediateDirectories:YES attributes:nil error:nil];
      NSString* why=nil;NSArray* wavs=[t exportProject:p samples:samples to:folder settings:b plan:wavPlan flac:NO progress:nil error:&why];assert(wavs.count==wavPlan.count);
      NSArray* flacs=[t exportProject:p samples:samples to:folder settings:b plan:flacPlan flac:YES progress:nil error:&why];assert(flacs.count==1);
      {Sample check;NSString* e=nil;assert(loadSample(flacs[0],check,&e)&&check.pcm.size()>48000);}
      // The same audio as WAV and as FLAC reads back the same, to 24 bits.
      const std::vector<float> audio=bounce(p,samples,b);NSURL* a=[folder URLByAppendingPathComponent:@"a.wav"],*z=[folder URLByAppendingPathComponent:@"a.flac"];
      assert(writeWav24(a.path.UTF8String,audio)&&writeFlac(z,audio));
      Sample wav,flac;std::string w;NSString* e=nil;assert(loadWav(a.path.UTF8String,wav,w)&&loadSample(z,flac,&e));
      assert(wav.pcm.size()==flac.pcm.size()&&wav.pcm.size()==audio.size());double worst=0;for(size_t k=0;k<wav.pcm.size();k++)worst=std::max(worst,std::abs(double(wav.pcm[k])-flac.pcm[k]));assert(worst<1e-6);
      [NSFileManager.defaultManager removeItemAtURL:folder error:nil];}
     // The Jam area: Return launches the clip under the cursor (now, with Option), Shift-Delete stops
     // everything; live effects are held keys; what's jamming can become a pattern.
     {[t chooseTab:TabJam];assert(t->currentTab==TabJam&&[t->jamGrid isDescendantOf:t->tabHost]);
      auto press=[&](unsigned short code,NSString* chars,NSEventModifierFlags flags,BOOL up){return [NSEvent keyEventWithType:up?NSEventTypeKeyUp:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:0 context:nil characters:chars charactersIgnoringModifiers:chars isARepeat:NO keyCode:code];};
      std::vector<float> audio(512*2);auto run=[&]{t->engine.render(audio.data(),512);};
      t->jamTrack=1;t->jamRow=0;assert([t jamKey:press(36,@"\r",NSEventModifierFlagOption,NO)]);run();assert(t->engine.jamActive&&t->engine.jamClip[1].load()==0);
      assert([t jamKey:press(124,@"",0,NO)]&&t->jamTrack==2);
      assert([t jamKey:press(6,@"z",0,NO)]&&t->liveHeld==LiveFilter);assert([t jamKeyUp:press(6,@"z",0,YES)]&&t->liveHeld==0);
      [t jamKey:press(37,@"l",0,NO)];assert(!(t->liveTracks>>2&1));
      const size_t before=t->patterns.size();[t jamCapture:nil];assert(t->patterns.size()==before+1&&[[t patternNameList].lastObject hasPrefix:@"Jam"]);
      assert([t jamKey:press(51,@"\x7f",NSEventModifierFlagShift,NO)]);run();assert(!t->engine.jamActive);
      [t jamKey:press(6,@"z",0,NO)];[t showTab:TabPattern];assert(t->liveHeld==0);}   // leaving lets go
     // A look at each area, when asked for (OCKM_SNAPSHOTS=folder).
     // OCKM_SNAPSHOT_PROJECT=file.trkr: that project in the pictures (the user guide's demo).
     if(const char* file=getenv("OCKM_SNAPSHOT_PROJECT"))if(getenv("OCKM_SNAPSHOTS")){NSData* d=[NSData dataWithContentsOfFile:@(file)];id json=d?[NSJSONSerialization JSONObjectWithData:d options:0 error:nil]:nil;assert(json&&[t restoreProject:json]);[t showTab:TabPattern];[t message:@""];
         NSWindow* w=[[NSWindow alloc]initWithContentRect:t.frame styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];w.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];w.contentView=t;[w orderFront:nil];[w makeKeyWindow];}
     if(const char* dir=getenv("OCKM_SNAPSHOTS"))for(int a=0;a<TrackerTabs;a++){[t chooseTab:a];[t layoutSubtreeIfNeeded];NSBitmapImageRep* rep=[t bitmapImageRepForCachingDisplayInRect:t.bounds];[t cacheDisplayInRect:t.bounds toBitmapImageRep:rep];
         [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[NSString stringWithFormat:@"%s/area%d.png",dir,a] atomically:YES];}
     printf("PASS: the six areas: tabs, Mixer and Song inside, Pattern's controls kept as they were\n");}
}return 0;}
