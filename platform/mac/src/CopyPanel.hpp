// The Copy sheet (Shift-Command-C): a track (all its note columns) or a whole pattern, to another
// pattern and track, or to a new pattern. The same rules as the handheld's Copy page.
-(BOOL)copyTracks:(TrackCopy)c {
    patterns[selectedPattern]=cells;
    const int n=int(patterns.size());const bool fresh=c.toPattern>=n;
    if(fresh){
        if(n>=MaxPatterns){[self message:@"This project already has 32 patterns."];return NO;}
        patterns.emplace_back();patternLengths.push_back(patternLengths[c.fromPattern]);c.toPattern=n;
        engine.push({Command::PatternLength,n,patternLengths[n]});
    }else{[self selectPattern:c.toPattern];[self rememberRows];[patternUndo setActionName:@"Copy"];}
    const int to=c.toPattern;
    if(!copyTracks(patterns,patternLengths,columnCounts,c,[&](int r,int t,int col){const Cell& x=patterns[to][r][t][col];Command e{Command::Edit,r,t,x.note,x.velocity,x.instrument,x.effect,x.value};e.pattern=to;e.column=col;engine.push(e);})){
        if(fresh){patterns.pop_back();patternLengths.pop_back();}return NO;}
    engine.push({Command::PatternLength,to,patternLengths[to]});
    cells=patterns[to];if(fresh)[self selectPattern:to];
    [self markChanged];[self syncControls];[self syncSong];
    NSString* what=c.fromTrack==AllTracks?[NSString stringWithFormat:@"Pattern %02d",c.fromPattern+1]:[NSString stringWithFormat:@"Track %02d of pattern %02d",c.fromTrack+1,c.fromPattern+1];
    NSString* where=c.toTrack==AllTracks?[NSString stringWithFormat:@"pattern %02d",to+1]:[NSString stringWithFormat:@"track %02d of pattern %02d",c.toTrack+1,to+1];
    [self message:[NSString stringWithFormat:@"%@ copied to %@%@",what,where,fresh?@". Add it to the song with Command-P.":@". Command-Z undoes it."]];
    return YES;
}
-(TrackCopy)copyChoice {
    TrackCopy c;c.fromPattern=(int)copyFromPattern.indexOfSelectedItem;c.fromTrack=(int)copyFromTrack.indexOfSelectedItem-1;
    c.toPattern=(int)copyToPattern.indexOfSelectedItem;c.toTrack=c.fromTrack==AllTracks?AllTracks:(int)copyToTrack.indexOfSelectedItem;
    return c;
}
-(void)updateCopy:(id)sender {
    patterns[selectedPattern]=cells;
    TrackCopy c=[self copyChoice];const int n=int(patterns.size());const bool fresh=c.toPattern>=n;
    copyToTrack.enabled=c.fromTrack!=AllTracks;
    if(c.fromTrack==AllTracks){[copyToTrack removeAllItems];[copyToTrack addItemWithTitle:@"All tracks"];}
    else if(copyToTrack.numberOfItems!=Tracks){[copyToTrack removeAllItems];for(int t=0;t<Tracks;t++)[copyToTrack addItemWithTitle:[NSString stringWithFormat:@"Track %02d",t+1]];[copyToTrack selectItemAtIndex:c.fromTrack];c.toTrack=c.fromTrack;}
    BOOL same=!fresh&&c.toPattern==c.fromPattern&&c.toTrack==c.fromTrack,replaces=!same&&copyOverwrites(patterns,c);
    NSString* what=c.fromTrack==AllTracks?[NSString stringWithFormat:@"Every track of pattern %02d, and its length (%d rows),",c.fromPattern+1,patternLengths[c.fromPattern]]:[NSString stringWithFormat:@"Track %02d of pattern %02d, with all its note columns,",c.fromTrack+1,c.fromPattern+1];
    NSString* where=fresh?[NSString stringWithFormat:@"a new pattern %02d",c.toPattern+1]:c.toTrack==AllTracks?[NSString stringWithFormat:@"pattern %02d",c.toPattern+1]:[NSString stringWithFormat:@"track %02d of pattern %02d",c.toTrack+1,c.toPattern+1];
    copySummary.stringValue=same?@"That’s the same place: choose where it goes.":[NSString stringWithFormat:@"%@ goes to %@.%@",what,where,replaces?@"\nWhat’s there now is replaced. Command-Z undoes it.":fresh?@"\nAdd the new pattern to the song with Command-P.":@""];
    copySummary.textColor=replaces?NSColor.systemOrangeColor:NSColor.labelColor;
    copyApply.enabled=!same;copyApply.title=replaces?@"Copy and replace":@"Copy";
}
-(void)cancelCopy:(id)sender {if(copyWindow.sheetParent)[copyWindow.sheetParent endSheet:copyWindow];[copyWindow orderOut:nil];[self.window makeFirstResponder:self];}
-(void)applyCopy:(id)sender {if(!copyApply.enabled)return;TrackCopy c=[self copyChoice];[self cancelCopy:nil];[self copyTracks:c];}
-(void)showCopy:(id)sender {
    if(self.window.attachedSheet)return;
    if(!copyWindow){
        copyWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,530,300) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];copyWindow.title=@"Copy";copyWindow.releasedWhenClosed=NO;copyWindow.trackerWindow=self.window;copyWindow.cancelTarget=self;copyWindow.cancelAction=@selector(cancelCopy:);copyWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        auto label=[&](NSString* title,NSRect frame){NSTextField* l=[NSTextField labelWithString:title];l.frame=frame;l.maximumNumberOfLines=3;l.lineBreakMode=NSLineBreakByWordWrapping;l.cell.wraps=YES;l.cell.scrollable=NO;[copyWindow.contentView addSubview:l];return l;};
        auto popup=[&](NSRect frame,NSString* name){NSPopUpButton* p=[[NSPopUpButton alloc]initWithFrame:frame pullsDown:NO];p.target=self;p.action=@selector(updateCopy:);[p setAccessibilityLabel:name];[copyWindow.contentView addSubview:p];return p;};
        label(@"Copy a track, with all its note columns, or a whole pattern to another place.",NSMakeRect(20,262,490,24));
        label(@"From",NSMakeRect(20,220,60,24));copyFromPattern=popup(NSMakeRect(85,216,200,30),@"Copy from pattern");copyFromTrack=popup(NSMakeRect(295,216,215,30),@"Copy from track");
        label(@"To",NSMakeRect(20,178,60,24));copyToPattern=popup(NSMakeRect(85,174,200,30),@"Copy to pattern");copyToTrack=popup(NSMakeRect(295,174,215,30),@"Copy to track");
        copySummary=label(@"",NSMakeRect(20,90,490,70));
        label(@"Tab / Shift-Tab: move · Return: Copy · Escape: Cancel",NSMakeRect(20,62,490,22));
        NSButton* cancel=[NSButton buttonWithTitle:@"Cancel" target:self action:@selector(cancelCopy:)];cancel.frame=NSMakeRect(215,20,120,32);cancel.bezelStyle=NSBezelStyleRounded;[copyWindow.contentView addSubview:cancel];
        copyApply=[NSButton buttonWithTitle:@"Copy" target:self action:@selector(applyCopy:)];copyApply.frame=NSMakeRect(345,20,165,32);copyApply.bezelStyle=NSBezelStyleRounded;copyApply.keyEquivalent=@"\r";[copyWindow.contentView addSubview:copyApply];
        copyWindow.effectControls=@[copyFromPattern,copyFromTrack,copyToPattern,copyToTrack,cancel,copyApply];
    }
    patterns[selectedPattern]=cells;
    [copyFromPattern removeAllItems];[copyToPattern removeAllItems];[copyFromTrack removeAllItems];[copyToTrack removeAllItems];
    for(int i=0;i<int(patterns.size());i++){NSString* t=[NSString stringWithFormat:@"%@ · %d rows",[self patternTitle:i],patternLengths[i]];[copyFromPattern addItemWithTitle:t];[copyToPattern addItemWithTitle:t];}
    if(patterns.size()<MaxPatterns)[copyToPattern addItemWithTitle:[NSString stringWithFormat:@"New pattern %02d",int(patterns.size())+1]];
    [copyFromTrack addItemWithTitle:@"All tracks"];for(int t=0;t<Tracks;t++)[copyFromTrack addItemWithTitle:[NSString stringWithFormat:@"Track %02d",t+1]];
    [copyFromPattern selectItemAtIndex:selectedPattern];[copyFromTrack selectItemAtIndex:0];[copyToPattern selectItemAtIndex:copyToPattern.numberOfItems-1];
    [self updateCopy:nil];[self.window beginSheet:copyWindow completionHandler:nil];[copyWindow makeFirstResponder:copyFromPattern];
}
