// TrackerView editing methods. Included inside its implementation.
-(void)sendCell:(int)row track:(int)track {
    for(int col=0;col<NoteColumns;col++){Cell c=cells[row][track][col];Command command{Command::Edit,row,track,c.note,c.velocity,c.instrument,c.effect,c.value};command.pattern=selectedPattern;command.column=col;engine.push(command);}
}
-(void)spacing:(id)sender {entrySpacing=(int)spacingMenu.indexOfSelectedItem;[self.window makeFirstResponder:self];[self syncControls];}
-(void)resetSelection {anchorRow=-1;anchorColumn=-1;numberEntry=nil;}
-(int)column {return [self laneForTrack:selectedTrack noteColumn:selectedNoteColumn]*5+selectedField;}
-(void)moveRow:(int)dr column:(int)dc extending:(BOOL)extend {
    if(extend&&anchorRow<0){anchorRow=selectedRow;anchorColumn=[self column];}
    if(!extend)[self resetSelection];
    int col=std::clamp([self column]+dc,0,[self totalColumns]*5-1);[self setCursorColumn:col];
    selectedRow=std::clamp(selectedRow+dr,0,[self patternLength]-1);numberEntry=nil;[self followStepInstrument];
}
-(int)fieldValue:(int)field cell:(Cell)c {
    switch(field){case 0:return c.note;case 1:return c.instrument;case 2:return c.velocity;case 3:return c.effect;default:return c.value;}
}
-(void)setField:(int)field value:(int)value cell:(Cell&)c {
    switch(field){
        case 0:c.note=std::clamp(value,-2,127);if(c.note>=0&&c.instrument<0)c.instrument=selectedInstrument;break;
        case 1:c.instrument=std::clamp(value,-1,Instruments-1);if(c.instrument<0&&c.note>=0)c.note=-1;break;
        case 2:c.velocity=std::clamp(value,1,127);break;
        case 3:c.effect=std::clamp(value,0,LastEffect);
        c.value=c.effect==MotionFx||c.effect==ShapeFx?1:c.effect==Pan||c.effect==DelaySend||c.effect==ReverbSend||c.effect==Timbre||c.effect==Colour?50:c.effect==Chance?100:c.effect==LowPass?70:c.effect==HighPass?30:c.effect==Pitch?PitchCentre:0;break;
        case 4:c.value=std::clamp(value,0,effectMaxValue(c.effect));break;
    }
}
-(void)copy:(id)sender {
    int r0=anchorRow<0?selectedRow:std::min(anchorRow,selectedRow),r1=anchorRow<0?selectedRow:std::max(anchorRow,selectedRow);
    int c0=anchorRow<0?[self column]:std::min(anchorColumn,[self column]),c1=anchorRow<0?[self column]:std::max(anchorColumn,[self column]);
    NSMutableArray* rows=[NSMutableArray array];NSMutableString* plain=[NSMutableString string];
    for(int r=r0;r<=r1;r++){NSMutableArray* values=[NSMutableArray array];for(int col=c0;col<=c1;col++){int v=[self fieldValue:col%5 cell:[self cellAtRow:r lane:col/5]];[values addObject:@(v)];[plain appendFormat:@"%@%d",col>c0?@"\t":@"",v];}[rows addObject:values];[plain appendString:@"\n"];}
    blockClipboard=rows;clipboardColumn=c0%5;
    if(!testMode){NSPasteboard* pb=NSPasteboard.generalPasteboard;[pb clearContents];NSData* data=[NSJSONSerialization dataWithJSONObject:@{@"field":@(clipboardColumn),@"rows":rows} options:0 error:nil];[pb setData:data forType:@"local.trackermac.pattern-block"];[pb setString:plain forType:NSPasteboardTypeString];}
    [self message:[NSString stringWithFormat:@"Copied %d rows × %d fields. Paste into the same starting field.",r1-r0+1,c1-c0+1]];
}
-(void)paste:(id)sender {
    if(!testMode){NSData* data=[NSPasteboard.generalPasteboard dataForType:@"local.trackermac.pattern-block"];id p=data?[NSJSONSerialization JSONObjectWithData:data options:0 error:nil]:nil;
        if(![p isKindOfClass:NSDictionary.class]||!projectInteger(p[@"field"],0,4)||![p[@"rows"]isKindOfClass:NSArray.class]){[self message:@"Copy a tracker selection first."];return;}
        NSArray* rows=p[@"rows"];if(!rows.count||rows.count>Rows)return;NSUInteger width=0;
        for(id row in rows){if(![row isKindOfClass:NSArray.class]||![row count]||[row count]>Tracks*NoteColumns*5)return;if(width&&[row count]!=width)return;width=[row count];for(id v in row)if(!projectInteger(v,-2,127))return;}
        blockClipboard=rows;clipboardColumn=[p[@"field"]intValue];
    }
    if(!blockClipboard.count)return;
    if(selectedField!=clipboardColumn){[self message:@"Move to the same field you copied from, then paste (Note, Instrument, Velocity, Effect or Value)."];return;}
    [self rememberRows];int start=[self column];
    for(NSUInteger r=0;r<blockClipboard.count&&selectedRow+(int)r<[self patternLength];r++){
        NSArray* values=blockClipboard[r];for(NSUInteger col=0;col<values.count&&start+(int)col<[self totalColumns]*5;col++){int dest=start+(int)col;[self setField:dest%5 value:[values[col]intValue] cell:[self cellAtRow:selectedRow+(int)r lane:dest/5]];}
        for(int t=[self trackForLane:start/5];t<=[self trackForLane:std::min([self totalColumns]-1,(start+(int)values.count-1)/5)];t++)[self sendCell:selectedRow+(int)r track:t];
    }
    [self resetSelection];[self markChanged];[self syncControls];[self message:@"Block pasted. Command-Z undoes it."];
}
-(void)deleteSelection:(id)sender {
    int r0=anchorRow<0?selectedRow:std::min(anchorRow,selectedRow),r1=anchorRow<0?selectedRow:std::max(anchorRow,selectedRow);
    int c0=anchorRow<0?[self column]:std::min(anchorColumn,[self column]),c1=anchorRow<0?[self column]:std::max(anchorColumn,[self column]);
    [self rememberRows];for(int r=r0;r<=r1;r++){for(int col=c0;col<=c1;col++){int f=col%5;[self setField:f value:f<2?-1:f==2?100:0 cell:[self cellAtRow:r lane:col/5]];}for(int t=[self trackForLane:c0/5];t<=[self trackForLane:c1/5];t++)[self sendCell:r track:t];}
    numberEntry=nil;[self markChanged];[self syncControls];
}
-(void)cut:(id)sender {[self copy:sender];[self deleteSelection:sender];}
-(void)selectAll:(id)sender {anchorRow=0;anchorColumn=[self laneForTrack:selectedTrack noteColumn:0]*5;selectedNoteColumn=columnCounts[selectedTrack]-1;selectedRow=[self patternLength]-1;selectedField=4;numberEntry=nil;[self syncControls];}
-(void)duplicate:(id)sender {
    int r0=anchorRow<0?selectedRow:std::min(anchorRow,selectedRow),r1=anchorRow<0?selectedRow:std::max(anchorRow,selectedRow);
    int col=anchorRow<0?[self column]:std::min(anchorColumn,[self column]);
    if(r1==[self patternLength]-1){[self message:@"No room below this selection. Copy and paste elsewhere instead."];return;}
    [self copy:nil];selectedRow=r1+1;[self setCursorColumn:col];[self paste:nil];
    [self message:[NSString stringWithFormat:@"Duplicated %d rows below the selection%@.",std::min(r1-r0+1,[self patternLength]-r1-1),r1-r0+1>[self patternLength]-r1-1?@" (trimmed at pattern end)":@""]];
}
-(void)adjust:(int)delta {
    int r0=anchorRow<0?selectedRow:std::min(anchorRow,selectedRow),r1=anchorRow<0?selectedRow:std::max(anchorRow,selectedRow);
    int c0=anchorRow<0?[self column]:std::min(anchorColumn,[self column]),c1=anchorRow<0?[self column]:std::max(anchorColumn,[self column]);
    [self rememberRows];for(int r=r0;r<=r1;r++){for(int col=c0;col<=c1;col++){
        int f=col%5;Cell& c=[self cellAtRow:r lane:col/5];int old=[self fieldValue:f cell:c];
        // With a block, adjust only the cursor's field type (e.g. transpose notes).
        if(f!=selectedField||(f==0&&old<0)||(f==1&&old<0))continue;
        int minimum=f==0||f==1?0:f==2?1:0;
        [self setField:f value:std::max(minimum,old+delta) cell:c];
    }for(int t=[self trackForLane:c0/5];t<=[self trackForLane:c1/5];t++)[self sendCell:r track:t];}
    numberEntry=nil;[self markChanged];[self followStepInstrument];
}
-(void)enterNumber:(NSString*)digit {
    NSTimeInterval now=NSDate.timeIntervalSinceReferenceDate;
    // K: type the semitones (00-24); minus flips the direction.
    Cell& pitched=cells[selectedRow][selectedTrack][selectedNoteColumn];
    if(selectedField==4&&pitched.effect==Pitch){
        if(!numberEntry||now-numberTime>1.5||numberEntry.length>=2)numberEntry=@"";
        numberEntry=[numberEntry stringByAppendingString:digit];numberTime=now;int amount=numberEntry.intValue;
        if(amount>PitchCentre){numberEntry=digit;amount=digit.intValue;}
        [self rememberRows];pitched.value=pitched.value<PitchCentre?PitchCentre-amount:PitchCentre+amount;
        [self sendCell:selectedRow track:selectedTrack];[self markChanged];[self syncControls];return;
    }
    int digits=selectedField==1?2:3;
    if(!numberEntry||now-numberTime>1.5||numberEntry.length>=(NSUInteger)digits)numberEntry=@"";
    numberEntry=[numberEntry stringByAppendingString:digit];numberTime=now;int value=numberEntry.intValue;
    int stepEffect=cells[selectedRow][selectedTrack][selectedNoteColumn].effect;int maxValue=selectedField==1?48:selectedField==2?127:effectMaxValue(stepEffect);
    if(value>maxValue){numberEntry=digit;value=digit.intValue;}
    // Permit a leading zero without clearing an instrument or making velocity zero.
    if(value==0&&(selectedField==1||selectedField==2))return;
    [self rememberRows];[self setField:selectedField value:selectedField==1?value-1:value cell:cells[selectedRow][selectedTrack][selectedNoteColumn]];
    [self sendCell:selectedRow track:selectedTrack];[self markChanged];[self followStepInstrument];
}
-(void)keyboardHelp:(id)sender {
    NSAlert* help=[NSAlert new];help.messageText=@"Make music from your Mac keyboard";
    help.informativeText=@"Arrows: move between rows and fields\nTab / Shift-Tab: next / previous note column\nControl-Tab / Control-Shift-Tab: next / previous track\nCommand-] / [: add / remove a note column (up to four)\nChords: set entry spacing to 0, enter notes across columns with Tab\nCommand-Option-Left / Right: change pattern\nCommand-Shift-L: pattern length (1–32 rows)\nCommand-P: song order · Command-Shift-Space: play song\nCommand-Shift-B: show / hide instrument bank\nShift-arrows: extend a block selection\nCommand-A: select all fields in this track\nCommand-C / X / V: copy / cut / paste fields\nCommand-D: duplicate below · Command-F: Fill From/To\nCommand-Z / Shift-Command-Z: undo / redo\nOption-Left / Right: adjust by 1\nOption-Up / Down: adjust by 10 (notes: octave)\nReturn: toggle writing notes · Space: play / stop\nShift-Space: play from the cursor · Escape: panic / deselect\nNote field: A W S E D F… play notes; Z / X change octave\nPeriod (.): write note-off · Delete: clear selected fields\nInstrument / velocity / value: type decimal numbers\nEffect: P pan, O offset, C chance, L low-pass, H high-pass, D delay, T timbre, B colour, K pitch, R reverb, Q chord, A acid (BSS and 03)\nCommand-K: pitch this step (K), then type the semitones; minus for down\n[ / ]: decrease / increase entry spacing (0–16)\nShift-Command-E: sample editor\nSample editor chops: Command-K drops a marker while Command-P plays · Command-Left/Right nudges it · Command-[ / ] selects one · Command-8 splits into 8 · Shift-Command-8 splits into 16\nCommand-B: sample library · Command-E: effects · Shift-Command-S: Braids synth · Command-G: swing · Shift-Command-M: mixer · ? : help\n\nPAN / LPF / HPF / DLY / REV / TIM / COL also change the sound already playing in that note column on rows without notes. New notes start from instrument defaults unless their row overrides them. PAN: 0 left, 50 centre, 100 right. OFF: sample start %. CHN: probability %. LPF/HPF: cutoff 0–100 (30 Hz–18 kHz). DLY: delay send %. REV: reverb send %. CHD (Q): the note plays a chord in its note column, the value picks the shape: 00 major, 01 minor, 02 7th, 03 major 7th, 04 minor 7th, 05 sus2, 06 sus4, 07 dim, 08 aug, 09 6th, 10 minor 6th, 11 add9, 12 minor 9th, 13 minor 11th, 14 power, 15 root-5th-octave, 16 octave. ACD (A), for BSS and 03 only: 00 ACC accent, 01 SLD slide from the note before without a new attack, 02 BTH both. TIM/COL: a synth's timbre/colour (0–100; on BSS and 03, cutoff and envelope depth), ignored by samples. PIT: this step up or down by 00–24 semitones. Slices: tick Slices on keys and notes choose them, C-4 = #01, C#4 = #02; with no chops, #01 is the whole sample. Instrument defaults and delay timing are in Effects.\nBlock adjustments affect the cursor’s field type. Paste starts at the cursor and stops at the pattern edge.";
    [help addButtonWithTitle:@"Got it"];[help beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r){[self.window makeFirstResponder:self];}];
}
-(int)keyNote:(NSString*)key {NSRange r=[@"awsedftgyhujkolp;" rangeOfString:key];return key.length==1&&r.location!=NSNotFound?octave*12+12+(int)r.location:-1;}
-(void)keyDown:(NSEvent*)event {
    NSString* k=event.charactersIgnoringModifiers.lowercaseString;BOOL shift=event.modifierFlags&NSEventModifierFlagShift;
    if(event.modifierFlags&NSEventModifierFlagCommand){
        if([k isEqual:@" "]&&shift){[self playSong:nil];return;}
        if(event.modifierFlags&NSEventModifierFlagOption&&(event.keyCode==123||event.keyCode==124)){[self selectPattern:std::clamp(selectedPattern+(event.keyCode==124?1:-1),0,(int)patterns.size()-1)];return;}
        if([k isEqual:@"]"]){[self addColumn:nil];return;}if([k isEqual:@"["]){[self removeColumn:nil];return;}
        if([k isEqual:@"k"]&&!shift){[self choosePitch:nil];return;}
        if([k isEqual:@"l"]&&shift){[self focusPatternLength:nil];return;}
        if([k isEqual:@"e"]&&shift){[self showSampleEditor:nil];return;}
        if([k isEqual:@"b"]&&shift){[self toggleBank:nil];return;}
        if([k isEqual:@"p"]){[self showSong:nil];return;}
        if([k isEqual:@"m"]&&shift)[self showMixer:nil];else if([k isEqual:@"s"]&&shift)[self showSynth:nil];else if([k isEqual:@"s"])[self save:nil];else if([k isEqual:@"o"])[self open:nil];else if([k isEqual:@"b"])[self browse:nil];else if([k isEqual:@"e"])[self showEffects:nil];else if([k isEqual:@"f"])[self showFill:nil];else if([k isEqual:@"g"])[self focusSwing:nil];
        else if([k isEqual:@"z"]){if(shift)[patternUndo redo];else [patternUndo undo];}
        else if([k isEqual:@"c"])[self copy:nil];else if([k isEqual:@"x"])[self cut:nil];else if([k isEqual:@"v"])[self paste:nil];else if([k isEqual:@"a"])[self selectAll:nil];else if([k isEqual:@"d"])[self duplicate:nil];else [super keyDown:event];return;
    }
    if(event.keyCode>=123&&event.keyCode<=126){
        if(event.modifierFlags&NSEventModifierFlagOption){int amount=event.keyCode==123?-1:event.keyCode==124?1:(selectedField==0?12:10)*(event.keyCode==126?1:-1);[self adjust:amount];}
        else [self moveRow:event.keyCode==125?1:event.keyCode==126?-1:0 column:event.keyCode==123?-1:event.keyCode==124?1:0 extending:shift];return;
    }
    if(event.keyCode==48){if(event.modifierFlags&NSEventModifierFlagControl){selectedTrack=std::clamp(selectedTrack+(shift?-1:1),0,Tracks-1);selectedNoteColumn=0;[self resetSelection];[self followStepInstrument];}else [self moveRow:0 column:shift?-5:5 extending:NO];return;}
    if(event.keyCode==51||event.keyCode==117){[self deleteSelection:nil];return;}
    if(event.isARepeat)return;
    if(event.keyCode==53){[self panic:nil];[self resetSelection];[self syncControls];return;}
    if(event.keyCode==36){[self record:nil];[self syncControls];return;}
    if([k isEqual:@" "]){if(shift){songPlayback=false;engine.push({Command::Play,selectedRow,selectedPattern});}else if(engine.playing)[self stop:nil];else if(songPlayback)[self playSong:nil];else [self play:nil];return;}
    if([event.characters isEqual:@"?"]){[self keyboardHelp:nil];return;}
    if([k isEqual:@"["]||[k isEqual:@"]"]){entrySpacing=std::clamp(entrySpacing+([k isEqual:@"]"]?1:-1),0,16);[spacingMenu selectItemAtIndex:entrySpacing];[self syncControls];return;}
    if([k isEqual:@"z"]||[k isEqual:@"x"]){octave=std::clamp(octave+([k isEqual:@"x"]?1:-1),0,8);[self syncControls];return;}
    if(selectedField==4&&cells[selectedRow][selectedTrack][selectedNoteColumn].effect==Pitch&&[k isEqual:@"-"]){
        [self rememberRows];Cell& c=cells[selectedRow][selectedTrack][selectedNoteColumn];c.value=2*PitchCentre-c.value;[self sendCell:selectedRow track:selectedTrack];[self markChanged];numberEntry=nil;[self syncControls];return;
    }
    if(selectedField==0){
        if([k isEqual:@"."]){[self noteOffStep:nil];selectedRow=(selectedRow+entrySpacing)%[self patternLength];[self resetSelection];}
        else{int n=[self keyNote:k];if(n>=0&&n<=127){heldKeys[event.keyCode]=n;[self note:n velocity:100];}}
    }else if(selectedField==3){int fx=[k isEqual:@"p"]?Pan:[k isEqual:@"o"]?Offset:[k isEqual:@"c"]?Chance:[k isEqual:@"l"]?LowPass:[k isEqual:@"h"]?HighPass:[k isEqual:@"d"]?DelaySend:[k isEqual:@"t"]?Timbre:[k isEqual:@"b"]?Colour:[k isEqual:@"k"]?Pitch:[k isEqual:@"r"]?ReverbSend:[k isEqual:@"q"]?Chord:[k isEqual:@"a"]?Acid:[k isEqual:@"m"]?MotionFx:[k isEqual:@"s"]?ShapeFx:-1;
        if(fx>=0){[self rememberRows];[self setField:3 value:fx cell:cells[selectedRow][selectedTrack][selectedNoteColumn]];[self sendCell:selectedRow track:selectedTrack];[self markChanged];numberEntry=nil;}}
    else if(k.length==1&&[k characterAtIndex:0]>='0'&&[k characterAtIndex:0]<='9')[self enterNumber:k];
    [self syncControls];
}
// Command-K: pitch this step (K) and go to its value.
-(void)choosePitch:(id)sender {
    [self rememberRows];Cell& c=cells[selectedRow][selectedTrack][selectedNoteColumn];if(c.effect!=Pitch){c.effect=Pitch;c.value=PitchCentre;}selectedField=4;[self sendCell:selectedRow track:selectedTrack];[self markChanged];[self resetSelection];[self syncControls];
    [self message:@"Pitch on this step: type the semitones (00–24), minus for down, or Option-Left/Right to nudge. K in the effect field also selects it."];
}
-(void)keyUp:(NSEvent*)event{auto key=heldKeys.find(event.keyCode);if(key!=heldKeys.end()){engine.push({Command::Off,0,key->second});heldKeys.erase(key);}}
