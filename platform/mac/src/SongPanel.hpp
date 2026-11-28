-(int)patternLength {return patternLengths[selectedPattern];}
-(void)focusPatternLength:(id)sender {[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:patternLengthMenu];}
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
-(NSInteger)numberOfRowsInTableView:(NSTableView*)table{return table==instrumentTable?Instruments:table==patternsTable||table==tracksTable?[self projectRows:table]:(NSInteger)songOrder.count;}
-(id)tableView:(NSTableView*)table objectValueForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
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
        songWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,540,550) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];songWindow.title=@"Patterns & Song";songWindow.releasedWhenClosed=NO;songWindow.trackerWindow=self.window;songWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        auto label=[&](NSString* title,NSRect frame){NSTextField* v=[NSTextField labelWithString:title];v.frame=frame;v.maximumNumberOfLines=3;v.lineBreakMode=NSLineBreakByWordWrapping;v.cell.wraps=YES;v.cell.scrollable=NO;[songWindow.contentView addSubview:v];return v;};
        label(@"Add patterns in playback order. Each plays for its chosen length. Add a pattern again to repeat it; Copy makes a separate variation.",NSMakeRect(20,447,500,48));
        label(@"New patterns start at",NSMakeRect(20,510,150,24));newLengthMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(175,505,345,30) pullsDown:NO];
        for(int i=1;i<=Rows;i++)[newLengthMenu addItemWithTitle:[NSString stringWithFormat:@"%d %@%@",i,i==1?@"row":@"rows",i%16==0?[NSString stringWithFormat:@" · %d %@",i/16,i==16?@"bar":@"bars"]:@""]];
        newLengthMenu.target=self;newLengthMenu.action=@selector(newLengthChanged:);[newLengthMenu setAccessibilityLabel:@"Length new patterns start at"];[songWindow.contentView addSubview:newLengthMenu];
        NSScrollView* scroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(20,125,300,310)];scroll.hasVerticalScroller=YES;songTable=[[SongTable alloc]initWithFrame:scroll.bounds];[(SongTable*)songTable setTracker:self];songTable.rowHeight=26;songTable.allowsEmptySelection=NO;songTable.dataSource=self;songTable.delegate=self;songTable.target=self;songTable.doubleAction=@selector(editSongPattern:);
        for(NSString* key in @[@"position",@"pattern",@"length"]){NSTableColumn* col=[[NSTableColumn alloc]initWithIdentifier:key];col.title=[key isEqual:@"position"]?@"Order":[key isEqual:@"length"]?@"Rows":@"Pattern";col.width=[key isEqual:@"position"]?55:[key isEqual:@"length"]?50:165;[songTable addTableColumn:col];}scroll.documentView=songTable;[songWindow.contentView addSubview:scroll];
        songPatternMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(340,402,180,30) pullsDown:NO];[songWindow.contentView addSubview:songPatternMenu];
        auto button=[&](NSString* title,int y,SEL action){NSButton* b=[NSButton buttonWithTitle:title target:self action:action];b.frame=NSMakeRect(340,y,180,32);b.bezelStyle=NSBezelStyleRounded;[songWindow.contentView addSubview:b];return b;};
        NSButton* add=button(@"Add after selection",360,@selector(appendSong:));NSButton* remove=button(@"Remove entry",318,@selector(removeSong:));NSButton* up=button(@"Move up",276,@selector(moveSong:));up.tag=-1;NSButton* down=button(@"Move down",234,@selector(moveSong:));down.tag=1;NSButton* edit=button(@"Edit this pattern",192,@selector(editSongPattern:));NSButton* play=button(@"▶ Play from entry",150,@selector(playSong:));NSButton* stop=button(@"■ Stop",110,@selector(stop:));
        songStatus=label(@"",NSMakeRect(20,87,500,28));label(@"↑ ↓: select entry · Tab: controls · Space in list: play / stop\nReturn / double-click: edit pattern · Escape: back to tracker\n⌘⌥← / →: change pattern · ⌘⇧Space: play song",NSMakeRect(20,18,500,64));
        songWindow.effectControls=@[newLengthMenu,songTable,songPatternMenu,add,remove,up,down,edit,play,stop];[songWindow center];
    }
    [newLengthMenu selectItemAtIndex:newPatternLength-1];[self syncSong];if(songTable.selectedRow<0)[songTable selectRowIndexes:[NSIndexSet indexSetWithIndex:0] byExtendingSelection:NO];[self adoptTab:TabSong from:songWindow];[self showTab:TabSong];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:songTable];
}
