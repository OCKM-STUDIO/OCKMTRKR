-(int)patternLength {return patternLengths[selectedPattern];}
-(void)focusPatternLength:(id)sender {[self.window makeKeyAndOrderFront:nil];[self chooseTab:TabProject];projOnStrip=NO;projLevel=1;projPatRow=PRLength;[projectScreen setNeedsDisplay:YES];[self message:@"Pattern length: ⌥← → by a step, ⌥↑↓ by a bar"];}   // on Project, as on the handheld
-(void)setPatternLength:(int)length {
    length=std::clamp(length,1,Rows);if(length==[self patternLength])return;
    [self rememberRows];patternLengths[selectedPattern]=length;engine.push({Command::PatternLength,selectedPattern,length});selectedRow=std::min(selectedRow,length-1);[self resetSelection];[self markChanged];[self syncControls];
    [self message:[NSString stringWithFormat:@"Pattern %02d: %d rows. Later rows are kept; extend the length to bring them back. Command-Z undoes this.",selectedPattern+1,length]];
}
-(void)patternLengthChanged:(id)sender {[self setPatternLength:(int)patternLengthMenu.indexOfSelectedItem+1];[self.window makeFirstResponder:self];}
// PatternData bank and song order. Repeated entries reference the same pattern.
-(void)selectPattern:(int)index {
    if(index<0||index>=int(patterns.size()))return;
    patterns[selectedPattern]=cells;selectedPattern=index;cells=patterns[index];[self resetSelection];[self syncControls];
}
-(void)choosePattern:(id)sender {[self selectPattern:(int)patternMenu.indexOfSelectedItem];[self.window makeFirstResponder:self];}
-(void)newPattern:(id)sender {
    if(patterns.size()>=MaxPatterns){[self message:@"This project already has 32 patterns."];return;}
    patterns[selectedPattern]=cells;patterns.emplace_back();patternLengths.push_back(newPatternLength);[self appendMotionRow:-1];engine.push({Command::PatternLength,(int)patterns.size()-1,newPatternLength});[self selectPattern:(int)patterns.size()-1];[self markChanged];[self.window makeFirstResponder:self];[self message:@"Empty pattern created. Add it to the song with Command-P."];
}
-(void)duplicatePattern:(id)sender {
    if(patterns.size()>=MaxPatterns){[self message:@"This project already has 32 patterns."];return;}
    patterns[selectedPattern]=cells;int source=selectedPattern;PatternData copy=cells;patterns.push_back(copy);patternLengths.push_back(patternLengths[source]);[self appendMotionRow:source];engine.push({Command::CopyPattern,source,(int)patterns.size()-1});[self selectPattern:(int)patterns.size()-1];[self markChanged];[self.window makeFirstResponder:self];[self message:@"Independent pattern copy created. Add it to the song with Command-P."];
}
-(void)addColumn:(id)sender {
    if(columnCounts[selectedTrack]==NoteColumns){[self message:@"Each track supports up to four note columns."];return;}
    selectedNoteColumn=columnCounts[selectedTrack]++;selectedField=0;[self resetSelection];[self markChanged];[self syncControls];[self.window makeFirstResponder:self];[self message:@"Note column added. Set spacing to 0, enter a note, then Tab across to build a chord."];
}
-(void)removeColumn:(id)sender {
    int col=columnCounts[selectedTrack]-1;if(col==0)return;
    patterns[selectedPattern]=cells;
    for(const auto& pattern:patterns)for(const auto& row:pattern){const auto& c=row[selectedTrack][col];if(c.note!=-1||c.instrument!=-1||c.effect!=0){[self message:@"The last column contains notes or effects in a pattern. Clear that column first; removing it will not erase your music."];return;}}
    columnCounts[selectedTrack]--;selectedNoteColumn=std::min(selectedNoteColumn,col-1);[self resetSelection];[self markChanged];[self followStepInstrument];[self.window makeFirstResponder:self];[self message:@"Empty note column removed."];
}
-(int)usesOfInstrument:(int)instrument {
    int count=0;for(int p=0;p<int(patterns.size());p++)for(const auto& row:(p==selectedPattern?cells:patterns[p]))for(const auto& track:row)for(auto c:track)if(c.note>=0&&c.instrument==instrument)count++;return count;
}
-(void)sendSong {for(int i=0;i<(int)songOrder.count;i++)engine.push({Command::SongEntry,i,[songOrder[i]intValue]});engine.push({Command::SongLength,(int)songOrder.count});}
-(void)syncSong {
    [patternLengthMenu selectItemAtIndex:[self patternLength]-1];[patternMenu removeAllItems];[songPatternMenu removeAllItems];
    for(int i=0;i<int(patterns.size());i++){NSString* title=[self patternTitle:i];[patternMenu addItemWithTitle:title];[songPatternMenu addItemWithTitle:[NSString stringWithFormat:@"%@ · %d rows",title,patternLengths[i]]];}
    [patternMenu selectItemAtIndex:selectedPattern];[songPatternMenu selectItemAtIndex:selectedPattern];
    NSInteger selected=songTable.selectedRow;[songTable reloadData];if(selected>=0&&selected<(NSInteger)songOrder.count)[songTable selectRowIndexes:[NSIndexSet indexSetWithIndex:selected] byExtendingSelection:NO];[self refreshSongStatus];
}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table{return table==soundList?[self soundRowCount]:table==instrumentTable?Instruments:table==patternsTable||table==tracksTable?[self projectRows:table]:(NSInteger)songOrder.count;}
-(id)tableView:(NSTableView*)table objectValueForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    if(table==soundList)return [self soundRowValue:row];
    if(table==instrumentTable)return [self instrumentListTitle:(int)row];
    if(table==patternsTable||table==tracksTable)return [self projectValue:table column:column.identifier row:(int)row];
    if([column.identifier isEqual:@"length"])return @(patternLengths[[songOrder[row]intValue]]);
    return [column.identifier isEqual:@"position"]?[NSString stringWithFormat:@"%02ld",row+1]:[self patternTitle:[songOrder[row]intValue]];
}
-(void)editSongPattern:(id)sender {NSInteger row=songTable.selectedRow;if(row<0)return;[self selectPattern:[songOrder[row]intValue]];[self showTab:TabPattern];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self];}
-(void)appendSong:(id)sender {
    if(songOrder.count>=MaxSong){songStatus.stringValue=@"The song can contain up to 128 entries.";return;}
    NSInteger row=songTable.selectedRow;NSUInteger insertion=row<0?songOrder.count:row+1;[songOrder insertObject:@(songPatternMenu.indexOfSelectedItem) atIndex:insertion];[self sendSong];[self markChanged];[self syncSong];[songTable selectRowIndexes:[NSIndexSet indexSetWithIndex:insertion] byExtendingSelection:NO];[songTable scrollRowToVisible:insertion];
}
-(void)removeSong:(id)sender {
    NSInteger row=songTable.selectedRow;if(row<0||songOrder.count==1)return;[songOrder removeObjectAtIndex:row];[self sendSong];[self markChanged];[self syncSong];[songTable selectRowIndexes:[NSIndexSet indexSetWithIndex:std::min(row,(NSInteger)songOrder.count-1)] byExtendingSelection:NO];
}
-(void)moveSong:(NSButton*)sender {
    NSInteger row=songTable.selectedRow,next=row+sender.tag;if(row<0||next<0||next>=(NSInteger)songOrder.count)return;[songOrder exchangeObjectAtIndex:row withObjectAtIndex:next];[self sendSong];[self markChanged];[self syncSong];[songTable selectRowIndexes:[NSIndexSet indexSetWithIndex:next] byExtendingSelection:NO];
}
-(void)playSong:(id)sender {songPlayback=true;int position=std::max(0,(int)songTable.selectedRow);engine.push({Command::PlaySong,0,position});[self message:@"Playing the song order. It loops at the end; Space stops. Command-Shift-Space starts the song."];}
-(void)refreshSongStatus {
    if(!songWindow)return;
    songStatus.stringValue=engine.playing&&engine.songPosition>=0?[NSString stringWithFormat:@"Playing entry %02d · Pattern %02d · row %02d",engine.songPosition.load()+1,engine.playingPattern.load()+1,engine.row.load()+1]:[NSString stringWithFormat:@"%lu %@ · repeats share their pattern · loops at end",songOrder.count,songOrder.count==1?@"entry":@"entries"];
}
-(void)newLengthChanged:(id)sender {newPatternLength=(int)newLengthMenu.indexOfSelectedItem+1;[projectNewLength selectItemAtIndex:newPatternLength-1];[self markChanged];[self message:[NSString stringWithFormat:@"New patterns start at %d rows.",newPatternLength]];}
-(void)showSong:(id)sender {
    if(!songWindow){
        // The Song area: only the order the patterns play in. The patterns themselves (names,
        // lengths, new ones) are on Project. The list takes the height; its buttons sit under it.
        const CGFloat height=tabHost.bounds.size.height,width=std::max(1000.,tabHost.bounds.size.width);
        songWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,width,height) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];songWindow.title=@"Song";songWindow.releasedWhenClosed=NO;songWindow.trackerWindow=self.window;songWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        NSView* v=songWindow.contentView;
        auto label=[&](NSString* title,NSRect frame){NSTextField* l=[NSTextField labelWithString:title];l.frame=frame;l.textColor=ink();[v addSubview:l];return l;};
        NSTextField* head=label(@"SONG",NSMakeRect(20,height-27,60,18));head.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightBold];head.textColor=accent();head.autoresizingMask=NSViewMinYMargin;
        NSTextField* about=label(@"The order the patterns play in. Add a pattern again to repeat it; Duplicate on Project makes a variation.",NSMakeRect(80,height-28,700,18));about.textColor=NSColor.secondaryLabelColor;about.font=[NSFont systemFontOfSize:12];about.autoresizingMask=NSViewMinYMargin;
        newLengthMenu=[[NSPopUpButton alloc]initWithFrame:NSZeroRect pullsDown:NO];   // set on Project; kept for the shared sync
        for(int i=1;i<=Rows;i++)[newLengthMenu addItemWithTitle:[NSString stringWithFormat:@"%d",i]];newLengthMenu.target=self;newLengthMenu.action=@selector(newLengthChanged:);
        NSScrollView* scroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(20,112,460,height-150)];scroll.hasVerticalScroller=YES;scroll.autoresizingMask=NSViewHeightSizable;
        songTable=[[SongTable alloc]initWithFrame:scroll.bounds];[(SongTable*)songTable setTracker:self];songTable.rowHeight=22;songTable.allowsEmptySelection=NO;songTable.dataSource=self;songTable.delegate=self;songTable.target=self;songTable.doubleAction=@selector(editSongPattern:);[songTable setAccessibilityLabel:@"Song order"];
        for(NSString* key in @[@"position",@"pattern",@"length"]){NSTableColumn* col=[[NSTableColumn alloc]initWithIdentifier:key];col.title=[key isEqual:@"position"]?@"#":[key isEqual:@"length"]?@"Rows":@"Pattern";col.width=[key isEqual:@"position"]?40:[key isEqual:@"length"]?50:330;[songTable addTableColumn:col];}
        scroll.documentView=songTable;[v addSubview:scroll];
        auto button=[&](NSString* title,CGFloat x,CGFloat y,CGFloat w,SEL action){NSButton* b=[NSButton buttonWithTitle:title target:self action:action];b.frame=NSMakeRect(x,y,w,32);b.bezelStyle=NSBezelStyleRounded;[v addSubview:b];return b;};
        songPatternMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(18,74,214,30) pullsDown:NO];[songPatternMenu setAccessibilityLabel:@"Pattern to add"];[v addSubview:songPatternMenu];
        NSButton* add=button(@"Add",236,73,70,@selector(appendSong:));add.toolTip=@"Adds the pattern after the selected entry.";
        NSButton* remove=button(@"Remove",310,73,82,@selector(removeSong:));
        NSButton* up=button(@"↑",396,73,40,@selector(moveSong:));up.tag=-1;[up setAccessibilityLabel:@"Move up"];
        NSButton* down=button(@"↓",440,73,40,@selector(moveSong:));down.tag=1;[down setAccessibilityLabel:@"Move down"];
        NSButton* play=button(@"▶ Play from here",18,38,150,@selector(playSong:));
        NSButton* stop=button(@"■ Stop",172,38,80,@selector(stop:));
        NSButton* edit=button(@"Edit pattern",256,38,224,@selector(editSongPattern:));
        songStatus=label(@"",NSMakeRect(20,10,460,20));songStatus.textColor=NSColor.secondaryLabelColor;songStatus.font=[NSFont systemFontOfSize:12];
        NSTextField* keys=[NSTextField wrappingLabelWithString:@"↑ ↓ choose an entry · Return or double-click: edit its pattern · Space: play / stop\n⌘⇧Space: play the song · ⌘⌥← →: change the entry's pattern · Escape: Pattern"];
        keys.frame=NSMakeRect(500,74,480,34);keys.textColor=NSColor.secondaryLabelColor;keys.font=[NSFont systemFontOfSize:11];[v addSubview:keys];
        songWindow.effectControls=@[songTable,songPatternMenu,add,remove,up,down,play,stop,edit];
    }
    [newLengthMenu selectItemAtIndex:newPatternLength-1];[self syncSong];if(songTable.selectedRow<0)[songTable selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];[self adoptTab:TabSong from:songWindow];
    // The handheld's Song screen, drawn, in front of the old panel (which goes in the last step).
    if(!songScreen){songScreen=[[InstrumentScreen alloc]initWithFrame:tabHost.bounds];songScreen.tracker=self;songScreen.area=TabSong;songScreen.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[songScreen setAccessibilityLabel:@"Song"];[tabHost addSubview:songScreen];tabViews[@(TabSong)]=songScreen;}
    songRow=std::max(0,(int)songTable.selectedRow);[self showTab:TabSong];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:songScreen];
}
