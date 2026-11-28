// The Song area as on the handheld: the entries in playing order, each with its pattern, its name or
// length, and a little map of which tracks have notes.
//   ↑↓ entry (⇧ by 16) · ⌥← → the entry's pattern (past the last makes a new one) · X adds one below
//   ⌫ removes it · Return edits its pattern · C copies (the Copy sheet) · Space plays from here / stops
-(std::array<bool,Tracks>)tracksUsed:(int)p {
    std::array<bool,Tracks> used{};const PatternData& data=p==selectedPattern?cells:patterns[size_t(p)];
    for(int r=0;r<patternLengths[size_t(p)];r++)for(int t=0;t<Tracks;t++)for(int c=0;c<NoteColumns;c++)if(data[size_t(r)][size_t(t)][size_t(c)].note>=0)used[size_t(t)]=true;
    return used;
}
-(void)songRowChanged {songRow=std::clamp(songRow,0,(int)songOrder.count-1);if(songTable)[songTable selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)songRow] byExtendingSelection:NO];[songScreen setNeedsDisplay:YES];}
-(BOOL)songScreenKey:(NSEvent*)event {
    const NSEventModifierFlags flags=event.modifierFlags;if(flags&NSEventModifierFlagCommand)return NO;
    const BOOL option=(flags&NSEventModifierFlagOption)!=0,shift=(flags&NSEventModifierFlagShift)!=0;const unsigned short code=event.keyCode;
    const int dx=code==123?-1:code==124?1:0,dy=code==126?-1:code==125?1:0;NSString* k=event.charactersIgnoringModifiers.lowercaseString;
    songRow=std::clamp(songRow,0,(int)songOrder.count-1);
    if(dx||dy){
        if(option&&dx){int next=[songOrder[(NSUInteger)songRow]intValue]+dx;if(next<0)return YES;
            if(next>=(int)patterns.size()){const int keep=selectedPattern;[self newPattern:nil];if((int)patterns.size()<=next)return YES;[self selectPattern:keep];[self message:[NSString stringWithFormat:@"New pattern %02d",next+1]];}
            songOrder[(NSUInteger)songRow]=@(next);[self sendSong];[self markChanged];[self syncSong];}
        else if(option)[self message:@"A pattern's length is on Project"];
        else if(dy)songRow+=dy*(shift?16:1);
        [self songRowChanged];return YES;
    }
    if([k isEqual:@"x"]){if(songOrder.count>=MaxSong){[self message:@"128 entries is the most"];return YES;}[songOrder insertObject:songOrder[(NSUInteger)songRow] atIndex:(NSUInteger)songRow+1];songRow++;[self sendSong];[self markChanged];[self syncSong];[self songRowChanged];return YES;}
    if(code==51||code==117){if(songOrder.count<=1){[self message:@"A song needs at least one entry"];return YES;}[songOrder removeObjectAtIndex:(NSUInteger)songRow];songRow=std::min(songRow,(int)songOrder.count-1);[self sendSong];[self markChanged];[self syncSong];[self songRowChanged];return YES;}
    if(code==36||code==76){[self songRowChanged];[self editSongPattern:nil];return YES;}
    if([k isEqual:@"c"]){[self selectPattern:[songOrder[(NSUInteger)songRow]intValue]];[self showCopy:nil];return YES;}
    if([k isEqual:@" "]){if(engine.playing)[self stop:nil];else{[self songRowChanged];[self playSong:nil];}[self.window makeFirstResponder:songScreen];return YES;}
    return NO;
}
-(void)songScreenClick:(NSPoint)p count:(NSInteger)count {
    const CGFloat listY=ScreenTop+ScreenRow+4;const int r=int((p.y-listY)/ScreenRow)+songTop;
    if(r>=0&&r<(int)songOrder.count){songRow=r;[self songRowChanged];if(count>1)[self editSongPattern:nil];}
}
-(void)drawSongScreen:(NSRect)b {
    [color(.045,.06,.075) setFill];NSRectFill(b);NSColor* gold=color(.95,.76,.48);NSColor* blue=color(.56,.72,1);
    const CGFloat listY=ScreenTop+ScreenRow+4,mapX=8+28*CellWidth;const int rows=std::max(1,int((b.size.height-listY)/ScreenRow));
    text([NSString stringWithFormat:@"SONG · %lu %@",(unsigned long)songOrder.count,songOrder.count==1?@"ENTRY":@"ENTRIES"],8,ScreenTop+3,14,accent(),true);
    text(@"TRACKS 1-16",mapX,ScreenTop+3,13,faintInk(),true);
    songRow=std::clamp(songRow,0,(int)songOrder.count-1);songTop=std::clamp(songTop,std::max(0,songRow-rows+1),songRow);
    const int playing=engine.playing?engine.songPosition.load():-1;
    for(int i=0;i<rows&&songTop+i<(int)songOrder.count;i++){
        const int e=songTop+i,p=[songOrder[(NSUInteger)e]intValue];const CGFloat y=listY+i*ScreenRow;const BOOL cur=e==songRow;
        if(cur){[selectFill() setFill];NSRectFill(NSMakeRect(0,y,b.size.width,ScreenRow));}
        if(e==playing)text(@"▸",2,y+3,13,accent(),true);
        text([NSString stringWithFormat:@"%03d",e+1],8+CellWidth,y+3,13,cur?ink():faintInk(),true);
        text([NSString stringWithFormat:@"P%02d",p+1],8+5*CellWidth,y+3,13,cur?accent():gold,true);
        NSString* name=p<(int)patternNames.count?patternNames[(NSUInteger)p]:@"";
        text(name.length?name:[NSString stringWithFormat:@"%02d STEPS",patternLengths[size_t(p)]],8+9*CellWidth,y+3,13,cur?color(.75,.78,.82):name.length?gold:dimInk(),true);
        const auto used=[self tracksUsed:p];
        for(int t=0;t<Tracks;t++){[(used[size_t(t)]?(cur?accent():blue):color(.16,.2,.24)) setFill];NSRectFill(NSMakeRect(mapX+t*16,y+6,12,10));}
    }
    const int p=[songOrder[(NSUInteger)songRow]intValue];NSString* name=p<(int)patternNames.count&&[patternNames[(NSUInteger)p] length]?[@" " stringByAppendingString:patternNames[(NSUInteger)p]]:@"";
    [self setBarInfo:[NSString stringWithFormat:@"ENTRY %03d PLAYS P%02d%@ · %02d STEPS · Return opens · ⌥← → another",songRow+1,p+1,name,patternLengths[size_t(p)]]
               hints:@[@"Space",engine.playing?@"stop":@"play from here",@"X",@"add",@"⌫",@"remove",@"Return",@"edit",@"C",@"copy",@"⌥← →",@"pattern"]];
}
