// The handheld's Shape page on the Instrument screen: the settings line (ON, SPEED, LENGTH, LOOP,
// and the ready-made PRESET at the top right), then the rows like a small pattern: TSP VOL FX VAL FX VAL.
//   arrows move · ⌥ with arrows changes (editing a row turns the shape on) · Return on ON: on / off
//   ⌫ clears · X hears · [ ] instrument · Escape back
#include "edit/PatternEdit.hpp"
static NSString* effectHelp(int e){static NSString* const n[]={@"NO EFFECT",@"PAN",@"SAMPLE OFFSET",@"CHANCE",@"LOW-PASS CUTOFF",@"HIGH-PASS CUTOFF",@"DELAY SEND",@"TIMBRE",@"COLOUR / MORPH",@"PITCH",@"REVERB SEND"};return e>=0&&e<=LastTableEffect?n[e]:@"?";}   // as the handheld names them
enum ShapeCol { TTsp, TVol, TFx1, TVal1, TFx2, TVal2, ShapeCols };
static NSString* shapeValueText(int fx,int value){if(!fx)return @"---";if(fx==Pitch)return value==PitchCentre?@" 00":[NSString stringWithFormat:@"%+03d",value-PitchCentre];return [NSString stringWithFormat:@"%03d",value];}
-(void)shapeChanged {[self sendTable:selectedInstrument];[self markChanged];[self syncControls];[instrumentScreen setNeedsDisplay:YES];}
-(void)editShape:(int)dx dy:(int)dy {
    InstrumentTable& t=instrumentTables[selectedInstrument];
    if(shapeRow<0){
        switch(shapeCol){
        case 0:t.on=!t.on;break;
        case 1:t.speed=std::clamp(t.speed+(dx?dx:-dy),0,TableSpeeds-1);break;
        case 2:t.length=std::clamp(t.length+(dx?dx:-dy*4),1,TableRows);if(t.loop>=t.length)t.loop=t.length-1;break;
        case 3:t.loop=std::clamp(t.loop+(dx?dx:-dy*4),-1,t.length-1);break;
        case 4:{const int n=int(shapePresets().size()),at=shapePresetOf(t);const int next=at<0?(dx>0||dy<0?0:n-1):(at+(dx?dx:-dy)+n)%n;t=shapePresets()[size_t(next)].table;[self message:[NSString stringWithFormat:@"%s · X plays it",shapePresets()[size_t(next)].name]];break;}
        }
        [self shapeChanged];return;
    }
    if(!t.on){t.on=true;[self message:@"Shape on: it runs on every note"];}
    TableRow& r=t.rows[size_t(shapeRow)];
    auto effect=[&](int& fx,int& value){const int step=dx?dx:-dy,n=LastTableEffect+1;fx=(fx+step+n)%n;if(fx==Chance)fx=(fx+step+n)%n;value=defaultEffectValue(fx);};
    auto amount=[&](int& fx,int& value){if(fx)value=std::clamp(value+(dx?dx:-dy*10),0,effectMaxValue(fx));};
    switch(shapeCol){
    case TTsp:r.transpose=std::clamp(r.transpose+(dx?dx:-dy*12),-MaxTableTranspose,MaxTableTranspose);break;
    case TVol:r.volume=std::clamp(r.volume+(dx?dx:-dy*10),0,100);break;
    case TFx1:effect(r.fx1,r.value1);break;case TVal1:amount(r.fx1,r.value1);break;
    case TFx2:effect(r.fx2,r.value2);break;case TVal2:amount(r.fx2,r.value2);break;
    }
    [self shapeChanged];
}
-(void)clearShapeField {
    if(shapeRow<0)return;TableRow& r=instrumentTables[selectedInstrument].rows[size_t(shapeRow)];
    switch(shapeCol){case TTsp:r.transpose=0;break;case TVol:r.volume=100;break;case TFx1:case TVal1:r.fx1=0;r.value1=0;break;default:r.fx2=0;r.value2=0;break;}
    [self shapeChanged];
}
-(BOOL)shapePageKey:(NSEvent*)event {
    const BOOL option=(event.modifierFlags&NSEventModifierFlagOption)!=0;const unsigned short code=event.keyCode;const int dx=code==123?-1:code==124?1:0,dy=code==126?-1:code==125?1:0;
    NSString* k=event.charactersIgnoringModifiers.lowercaseString;InstrumentTable& t=instrumentTables[selectedInstrument];
    const int cols=shapeRow<0?5:ShapeCols;
    if(dx||dy){
        if(option)[self editShape:dx dy:dy];
        else if(dy){shapeRow=std::clamp(shapeRow+dy,-1,t.length-1);if(shapeRow<0)shapeCol=std::min(shapeCol,4);}
        else shapeCol=(shapeCol+dx+cols)%cols;
        [instrumentScreen setNeedsDisplay:YES];return YES;
    }
    if(code==36||code==76){if(shapeRow<0&&shapeCol==0){t.on=!t.on;[self shapeChanged];}return YES;}
    if(code==51||code==117){[self clearShapeField];return YES;}
    if([k isEqual:@"x"]){if(!event.isARepeat)engine.push({Command::Audition,selectedTrack,60,100,selectedInstrument});return YES;}
    if([k isEqual:@"["]||[k isEqual:@"]"]){[self screenMoveSlot:selectedInstrument+([k isEqual:@"["]?-1:1)];return YES;}
    const int note=[self keyNote:k];
    if(note>=0){if(!event.isARepeat){engine.push({Command::On,selectedTrack,note,100,selectedInstrument});screenHeld[code]=note;}return YES;}
    return NO;
}
static CGFloat shapeColX(int c){static const int cells[]={6,11,16,19,25,28};return 16+cells[c]*CellWidth;}
-(void)shapePageClick:(NSPoint)p count:(NSInteger)count {
    const InstrumentTable& t=instrumentTables[selectedInstrument];const CGFloat y0=ScreenTop+ScreenRow+8,gy=y0+ScreenRow+10;
    if(p.y<ScreenTop+ScreenRow){if(p.x>instrumentScreen.bounds.size.width-300){shapeRow=-1;shapeCol=4;}}
    else if(p.y<gy){shapeRow=-1;CGFloat x=16;for(int c=0;c<4;c++){NSString* s=[self shapeSetting:c];const CGFloat w=(s.length+2)*CellWidth;if(p.x>=x&&p.x<x+w)shapeCol=c;x+=w;}if(count>1&&shapeCol==0)[self editShape:1 dy:0];}
    else{const int r=int((p.y-(gy+ScreenRow+2))/(ScreenRow-1));if(r>=0&&r<t.length){shapeRow=r;for(int c=0;c<ShapeCols;c++)if(p.x>=shapeColX(c)-4)shapeCol=c;}}
    [instrumentScreen setNeedsDisplay:YES];
}
-(NSString*)shapeSetting:(int)c {
    const InstrumentTable& t=instrumentTables[selectedInstrument];const int preset=shapePresetOf(t);
    switch(c){case 0:return t.on?@"ON":@"SHAPE OFF";case 1:return [NSString stringWithFormat:@"SPEED %s",tableSpeedName(t.speed)];case 2:return [NSString stringWithFormat:@"LENGTH %02d",t.length];
    case 3:return t.loop<0?@"LOOP OFF":[NSString stringWithFormat:@"LOOP FROM %02d",t.loop+1];default:return [NSString stringWithFormat:@"PRESET %@",preset>=0?[@(shapePresets()[size_t(preset)].name) uppercaseString]:@"-"];}
}
-(void)drawShapePage:(NSRect)b {
    [color(.045,.06,.075) setFill];NSRectFill(b);
    const InstrumentTable& t=instrumentTables[selectedInstrument];shapeRow=std::min(shapeRow,t.length-1);
    const CGFloat top=ScreenTop;
    text([NSString stringWithFormat:@"SHAPE · %02d %@",selectedInstrument+1,names[selectedInstrument]],16,top+3,14,accent(),true);
    NSColor* dark=color(.05,.08,.08);NSColor* red=color(.79,.34,.29);NSColor* gold=color(.95,.76,.48);
    // The settings line, and PRESET at the top right.
    CGFloat x=16;const CGFloat y0=top+ScreenRow+8;
    for(int c=0;c<5;c++){
        NSString* s=[self shapeSetting:c];const BOOL cur=shapeRow<0&&shapeCol==c;const CGFloat w=s.length*CellWidth;
        if(c==4){const CGFloat px=b.size.width-16-w;if(cur){[accent() setFill];NSRectFill(NSMakeRect(px-3,top,w+6,ScreenRow));}text(s,px,top+3,13,cur?dark:shapePresetOf(t)>=0?gold:dimInk(),true);continue;}
        const BOOL off=c==0&&!t.on;if(cur||off){[(cur&&!off?accent():red) setFill];NSRectFill(NSMakeRect(x-3,y0,w+6,ScreenRow));}
        text(s,x,y0+3,13,cur||off?dark:ink(),true);x+=w+2*CellWidth;
    }
    // The rows it uses (the rest are kept for when it's longer again).
    const CGFloat gy=y0+ScreenRow+10;text(@"ROW",16,gy+3,13,faintInk(),true);
    static NSString* const heads[]={@"TSP",@"VOL",@"FX",@"VAL",@"FX",@"VAL"};for(int c=0;c<ShapeCols;c++)text(heads[c],shapeColX(c),gy+3,13,faintInk(),true);
    for(int r=0;r<t.length;r++){
        const TableRow& row=t.rows[size_t(r)];const CGFloat y=gy+ScreenRow+2+r*(ScreenRow-1);NSColor* fg=t.on?ink():faintInk();
        text([NSString stringWithFormat:@"%@%02d",r==t.loop?@">":@" ",r+1],16,y+3,13,r==t.loop?accent():dimInk(),true);
        NSString* cells[]={row.transpose?[NSString stringWithFormat:@"%+03d",row.transpose]:@" 00",[NSString stringWithFormat:@"%03d",row.volume],row.fx1?[NSString stringWithFormat:@"%c",effectLetter(row.fx1)]:@"-",shapeValueText(row.fx1,row.value1),row.fx2?[NSString stringWithFormat:@"%c",effectLetter(row.fx2)]:@"-",shapeValueText(row.fx2,row.value2)};
        for(int c=0;c<ShapeCols;c++){const BOOL cur=r==shapeRow&&c==shapeCol;if(cur){[accent() setFill];NSRectFill(NSMakeRect(shapeColX(c)-3,y,cells[c].length*CellWidth+6,ScreenRow-2));}text(cells[c],shapeColX(c),y+3,13,cur?dark:fg,true);}
    }
    if(t.length<TableRows)text(@"+ LENGTH adds rows",16,gy+ScreenRow+6+t.length*(ScreenRow-1),13,faintInk(),true);
    NSString* help;
    if(shapeRow<0){static NSString* const h[]={@"Return turns the shape on or off",@"How fast it moves through its rows, in time with the tempo",@"How many rows it uses",@"Where it goes back to after its last row; OFF stays on the last row",@"⌥← → picks a ready-made shape: arps, gates, drops"};help=h[shapeCol];}
    else{const TableRow& row=t.rows[size_t(shapeRow)];
        switch(shapeCol){case TTsp:help=@"Semitones from the note · ⌥↑↓ an octave";break;case TVol:help=@"Volume, 0 to 100";break;case TFx1:case TFx2:help=@"⌥← → chooses a step effect";break;
        default:{const int fx=shapeCol==TVal1?row.fx1:row.fx2;help=fx?[NSString stringWithFormat:@"%@ · ⌥↑↓ by 10",effectHelp(fx)]:@"Choose an effect first";}}}
    if(!t.on&&!(shapeRow<0&&(shapeCol==0||shapeCol==4)))help=@"The shape is off: editing a row turns it on";
    if(!t.on&&shapeRow<0&&shapeCol==0)help=@"Return turns the shape on · or just edit a row";
    [self setBarInfo:help hints:@[@"⌥ arrows",@"change",@"Return on ON",@"on / off",@"⌫",@"clear",@"X",@"hear",@"[ ]",@"instrument",@"Escape",@"back"]];
}
