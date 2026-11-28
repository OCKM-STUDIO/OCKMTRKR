// Variable-width, scrollable note columns. Each column owns its note and effects.
-(int)totalColumns {int count=0;for(int n:columnCounts)count+=n;return count;}
-(int)laneForTrack:(int)track noteColumn:(int)column {int lane=column;for(int t=0;t<track;t++)lane+=columnCounts[t];return lane;}
-(int)trackForLane:(int)lane {for(int t=0;t<Tracks;t++){if(lane<columnCounts[t])return t;lane-=columnCounts[t];}return Tracks-1;}
-(int)noteColumnForLane:(int)lane {for(int t=0;t<Tracks;t++){if(lane<columnCounts[t])return lane;lane-=columnCounts[t];}return 0;}
-(Cell&)cellAtRow:(int)row lane:(int)lane {return cells[row][[self trackForLane:lane]][[self noteColumnForLane:lane]];}
-(void)setCursorColumn:(int)column {selectedTrack=[self trackForLane:column/5];selectedNoteColumn=[self noteColumnForLane:column/5];selectedField=column%5;}
-(void)layoutGrid {
    grid.frame=NSMakeRect(0,0,48+[self totalColumns]*156,40+[self patternLength]*17);
    [grid scrollRectToVisible:NSMakeRect(48+[self laneForTrack:selectedTrack noteColumn:selectedNoteColumn]*156,40+selectedRow*17,150,17)];
}
// A step's five fields as the grid shows them. With slices on keys a note is a slice: #01 for C-4.
-(NSArray<NSString*>*)cellTexts:(Cell)c {
    const bool slice=c.note>=0&&c.instrument>=0&&!engine.samples[c.instrument].synth&&engine.samples[c.instrument].sliceKeys;
    NSString* pitchText=c.value==PitchCentre?@" 00":[NSString stringWithFormat:@"%+03d",c.value-PitchCentre];
    return @[slice?[NSString stringWithFormat:@"#%02d",c.note-SliceBaseNote+1]:noteName(c.note),c.instrument>=0?[NSString stringWithFormat:@"%02d",c.instrument+1]:@"··",[NSString stringWithFormat:@"%03d",c.velocity],@[@"···",@"PAN",@"OFF",@"CHN",@"LPF",@"HPF",@"DLY",@"TIM",@"COL",@"PIT",@"REV",@"CHD",@"ACD",@"MOT",@"SHP"][std::clamp(c.effect,0,LastEffect)],c.effect==Pitch?pitchText:c.effect==Chord?@(ChordShapes[std::clamp(c.value,0,ChordCount-1)].tag):c.effect==Acid?@[@"ACC",@"SLD",@"BTH"][std::clamp(c.value,0,int(AcidBoth))]:c.effect==MotionFx?(c.value?[NSString stringWithFormat:@"M%02d",c.value]:@"OFF"):c.effect==ShapeFx?(c.value?[NSString stringWithFormat:@"S%02d",c.value]:@"OFF"):c.effect?[NSString stringWithFormat:@"%03d",c.value]:@"···"];
}
-(void)setFrameSize:(NSSize)size {
    NSSize old=self.frame.size;[super setFrameSize:size];CGFloat dx=size.width-old.width,dy=size.height-old.height;
    for(NSView* child in self.subviews){if(child==gridScroll)continue;NSRect f=child.frame;if(child==statusLabel||child==cursorLabel){f.origin.y+=dy;f.size.width+=dx;}else if(f.origin.x>=old.width-300&&f.origin.y>=175-HeaderLift)f.origin.x+=dx;child.frame=f;}
    gridScroll.frame=NSMakeRect(24,180-HeaderLift,size.width-(bankHidden?48:328),size.height-280+HeaderLift);[self layoutGrid];
}
-(void)gridClick:(NSPoint)p extending:(BOOL)extend {
    [self.window makeFirstResponder:self];if(p.x<48||p.x>=48+[self totalColumns]*156||p.y>=40+[self patternLength]*17)return;
    if(extend){if(anchorRow<0){anchorRow=selectedRow;anchorColumn=[self column];}}else [self resetSelection];
    int lane=std::clamp(int((p.x-48)/156),0,[self totalColumns]-1);[self setCursorColumn:lane*5+std::clamp(int(fmod(p.x-48,156)/30),0,4)];
    if(p.y>=40)selectedRow=std::clamp(int((p.y-40)/17),0,[self patternLength]-1);[self followStepInstrument];
}
-(void)drawGrid {
    [color(.045,.06,.075)setFill];NSRectFill(grid.bounds);int lanes=[self totalColumns];NSRect visible=grid.visibleRect;int first=std::max(0,int((NSMinX(visible)-48)/156)),last=std::min(lanes,int(std::ceil((NSMaxX(visible)-48)/156)));
    for(int lane=first;lane<last;lane++){int t=[self trackForLane:lane],n=[self noteColumnForLane:lane];double x=48+lane*156;
        [color(t==selectedTrack?.13:.08,.15,.16)setFill];NSRectFill(NSMakeRect(x,0,150,grid.bounds.size.height));
        text([trackNames[t] length]?[NSString stringWithFormat:@"%02d %@ · NOTE %d",t+1,trackNames[t],n+1]:[NSString stringWithFormat:@"TRACK %02d · NOTE %d",t+1,n+1],x+4,3,10,t==selectedTrack?accent():ink(),true);
        NSArray* headers=@[@"NOTE",@"INS",@"VEL",@"FX",@"VAL"];for(int f=0;f<5;f++)text(headers[f],x+f*30+3,23,9,ink(),true);
    }
    int c0=anchorRow<0?[self column]:std::min(anchorColumn,[self column]),c1=anchorRow<0?[self column]:std::max(anchorColumn,[self column]);
    int r0=anchorRow<0?selectedRow:std::min(anchorRow,selectedRow),r1=anchorRow<0?selectedRow:std::max(anchorRow,selectedRow);
    for(int r=0;r<[self patternLength];r++){double y=40+r*17;if(r%4==0){[color(.13,.18,.2)setFill];NSRectFill(NSMakeRect(0,y,grid.bounds.size.width,17));}if(engine.playing&&engine.playingPattern==selectedPattern&&engine.row==r){[color(.12,.32,.23)setFill];NSRectFill(NSMakeRect(0,y,grid.bounds.size.width,17));}text([NSString stringWithFormat:@"%02d",r+1],10,y+1,11,color(.5,.58,.64),true);
        for(int lane=first;lane<last;lane++){double x=48+lane*156;Cell c=[self cellAtRow:r lane:lane];
            NSArray* values=[self cellTexts:c];const bool slice=c.note>=0&&c.instrument>=0&&!engine.samples[c.instrument].synth&&engine.samples[c.instrument].sliceKeys;
            const bool missing=slice&&(c.note<SliceBaseNote||c.note-SliceBaseNote>=engine.samples[c.instrument].sliceCount());
            for(int f=0;f<5;f++){double fx=x+f*30;int col=lane*5+f;if(anchorRow>=0&&r>=r0&&r<=r1&&col>=c0&&col<=c1){[color(.17,.3,.28)setFill];NSRectFill(NSMakeRect(fx,y,30,17));}
                if(r==selectedRow&&col==[self column]){[color(.25,.45,.32)setFill];NSRectFill(NSMakeRect(fx,y,30,17));[accent()setStroke];NSFrameRect(NSMakeRect(fx,y,30,17));}
                text(values[f],fx+3,y+2,10,f==0&&missing?color(.85,.36,.3):f==0&&slice?color(.95,.76,.48):f>=3&&c.effect?accent():c.note<0?color(.42,.5,.55):ink(),true);
            }
        }
    }
}

-(void)toggleBank:(id)sender {
    if(currentTab!=TabPattern)[self showTab:TabPattern];
    bankHidden=!bankHidden;for(NSView* child in self.subviews)if(child!=gridScroll&&child.frame.origin.x>=self.bounds.size.width-300&&child.frame.origin.y>=175-HeaderLift)child.hidden=bankHidden;
    gridScroll.frame=NSMakeRect(24,180-HeaderLift,self.bounds.size.width-(bankHidden?48:328),self.bounds.size.height-280+HeaderLift);[self layoutGrid];[self syncInspector];[self setNeedsDisplay:YES];[self.window makeFirstResponder:self];
}
