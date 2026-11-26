#define TRACKER_TEST_MAIN
#include "../src/main.mm"
#include <cassert>
int main(){@autoreleasepool {
    [NSApplication sharedApplication];testMode=true;TrackerView* tracker=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];
    SampleEditor* editor=[[SampleEditor alloc]initWithTarget:tracker];editor->source=std::make_shared<const std::vector<float>>(48000*2,.2f);editor->draft={};editor->zoomStart=0;editor->zoomEnd=48000;[editor refresh];
    auto command=[&](NSString* key,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:editor.window.windowNumber context:nil characters:key charactersIgnoringModifiers:key isARepeat:NO keyCode:0];};
    assert(![editor dropChop:nil]&&editor->draft.chops.empty()); // ⌘K does nothing until the preview is playing
    editor->auditioning=YES;editor->previewFrame=24000;assert([editor.window performKeyEquivalent:command(@"k",NSEventModifierFlagCommand)]);assert(editor->draft.chops==std::vector<int>{24000}&&editor->selectedChop==0);
    NSEvent* nudge=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:NSEventModifierFlagCommand timestamp:0 windowNumber:editor.window.windowNumber context:nil characters:@"" charactersIgnoringModifiers:@"" isARepeat:NO keyCode:124];
    [editor.window sendEvent:nudge];assert(editor->draft.chops==std::vector<int>{24048});
    assert([editor.window performKeyEquivalent:command(@"8",NSEventModifierFlagCommand)]);assert(editor->draft.chops.size()==7&&editor->draft.chops[0]==6000&&editor->draft.chops[6]==42000);
    assert([editor.window performKeyEquivalent:command(@"8",NSEventModifierFlagCommand|NSEventModifierFlagShift)]);assert(editor->draft.chops.size()==15&&editor->draft.chops[0]==3000&&editor->draft.chops[14]==45000);
    auto keyCode=[&](int code,NSString* characters,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:editor.window.windowNumber context:nil characters:characters charactersIgnoringModifiers:characters isARepeat:NO keyCode:code];};
    [editor.window sendEvent:keyCode(28,@"8",NSEventModifierFlagCommand)];assert(editor->draft.chops.size()==7);
    [editor.window sendEvent:keyCode(28,@"*",NSEventModifierFlagCommand|NSEventModifierFlagShift)];assert(editor->draft.chops.size()==15&&editor->draft.chops[0]==3000&&editor->draft.chops[14]==45000&&editor->selectedChop==0);
    assert([editor.window performKeyEquivalent:command(@"]",NSEventModifierFlagCommand)]);assert(editor->selectedChop==1);
    int marker=editor->draft.chops[1],span=editor->zoomEnd-editor->zoomStart;assert(span==1920&&editor->zoomStart<=marker&&editor->zoomEnd>=marker&&std::abs(editor->zoomStart+span/2-marker)<=1);
    [editor.window sendEvent:keyCode(124,@"",NSEventModifierFlagCommand)];assert(editor->draft.chops[1]==marker+48&&editor->zoomEnd-editor->zoomStart==span&&editor->zoomStart<=editor->draft.chops[1]&&editor->zoomEnd>=editor->draft.chops[1]);
    [editor.window sendEvent:keyCode(124,@"",NSEventModifierFlagCommand|NSEventModifierFlagShift)];assert(editor->draft.chops[1]==marker+48+480);
    [editor.window sendEvent:keyCode(124,@"",NSEventModifierFlagCommand|NSEventModifierFlagOption)];assert(editor->draft.chops[1]==marker+48+480+1);
    [editor->waveform keyDown:[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:editor.window.windowNumber context:nil characters:@"" charactersIgnoringModifiers:@"" isARepeat:NO keyCode:51]];assert(editor->draft.chops.size()==14&&editor->selectedChop==1);
    editor->draft.reverse=YES;editor->previewFrame=100;editor->auditioning=YES;assert([editor dropChop:nil]);assert(editor->draft.chops.back()==47899);
    editor->draft={};editor->draft.chops={1000,5000};[editor waveFrame:2000 end:NO remember:YES];assert(editor->draft.start==2000&&editor->draft.chops==std::vector<int>{5000});
    editor->draft={};editor->selectedChop=-1;editor->selectedSlice=-1;editor->auditioning=NO;editor->previewingSlice=NO;[editor->undoEdits removeAllObjects];[editor->redoEdits removeAllObjects];[editor refresh];
    editor->zoomStart=1000;editor->zoomEnd=40000;editor->auditioning=YES;editor->previewingSlice=NO;editor->previewFrame=12000;editor->draft.chops.clear();
    NSEvent* kay=[NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:editor.window.windowNumber context:nil characters:@"k" charactersIgnoringModifiers:@"k" isARepeat:NO keyCode:40];
    [editor.window sendEvent:kay];assert(editor->draft.chops==std::vector<int>{12000}&&editor->zoomStart==1000&&editor->zoomEnd==40000);
    editor->previewFrame=18000;assert([editor.window performKeyEquivalent:command(@"k",NSEventModifierFlagCommand)]);assert(editor->draft.chops.size()==2&&editor->draft.chops[0]==12000&&editor->draft.chops[1]==18000&&editor->zoomStart==1000&&editor->zoomEnd==40000);
    editor->auditioning=NO;[editor.window sendEvent:kay];assert(editor->draft.chops.size()==2);
    editor->draft={};editor->zoomStart=0;editor->zoomEnd=48000;[editor refresh];[editor autoChopCount:8];assert(editor->draft.chops.size()==7&&editor->selectedSlice<0);
    [editor selectSlice:1];int sliceStart=0,sliceEnd=0;assert([editor sliceBounds:1 start:&sliceStart end:&sliceEnd]&&sliceStart==6000&&sliceEnd==12000);
    assert(editor.window.firstResponder==editor->sliceHandles[0]&&editor->zoomStart<=sliceStart&&editor->zoomEnd>=sliceEnd&&[editor renderedSliceFrames:1]==6000);
    editor->previewingSlice=YES;editor->slicePreviewStart=sliceStart;editor->slicePreviewEnd=sliceEnd;assert([editor sourceFrameForPreview:0]==6000&&[editor sourceFrameForPreview:5999]==11999);
    editor->draft.reverse=YES;assert([editor sourceFrameForPreview:0]==11999);editor->draft.reverse=NO;editor->previewingSlice=NO;
    [editor.window sendEvent:keyCode(124,@"",NSEventModifierFlagCommand)];assert(editor->draft.chops[0]==6048);
    [editor.window makeFirstResponder:editor->sliceHandles[1]];
    [editor.window sendEvent:keyCode(124,@"",NSEventModifierFlagCommand)];assert(editor->draft.chops[1]==12048);
    [editor.window sendEvent:keyCode(124,@"",NSEventModifierFlagCommand|NSEventModifierFlagShift)];assert(editor->draft.chops[1]==12528);
    [editor.window sendEvent:keyCode(124,@"",NSEventModifierFlagCommand|NSEventModifierFlagOption)];assert(editor->draft.chops[1]==12529);
    assert([editor.window performKeyEquivalent:keyCode(30,@"}",NSEventModifierFlagCommand|NSEventModifierFlagShift)]);assert(editor->selectedSlice==2);
    NSInteger beforeTab=editor->selectedSlice;[editor.window sendEvent:keyCode(48,@"",NSEventModifierFlagCommand)];assert(editor->selectedSlice==beforeTab);
    [editor.window sendEvent:keyCode(48,@"",NSEventModifierFlagOption)];assert(editor->selectedSlice==3);
    int nextStart=0,nextEnd=0;assert([editor sliceBounds:3 start:&nextStart end:&nextEnd]&&editor->zoomStart<=nextStart&&editor->zoomEnd>=nextEnd);
    [editor.window sendEvent:keyCode(48,@"",NSEventModifierFlagOption|NSEventModifierFlagShift)];assert(editor->selectedSlice==2);
    assert([editor.window performKeyEquivalent:keyCode(35,@"P",NSEventModifierFlagCommand|NSEventModifierFlagShift)]);
    int heardStart=0,heardEnd=0;assert(editor->previewingSlice&&[editor sliceBounds:2 start:&heardStart end:&heardEnd]&&editor->slicePreviewStart==heardStart&&editor->slicePreviewEnd==heardEnd);
    assert([editor.window performKeyEquivalent:keyCode(35,@"p",NSEventModifierFlagCommand)]);assert(!editor->previewingSlice);
    [editor stopPreview:nil];
    editor->draft={};editor->draft.chops.clear();for(int i=1;i<20;i++)editor->draft.chops.push_back(i*2000);[editor refresh];[editor.window makeFirstResponder:editor->waveform];
    [editor.window sendEvent:keyCode(18,@"1",0)];assert(editor->selectedSlice==0&&editor->previewingSlice);
    int playedStart=0,playedEnd=0;assert([editor sliceBounds:0 start:&playedStart end:&playedEnd]&&editor->slicePreviewStart==playedStart&&editor->slicePreviewEnd==playedEnd);
    [editor.window sendEvent:keyCode(29,@"0",0)];assert(editor->selectedSlice==9&&editor->previewingSlice);
    assert([editor sliceBounds:9 start:&playedStart end:&playedEnd]&&playedStart==18000&&playedEnd==20000&&editor->slicePreviewStart==playedStart&&editor->slicePreviewEnd==playedEnd);
    [editor.window sendEvent:keyCode(18,@"!",NSEventModifierFlagShift)];assert(editor->selectedSlice==10&&editor->previewingSlice);
    assert([editor sliceBounds:10 start:&playedStart end:&playedEnd]&&playedStart==20000&&playedEnd==22000&&editor->slicePreviewStart==playedStart&&editor->slicePreviewEnd==playedEnd);
    [editor.window sendEvent:keyCode(29,@")",NSEventModifierFlagShift)];assert(editor->selectedSlice==19&&editor->previewingSlice);
    assert([editor sliceBounds:19 start:&playedStart end:&playedEnd]&&playedStart==38000&&editor->slicePreviewStart==playedStart&&editor->slicePreviewEnd==playedEnd);
    assert([editor.window makeFirstResponder:editor->fields[0]]);NSInteger stayed=editor->selectedSlice;BOOL wasPreview=editor->previewingSlice;
    [editor.window sendEvent:keyCode(18,@"1",0)];assert(editor->selectedSlice==stayed&&editor->previewingSlice==wasPreview);
    [editor refresh];[editor.window makeFirstResponder:editor->waveform];
    [editor.window sendEvent:keyCode(28,@"*",NSEventModifierFlagCommand|NSEventModifierFlagShift)];assert(editor->draft.chops.size()==15&&!editor->previewingSlice);
    [editor.window sendEvent:keyCode(28,@"8",0)];assert(editor->selectedSlice==7&&editor->previewingSlice);
    [editor stopPreview:nil];
    editor->draft={};editor->selectedChop=-1;editor->selectedSlice=-1;editor->auditioning=NO;editor->previewingSlice=NO;editor->zoomStart=0;editor->zoomEnd=48000;[editor->undoEdits removeAllObjects];[editor->redoEdits removeAllObjects];[editor refresh];
    assert(editor->bpm==120);
    assert(std::abs([editor sourceFrameForBar:1])<1e-6&&std::abs([editor sourceFrameForBar:2]-96000)<1e-3&&std::abs([editor sourceFrameForBar:3]-192000)<1e-3&&std::abs([editor sourceFrameForBar:5]-384000)<1e-3);
    assert([editor patternForBar:1]==1&&[editor patternForBar:2]==1&&[editor patternForBar:3]==2&&[editor patternForBar:4]==2&&[editor patternForBar:5]==3);
    assert([[editor barMarkForBar:1 atEnd:NO] isEqual:@"PAT 1"]&&[[editor barMarkForBar:2 atEnd:NO] isEqual:@"BAR 2"]&&[[editor barMarkForBar:3 atEnd:NO] isEqual:@"PAT 2 · 2 bars"]&&[[editor barMarkForBar:5 atEnd:YES] isEqual:@"4 BARS · 2 PATTERNS"]);
    assert([[editor timeLabelForFrame:96000] isEqual:@"2.0s"]&&[[editor timeLabelForFrame:384000] isEqual:@"8.0s"]);
    editor->bpm=60;assert(std::abs([editor sourceFrameForBar:2]-192000)<1e-3);editor->bpm=120;
    editor->auditioning=YES;editor->previewFrame=24000;editor->previewFrames=48000;editor->zoomStart=0;editor->zoomEnd=48000;
    assert(editor->waveform.subviews.lastObject==editor->playhead);
    assert([editor->playhead hitTest:NSMakePoint(30,30)]==nil);
    NSPoint wavePoint=[editor->waveform convertPoint:NSMakePoint(400,100) toView:editor->waveform.superview];
    assert([editor->waveform hitTest:wavePoint]==editor->waveform);
    assert(std::fabs([editor playheadX]-24000.0/48000.0*editor->waveform.bounds.size.width)<1);
    editor->previewAnchorHost=NSDate.timeIntervalSinceReferenceDate-5.0;editor->previewAnchorFrame=0;editor->player=nil;[editor tickPlayhead:nil];
    assert(editor->previewFrame==47999&&editor->zoomStart==0&&editor->zoomEnd==48000);
    editor->zoomStart=0;editor->zoomEnd=1000;editor->previewAnchorHost=NSDate.timeIntervalSinceReferenceDate-5.0;editor->previewAnchorFrame=0;[editor tickPlayhead:nil];
    assert(editor->previewFrame==47999&&editor->zoomEnd-editor->zoomStart==1000&&editor->zoomStart<=47999&&editor->zoomEnd>=47999);
    editor->auditioning=NO;editor->previewFrame=0;editor->previewFrames=0;editor->previewAnchorHost=0;editor->previewAnchorFrame=0;editor->zoomStart=0;editor->zoomEnd=48000;editor->draft={};[editor refresh];
    auto arrow=[&](NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:0 context:nil characters:@"" charactersIgnoringModifiers:@"" isARepeat:NO keyCode:124];};
    [editor->handles[0] keyDown:arrow(0)];assert(editor->draft.start==48);[editor->handles[0] keyDown:arrow(NSEventModifierFlagShift)];assert(editor->draft.start==528);[editor->handles[0] keyDown:arrow(NSEventModifierFlagOption)];assert(editor->draft.start==529);
    [editor undoEdit:nil];assert(editor->draft.start==528);[editor redoEdit:nil];assert(editor->draft.start==529);
    editor->fields[0].stringValue=@"100.125";editor->fields[1].stringValue=@"900";editor->fields[2].stringValue=@"10";editor->fields[3].stringValue=@"20";assert([editor commitFields]);assert(editor->draft.start==4806&&editor->draft.end==43200&&editor->draft.fadeIn==480&&editor->draft.fadeOut==960);
    editor->reverseButton.state=YES;editor->normalizeButton.state=YES;[editor sampleFlagsChanged:nil];assert(editor->draft.reverse&&editor->draft.normalize);
    SampleEdit valid=editor->draft;for(NSString* bad in @[@"-1",@"nan",@"infinity",@"60087",@"nonsense",@"901"]){editor->fields[0].stringValue=bad;assert(![editor commitFields]);assert(editor->draft==valid);[editor refresh];}
    // End/start constraints are atomic; shortening with a handle keeps fades valid.
    [editor waveFrame:editor->draft.start+100 end:YES remember:YES];assert(editor->draft.end==editor->draft.start+100&&editor->draft.fadeIn==99&&editor->draft.fadeOut==99);
    [editor reset:nil];assert(editor->draft==SampleEdit{});[editor undoEdit:nil];assert(editor->draft.reverse&&editor->draft.fadeIn==99);
    [editor waveFrame:2000 end:NO remember:YES];assert(editor->draft.start==2000);[editor waveFrame:6000 end:YES remember:NO];assert(editor->draft.end==6000);[editor undoEdit:nil];assert(editor->draft.start==4806); // drag is one undo operation
    NSButton* fit=[NSButton new];fit.tag=2;[editor zoom:fit];assert(editor->zoomStart==editor->draft.start&&editor->zoomEnd==editor->draft.end);
    // Tab selects Start then End; command arrows operate on the active handle.
    [editor selectMarker:NO];assert(editor.window.firstResponder==editor->handles[0]);
    auto key=[&](int code,NSEventModifierFlags flags){return [NSEvent keyEventWithType:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:flags timestamp:0 windowNumber:editor.window.windowNumber context:nil characters:@"" charactersIgnoringModifiers:@"" isARepeat:NO keyCode:code];};
    [editor.window sendEvent:key(48,0)];assert(editor.window.firstResponder==editor->handles[1]&&editor->waveform.endMarker);
    int before=editor->draft.end;[editor.window sendEvent:key(124,NSEventModifierFlagCommand)];assert(editor->draft.end==before+48);
    [editor.window sendEvent:key(48,NSEventModifierFlagShift)];assert(editor.window.firstResponder==editor->handles[0]&&!editor->waveform.endMarker);
    [editor zoomAction:3];[editor.window sendEvent:key(126,NSEventModifierFlagCommand)];assert(editor->zoomEnd-editor->zoomStart==24000);
    [editor.window sendEvent:key(125,NSEventModifierFlagCommand)];assert(editor->zoomStart==0&&editor->zoomEnd==48000);
    // Non-crossing clamps to one decoded frame, and no-op nudges do not pollute undo.
    [editor waveFrame:48000 end:NO remember:YES];assert(editor->draft.start==editor->draft.end-1);
    NSUInteger undoCount=editor->undoEdits.count;[editor nudgeMarker:arrow(NSEventModifierFlagCommand)];assert(editor->undoEdits.count==undoCount);
    [editor waveFrame:0 end:YES remember:YES];assert(editor->draft.end==editor->draft.start+1);
    [editor undoEdit:nil];
    // A selected offscreen edge pans into view; zoom centres on it where possible.
    [editor waveFrame:30000 end:YES remember:YES];[editor waveFrame:20000 end:NO remember:YES];
    editor->zoomStart=0;editor->zoomEnd=1000;[editor selectMarker:YES];assert(editor->zoomStart<=30000&&editor->zoomEnd>=30000&&editor->zoomEnd-editor->zoomStart==1000);
    [editor zoomAction:0];assert(editor->zoomStart==29750&&editor->zoomEnd==30250);
    [editor.window sendEvent:key(123,NSEventModifierFlagCommand|NSEventModifierFlagOption)];assert(editor->draft.end==29999);
    // Only the fade controls are sliders; trim values remain directly editable.
    assert(editor->sliders.count==2&&editor->sliders[0].tag==2&&editor->sliders[1].tag==3);
    // A mouse press selects without jumping; dragging remembers one undo snapshot.
    [editor zoomAction:3];[editor selectMarker:NO];SampleTrimHandle* handle=editor->handles[0];SampleEdit dragBefore=editor->draft;NSUInteger dragUndo=editor->undoEdits.count;
    NSPoint press=[editor->waveform convertPoint:NSMakePoint(handle.frame.origin.x+20,12) toView:nil];
    auto mouse=[&](NSEventType type,NSPoint p){return [NSEvent mouseEventWithType:type location:p modifierFlags:0 timestamp:0 windowNumber:editor.window.windowNumber context:nil eventNumber:1 clickCount:1 pressure:1];};
    [handle mouseDown:mouse(NSEventTypeLeftMouseDown,press)];assert(editor->draft==dragBefore&&editor->undoEdits.count==dragUndo);
    [handle mouseDragged:mouse(NSEventTypeLeftMouseDragged,NSMakePoint(press.x+20,press.y))];int dragged=editor->draft.start;assert(dragged>dragBefore.start&&editor->undoEdits.count==dragUndo+1);
    [handle mouseDragged:mouse(NSEventTypeLeftMouseDragged,NSMakePoint(press.x+40,press.y))];assert(editor->draft.start>dragged&&editor->undoEdits.count==dragUndo+1);
    [editor undoEdit:nil];assert(editor->draft==dragBefore);
    // Even adjacent markers expose separate top/bottom tabs for hit testing.
    [editor waveFrame:editor->draft.start+1 end:YES remember:YES];
    SampleTrimHandle* endHandle=editor->handles[1];
    NSPoint top=NSMakePoint(handle.frame.origin.x+20,12),bottom=NSMakePoint(endHandle.frame.origin.x+20,192);
    assert([handle hitTest:top]==handle&&[endHandle hitTest:top]==nil);
    assert([endHandle hitTest:bottom]==endHandle&&[handle hitTest:bottom]==nil);
    // Draft editing has not touched the target instrument or its saved project.
    assert(tracker->engine.samples[0].edit==SampleEdit{}&&!tracker->engine.samples[0].original);[editor cancel:nil];assert(tracker->engine.samples[0].edit==SampleEdit{});
    // Applying the first chops turns on slices on keys; Apply also sets TUNE and FINE; a newly loaded sample starts unsliced.
    {TrackerView* t=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];t->engine.samples[9].pcm.assign(48000*2,.2f);t->selectedInstrument=9;
     assert(!t->engine.samples[9].sliceKeys);SampleEdit chopped;chopped.chops={12000,24000,36000};
     assert([t applySampleEdit:chopped slot:9 generation:t->sampleGenerations[9]]);assert(t->engine.samples[9].sliceKeys&&t->engine.samples[9].slices.size()==4&&t->sliceKeys.state==NSControlStateValueOn);
     t->sliceKeys.state=NSControlStateValueOff;[t sliceKeys:t->sliceKeys];assert(!t->engine.samples[9].sliceKeys);
     SampleEdit more=chopped;more.chops.push_back(40000);assert([t applySampleEdit:more slot:9 generation:t->sampleGenerations[9]]);assert(!t->engine.samples[9].sliceKeys); // only the first chops switch it on
     SampleEditor* e=[[SampleEditor alloc]initWithTarget:t];[e showSlot:9 sample:t->engine.samples[9] name:@"Test" uses:0 generation:t->sampleGenerations[9] parent:t.window tempo:120];
     e->tuneStepper.intValue=7;e->fineStepper.intValue=-20;[e tuningChanged:nil];assert(t->engine.samples[9].tune==0);   // nothing until Apply
     [e apply:nil];assert(t->engine.samples[9].tune==7&&t->engine.samples[9].fine==-20);
     assert(t->engine.samples[9].edit.chops.size()==4);
     // Loop BPM, Sync and Stretch: applied, the sample is stretched to the project's tempo and its slices follow.
     t->tempo.integerValue=60;[e showSlot:9 sample:t->engine.samples[9] name:@"Test" uses:0 generation:t->sampleGenerations[9] parent:t.window tempo:60];
     e->bpmField.stringValue=@"120";e->syncButton.state=NSControlStateValueOn;e->stretchButton.state=NSControlStateValueOn;[e apply:nil];
     const Sample& stretched=t->engine.samples[9];assert(stretched.bpm10==1200&&stretched.sync&&stretched.stretch&&stretched.stretched&&stretched.stretchedRatio==2);
     assert(stretched.slices.size()==5&&stretched.slices[1].start==24000);   // the chop at 12000 is at 24000 in the stretched audio
     // At its own tempo the length stays, but Pitch (+7, -20 cents from above) is still rendered, tempo unchanged.
     t->tempo.integerValue=120;[t tempo:t->tempo];{const Sample& own=t->engine.samples[9];assert(own.stretched&&own.stretchedRatio==1&&std::abs(own.stretchedSemitones-6.8)<1e-9&&own.stretched->size()==sampleSource(own).size());}
     [e close];[t shutdown];}
    [editor close];[tracker shutdown];puts("PASS: first chops turn on slices on keys, TUNE and FINE apply with Apply, sample editor handle focus, command nudging/zoom, non-crossing, mouse drag/undo, adjacent hit targets, numeric entry, trim/fade constraints, undo/redo/reset, reverse/normalise controls, zoom and cancelled drafts");
}return 0;}
