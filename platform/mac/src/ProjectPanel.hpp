// TrackerView's Project area, as on the handheld: the patterns on the left; the chosen pattern's
// name, length and sixteen tracks on the right; and the chosen track's name, note columns, motion
// (in this pattern) and effects (in every pattern) underneath. The pattern and track chosen here
// are the Pattern area's too.
static NSArray* noMotionRow(){NSMutableArray* row=[NSMutableArray array];for(int t=0;t<Tracks;t++)[row addObject:@(-1)];return row;}
-(int)motionOfPattern:(int)p track:(int)t {
    if(p<0||p>=(int)patternMotionList.count)return -1;NSArray* row=patternMotionList[p];
    return t<(int)row.count?[row[t]intValue]:-1;
}
-(void)setMotion:(int)m pattern:(int)p track:(int)t {
    NSMutableArray* all=[NSMutableArray array];
    for(int i=0;i<(int)patterns.size();i++){NSMutableArray* row=[(i<(int)patternMotionList.count?patternMotionList[i]:noMotionRow()) mutableCopy];if(i==p)row[t]=@(m);[all addObject:row];}
    patternMotionList=all;engine.push({Command::PatternMotion,p,t,m});[self markChanged];
}
// A new pattern's tracks run no motion, or a copy's run what its original's did.
-(void)appendMotionRow:(int)from {
    NSMutableArray* all=[NSMutableArray array];
    for(int i=0;i<(int)patterns.size()-1;i++)[all addObject:i<(int)patternMotionList.count?patternMotionList[i]:noMotionRow()];
    [all addObject:from>=0&&from<(int)all.count?all[from]:noMotionRow()];patternMotionList=all;
    if(from<0)for(int t=0;t<Tracks;t++)engine.push({Command::PatternMotion,(int)patterns.size()-1,t,-1});
}
-(NSString*)motionTitle:(int)m {
    if(m<0)return @"None";
    if(m>=Motions||!motionData[size_t(m)].used)return [NSString stringWithFormat:@"M%02d",m+1];
    NSString* name=@(motionNameData[size_t(m)].c_str());const int e=motionData[size_t(m)].engine;
    return [NSString stringWithFormat:@"M%02d%@ · %s",m+1,name.length?[@" " stringByAppendingString:name]:@"",e==MotionSamples?"Sample":synthEngineName(e)];
}
-(int)notesInPattern:(int)p track:(int)t {
    const PatternData& data=p==selectedPattern?cells:patterns[p];int n=0;
    for(int r=0;r<patternLengths[p];r++)for(const auto& c:data[r][t])n+=c.note>=0;
    return n;
}
-(NSView*)buildProjectTab {
    const CGFloat width=std::max(1000.,tabHost.bounds.size.width);
    NSView* v=[[NSView alloc]initWithFrame:NSMakeRect(0,0,width,605)];v.autoresizingMask=NSViewWidthSizable|NSViewMinYMargin;
    auto label=[&](NSString* s,NSRect f){NSTextField* l=[NSTextField labelWithString:s];l.frame=f;l.textColor=ink();l.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightMedium];[v addSubview:l];return l;};
    auto button=[&](NSString* title,NSRect f,SEL action){NSButton* b=[NSButton buttonWithTitle:title target:self action:action];b.bezelStyle=NSBezelStyleRounded;b.frame=f;[v addSubview:b];return b;};
    auto table=[&](NSRect f,NSArray* columns,NSString* name){
        NSScrollView* scroll=[[NSScrollView alloc]initWithFrame:f];scroll.hasVerticalScroller=YES;
        NSTableView* t=[[NSTableView alloc]initWithFrame:scroll.bounds];t.rowHeight=20;t.allowsEmptySelection=NO;
        for(NSArray* c in columns){NSTableColumn* col=[[NSTableColumn alloc]initWithIdentifier:c[0]];col.title=c[1];col.width=[c[2]doubleValue];[t addTableColumn:col];}
        t.dataSource=self;t.delegate=self;[t setAccessibilityLabel:name];scroll.documentView=t;[v addSubview:scroll];return t;};
    // The patterns.
    label(@"PATTERNS",NSMakeRect(20,578,200,18)).textColor=accent();
    patternsTable=table(NSMakeRect(20,150,300,420),@[@[@"pattern",@"Pattern",@150],@[@"rows",@"Rows",@45],@[@"song",@"In song",@60]],@"Patterns");
    NSButton* add=button(@"+ New",NSMakeRect(20,110,95,32),@selector(newPattern:));
    NSButton* copy=button(@"Duplicate",NSMakeRect(118,110,100,32),@selector(duplicatePattern:));
    NSButton* edit=button(@"Edit ⌘2",NSMakeRect(221,110,100,32),@selector(editProjectPattern:));
    label(@"New patterns start at",NSMakeRect(20,78,170,18));
    projectNewLength=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,44,300,30) pullsDown:NO];
    for(int i=1;i<=Rows;i++)[projectNewLength addItemWithTitle:[NSString stringWithFormat:@"%d %@%@",i,i==1?@"row":@"rows",i%16==0?[NSString stringWithFormat:@" · %d %@",i/16,i==16?@"bar":@"bars"]:@""]];
    projectNewLength.target=self;projectNewLength.action=@selector(projectNewLengthChanged:);[projectNewLength setAccessibilityLabel:@"Length new patterns start at"];[v addSubview:projectNewLength];
    // The chosen pattern: its name and length, then its tracks.
    const CGFloat x=340,w=width-x-20;
    projectPatternLabel=label(@"PATTERN 01",NSMakeRect(x,578,120,18));projectPatternLabel.textColor=accent();
    label(@"Name",NSMakeRect(x+125,578,40,18));
    projectPatternName=[[NSTextField alloc]initWithFrame:NSMakeRect(x+170,573,200,26)];projectPatternName.placeholderString=@"no name";projectPatternName.target=self;projectPatternName.action=@selector(projectNameChanged:);[projectPatternName setAccessibilityLabel:@"Pattern name"];[v addSubview:projectPatternName];
    projectPatternLength=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(x+385,571,150,30) pullsDown:NO];for(int i=1;i<=Rows;i++)[projectPatternLength addItemWithTitle:[NSString stringWithFormat:@"%d %@",i,i==1?@"row":@"rows"]];
    projectPatternLength.target=self;projectPatternLength.action=@selector(projectLengthChanged:);[projectPatternLength setAccessibilityLabel:@"Pattern length"];[v addSubview:projectPatternLength];
    tracksTable=table(NSMakeRect(x,388,w,176),@[@[@"track",@"Track",@50],@[@"name",@"Name",@150],@[@"columns",@"Columns",@65],@[@"motion",@"Motion here",@200],@[@"notes",@"Notes here",@85]],@"Tracks in this pattern");
    // The chosen track.
    projectTrackLabel=label(@"TRACK 01",NSMakeRect(x,352,100,18));projectTrackLabel.textColor=accent();
    projectTrackName=[[NSTextField alloc]initWithFrame:NSMakeRect(x+100,347,160,26)];projectTrackName.placeholderString=@"no name";projectTrackName.target=self;projectTrackName.action=@selector(projectNameChanged:);[projectTrackName setAccessibilityLabel:@"Track name"];[v addSubview:projectTrackName];
    NSButton* fewer=button(@"− Column",NSMakeRect(x+268,344,95,32),@selector(removeColumn:));NSButton* more=button(@"+ Column",NSMakeRect(x+366,344,95,32),@selector(addColumn:));
    projectTrackMotion=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(x+470,345,std::min(260.,w-470),30) pullsDown:NO];projectTrackMotion.target=self;projectTrackMotion.action=@selector(projectMotionChanged:);[projectTrackMotion setAccessibilityLabel:@"Motion this track runs in this pattern"];[v addSubview:projectTrackMotion];
    // Its effects: the Track Effects window's contents.
    [self buildTrackFxWindow];
    NSView* fx=trackFxWindow.contentView;trackFxWindow.contentView=[NSView new];[self dropReturnKeys:fx];
    trackFxTrack.hidden=YES;   // the tracks table picks the track
    for(NSView* c in fx.subviews)if([c isKindOfClass:NSTextField.class]&&[[(NSTextField*)c stringValue]hasPrefix:@"TRACK EFFECTS"]){NSTextField* h=(NSTextField*)c;h.stringValue=@"TRACK EFFECTS · on everything this track plays, in every pattern";h.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightBold];h.textColor=accent();}
    fx.frame=NSMakeRect(x-20,-20,640,330);[v addSubview:fx];   // its empty bottom row (the old Back button) below the edge
    // Fill the area: the headings stay at the top, the two lists take the height, and the chosen
    // track's row and effects stay at the foot.
    const CGFloat height=tabHost.bounds.size.height,rise=height-605;
    v.frame=NSMakeRect(0,0,width,height);v.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    for(NSView* c in v.subviews){
        if(c==fx)continue;
        if(c.frame.origin.y>=560){[c setFrameOrigin:NSMakePoint(c.frame.origin.x,c.frame.origin.y+rise)];c.autoresizingMask=NSViewMinYMargin;}
        else if(c.frame.origin.y>=340&&c.frame.origin.y<360)[c setFrameOrigin:NSMakePoint(c.frame.origin.x,c.frame.origin.y-38)];
    }
    patternsTable.enclosingScrollView.frame=NSMakeRect(20,150,300,height-185);patternsTable.enclosingScrollView.autoresizingMask=NSViewHeightSizable;
    tracksTable.enclosingScrollView.frame=NSMakeRect(x,346,w,height-394);tracksTable.enclosingScrollView.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    NSMutableArray* order=[NSMutableArray arrayWithObjects:patternsTable,add,copy,edit,projectNewLength,projectPatternName,projectPatternLength,tracksTable,projectTrackName,fewer,more,projectTrackMotion,nil];
    for(NSView* c in trackFxWindow.effectControls)if(c!=trackFxTrack&&![c isKindOfClass:NSButton.class])[order addObject:c];
    projectControls=order;
    tabViews[@(TabProject)]=v;[tabHost addSubview:v];
    [self syncProjectTab];
    // The handheld's Project screen, drawn, in front of the old panel (which goes in the last step).
    projectScreen=[[InstrumentScreen alloc]initWithFrame:tabHost.bounds];projectScreen.tracker=self;projectScreen.area=TabProject;projectScreen.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[projectScreen setAccessibilityLabel:@"Project"];
    [tabHost addSubview:projectScreen];tabViews[@(TabProject)]=projectScreen;v.hidden=YES;projListRow=selectedPattern;
    return projectScreen;
}
-(void)syncProjectTab {
    if(!patternsTable||currentTab!=TabProject)return;
    [patternsTable reloadData];[tracksTable reloadData];
    if(patternsTable.selectedRow!=selectedPattern)[patternsTable selectRowIndexes:[NSIndexSet indexSetWithIndex:selectedPattern] byExtendingSelection:NO];
    if(tracksTable.selectedRow!=selectedTrack)[tracksTable selectRowIndexes:[NSIndexSet indexSetWithIndex:selectedTrack] byExtendingSelection:NO];
    [projectNewLength selectItemAtIndex:newPatternLength-1];
    projectPatternLabel.stringValue=[NSString stringWithFormat:@"PATTERN %02d",selectedPattern+1];
    if(projectPatternName.currentEditor==nil)projectPatternName.stringValue=[self patternNameList][selectedPattern];
    [projectPatternLength selectItemAtIndex:[self patternLength]-1];
    projectTrackLabel.stringValue=[NSString stringWithFormat:@"TRACK %02d",selectedTrack+1];
    if(projectTrackName.currentEditor==nil)projectTrackName.stringValue=trackNames[selectedTrack];
    [projectTrackMotion removeAllItems];[projectTrackMotion addItemWithTitle:@"No motion"];projectTrackMotion.lastItem.tag=-1;
    int made=0;for(int m=0;m<Motions;m++)if(motionData[size_t(m)].used){made++;[projectTrackMotion addItemWithTitle:[self motionTitle:m]];projectTrackMotion.lastItem.tag=m;}
    [projectTrackMotion selectItemWithTag:[self motionOfPattern:selectedPattern track:selectedTrack]];
    projectTrackMotion.enabled=made>0;if(!made)[projectTrackMotion.itemArray.firstObject setTitle:@"No motions yet (Instrument › Motion)"];
    [self syncTrackFxControls];
}
-(NSInteger)projectRows:(NSTableView*)table {return table==patternsTable?(NSInteger)patterns.size():Tracks;}
-(id)projectValue:(NSTableView*)table column:(NSString*)c row:(int)r {
    if(table==patternsTable){
        if([c isEqual:@"rows"])return @(patternLengths[r]);
        if([c isEqual:@"song"]){int n=0;for(NSNumber* e in songOrder)n+=e.intValue==r;return n?[NSString stringWithFormat:@"×%d",n]:@"";}
        return [self patternTitle:r];
    }
    if([c isEqual:@"track"])return [NSString stringWithFormat:@"%02d",r+1];
    if([c isEqual:@"name"])return trackNames[r];
    if([c isEqual:@"columns"])return @(columnCounts[r]);
    if([c isEqual:@"motion"]){const int m=[self motionOfPattern:selectedPattern track:r];return m<0?@"":[self motionTitle:m];}
    const int n=[self notesInPattern:selectedPattern track:r];return n?@(n):@"";
}
-(void)projectSelectionChanged:(NSTableView*)table {
    const int row=(int)table.selectedRow;if(row<0)return;
    if(table==patternsTable&&row!=selectedPattern)[self selectPattern:row];
    else if(table==tracksTable&&row!=selectedTrack){selectedTrack=row;selectedNoteColumn=0;trackPage=selectedTrack/4;[self resetSelection];[self syncControls];}
}
-(void)projectNameChanged:(NSTextField*)field {
    const BOOL ok=field==projectPatternName?[self setPatternName:field.stringValue index:selectedPattern]:[self setTrackName:field.stringValue index:selectedTrack];
    if(!ok)[self message:@"Names are up to 16 letters, numbers and symbols."];
    [self syncControls];
}
-(void)projectLengthChanged:(id)sender {[self setPatternLength:(int)projectPatternLength.indexOfSelectedItem+1];}
-(void)projectNewLengthChanged:(id)sender {newPatternLength=(int)projectNewLength.indexOfSelectedItem+1;[newLengthMenu selectItemAtIndex:newPatternLength-1];[self markChanged];[self message:[NSString stringWithFormat:@"New patterns start at %d rows.",newPatternLength]];}
-(void)projectMotionChanged:(id)sender {
    const int m=(int)projectTrackMotion.selectedTag;[self setMotion:m pattern:selectedPattern track:selectedTrack];
    [self message:m<0?[NSString stringWithFormat:@"Track %02d runs no motion in pattern %02d.",selectedTrack+1,selectedPattern+1]:[NSString stringWithFormat:@"Track %02d runs %@ in pattern %02d, from its first step.",selectedTrack+1,[self motionTitle:m],selectedPattern+1]];
    [self syncProjectTab];
}
-(void)editProjectPattern:(id)sender {[self chooseTab:TabPattern];}
