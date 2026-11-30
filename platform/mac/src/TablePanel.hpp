// TrackerView's Shape panel (the code still calls it a table): the selected instrument's shape
// (core/engine/Table.hpp). Its rows run by themselves on every note the instrument plays, unless
// an S step picks another for that note. A ready-made one fills it in, to tweak.
static NSArray<NSString*>* tableEffectTitles(){return @[@"—",@"P pan",@"O offset",@"C chance",@"L low-pass",@"H high-pass",@"D delay",@"T timbre",@"B colour",@"K pitch",@"R reverb"];}
-(void)sendTable:(int)i {sendTable(engine,i,instrumentTables[i]);}
-(NSTextField*)tableField:(NSRect)frame {
    NSTextField* f=[[NSTextField alloc]initWithFrame:frame];f.alignment=NSTextAlignmentRight;f.target=self;f.action=@selector(tableChanged:);f.font=[NSFont monospacedDigitSystemFontOfSize:13 weight:NSFontWeightRegular];[tableWindow.contentView addSubview:f];return f;
}
-(NSPopUpButton*)tablePopup:(NSRect)frame titles:(NSArray<NSString*>*)titles {
    NSPopUpButton* p=[[NSPopUpButton alloc]initWithFrame:frame pullsDown:NO];[p addItemsWithTitles:titles];p.target=self;p.action=@selector(tableChanged:);[tableWindow.contentView addSubview:p];return p;
}
// A value as shown: K as signed semitones, everything else as stored.
static NSString* tableValueText(int fx,int value){return !fx?@"":fx==Pitch?[NSString stringWithFormat:@"%+d",value-PitchCentre]:[NSString stringWithFormat:@"%d",value];}
static int tableValueFrom(int fx,NSString* text){if(!fx)return 0;const int v=text.intValue;return fx==Pitch?std::clamp(v+PitchCentre,0,2*PitchCentre):std::clamp(v,0,effectMaxValue(fx));}
-(void)syncTableControls {
    if(!tableWindow)return;
    [tableInstrument removeAllItems];[tableInstrument addItemsWithTitles:[self instrumentSlotTitles]];[tableInstrument selectItemAtIndex:selectedInstrument];
    const InstrumentTable& t=instrumentTables[selectedInstrument];
    [shapePresetMenu selectItemAtIndex:shapePresetOf(t)+1];   // its name if it's one unchanged, else Ready-made…
    tableOn.state=t.on?NSControlStateValueOn:NSControlStateValueOff;[tableSpeed selectItemAtIndex:t.speed];[tableLength selectItemAtIndex:t.length-1];[tableLoop selectItemAtIndex:t.loop+1];
    for(int r=0;r<TableRows;r++){
        const TableRow& row=t.rows[r];const BOOL used=r<t.length;
        NSArray* c=tableCells[r];
        [(NSTextField*)c[0] setStringValue:[NSString stringWithFormat:@"%+d",row.transpose]];[(NSTextField*)c[1] setIntegerValue:row.volume];
        [(NSPopUpButton*)c[2] selectItemAtIndex:row.fx1];[(NSTextField*)c[3] setStringValue:tableValueText(row.fx1,row.value1)];
        [(NSPopUpButton*)c[4] selectItemAtIndex:row.fx2];[(NSTextField*)c[5] setStringValue:tableValueText(row.fx2,row.value2)];
        [(NSTextField*)c[3] setEnabled:row.fx1!=0];[(NSTextField*)c[5] setEnabled:row.fx2!=0];
        tableRowLabels[r].stringValue=[NSString stringWithFormat:@"%@%02d",r==t.loop?@"↻ ":@"",r+1];tableRowLabels[r].textColor=ink();
        // Rows past Length are hidden, and kept for when it's longer again.
        tableRowLabels[r].hidden=!used;for(NSView* v in c)v.hidden=!used;
    }
}
-(void)tableInstrumentChanged:(id)sender {selectedInstrument=(int)tableInstrument.indexOfSelectedItem;[self syncControls];}
-(void)tableChanged:(id)sender {
    InstrumentTable& t=instrumentTables[selectedInstrument];
    t.on=tableOn.state==NSControlStateValueOn;t.speed=(int)tableSpeed.indexOfSelectedItem;t.loop=std::min((int)tableLoop.indexOfSelectedItem-1,(int)tableLength.indexOfSelectedItem);
    const int shown=t.length;   // the rows on screen; hidden ones keep what they had
    t.length=(int)tableLength.indexOfSelectedItem+1;
    for(int r=0;r<shown;r++){
        NSArray* c=tableCells[r];TableRow& row=t.rows[r];
        row.transpose=std::clamp((int)[(NSTextField*)c[0] intValue],-MaxTableTranspose,MaxTableTranspose);row.volume=std::clamp((int)[(NSTextField*)c[1] intValue],0,100);
        const int f1=(int)[(NSPopUpButton*)c[2] indexOfSelectedItem],f2=(int)[(NSPopUpButton*)c[4] indexOfSelectedItem];
        // A newly chosen effect starts where a step's would; otherwise keep the typed value.
        row.value1=f1!=row.fx1?(f1==Pitch?PitchCentre:f1==Chance?100:f1==Pan||f1==DelaySend||f1==ReverbSend||f1==Timbre||f1==Colour?50:f1==LowPass?70:f1==HighPass?30:0):tableValueFrom(f1,[(NSTextField*)c[3] stringValue]);
        row.value2=f2!=row.fx2?(f2==Pitch?PitchCentre:f2==Chance?100:f2==Pan||f2==DelaySend||f2==ReverbSend||f2==Timbre||f2==Colour?50:f2==LowPass?70:f2==HighPass?30:0):tableValueFrom(f2,[(NSTextField*)c[5] stringValue]);
        row.fx1=f1;row.fx2=f2;
    }
    [self sendTable:selectedInstrument];[self markChanged];[self syncTableControls];
}
-(void)shapePresetChosen:(id)sender {
    const NSInteger i=shapePresetMenu.indexOfSelectedItem-1;if(i<0||i>=(NSInteger)shapePresets().size())return;
    instrumentTables[selectedInstrument]=shapePresets()[size_t(i)].table;[self sendTable:selectedInstrument];[self markChanged];[self syncTableControls];
    [self message:[NSString stringWithFormat:@"%s: every note of this instrument, unless an S step picks another. Tweak its rows below.",shapePresets()[size_t(i)].name]];
}
-(void)tableAudition:(id)sender {engine.push({engine.samples[selectedInstrument].synth?Command::Audition:Command::On,selectedTrack,60,100,selectedInstrument});}
-(void)tableDone:(id)sender {[self showTab:TabPattern];[self.window makeFirstResponder:self];}
-(void)buildTableWindow {
    if(!tableWindow){
        tableWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,640,620) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
        tableWindow.trackerWindow=self.window;tableWindow.title=@"Shape";tableWindow.releasedWhenClosed=NO;tableWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
        auto label=[&](NSString* s,NSRect f){NSTextField* l=[NSTextField labelWithString:s];l.frame=f;l.textColor=ink();l.font=[NSFont systemFontOfSize:13];[tableWindow.contentView addSubview:l];return l;};
        label(@"SHAPE — runs on every note this instrument plays",NSMakeRect(20,584,340,22));
        shapePresetMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(370,580,250,28) pullsDown:NO];[shapePresetMenu addItemWithTitle:@"Ready-made…"];for(const ShapePreset& p:shapePresets())[shapePresetMenu addItemWithTitle:@(p.name)];
        shapePresetMenu.target=self;shapePresetMenu.action=@selector(shapePresetChosen:);[shapePresetMenu setAccessibilityLabel:@"Ready-made shapes"];[tableWindow.contentView addSubview:shapePresetMenu];
        tableInstrument=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(20,548,600,30) pullsDown:NO];tableInstrument.target=self;tableInstrument.action=@selector(tableInstrumentChanged:);[tableWindow.contentView addSubview:tableInstrument];
        tableOn=[NSButton checkboxWithTitle:@"On" target:self action:@selector(tableChanged:)];tableOn.frame=NSMakeRect(20,512,60,24);[tableWindow.contentView addSubview:tableOn];
        label(@"Speed",NSMakeRect(90,513,50,22));NSMutableArray* speeds=[NSMutableArray array];for(int i=0;i<TableSpeeds;i++)[speeds addObject:@(tableSpeedName(i))];tableSpeed=[self tablePopup:NSMakeRect(140,509,90,28) titles:speeds];
        NSMutableArray* lengths=[NSMutableArray array];NSMutableArray* loops=[NSMutableArray arrayWithObject:@"Off"];for(int i=1;i<=TableRows;i++){[lengths addObject:[NSString stringWithFormat:@"%d rows",i]];[loops addObject:[NSString stringWithFormat:@"Row %02d",i]];}
        label(@"Length",NSMakeRect(245,513,55,22));tableLength=[self tablePopup:NSMakeRect(300,509,110,28) titles:lengths];
        label(@"Loop from",NSMakeRect(425,513,75,22));tableLoop=[self tablePopup:NSMakeRect(500,509,120,28) titles:loops];
        label(@"ROW",NSMakeRect(20,480,50,20));label(@"TSP",NSMakeRect(90,480,50,20));label(@"VOL",NSMakeRect(150,480,50,20));label(@"EFFECT",NSMakeRect(210,480,120,20));label(@"VALUE",NSMakeRect(335,480,60,20));label(@"EFFECT",NSMakeRect(405,480,120,20));label(@"VALUE",NSMakeRect(530,480,60,20));
        NSMutableArray* cells=[NSMutableArray array];NSMutableArray* labels=[NSMutableArray array];NSMutableArray<NSView*>* order=[NSMutableArray arrayWithArray:@[tableInstrument,shapePresetMenu,tableOn,tableSpeed,tableLength,tableLoop]];
        for(int r=0;r<TableRows;r++){
            const double y=452-r*25;
            [labels addObject:label(@"",NSMakeRect(20,y,60,20))];
            NSArray* c=@[[self tableField:NSMakeRect(90,y,50,22)],[self tableField:NSMakeRect(150,y,50,22)],[self tablePopup:NSMakeRect(208,y-3,120,26) titles:tableEffectTitles()],[self tableField:NSMakeRect(335,y,55,22)],[self tablePopup:NSMakeRect(403,y-3,120,26) titles:tableEffectTitles()],[self tableField:NSMakeRect(530,y,55,22)]];
            [cells addObject:c];[order addObjectsFromArray:c];
        }
        tableCells=cells;tableRowLabels=labels;
        NSButton* audition=[NSButton buttonWithTitle:@"Audition C4" target:self action:@selector(tableAudition:)];audition.frame=NSMakeRect(20,20,145,32);audition.bezelStyle=NSBezelStyleRounded;[tableWindow.contentView addSubview:audition];
        NSButton* stop=[NSButton buttonWithTitle:@"Silence" target:self action:@selector(panic:)];stop.frame=NSMakeRect(178,20,145,32);stop.bezelStyle=NSBezelStyleRounded;[tableWindow.contentView addSubview:stop];
        NSButton* done=[NSButton buttonWithTitle:@"Back to pattern" target:self action:@selector(tableDone:)];done.frame=NSMakeRect(418,20,202,32);done.bezelStyle=NSBezelStyleRounded;done.keyEquivalent=@"\r";[tableWindow.contentView addSubview:done];
        [order addObjectsFromArray:@[audition,stop,done]];
        for(NSUInteger i=0;i<order.count;i++)order[i].nextKeyView=order[(i+1)%order.count];
        tableWindow.effectControls=order;tableWindow.initialFirstResponder=tableInstrument;[tableWindow center];
    }
}
// Shape… (⌘T): the Instrument screen's Shape page.
-(void)showTable:(id)sender {[self openInstrumentScreen];screenPage=2;if(!instrumentTables[selectedInstrument].on){shapeRow=-1;shapeCol=0;}[instrumentScreen setNeedsDisplay:YES];}
