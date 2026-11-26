// Fill affects only FX and Value. Selection bounds are captured when the sheet opens.
-(BOOL)fillAutomation:(int)effect from:(int)from to:(int)to rowStart:(int)r0 rowEnd:(int)r1 trackStart:(int)t0 trackEnd:(int)t1 {
    if(!continuousEffect(effect)||from<0||from>100||to<0||to>100||r0<0||r1>=[self patternLength]||r1<r0||t0<0||t1>=Tracks||t1<t0)return NO;
    [patternUndo beginUndoGrouping];[self rememberRows];
    for(int r=r0;r<=r1;r++)for(int t=t0;t<=t1;t++){
        for(int col=0;col<columnCounts[t];col++){Cell& c=cells[r][t][col];c.effect=effect;c.value=rampValue(from,to,r-r0,r1-r0+1);}[self sendCell:r track:t];
    }
    [patternUndo setActionName:@"Fill From/To"];[patternUndo endUndoGrouping];
    numberEntry=nil;[self markChanged];[self syncControls];
    [self message:[NSString stringWithFormat:@"Filled rows %02d–%02d on tracks %02d–%02d. Notes preserved. Command-Z undoes the fill.",r0+1,r1+1,t0+1,t1+1]];return YES;
}
-(BOOL)readFillNumber:(NSTextField*)field value:(int*)value {
    NSString* s=[field.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    if(!s.length||s.length>3)return NO;
    for(NSUInteger i=0;i<s.length;i++)if([s characterAtIndex:i]<'0'||[s characterAtIndex:i]>'9')return NO;
    int n=s.intValue;if(n>100)return NO;*value=n;return YES;
}
-(int)fillEffect {return std::array<int,7>{LowPass,HighPass,DelaySend,Pan,Timbre,Colour,ReverbSend}[fillParameter.indexOfSelectedItem];}
-(void)updateFill:(id)sender {
    int from=0,to=0;BOOL valid=[self readFillNumber:fillFrom value:&from]&&[self readFillNumber:fillTo value:&to];fillApply.enabled=valid;
    if(!valid){fillSummary.stringValue=@"Enter whole numbers from 0 to 100 in both boxes.";return;}
    NSString* units=([self fillEffect]==LowPass||[self fillEffect]==HighPass)?[NSString stringWithFormat:@"%.0f Hz → %.0f Hz",cutoffHz(from),cutoffHz(to)]:[self fillEffect]==Pan?@"0 left · 50 centre · 100 right":[self fillEffect]==DelaySend?@"Delay send percentage":[self fillEffect]==ReverbSend?@"Reverb send percentage":@"Braids parameter (0–100); sample instruments ignore this command";
    fillSummary.stringValue=[NSString stringWithFormat:@"%@\n%@",fillRowStart==fillRowEnd?@"One row selected: uses the From value.":[NSString stringWithFormat:@"%d rows · %03d → %03d, evenly spaced from top to bottom",fillRowEnd-fillRowStart+1,from,to],units];
}
-(void)controlTextDidChange:(NSNotification*)notification {if(notification.object==fillFrom||notification.object==fillTo)[self updateFill:nil];}
-(void)cancelFill:(id)sender {if(fillWindow.sheetParent)[fillWindow.sheetParent endSheet:fillWindow];[fillWindow orderOut:nil];[self.window makeFirstResponder:self];}
-(void)applyFill:(id)sender {
    int from=0,to=0;if(![self readFillNumber:fillFrom value:&from]||![self readFillNumber:fillTo value:&to]){[self updateFill:nil];return;}
    [self fillAutomation:[self fillEffect] from:from to:to rowStart:fillRowStart rowEnd:fillRowEnd trackStart:fillTrackStart trackEnd:fillTrackEnd];[self cancelFill:nil];
}
-(void)showFill:(id)sender {
    if(self.window.attachedSheet)return;
    fillRowStart=anchorRow<0?selectedRow:std::min(anchorRow,selectedRow);fillRowEnd=anchorRow<0?selectedRow:std::max(anchorRow,selectedRow);
    fillTrackStart=anchorRow<0?selectedTrack:std::min([self trackForLane:anchorColumn/5],selectedTrack);fillTrackEnd=anchorRow<0?selectedTrack:std::max([self trackForLane:anchorColumn/5],selectedTrack);
    if(!fillWindow){
        fillWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,530,340) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];fillWindow.title=@"Fill From/To";fillWindow.releasedWhenClosed=NO;fillWindow.trackerWindow=self.window;fillWindow.cancelTarget=self;fillWindow.cancelAction=@selector(cancelFill:);fillWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        auto label=[&](NSString* title,NSRect frame){NSTextField* l=[NSTextField labelWithString:title];l.frame=frame;l.maximumNumberOfLines=3;l.lineBreakMode=NSLineBreakByWordWrapping;l.cell.wraps=YES;l.cell.scrollable=NO;[fillWindow.contentView addSubview:l];return l;};
        fillRange=label(@"",NSMakeRect(20,310,490,24));
        label(@"Parameter",NSMakeRect(20,275,110,24));fillParameter=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(135,271,375,30) pullsDown:NO];[fillParameter addItemsWithTitles:@[@"Low-pass cutoff — LPF",@"High-pass cutoff — HPF",@"Delay send — DLY",@"Pan — PAN",@"Timbre — TIM",@"Colour / Morph — COL",@"Reverb send — REV"]];fillParameter.target=self;fillParameter.action=@selector(updateFill:);[fillWindow.contentView addSubview:fillParameter];
        label(@"From",NSMakeRect(20,227,60,24));label(@"To",NSMakeRect(285,227,40,24));
        fillFrom=[[NSTextField alloc]initWithFrame:NSMakeRect(85,223,150,28)];fillTo=[[NSTextField alloc]initWithFrame:NSMakeRect(330,223,180,28)];
        for(NSTextField* f in @[fillFrom,fillTo]){f.delegate=self;f.target=self;f.action=@selector(applyFill:);[fillWindow.contentView addSubview:f];}
        [fillFrom setAccessibilityLabel:@"From value (0–100)"];[fillTo setAccessibilityLabel:@"To value (0–100)"];
        fillSummary=label(@"",NSMakeRect(20,157,490,50));
        label(@"Replaces FX + Value in ALL note columns of the selected tracks, including rows without notes. Notes, instruments and velocities stay unchanged.\nTab / Shift-Tab: move · Return: Fill · Escape: Cancel",NSMakeRect(20,69,490,76));
        NSButton* cancel=[NSButton buttonWithTitle:@"Cancel" target:self action:@selector(cancelFill:)];cancel.frame=NSMakeRect(235,20,120,32);cancel.bezelStyle=NSBezelStyleRounded;[fillWindow.contentView addSubview:cancel];
        fillApply=[NSButton buttonWithTitle:@"Fill selection" target:self action:@selector(applyFill:)];fillApply.frame=NSMakeRect(365,20,145,32);fillApply.bezelStyle=NSBezelStyleRounded;fillApply.keyEquivalent=@"\r";[fillWindow.contentView addSubview:fillApply];
        fillWindow.effectControls=@[fillParameter,fillFrom,fillTo,cancel,fillApply];
    }
    fillWindow.title=[NSString stringWithFormat:@"Fill rows %02d–%02d · tracks %02d–%02d",fillRowStart+1,fillRowEnd+1,fillTrackStart+1,fillTrackEnd+1];
    fillRange.stringValue=fillWindow.title;
    int effect=cells[selectedRow][selectedTrack][selectedNoteColumn].effect;if(!continuousEffect(effect))effect=LowPass;
    [fillParameter selectItemAtIndex:effect==LowPass?0:effect==HighPass?1:effect==DelaySend?2:effect==Pan?3:effect==Timbre?4:effect==ReverbSend?6:5];
    Cell a=cells[fillRowStart][fillTrackStart][0],b=cells[fillRowEnd][fillTrackStart][0];
    fillFrom.integerValue=a.effect==effect?a.value:20;fillTo.integerValue=b.effect==effect?b.value:80;
    [self updateFill:nil];[self.window beginSheet:fillWindow completionHandler:nil];[fillWindow makeFirstResponder:fillParameter];
}
