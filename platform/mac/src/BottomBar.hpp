// The bar along the bottom of every area, as on the handheld: a line of help for what you're on
// (or, for a moment, what just happened), and the keys that work there, each on a key cap.
// Areas set barInfo and barHints (key, words, key, words…); message: puts up the moment's line.
-(void)setBarInfo:(NSString*)info hints:(NSArray<NSString*>*)hints {
    if([info isEqual:barInfo]&&[hints isEqual:barHints])return;barInfo=info;barHints=hints;[bottomBar setNeedsDisplay:YES];
}
// The keys for areas that aren't drawn screens yet.
-(void)setBarForTab {
    switch(currentTab){
    case TabProject:[self setBarInfo:@"The patterns, each pattern's tracks, and the chosen track's settings and effects" hints:@[@"Tab",@"next control",@"↑↓",@"choose",@"⌘2",@"edit the pattern",@"Escape",@"Pattern"]];break;
    case TabMixer:[self setBarInfo:@"The 16 tracks' levels and pans, mute and solo, and the master" hints:@[@"[ ]",@"track",@"↑↓",@"level",@"⇧ arrows",@"by 10",@"M",@"mute",@"S",@"solo",@"Space",@"play",@"Escape",@"Pattern"]];break;
    case TabJam:[self setBarInfo:@"Each track plays its own pattern as a clip, launched on the quantise" hints:@[@"Return",@"launch",@"⌥Return",@"now",@"⇧Return",@"row",@"⌫",@"stop track",@"Z X C V B",@"live effects",@"Space",@"play"]];break;
    case TabSong:[self setBarInfo:@"The order the patterns play in" hints:@[@"↑↓",@"choose",@"Return",@"edit its pattern",@"Space",@"play / stop",@"⌘⇧Space",@"play the song",@"Escape",@"Pattern"]];break;
    default:break;
    }
}
-(void)drawBottomBar:(NSRect)b {
    [color(.07,.09,.11) setFill];NSRectFill(b);
    const BOOL fresh=barMessage.length&&NSDate.timeIntervalSinceReferenceDate<barMessageUntil;
    NSString* line=fresh?barMessage:barInfo?:@"";
    text(line,12,5,12,fresh?accent():ink(),false);
    [color(.04,.05,.06) setFill];NSRectFill(NSMakeRect(0,26,b.size.width,b.size.height-26));
    CGFloat x=8;NSDictionary* capFont=@{NSFontAttributeName:[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightSemibold]};NSDictionary* wordFont=@{NSFontAttributeName:[NSFont systemFontOfSize:11]};
    for(NSUInteger k=0;k+1<barHints.count;k+=2){
        const CGFloat kw=[barHints[k] sizeWithAttributes:capFont].width+10,ww=[barHints[k+1] sizeWithAttributes:wordFont].width;
        if(x+kw+ww>b.size.width-8)break;
        [color(.17,.2,.24) setFill];[[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,30,kw,17) xRadius:3 yRadius:3] fill];
        text(barHints[k],x+5,31,11,ink(),true);x+=kw+5;
        text(barHints[k+1],x,31,11,color(.55,.6,.66),false);x+=ww+16;
    }
}
