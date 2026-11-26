#pragma once
#import <Cocoa/Cocoa.h>
#import <AVFoundation/AVFoundation.h>
#include "engine/SampleEditing.hpp"
using namespace tracker;
@protocol SampleEditTarget <NSObject>
-(BOOL)applySampleEdit:(SampleEdit)edit slot:(NSInteger)slot generation:(uint64_t)generation;
// The whole sample's pitch (semitones, cents), its own tempo (tenths of a BPM, 0: unknown), and
// whether it follows the project's tempo and keeps tempo and pitch independent.
-(void)setSampleTune:(int)tune fine:(int)fine bpm10:(int)bpm10 sync:(BOOL)sync stretch:(BOOL)stretch slot:(NSInteger)slot;
@end
@class SampleEditor;
@interface SampleEditWindow : NSWindow
@property(weak) SampleEditor* editor;
@property(strong) NSArray<NSView*>* controls;
@end
@interface SampleEditSlider : NSSlider
@end
@implementation SampleEditSlider
-(BOOL)acceptsFirstResponder{return YES;}
-(void)keyDown:(NSEvent*)event {
    if(event.keyCode>=123&&event.keyCode<=126){double step=(event.modifierFlags&NSEventModifierFlagOption)?1:(event.modifierFlags&NSEventModifierFlagShift)?480:48;if(event.keyCode==123||event.keyCode==125)step=-step;self.doubleValue=std::clamp(std::round(self.doubleValue)+step,self.minValue,self.maxValue);[self sendAction:self.action to:self.target];return;}[super keyDown:event];
}
@end
@interface SampleTrimHandle : NSControl
@property(weak) SampleEditor* editor;
@property BOOL endMarker;
@property CGFloat markerX;
@property CGFloat dragOffset;
@property BOOL dragRemembered;
@end
@interface SampleWaveform : NSView
@property(weak) SampleEditor* editor;
@property BOOL endMarker;
@end
@interface SamplePlayhead : NSView
@property(weak) SampleEditor* editor;
@end
@interface SampleSliceHandle : NSControl
@property(weak) SampleEditor* editor;
@property BOOL endEdge;
@property CGFloat markerX;
@property CGFloat dragOffset;
@property BOOL dragRemembered;
@end
@interface SampleEditor : NSWindowController<NSTextFieldDelegate,NSWindowDelegate> { @public
    __weak id<SampleEditTarget> target;
    std::shared_ptr<const std::vector<float>> source;
    SampleEdit draft;
    NSInteger slot;uint64_t generation;
    int zoomStart,zoomEnd,previewFrame,previewFrames,previewAnchorFrame,bpm;
    double previewAnchorHost;
    NSInteger selectedChop,selectedSlice;
    BOOL previewingSlice;
    int slicePreviewStart,slicePreviewEnd;
    NSTimer* playheadTimer;
    SamplePlayhead* playhead;
    NSArray<SampleSliceHandle*>* sliceHandles;
    NSMutableArray<NSDictionary*>* undoEdits;NSMutableArray<NSDictionary*>* redoEdits;
    NSArray<SampleEditSlider*>* sliders;NSArray<NSTextField*>* fields;
    NSButton* reverseButton;NSButton* normalizeButton;NSButton* applyButton;NSButton* undoButton;NSButton* redoButton;NSButton* previewButton;
    NSArray<SampleTrimHandle*>* handles;
    NSTextField* titleLabel;NSTextField* summary;NSTextField* zoomLabel;SampleWaveform* waveform;
    int draftTune,draftFine,draftBpm10;BOOL draftSync,draftStretch;NSStepper* tuneStepper;NSStepper* fineStepper;NSTextField* tuneValue;NSTextField* fineValue;
    NSTextField* bpmField;NSButton* syncButton;NSButton* stretchButton;
    AVAudioEngine* previewEngine;AVAudioPlayerNode* player;uint64_t previewGeneration;BOOL auditioning;
}
-(id)initWithTarget:(id<SampleEditTarget>)owner;
-(void)showSlot:(NSInteger)index sample:(const Sample&)sample name:(NSString*)name uses:(int)uses generation:(uint64_t)revision parent:(NSWindow*)parent tempo:(int)tempo;
-(void)refresh;
-(BOOL)commitFields;
-(void)preview:(id)sender;
-(void)stopPreview:(id)sender;
-(void)apply:(id)sender;
-(void)cancel:(id)sender;
-(void)undoEdit:(id)sender;
-(void)redoEdit:(id)sender;
-(void)waveFrame:(int)frame end:(BOOL)end remember:(BOOL)remember;
-(void)selectMarker:(BOOL)end;
-(void)keepMarkerVisible;
-(void)nudgeMarker:(NSEvent*)event;
-(void)zoomAction:(NSInteger)action;
-(void)layoutHandles;
-(BOOL)dropChop:(id)sender;
-(void)autoChop:(id)sender;
-(void)autoChopCount:(int)count;
-(void)clearChops:(id)sender;
-(void)deleteSelectedChop:(id)sender;
-(void)cycleChop:(BOOL)next;
-(void)selectChop:(NSInteger)index;
-(void)selectSlice:(NSInteger)index;
-(void)cycleSlice:(BOOL)next;
-(BOOL)sliceBounds:(NSInteger)index start:(int*)start end:(int*)end;
-(void)previewSlice:(id)sender;
-(void)playChop:(NSInteger)number;
-(int)renderedSliceFrames:(NSInteger)index;
-(BOOL)moveSliceEdge:(BOOL)endEdge to:(int)frame remember:(BOOL)remember;
-(int)sourceFrameForPreview:(int)frame;
-(void)keepChopVisible;
-(void)tickPlayhead:(NSTimer*)timer;
-(CGFloat)playheadX;
-(void)keepPlayheadVisible;
-(double)sourceFrameForBar:(int)barNumber;
-(int)patternForBar:(int)barNumber;
-(NSString*)barMarkForBar:(int)barNumber atEnd:(BOOL)atEnd;
-(NSString*)timeLabelForFrame:(double)frame;
-(void)drawBarMarksInWidth:(CGFloat)width height:(CGFloat)height;
@end
// Shift is not stripped from the character, so Shift-1 arrives as "!" (key code 18), not "1".
static int chopFromNumberKey(unsigned short keyCode, BOOL shift) {
    int digit=0;
    switch(keyCode){
        case 18: digit=1; break; case 19: digit=2; break; case 20: digit=3; break; case 21: digit=4; break; case 23: digit=5; break;
        case 22: digit=6; break; case 26: digit=7; break; case 28: digit=8; break; case 25: digit=9; break; case 29: digit=10; break;
        default: return 0;
    }
    return digit+(shift?10:0);
}
@implementation SampleEditWindow
-(BOOL)performKeyEquivalent:(NSEvent*)event {
    if(event.modifierFlags&NSEventModifierFlagCommand){
        if(event.keyCode==123||event.keyCode==124){[self.editor nudgeMarker:event];return YES;}
        if(event.keyCode==125||event.keyCode==126){[self.editor zoomAction:event.keyCode==126?0:1];return YES;}
        NSString* k=event.charactersIgnoringModifiers.lowercaseString;
        if([k isEqual:@"z"]){if(event.modifierFlags&NSEventModifierFlagShift)[self.editor redoEdit:nil];else [self.editor undoEdit:nil];return YES;}
        if([k isEqual:@"p"]||event.keyCode==35){if(event.modifierFlags&NSEventModifierFlagShift)[self.editor previewSlice:nil];else [self.editor preview:nil];return YES;}
        if([k isEqual:@"k"]&&!(event.modifierFlags&NSEventModifierFlagShift)){[self.editor dropChop:nil];return YES;}
        // Shift is not ignored by charactersIgnoringModifiers, so Shift-Command-8 arrives as "*" (key code 28), not "8".
        if(event.keyCode==28||[k isEqual:@"8"]){[self.editor autoChopCount:(event.modifierFlags&NSEventModifierFlagShift)?16:8];return YES;}
        // Same for the bracket keys: Shift-Command-[ arrives as "{", key code 33.
        if(event.keyCode==33||event.keyCode==30||[k isEqual:@"["]||[k isEqual:@"]"]){BOOL next=event.keyCode==30||[k isEqual:@"]"];if(event.modifierFlags&NSEventModifierFlagShift)[self.editor cycleSlice:next];else [self.editor cycleChop:next];return YES;}
        if(event.keyCode==36){[self.editor apply:nil];return YES;}
    }return [super performKeyEquivalent:event];
}
-(void)sendEvent:(NSEvent*)event {
    NSEventModifierFlags mods=event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl|NSEventModifierFlagShift);
    if(event.type==NSEventTypeKeyDown&&!event.isARepeat&&!mods&&self.editor->auditioning&&(event.keyCode==40||[event.charactersIgnoringModifiers.lowercaseString isEqual:@"k"])){[self.editor dropChop:nil];return;}
    id focus=self.firstResponder;if([focus isKindOfClass:NSTextView.class])focus=[(NSTextView*)focus delegate];
    BOOL typing=[focus isKindOfClass:NSTextField.class];
    if(event.type==NSEventTypeKeyDown&&!event.isARepeat&&!typing&&!(event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl))){
        int chop=chopFromNumberKey(event.keyCode,(event.modifierFlags&NSEventModifierFlagShift)!=0);
        if(chop){[self.editor playChop:chop];return;}
    }
    if(event.type==NSEventTypeKeyDown&&!event.isARepeat&&!mods&&!typing&&self.editor->selectedSlice>=0){
        NSString* key=event.charactersIgnoringModifiers.lowercaseString;
        if([key isEqual:@"s"]||[key isEqual:@"e"]){[self makeFirstResponder:self.editor->sliceHandles[[key isEqual:@"e"]?1:0]];return;}
        if(event.keyCode==49&&![focus isKindOfClass:NSButton.class]){[self.editor previewSlice:nil];return;}
    }
    if(event.type==NSEventTypeKeyDown&&(event.modifierFlags&NSEventModifierFlagCommand)&&(event.keyCode==28||(event.keyCode>=123&&event.keyCode<=126))){[self performKeyEquivalent:event];return;}
    if(event.type==NSEventTypeKeyDown&&event.keyCode==53){[self.editor cancel:nil];return;}
    // Command-Tab is reserved by macOS for switching apps, so this window never handles it.
    if(event.type==NSEventTypeKeyDown&&event.keyCode==48&&(event.modifierFlags&NSEventModifierFlagOption)&&!(event.modifierFlags&NSEventModifierFlagCommand)){[self.editor cycleSlice:!(event.modifierFlags&NSEventModifierFlagShift)];return;}
    if(event.type==NSEventTypeKeyDown&&event.keyCode==48&&!(event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl))){
        id focus=self.firstResponder;if([focus isKindOfClass:NSTextView.class])focus=[focus delegate];NSInteger index=[self.controls indexOfObjectIdenticalTo:focus],count=self.controls.count;
        if(count){BOOL back=event.modifierFlags&NSEventModifierFlagShift;if(index==NSNotFound)index=back?0:-1;for(NSInteger tries=0;tries<count;tries++){index=(index+(back?-1:1)+count)%count;NSView* control=self.controls[index];if([control isKindOfClass:NSControl.class]&&![(NSControl*)control isEnabled])continue;[self makeFirstResponder:control];if([control isKindOfClass:NSTextField.class])[(NSTextField*)control selectText:nil];break;}return;}
    }[super sendEvent:event];
}
@end
@implementation SampleWaveform
-(BOOL)isFlipped{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(void)drawRect:(NSRect)rect {
    SampleEditor* e=self.editor;[[NSColor colorWithCalibratedWhite:.07 alpha:1]setFill];NSRectFill(self.bounds);if(!e->source||e->zoomEnd<=e->zoomStart)return;
    int frames=int(e->source->size()/2),start=e->draft.start,end=e->draft.end<0?frames:e->draft.end;double width=self.bounds.size.width,height=self.bounds.size.height,span=e->zoomEnd-e->zoomStart;
    auto x=[&](int frame){return (frame-e->zoomStart)*width/span;};
    [[NSColor colorWithCalibratedRed:.1 green:.23 blue:.18 alpha:1]setFill];NSRectFill(NSMakeRect(x(start),0,x(end)-x(start),height));
    if(e->selectedSlice>=0){int sliceStart=0,sliceEnd=0;if([e sliceBounds:e->selectedSlice start:&sliceStart end:&sliceEnd]){[[NSColor colorWithCalibratedRed:.15 green:.35 blue:.55 alpha:.45]setFill];NSRectFill(NSMakeRect(x(sliceStart),0,std::max(1.,x(sliceEnd)-x(sliceStart)),height));}}
    NSBezierPath* wave=[NSBezierPath bezierPath];const auto& pcm=*e->source;
    for(int px=0;px<int(width);px++){int first=e->zoomStart+int(px*span/width),last=std::min(frames,e->zoomStart+int((px+1)*span/width)+1);float peak=0;
        for(int f=first;f<last;f++)peak=std::max({peak,std::abs(pcm[size_t(f)*2]),std::abs(pcm[size_t(f)*2+1])});peak=std::min(1.f,peak);
        [wave moveToPoint:NSMakePoint(px,height*.5-peak*(height*.42))];[wave lineToPoint:NSMakePoint(px,height*.5+peak*(height*.42))];
    }[[NSColor colorWithCalibratedRed:.55 green:.97 blue:.64 alpha:1]setStroke];[wave stroke];
    // Fade overlays follow playback direction, including reversed samples.
    int leftFade=e->draft.reverse?e->draft.fadeOut:e->draft.fadeIn,rightFade=e->draft.reverse?e->draft.fadeIn:e->draft.fadeOut;
    NSBezierPath* fades=[NSBezierPath bezierPath];if(leftFade){[fades moveToPoint:NSMakePoint(x(start),height-10)];[fades lineToPoint:NSMakePoint(x(start+leftFade),10)];}if(rightFade){[fades moveToPoint:NSMakePoint(x(end-rightFade),10)];[fades lineToPoint:NSMakePoint(x(end),height-10)];}    [[NSColor colorWithCalibratedRed:1 green:.75 blue:.3 alpha:1]setStroke];fades.lineWidth=2;[fades stroke];
    [e drawBarMarksInWidth:width height:height];
    for(int i=0;i<(int)e->draft.chops.size();i++){CGFloat cx=x(e->draft.chops[i]);BOOL selected=e->selectedChop==i;NSColor* chop=selected?[NSColor colorWithCalibratedRed:1 green:.78 blue:.35 alpha:1]:[NSColor colorWithCalibratedRed:.35 green:.86 blue:1 alpha:1];
        [chop setStroke];NSBezierPath* marker=[NSBezierPath bezierPath];[marker moveToPoint:NSMakePoint(cx,0)];[marker lineToPoint:NSMakePoint(cx,height)];marker.lineWidth=selected?3:1.5;[marker stroke];
        text([NSString stringWithFormat:@"%d",i+1],cx+4,8,11,chop,true);
    }
}
-(void)mouseDown:(NSEvent*)event {
    SampleEditor* e=self.editor;if(![e commitFields])return;NSPoint p=[self convertPoint:event.locationInWindow fromView:nil];
    double span=std::max(1,e->zoomEnd-e->zoomStart);int nearest=-1;double best=8;
    for(int i=0;i<(int)e->draft.chops.size();i++){double cx=(e->draft.chops[i]-e->zoomStart)*self.bounds.size.width/span;double distance=std::abs(cx-p.x);if(distance<best){best=distance;nearest=i;}}
    if(nearest>=0){[e selectChop:nearest];return;}
    int frame=e->zoomStart+int(p.x/self.bounds.size.width*span),end=e->draft.end<0?int(e->source->size()/2):e->draft.end;
    if(!e->draft.chops.empty()&&frame>e->draft.start&&frame<end){int index=0;for(int marker:e->draft.chops){if(frame<marker)break;index++;}[e selectSlice:index];return;}
    [e selectMarker:std::abs(frame-end)<std::abs(frame-e->draft.start)];
}
-(void)keyDown:(NSEvent*)event {
    SampleEditor* e=self.editor;NSString* k=event.charactersIgnoringModifiers.lowercaseString;NSEventModifierFlags mods=event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl|NSEventModifierFlagShift);
    if(!mods&&e->auditioning&&(event.keyCode==40||[k isEqual:@"k"])){[e dropChop:nil];return;}
    if(!mods&&e->selectedSlice>=0&&([k isEqual:@"s"]||[k isEqual:@"e"])){[e.window makeFirstResponder:e->sliceHandles[[k isEqual:@"e"]?1:0]];return;}
    if(!mods&&event.keyCode==49&&e->selectedSlice>=0){[e previewSlice:nil];return;}
    if(event.keyCode==51||event.keyCode==117){[e deleteSelectedChop:nil];return;}[super keyDown:event];
}
@end
@implementation SamplePlayhead
-(BOOL)isFlipped{return YES;}
-(NSView*)hitTest:(NSPoint)point{return nil;}
-(void)drawRect:(NSRect)rect {
    SampleEditor* e=self.editor;if(!e||!e->auditioning)return;
    CGFloat x=[e playheadX],width=self.bounds.size.width,height=self.bounds.size.height;
    if(x<-6||x>width+6)return;
    [[NSColor colorWithCalibratedWhite:0 alpha:.9]setStroke];NSBezierPath* shadow=[NSBezierPath bezierPath];[shadow moveToPoint:NSMakePoint(x,0)];[shadow lineToPoint:NSMakePoint(x,height)];shadow.lineWidth=5;[shadow stroke];
    [[NSColor whiteColor]setStroke];NSBezierPath* line=[NSBezierPath bezierPath];[line moveToPoint:NSMakePoint(x,0)];[line lineToPoint:NSMakePoint(x,height)];line.lineWidth=2;[line stroke];
    NSRect flag=NSMakeRect(std::clamp(x-18,2.,std::max(2.,width-40)),4,36,16);
    [[NSColor colorWithCalibratedWhite:0 alpha:.88]setFill];[[NSBezierPath bezierPathWithRoundedRect:flag xRadius:3 yRadius:3]fill];
    text(@"PLAY",flag.origin.x+4,flag.origin.y+1,11,NSColor.whiteColor,true);
}
@end
@implementation SampleTrimHandle
-(BOOL)isFlipped{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)becomeFirstResponder {SampleEditor* e=self.editor;e->selectedChop=-1;e->selectedSlice=-1;e->waveform.endMarker=self.endMarker;[e keepMarkerVisible];[e refresh];return YES;}
-(BOOL)resignFirstResponder {[self setNeedsDisplay:YES];return YES;}
-(NSRect)tabRect {return NSMakeRect(0,self.endMarker?self.bounds.size.height-25:0,self.bounds.size.width,25);}
-(NSView*)hitTest:(NSPoint)point {NSPoint p=[self convertPoint:point fromView:self.superview];return NSPointInRect(p,self.bounds)&&(NSPointInRect(p,[self tabRect])||std::abs(p.x-self.markerX)<6)?self:nil;}
-(void)drawRect:(NSRect)rect {
    BOOL selected=self.window.firstResponder==self;NSColor* color=selected?[NSColor colorWithCalibratedRed:1 green:.78 blue:.35 alpha:1]:[NSColor colorWithCalibratedRed:.66 green:.95 blue:.78 alpha:1];
    [color setStroke];NSBezierPath* line=[NSBezierPath bezierPath];[line moveToPoint:NSMakePoint(self.markerX,0)];[line lineToPoint:NSMakePoint(self.markerX,self.bounds.size.height)];line.lineWidth=selected?3:1.5;[line stroke];
    [color setFill];[[NSBezierPath bezierPathWithRoundedRect:[self tabRect] xRadius:4 yRadius:4]fill];
    SampleEditor* e=self.editor;int frame=self.endMarker?(e->draft.end<0?int(e->source->size()/2):e->draft.end):e->draft.start;
    NSString* title=self.endMarker?@"END":@"START";if(frame<e->zoomStart)title=[@"‹ " stringByAppendingString:title];else if(frame>e->zoomEnd)title=[title stringByAppendingString:@" ›"];
    [title drawAtPoint:NSMakePoint(7,[self tabRect].origin.y+5) withAttributes:@{NSFontAttributeName:[NSFont boldSystemFontOfSize:11],NSForegroundColorAttributeName:NSColor.blackColor}];
}
-(void)mouseDown:(NSEvent*)event {
    SampleEditor* e=self.editor;if(![e commitFields])return;[self.window makeFirstResponder:self];
    NSPoint p=[e->waveform convertPoint:event.locationInWindow fromView:nil];self.dragOffset=p.x-(self.frame.origin.x+self.markerX);self.dragRemembered=NO;
}
-(void)mouseDragged:(NSEvent*)event {
    SampleEditor* e=self.editor;NSPoint p=[e->waveform convertPoint:event.locationInWindow fromView:nil];
    int frame=e->zoomStart+int(std::lround((p.x-self.dragOffset)/e->waveform.bounds.size.width*(e->zoomEnd-e->zoomStart)));
    SampleEdit before=e->draft;[e waveFrame:frame end:self.endMarker remember:!self.dragRemembered];if(e->draft!=before)self.dragRemembered=YES;
}
-(void)keyDown:(NSEvent*)event {
    SampleEditor* e=self.editor;NSString* k=event.charactersIgnoringModifiers.lowercaseString;
    if([k isEqual:@"s"]||[k isEqual:@"e"]){[e selectMarker:[k isEqual:@"e"]];return;}
    if([k isEqual:@" "]){[e preview:nil];return;}
    if(event.keyCode==123||event.keyCode==124){[e nudgeMarker:event];return;}[super keyDown:event];
}
@end
@implementation SampleSliceHandle
-(BOOL)isFlipped{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)becomeFirstResponder {[self setNeedsDisplay:YES];return YES;}
-(BOOL)resignFirstResponder {[self setNeedsDisplay:YES];return YES;}
-(NSRect)tabRect {return NSMakeRect(0,self.endEdge?self.bounds.size.height-25:0,self.bounds.size.width,25);}
-(NSView*)hitTest:(NSPoint)point {if(self.hidden)return nil;NSPoint p=[self convertPoint:point fromView:self.superview];return NSPointInRect(p,self.bounds)&&(NSPointInRect(p,[self tabRect])||std::abs(p.x-self.markerX)<6)?self:nil;}
-(void)drawRect:(NSRect)rect {
    BOOL selected=self.window.firstResponder==self;NSColor* color=selected?[NSColor colorWithCalibratedRed:.45 green:.82 blue:1 alpha:1]:[NSColor colorWithCalibratedRed:.55 green:.75 blue:.95 alpha:1];
    [color setStroke];NSBezierPath* line=[NSBezierPath bezierPath];[line moveToPoint:NSMakePoint(self.markerX,0)];[line lineToPoint:NSMakePoint(self.markerX,self.bounds.size.height)];line.lineWidth=selected?3:1.5;[line stroke];
    [color setFill];[[NSBezierPath bezierPathWithRoundedRect:[self tabRect] xRadius:4 yRadius:4]fill];
    SampleEditor* e=self.editor;int frame=0,other=0;if(self.endEdge)[e sliceBounds:e->selectedSlice start:&other end:&frame];else [e sliceBounds:e->selectedSlice start:&frame end:&other];
    NSString* title=self.endEdge?@"END":@"START";if(frame<e->zoomStart)title=[@"‹ " stringByAppendingString:title];else if(frame>e->zoomEnd)title=[title stringByAppendingString:@" ›"];
    [title drawAtPoint:NSMakePoint(6,[self tabRect].origin.y+5) withAttributes:@{NSFontAttributeName:[NSFont boldSystemFontOfSize:11],NSForegroundColorAttributeName:NSColor.blackColor}];
}
-(void)mouseDown:(NSEvent*)event {
    SampleEditor* e=self.editor;if(![e commitFields])return;[self.window makeFirstResponder:self];
    NSPoint p=[e->waveform convertPoint:event.locationInWindow fromView:nil];self.dragOffset=p.x-(self.frame.origin.x+self.markerX);self.dragRemembered=NO;
}
-(void)mouseDragged:(NSEvent*)event {
    SampleEditor* e=self.editor;NSPoint p=[e->waveform convertPoint:event.locationInWindow fromView:nil];
    int frame=e->zoomStart+int(std::lround((p.x-self.dragOffset)/e->waveform.bounds.size.width*(e->zoomEnd-e->zoomStart)));
    if([e moveSliceEdge:self.endEdge to:frame remember:!self.dragRemembered])self.dragRemembered=YES;
}
-(void)keyDown:(NSEvent*)event {
    SampleEditor* e=self.editor;NSString* k=event.charactersIgnoringModifiers.lowercaseString;NSEventModifierFlags mods=event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl|NSEventModifierFlagShift);
    if(!mods&&([k isEqual:@"s"]||[k isEqual:@"e"])){[e.window makeFirstResponder:e->sliceHandles[[k isEqual:@"e"]?1:0]];return;}
    if(!mods&&event.keyCode==49){[e previewSlice:nil];return;}
    if(event.keyCode==123||event.keyCode==124){[e nudgeMarker:event];return;}[super keyDown:event];
}
@end
@implementation SampleEditor
-(id)initWithTarget:(id<SampleEditTarget>)owner {
    SampleEditWindow* window=[[SampleEditWindow alloc]initWithContentRect:NSMakeRect(0,0,860,790) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    if(!(self=[super initWithWindow:window]))return nil;target=owner;selectedChop=-1;selectedSlice=-1;bpm=120;window.editor=self;window.delegate=self;window.title=@"Sample Editor · OCKM TRKR";window.releasedWhenClosed=NO;window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];undoEdits=[NSMutableArray array];redoEdits=[NSMutableArray array];NSView* content=window.contentView;
    auto label=[&](NSString* title,NSRect frame){NSTextField* v=[NSTextField labelWithString:title];v.frame=frame;v.maximumNumberOfLines=3;v.lineBreakMode=NSLineBreakByWordWrapping;v.cell.wraps=YES;v.cell.scrollable=NO;[content addSubview:v];return v;};
    titleLabel=label(@"",NSMakeRect(20,732,820,42));
    label(@"1–0 plays chops 1–10. ⇧1–0 plays chops 11–20, and selects that slice. K drops a marker while ⌘P plays, without zooming. ⌥Tab / ⌥⇧Tab moves between chops. ⇧⌘P previews the selected chop.",NSMakeRect(20,688,820,42));
    waveform=[[SampleWaveform alloc]initWithFrame:NSMakeRect(20,482,820,204)];waveform.editor=self;[waveform setAccessibilityLabel:@"Original waveform with trim handles, chop markers, and bar marks."];[content addSubview:waveform];
    auto button=[&](NSString* title,NSRect frame,SEL action){NSButton* b=[NSButton buttonWithTitle:title target:self action:action];b.frame=frame;b.bezelStyle=NSBezelStyleRounded;[content addSubview:b];return b;};
    NSMutableArray* handleList=[NSMutableArray array];for(int i=0;i<2;i++){SampleTrimHandle* h=[[SampleTrimHandle alloc]initWithFrame:NSZeroRect];h.editor=self;h.endMarker=i;[h setAccessibilityElement:YES];[h setAccessibilityRole:NSAccessibilitySliderRole];[h setAccessibilityLabel:i?@"Trim End handle":@"Trim Start handle"];[h setAccessibilityHelp:@"Tab selects handles. Command Left/Right nudges; Command Up/Down zooms. Shift: 10 ms, Option: one frame."];[waveform addSubview:h];[handleList addObject:h];}handles=handleList;
    NSMutableArray* sliceList=[NSMutableArray array];for(int i=0;i<2;i++){SampleSliceHandle* h=[[SampleSliceHandle alloc]initWithFrame:NSZeroRect];h.editor=self;h.endEdge=i;h.hidden=YES;[h setAccessibilityElement:YES];[h setAccessibilityRole:NSAccessibilitySliderRole];[h setAccessibilityLabel:i?@"Slice end handle":@"Slice start handle"];[h setAccessibilityHelp:@"S selects the slice start, E the slice end. Command Left/Right nudges. Shift: 10 ms, Option: one frame. Space previews this slice."];[waveform addSubview:h];[sliceList addObject:h];}sliceHandles=sliceList;
    playhead=[[SamplePlayhead alloc]initWithFrame:waveform.bounds];playhead.editor=self;[playhead setAccessibilityElement:YES];[playhead setAccessibilityLabel:@"Preview playhead. K drops a chop marker at this line while the sample plays."];[waveform addSubview:playhead];
    NSMutableArray* controls=[NSMutableArray arrayWithArray:handles];[controls addObjectsFromArray:sliceHandles];
    for(int i=0;i<4;i++){NSButton* b=button(@[@"Zoom in",@"Zoom out",@"Fit trim",@"Show all"][i],NSMakeRect(20+i*105,371,100,30),@selector(zoom:));b.tag=i;[controls addObject:b];}
    zoomLabel=label(@"",NSMakeRect(450,374,390,26));
    NSButton* drop=button(@"Drop chop K",NSMakeRect(20,436,150,30),@selector(dropChop:));drop.toolTip=@"While the preview plays, drop a marker at the playhead (K). The zoom stays put.";
    NSButton* eight=button(@"8 slices ⌘8",NSMakeRect(180,436,140,30),@selector(autoChop:));eight.tag=8;eight.toolTip=@"Split the trimmed sample into 8 equal slices (Command-8).";
    NSButton* sixteen=button(@"16 slices ⇧⌘8",NSMakeRect(330,436,160,30),@selector(autoChop:));sixteen.tag=16;sixteen.toolTip=@"Split the trimmed sample into 16 equal slices (Shift-Command-8).";
    NSButton* clearChops=button(@"Clear chops",NSMakeRect(500,436,130,30),@selector(clearChops:));
    [controls addObjectsFromArray:@[drop,eight,sixteen,clearChops]];
    NSMutableArray* allSliders=[NSMutableArray array];NSMutableArray* allFields=[NSMutableArray array];
    for(int i=0;i<4;i++){
        NSString* title=@[@"Trim start",@"Trim end",@"Fade in",@"Fade out"][i];CGFloat y=i<2?329:286-(i-2)*56;CGFloat x=i==1?430:20;label(title,NSMakeRect(x,y,110,25));
        if(i>=2){SampleEditSlider* slider=[[SampleEditSlider alloc]initWithFrame:NSMakeRect(145,y,465,26)];slider.tag=i;slider.minValue=0;slider.maxValue=1;slider.continuous=NO;slider.target=self;slider.action=@selector(sliderChanged:);[slider setAccessibilityLabel:[title stringByAppendingString:@" (arrows: 1 ms, Shift: 10 ms, Option: one frame)"]];[content addSubview:slider];[allSliders addObject:slider];[controls addObject:slider];}
        NSTextField* field=[[NSTextField alloc]initWithFrame:NSMakeRect(i<2?x+110:630,y,145,26)];field.tag=i;field.delegate=self;field.target=self;field.action=@selector(fieldReturn:);[field setAccessibilityLabel:[title stringByAppendingString:@" milliseconds"]];[content addSubview:field];[allFields addObject:field];[controls addObject:field];label(@"ms",NSMakeRect(i<2?x+265:790,y,40,26));
    }sliders=allSliders;fields=allFields;
    // PITCH and FINE (the whole sample), and its tempo: Loop BPM, Sync (follow the project's
    // tempo) and Stretch (tempo and pitch independent). Applied with Apply.
    label(@"Pitch",NSMakeRect(20,194,45,22));tuneValue=label(@"",NSMakeRect(65,194,105,22));
    tuneStepper=[[NSStepper alloc]initWithFrame:NSMakeRect(170,191,19,28)];tuneStepper.minValue=-MaxTune;tuneStepper.maxValue=MaxTune;tuneStepper.increment=1;tuneStepper.valueWraps=NO;tuneStepper.target=self;tuneStepper.action=@selector(tuningChanged:);[tuneStepper setAccessibilityLabel:@"Tune, semitones"];[content addSubview:tuneStepper];
    label(@"Fine",NSMakeRect(200,194,35,22));fineValue=label(@"",NSMakeRect(235,194,85,22));
    fineStepper=[[NSStepper alloc]initWithFrame:NSMakeRect(320,191,19,28)];fineStepper.minValue=-MaxFine;fineStepper.maxValue=MaxFine;fineStepper.increment=1;fineStepper.valueWraps=NO;fineStepper.target=self;fineStepper.action=@selector(tuningChanged:);[fineStepper setAccessibilityLabel:@"Fine tune, cents"];[content addSubview:fineStepper];
    label(@"Loop BPM",NSMakeRect(360,194,70,22));
    bpmField=[[NSTextField alloc]initWithFrame:NSMakeRect(430,192,70,26)];bpmField.target=self;bpmField.action=@selector(tempoChanged:);bpmField.placeholderString=@"none";[bpmField setAccessibilityLabel:@"The loop's own tempo in BPM"];[content addSubview:bpmField];
    syncButton=[NSButton checkboxWithTitle:@"Sync" target:self action:@selector(tempoChanged:)];syncButton.frame=NSMakeRect(515,192,70,26);syncButton.toolTip=@"Follow the project's tempo.";[content addSubview:syncButton];
    stretchButton=[NSButton checkboxWithTitle:@"Stretch" target:self action:@selector(tempoChanged:)];stretchButton.frame=NSMakeRect(590,192,90,26);stretchButton.toolTip=@"Tempo and pitch independent. Off: turntable style, faster is higher.";[content addSubview:stretchButton];
    [controls addObjectsFromArray:@[tuneStepper,fineStepper,bpmField,syncButton,stretchButton]];
    reverseButton=[NSButton checkboxWithTitle:@"Reverse playback" target:self action:@selector(sampleFlagsChanged:)];reverseButton.frame=NSMakeRect(20,151,225,28);[content addSubview:reverseButton];[controls addObject:reverseButton];
    normalizeButton=[NSButton checkboxWithTitle:@"Normalise peak to −1 dB" target:self action:@selector(sampleFlagsChanged:)];normalizeButton.frame=NSMakeRect(265,151,280,28);[content addSubview:normalizeButton];[controls addObject:normalizeButton];
    NSButton* reset=button(@"Reset to original",NSMakeRect(650,150,190,30),@selector(reset:));[controls addObject:reset];
    summary=label(@"",NSMakeRect(20,100,820,48));
    label(@"S / E then ⌘← / ⌘→ moves the chop start or end. Shift is 10 ms, Option is one frame. Drag the blue handles. Space also previews it.\n⌘[ / ⌘] zooms to a marker. ⌘8 splits into 8. ⇧⌘8 splits into 16. ⌘P previews the whole sample. ⇧⌘P previews the selected chop.",NSMakeRect(20,52,820,48));
    previewButton=button(@"Preview ⌘P",NSMakeRect(20,15,140,32),@selector(preview:));NSButton* stop=button(@"Stop",NSMakeRect(170,15,85,32),@selector(stopPreview:));undoButton=button(@"Undo",NSMakeRect(285,15,90,32),@selector(undoEdit:));redoButton=button(@"Redo",NSMakeRect(385,15,90,32),@selector(redoEdit:));NSButton* cancel=button(@"Cancel",NSMakeRect(595,15,110,32),@selector(cancel:));applyButton=button(@"Apply",NSMakeRect(715,15,125,32),@selector(apply:));
    [controls addObjectsFromArray:@[previewButton,stop,undoButton,redoButton,cancel,applyButton]];window.controls=controls;return self;
}
-(void)showSlot:(NSInteger)index sample:(const Sample&)sample name:(NSString*)name uses:(int)uses generation:(uint64_t)revision parent:(NSWindow*)parent tempo:(int)tempo {
    [self stopPreview:nil];draftTune=sample.tune;draftFine=sample.fine;draftBpm10=sample.bpm10;draftSync=sample.sync;draftStretch=sample.stretch;slot=index;generation=revision;bpm=std::clamp(tempo,40,240);source=sample.original?sample.original:std::make_shared<const std::vector<float>>(sample.pcm);draft=sample.edit;zoomStart=0;zoomEnd=int(source->size()/2);selectedChop=-1;selectedSlice=-1;[undoEdits removeAllObjects];[redoEdits removeAllObjects];waveform.endMarker=NO;
    titleLabel.stringValue=[NSString stringWithFormat:@"INSTRUMENT %02ld · %@\nApplies to all %d steps using this instrument. The original file stays untouched.",index+1,name,uses];[self refresh];[self showTuning];[parent beginSheet:self.window completionHandler:nil];[self.window makeFirstResponder:handles[0]];
}
-(void)refresh {
    int frames=int(source->size()/2),end=draft.end<0?frames:draft.end,length=end-draft.start;int values[]={draft.start,end,draft.fadeIn,draft.fadeOut};
    for(int i=0;i<4;i++)fields[i].stringValue=[NSString stringWithFormat:@"%.3f",values[i]/48.];
    for(int i=0;i<2;i++){sliders[i].minValue=0;sliders[i].maxValue=length-1;sliders[i].integerValue=values[i+2];}
    [self layoutHandles];
    if(selectedChop>=(NSInteger)draft.chops.size())selectedChop=-1;
    NSInteger sliceCount=draft.chops.empty()?0:(NSInteger)draft.chops.size()+1;if(selectedSlice>=sliceCount)selectedSlice=-1;
    reverseButton.state=draft.reverse;normalizeButton.state=draft.normalize;undoButton.enabled=undoEdits.count>0;redoButton.enabled=redoEdits.count>0;applyButton.enabled=YES;
    zoomLabel.stringValue=[NSString stringWithFormat:@"View %.3f–%.3f ms",zoomStart/48.,zoomEnd/48.];
    int slices=draft.chops.empty()?0:(int)draft.chops.size()+1;
    NSString* chops=slices?[NSString stringWithFormat:@" · %d slices on this instrument",slices]:@" · no chops yet";
    if(selectedChop>=0)chops=[chops stringByAppendingFormat:@" · marker %ld at %.3f ms",(long)selectedChop+1,draft.chops[selectedChop]/48.];
    if(selectedSlice>=0){int a=0,b=0;if([self sliceBounds:selectedSlice start:&a end:&b])chops=[chops stringByAppendingFormat:@" · slice %ld %.3f–%.3f ms",(long)selectedSlice+1,a/48.,b/48.];}
    summary.stringValue=[NSString stringWithFormat:@"Kept: %.3f ms of %.3f ms · %@%@%@\n%d BPM · 1 bar = 16 sixteenths · 2 bars = 1 pattern. A 4-bar sample is 2 patterns. K drops on the PLAY cursor.",length/48.,frames/48.,draft.reverse?@"right → left":@"left → right",draft.normalize?@" · linked stereo normalisation":@"",chops,std::clamp(bpm?bpm:120,40,240)];[waveform setNeedsDisplay:YES];
}
-(void)remember {[undoEdits addObject:sampleEditDictionary(draft)];if(undoEdits.count>128)[undoEdits removeObjectAtIndex:0];[redoEdits removeAllObjects];}
-(BOOL)commitFields {
    int values[4];for(int i=0;i<4;i++){NSString* string=[fields[i].stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];NSScanner* scanner=[NSScanner scannerWithString:string];scanner.locale=[NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"];double ms=0;
        if(![scanner scanDouble:&ms]||!scanner.isAtEnd||!std::isfinite(ms)||ms<0||ms>60086){summary.stringValue=@"Enter a non-negative time in milliseconds (use a decimal point).";applyButton.enabled=NO;return NO;}values[i]=int(std::llround(ms*48));}
    int frames=int(source->size()/2);SampleEdit next{values[0],values[1]==frames?-1:values[1],values[2],values[3],draft.reverse,draft.normalize,draft.chops};constrainChops(next,frames);
    if(!validSampleEdit(next,frames)){summary.stringValue=@"Start must be before End, within the original sample. Each fade must be shorter than the kept audio.";applyButton.enabled=NO;return NO;}
    if(next!=draft){[self remember];draft=next;[self stopPreview:nil];}[self refresh];return YES;
}
-(void)controlTextDidChange:(NSNotification*)notification {applyButton.enabled=YES;}
-(void)controlTextDidEndEditing:(NSNotification*)notification {[self commitFields];}
-(void)fieldReturn:(NSTextField*)field {if([self commitFields])[self.window makeFirstResponder:field.tag<2?(NSView*)handles[field.tag]:(NSView*)sliders[field.tag-2]];}
-(void)sliderChanged:(NSSlider*)sender {
    int value=int(std::lround(sender.doubleValue));if(![self commitFields])return;[self remember];
    int frames=int(source->size()/2),end=draft.end<0?frames:draft.end;
    if(sender.tag==0)draft.start=std::clamp(value,0,end-1);
    else if(sender.tag==1){end=std::clamp(value,draft.start+1,frames);draft.end=end==frames?-1:end;}
    else if(sender.tag==2)draft.fadeIn=std::clamp(value,0,end-draft.start-1);
    else draft.fadeOut=std::clamp(value,0,end-draft.start-1);
    draft.fadeIn=std::min(draft.fadeIn,end-draft.start-1);draft.fadeOut=std::min(draft.fadeOut,end-draft.start-1);constrainChops(draft,frames);
    [self stopPreview:nil];[self refresh];
}
-(void)sampleFlagsChanged:(NSButton*)sender {
    BOOL reverse=reverseButton.state==NSControlStateValueOn,normalize=normalizeButton.state==NSControlStateValueOn;
    if(![self commitFields])return;[self remember];draft.reverse=reverse;draft.normalize=normalize;[self stopPreview:nil];[self refresh];
}
-(void)layoutHandles {
    int frames=int(source->size()/2),span=std::max(1,zoomEnd-zoomStart);CGFloat width=waveform.bounds.size.width;
    for(int i=0;i<2;i++){int frame=i?(draft.end<0?frames:draft.end):draft.start;CGFloat x=std::clamp((frame-zoomStart)*width/span,1.,width-1.);SampleTrimHandle* h=handles[i];CGFloat left=std::clamp(x-32,0.,width-64);h.frame=NSMakeRect(left,0,64,waveform.bounds.size.height);h.markerX=x-left;[h setAccessibilityValue:[NSString stringWithFormat:@"%.3f ms",frame/48.]];[h setNeedsDisplay:YES];}
    int sliceStart=0,sliceEnd=0;BOOL showSlice=[self sliceBounds:selectedSlice start:&sliceStart end:&sliceEnd];
    for(int i=0;i<2;i++){SampleSliceHandle* h=sliceHandles[i];h.hidden=!showSlice;if(!showSlice)continue;int frame=i?sliceEnd:sliceStart;CGFloat x=std::clamp((frame-zoomStart)*width/span,1.,width-1.);CGFloat left=std::clamp(x-32,0.,width-64);h.frame=NSMakeRect(left,0,64,waveform.bounds.size.height);h.markerX=x-left;[h setAccessibilityValue:[NSString stringWithFormat:@"%.3f ms",frame/48.]];[h setNeedsDisplay:YES];}
    playhead.frame=waveform.bounds;[playhead setNeedsDisplay:YES];
}
-(void)selectMarker:(BOOL)end {[self.window makeFirstResponder:handles[end?1:0]];}
-(void)keepMarkerVisible {
    int frames=int(source->size()/2),span=zoomEnd-zoomStart,frame=waveform.endMarker?(draft.end<0?frames:draft.end):draft.start;
    if(frame<zoomStart||frame>zoomEnd){zoomStart=std::clamp(frame-span/2,0,frames-span);zoomEnd=zoomStart+span;}
}
-(void)nudgeMarker:(NSEvent*)event {
    if(![self commitFields])return;int step=(event.modifierFlags&NSEventModifierFlagOption)?1:(event.modifierFlags&NSEventModifierFlagShift)?480:48;if(event.keyCode==123)step=-step;
    id focus=self.window.firstResponder;BOOL sliceStartFocus=focus==sliceHandles[0],sliceEndFocus=focus==sliceHandles[1];
    if((sliceStartFocus||sliceEndFocus)&&selectedSlice>=0){int a=0,b=0;if(![self sliceBounds:selectedSlice start:&a end:&b])return;[self moveSliceEdge:sliceEndFocus to:(sliceEndFocus?b:a)+step remember:YES];return;}
    if(selectedChop>=0&&selectedChop<(NSInteger)draft.chops.size()){
        int frames=int(source->size()/2),end=draft.end<0?frames:draft.end,previous=selectedChop==0?draft.start:draft.chops[selectedChop-1],next=selectedChop+1==(NSInteger)draft.chops.size()?end:draft.chops[selectedChop+1];
        int moved=std::clamp(draft.chops[selectedChop]+step,previous+1,next-1);if(moved==draft.chops[selectedChop])return;
        [self remember];draft.chops[selectedChop]=moved;[self keepChopVisible];[self refresh];return;
    }
    int value=waveform.endMarker?(draft.end<0?int(source->size()/2):draft.end):draft.start;
    [self waveFrame:value+step end:waveform.endMarker remember:YES];[self keepMarkerVisible];[self refresh];
}
-(void)waveFrame:(int)frame end:(BOOL)end remember:(BOOL)remember {
    if(remember&&![self commitFields])return;
    int frames=int(source->size()/2),finish=draft.end<0?frames:draft.end;SampleEdit next=draft;
    if(end){finish=std::clamp(frame,draft.start+1,frames);next.end=finish==frames?-1:finish;}else next.start=std::clamp(frame,0,finish-1);
    int maximum=finish-next.start-1;next.fadeIn=std::min(next.fadeIn,maximum);next.fadeOut=std::min(next.fadeOut,maximum);constrainChops(next,frames);
    if(next==draft)return;if(remember)[self remember];draft=next;[self stopPreview:nil];[self refresh];
}
-(void)zoom:(NSButton*)sender {[self zoomAction:sender.tag];}
-(void)zoomAction:(NSInteger)action {
    if(![self commitFields])return;int frames=int(source->size()/2),span=zoomEnd-zoomStart,center=selectedChop>=0&&selectedChop<(NSInteger)draft.chops.size()?draft.chops[selectedChop]:waveform.endMarker?(draft.end<0?frames:draft.end):draft.start;
    if(action==3){zoomStart=0;zoomEnd=frames;}else if(action==2){zoomStart=draft.start;zoomEnd=draft.end<0?frames:draft.end;}else{span=action==0?std::max(1,span/2):std::min(frames,span*2);zoomStart=std::clamp(center-span/2,0,frames-span);zoomEnd=zoomStart+span;}[self refresh];
}
-(void)reset:(id)sender {[self remember];draft={};draftTune=0;draftFine=0;[self showTuning];selectedChop=-1;selectedSlice=-1;[self stopPreview:nil];[self refresh];}
-(void)undoEdit:(id)sender {if(!undoEdits.count)return;[redoEdits addObject:sampleEditDictionary(draft)];draft=sampleEditFromDictionary(undoEdits.lastObject);[undoEdits removeLastObject];[self stopPreview:nil];[self refresh];}
-(void)redoEdit:(id)sender {if(!redoEdits.count)return;[undoEdits addObject:sampleEditDictionary(draft)];draft=sampleEditFromDictionary(redoEdits.lastObject);[redoEdits removeLastObject];[self stopPreview:nil];[self refresh];}
-(void)stopPreview:(id)sender {[playheadTimer invalidate];playheadTimer=nil;previewGeneration++;[player stop];[previewEngine stop];auditioning=NO;previewingSlice=NO;previewFrame=0;previewAnchorHost=0;previewAnchorFrame=0;[playhead setNeedsDisplay:YES];previewButton.title=@"Preview ⌘P";}
-(int)sourceFrameForPreview:(int)frame {int frames=int(source->size()/2),start=previewingSlice?slicePreviewStart:draft.start,end=previewingSlice?slicePreviewEnd:(draft.end<0?frames:draft.end),length=std::max(1,end-start);frame=std::clamp(frame,0,length-1);return draft.reverse?end-1-frame:start+frame;}
-(CGFloat)playheadX {if(!source||zoomEnd<=zoomStart)return -1;return ([self sourceFrameForPreview:previewFrame]-zoomStart)*waveform.bounds.size.width/double(zoomEnd-zoomStart);}
-(void)keepPlayheadVisible {
    if(!source)return;int frames=int(source->size()/2),span=std::max(1,zoomEnd-zoomStart),frame=[self sourceFrameForPreview:previewFrame];
    if(frame>=zoomStart&&frame<=zoomEnd)return;int next=std::clamp(frame-span/2,0,std::max(0,frames-span));if(next==zoomStart)return;
    zoomStart=next;zoomEnd=next+span;[self layoutHandles];[waveform setNeedsDisplay:YES];
}
-(double)sourceFrameForBar:(int)barNumber {if(barNumber<1)return 0;int tempo=std::clamp(bpm?bpm:120,40,240);return (barNumber-1)*(48000.0*60.0/tempo/4.0)*16.0;}
-(int)patternForBar:(int)barNumber {return barNumber<1?1:(barNumber-1)/2+1;}
-(NSString*)barMarkForBar:(int)barNumber atEnd:(BOOL)atEnd {
    if(barNumber<1)return @"";
    if(barNumber%2==1){int elapsed=barNumber-1;if(barNumber==1)return @"PAT 1";if(atEnd)return [NSString stringWithFormat:@"%d BARS · %d PATTERNS",elapsed,elapsed/2];return [NSString stringWithFormat:@"PAT %d · %d bars",[self patternForBar:barNumber],elapsed];}
    return [NSString stringWithFormat:@"BAR %d",barNumber];
}
-(NSString*)timeLabelForFrame:(double)frame {double seconds=std::max(0.0,frame/48000.0);int minutes=int(seconds)/60;double remain=seconds-minutes*60;return minutes?[NSString stringWithFormat:@"%d:%04.1f",minutes,remain]:[NSString stringWithFormat:@"%.1fs",remain];}
-(void)drawBarMarksInWidth:(CGFloat)width height:(CGFloat)height {
    if(!source||zoomEnd<=zoomStart||width<=0)return;
    int tempo=std::clamp(bpm?bpm:120,40,240),frames=int(source->size()/2);double span=zoomEnd-zoomStart,row=48000.0*60.0/tempo/4.0,bar=row*16.0,beat=row*4.0;
    auto x=[&](double frame){return (frame-zoomStart)*width/span;};double pixelsPerBar=bar/span*width;BOOL labeled=NO;
    if(pixelsPerBar>=360){[[NSColor colorWithCalibratedWhite:1 alpha:.1]setStroke];NSBezierPath* ticks=[NSBezierPath bezierPath];int first=std::max(0,(int)std::floor(zoomStart/row)),last=(int)std::ceil(zoomEnd/row);
        for(int i=first;i<=last;i++){if(i%4==0)continue;double frame=i*row;if(frame<zoomStart||frame>zoomEnd||frame>frames)continue;CGFloat px=x(frame);[ticks moveToPoint:NSMakePoint(px,height-7)];[ticks lineToPoint:NSMakePoint(px,height)];}ticks.lineWidth=1;[ticks stroke];}
    if(pixelsPerBar>=140){[[NSColor colorWithCalibratedWhite:1 alpha:.22]setStroke];NSBezierPath* beats=[NSBezierPath bezierPath];int first=std::max(0,(int)std::floor(zoomStart/beat)),last=(int)std::ceil(zoomEnd/beat);
        for(int i=first;i<=last;i++){if(i%4==0)continue;double frame=i*beat;if(frame<zoomStart||frame>zoomEnd||frame>frames)continue;CGFloat px=x(frame);[beats moveToPoint:NSMakePoint(px,14)];[beats lineToPoint:NSMakePoint(px,height)];}beats.lineWidth=1;[beats stroke];}
    int first=std::max(0,(int)std::floor((zoomStart-1)/bar)),last=(int)std::ceil(zoomEnd/bar);
    for(int i=first;i<=last;i++){double frame=i*bar;if(frame>frames+0.5||frame<zoomStart-1||frame>zoomEnd+1)continue;BOOL pattern=i%2==0;CGFloat px=x(frame);
        NSColor* color=pattern?[NSColor colorWithCalibratedRed:1 green:.86 blue:.45 alpha:.95]:[NSColor colorWithCalibratedWhite:1 alpha:.5];
        [color setStroke];NSBezierPath* line=[NSBezierPath bezierPath];[line moveToPoint:NSMakePoint(px,0)];[line lineToPoint:NSMakePoint(px,height)];line.lineWidth=pattern?2:1;[line stroke];
        if((pattern&&pixelsPerBar<18)||(!pattern&&pixelsPerBar<46))continue;labeled=YES;
        BOOL atEnd=frame>=frames-1;NSString* name=[self barMarkForBar:i+1 atEnd:atEnd];
        if(pattern&&pixelsPerBar<70)name=atEnd?[NSString stringWithFormat:@"%d BARS",i]:[NSString stringWithFormat:@"PAT %d",[self patternForBar:i+1]];
        text(name,std::min(px+4,std::max(4.,width-8)),3,10,color,true);
        if(pattern||pixelsPerBar>=80)text([self timeLabelForFrame:frame],std::min(px+4,std::max(4.,width-8)),height-14,10,[NSColor colorWithCalibratedWhite:.9 alpha:.85],true);
    }
    if(!labeled)text([self timeLabelForFrame:zoomStart],4,height-14,10,[NSColor colorWithCalibratedWhite:.9 alpha:.85],true);
}
-(void)keepChopVisible {if(selectedChop<0||selectedChop>=(NSInteger)draft.chops.size())return;int frames=int(source->size()/2),span=std::max(1,zoomEnd-zoomStart),frame=draft.chops[selectedChop];if(frame<zoomStart||frame>zoomEnd){zoomStart=std::clamp(frame-span/2,0,std::max(0,frames-span));zoomEnd=zoomStart+span;}}
-(void)zoomOntoSelectedChop {if(selectedChop<0||selectedChop>=(NSInteger)draft.chops.size()||!source)return;int frames=int(source->size()/2),frame=draft.chops[selectedChop],span=std::min(frames,1920);zoomStart=std::clamp(frame-span/2,0,std::max(0,frames-span));zoomEnd=zoomStart+span;}
-(void)selectChop:(NSInteger)index {if(index<0||index>=(NSInteger)draft.chops.size()){selectedChop=-1;[self refresh];return;}selectedChop=index;[self zoomOntoSelectedChop];[self.window makeFirstResponder:waveform];[self refresh];}
-(void)cycleChop:(BOOL)next {if(draft.chops.empty())return;NSInteger index=selectedChop<0?(next?0:(NSInteger)draft.chops.size()-1):(selectedChop+(next?1:-1)+(NSInteger)draft.chops.size())%(NSInteger)draft.chops.size();[self selectChop:index];}
-(void)tickPlayhead:(NSTimer*)timer {
    if(!auditioning)return;int frame=-1;
    if(player){AVAudioTime* node=player.lastRenderTime;AVAudioTime* played=node?[player playerTimeForNodeTime:node]:nil;if(played&&played.sampleTimeValid&&played.sampleTime>=0){frame=(int)played.sampleTime;previewAnchorFrame=frame;previewAnchorHost=NSDate.timeIntervalSinceReferenceDate;}}
    if(frame<0){if(previewAnchorHost<=0)return;frame=previewAnchorFrame+(int)std::llround((NSDate.timeIntervalSinceReferenceDate-previewAnchorHost)*48000.0);}
    if(frame<0)frame=0;if(previewFrames>0)frame=std::min(frame,previewFrames-1);previewFrame=frame;[self keepPlayheadVisible];[playhead setNeedsDisplay:YES];
}
-(BOOL)sliceBounds:(NSInteger)index start:(int*)start end:(int*)end {
    if(!source||draft.chops.empty()||index<0||index>(NSInteger)draft.chops.size())return NO;
    int frames=int(source->size()/2),regionEnd=draft.end<0?frames:draft.end;
    if(start)*start=index==0?draft.start:draft.chops[index-1];
    if(end)*end=index==(NSInteger)draft.chops.size()?regionEnd:draft.chops[index];
    return YES;
}
-(BOOL)moveSliceEdge:(BOOL)endEdge to:(int)frame remember:(BOOL)remember {
    int frames=int(source->size()/2),a=0,b=0;if(![self sliceBounds:selectedSlice start:&a end:&b])return NO;
    SampleEdit next=draft;NSInteger last=(NSInteger)draft.chops.size();
    if(!endEdge){if(selectedSlice==0)next.start=std::clamp(frame,0,b-1);else{int previous=selectedSlice==1?draft.start:draft.chops[selectedSlice-2];next.chops[selectedSlice-1]=std::clamp(frame,previous+1,b-1);}}
    else if(selectedSlice==last){int finish=std::clamp(frame,a+1,frames);next.end=finish==frames?-1:finish;}
    else{int regionEnd=draft.end<0?frames:draft.end,following=selectedSlice+1==last?regionEnd:draft.chops[selectedSlice+1];next.chops[selectedSlice]=std::clamp(frame,a+1,following-1);}
    int finish=next.end<0?frames:next.end,maximum=std::max(0,finish-next.start-1);next.fadeIn=std::min(next.fadeIn,maximum);next.fadeOut=std::min(next.fadeOut,maximum);constrainChops(next,frames);
    if(!validSampleEdit(next,frames)||next==draft)return NO;if(remember)[self remember];draft=next;[self stopPreview:nil];[self refresh];return YES;
}
-(void)selectSlice:(NSInteger)index {
    int a=0,b=0;if(![self sliceBounds:index start:&a end:&b]){selectedSlice=-1;[self refresh];return;}
    selectedSlice=index;int frames=int(source->size()/2),pad=std::max(48,(b-a)/8),span=std::min(frames,std::max(1,b-a+pad*2));
    zoomStart=std::clamp(a-pad,0,std::max(0,frames-span));zoomEnd=zoomStart+span;[self refresh];[self.window makeFirstResponder:sliceHandles[0]];
}
-(void)cycleSlice:(BOOL)next {NSInteger count=draft.chops.empty()?0:(NSInteger)draft.chops.size()+1;if(!count)return;NSInteger index=selectedSlice<0?(next?0:count-1):(selectedSlice+(next?1:-1)+count)%count;[self selectSlice:index];}
-(int)renderedSliceFrames:(NSInteger)index {
    int a=0,b=0,frames=source?int(source->size()/2):0;if(![self sliceBounds:index start:&a end:&b]||b<=a)return -1;
    SampleEdit slice=draft;slice.start=a;slice.end=b==frames?-1:b;slice.chops.clear();int length=b-a;slice.fadeIn=std::min(slice.fadeIn,std::max(0,length-1));slice.fadeOut=std::min(slice.fadeOut,std::max(0,length-1));
    std::vector<float> pcm;return renderSampleEdit(*source,slice,pcm)?(int)pcm.size()/2:-1;
}
-(BOOL)dropChop:(id)sender {
    if(!auditioning){summary.stringValue=@"Play the preview with ⌘P, then press K to drop a chop marker at the playhead.";return NO;}
    if(![self commitFields])return NO;if((int)draft.chops.size()>=MaxChops){summary.stringValue=@"This sample already has 64 slices.";return NO;}
    int frames=int(source->size()/2),marker=[self sourceFrameForPreview:previewFrame],end=draft.end<0?frames:draft.end;
    if(marker<=draft.start||marker>=end){summary.stringValue=@"The playhead is at the trim edge. Let the sample move, then drop the marker.";return NO;}
    for(int existing:draft.chops)if(existing==marker){summary.stringValue=@"A chop marker is already on this frame.";return NO;}
    [self remember];draft.chops.push_back(marker);std::sort(draft.chops.begin(),draft.chops.end());selectedChop=(NSInteger)(std::find(draft.chops.begin(),draft.chops.end(),marker)-draft.chops.begin());[self refresh];return YES;
}
-(void)autoChop:(id)sender {[self autoChopCount:(int)[(NSButton*)sender tag]];}
-(void)autoChopCount:(int)count {
    if(![self commitFields])return;int frames=int(source->size()/2);SampleEdit next=draft;if(!setEvenChops(next,frames,count)){summary.stringValue=@"The kept audio is too short to split into that many slices.";return;}
    [self remember];draft=next;selectedChop=0;selectedSlice=-1;int keptEnd=draft.end<0?frames:draft.end;zoomStart=draft.start;zoomEnd=std::max(draft.start+1,keptEnd);[self stopPreview:nil];[self refresh];
}
-(void)clearChops:(id)sender {if(![self commitFields]||draft.chops.empty())return;[self remember];draft.chops.clear();selectedChop=-1;selectedSlice=-1;[self stopPreview:nil];[self refresh];}
-(void)deleteSelectedChop:(id)sender {
    if(selectedChop<0||selectedChop>=(NSInteger)draft.chops.size()||![self commitFields])return;[self remember];draft.chops.erase(draft.chops.begin()+selectedChop);
    if(draft.chops.empty())selectedChop=-1;else if(selectedChop>=(NSInteger)draft.chops.size())selectedChop=(NSInteger)draft.chops.size()-1;[self refresh];
}
-(void)startPreviewPCM:(const std::vector<float>&)pcm {
    if(pcm.size()<2){summary.stringValue=@"Could not allocate audio for preview.";return;}
    if(!previewEngine){previewEngine=[AVAudioEngine new];player=[AVAudioPlayerNode new];[previewEngine attachNode:player];AVAudioFormat* format=[[AVAudioFormat alloc]initStandardFormatWithSampleRate:48000 channels:2];[previewEngine connect:player to:previewEngine.mainMixerNode format:format];}
    AVAudioFormat* format=[[AVAudioFormat alloc]initStandardFormatWithSampleRate:48000 channels:2];AVAudioPCMBuffer* buffer=[[AVAudioPCMBuffer alloc]initWithPCMFormat:format frameCapacity:(AVAudioFrameCount)(pcm.size()/2)];if(!buffer){summary.stringValue=@"Could not allocate audio for preview.";return;}buffer.frameLength=buffer.frameCapacity;
    previewFrames=(int)(pcm.size()/2);previewFrame=0;previewAnchorFrame=0;previewAnchorHost=NSDate.timeIntervalSinceReferenceDate;for(NSUInteger i=0;i<buffer.frameLength;i++){buffer.floatChannelData[0][i]=pcm[i*2];buffer.floatChannelData[1][i]=pcm[i*2+1];}
    NSError* error=nil;if(![previewEngine startAndReturnError:&error]){summary.stringValue=[@"Preview could not start: " stringByAppendingString:error.localizedDescription?:@"audio unavailable"];return;}
    uint64_t token=++previewGeneration;__weak SampleEditor* weak=self;
    [player scheduleBuffer:buffer completionCallbackType:AVAudioPlayerNodeCompletionDataPlayedBack completionHandler:^(AVAudioPlayerNodeCompletionCallbackType type){dispatch_async(dispatch_get_main_queue(),^{SampleEditor* strong=weak;if(strong&&strong->previewGeneration==token)[strong stopPreview:nil];});}];
    [player play];auditioning=YES;[playheadTimer invalidate];playheadTimer=[NSTimer timerWithTimeInterval:1./30 target:self selector:@selector(tickPlayhead:) userInfo:nil repeats:YES];[NSRunLoop.mainRunLoop addTimer:playheadTimer forMode:NSRunLoopCommonModes];[playhead setNeedsDisplay:YES];previewButton.title=previewingSlice?@"Stop slice":@"Stop preview ⌘P";
}
-(void)preview:(id)sender {
    if(auditioning&&!previewingSlice){[self stopPreview:nil];return;}if(![self commitFields])return;
    std::vector<float> pcm;if(!renderSampleEdit(*source,draft,pcm))return;if(auditioning)[self stopPreview:nil];previewingSlice=NO;[self startPreviewPCM:pcm];
}
-(void)playChop:(NSInteger)number {
    int a=0,b=0;if(![self sliceBounds:number-1 start:&a end:&b]){if(number>=1)summary.stringValue=[NSString stringWithFormat:@"There is no chop %ld.",(long)number];return;}
    if(![self commitFields])return;[self selectSlice:number-1];if(auditioning)[self stopPreview:nil];[self previewSlice:nil];
}
-(void)previewSlice:(id)sender {
    if(selectedSlice<0||draft.chops.empty()){summary.stringValue=@"Select a chop, then press Shift-Command-P to hear it.";return;}
    if(auditioning&&previewingSlice){[self stopPreview:nil];return;}if(![self commitFields])return;
    int a=0,b=0,frames=int(source->size()/2);if(![self sliceBounds:selectedSlice start:&a end:&b])return;
    SampleEdit slice=draft;slice.start=a;slice.end=b==frames?-1:b;slice.chops.clear();int length=b-a;slice.fadeIn=std::min(slice.fadeIn,std::max(0,length-1));slice.fadeOut=std::min(slice.fadeOut,std::max(0,length-1));
    std::vector<float> pcm;if(!renderSampleEdit(*source,slice,pcm)){summary.stringValue=@"That slice could not be previewed.";return;}
    if(auditioning)[self stopPreview:nil];previewingSlice=YES;slicePreviewStart=a;slicePreviewEnd=b;[self startPreviewPCM:pcm];
}
-(void)finish {[self stopPreview:nil];NSWindow* parent=self.window.sheetParent;if(parent)[parent endSheet:self.window];[self.window orderOut:nil];[parent makeKeyAndOrderFront:nil];[parent makeFirstResponder:parent.contentView];}
-(void)tuningChanged:(id)sender {draftTune=tuneStepper.intValue;draftFine=fineStepper.intValue;[self showTuning];}
-(void)tempoChanged:(id)sender {
    double bpm=bpmField.stringValue.doubleValue;draftBpm10=bpm>=30&&bpm<=300?int(std::lround(bpm*10)):0;
    draftSync=syncButton.state==NSControlStateValueOn;draftStretch=stretchButton.state==NSControlStateValueOn;[self showTuning];
}
-(void)showTuning {
    tuneStepper.intValue=draftTune;fineStepper.intValue=draftFine;
    tuneValue.stringValue=draftTune?[NSString stringWithFormat:@"%+d st",draftTune]:@"0";
    fineValue.stringValue=draftFine?[NSString stringWithFormat:@"%+d cents",draftFine]:@"0";
    bpmField.stringValue=draftBpm10?[NSString stringWithFormat:@"%g",draftBpm10/10.]:@"";
    syncButton.state=draftSync?NSControlStateValueOn:NSControlStateValueOff;stretchButton.state=draftStretch?NSControlStateValueOn:NSControlStateValueOff;
    syncButton.enabled=draftBpm10>0;
}
-(void)apply:(id)sender {if(![self commitFields])return;if([target applySampleEdit:draft slot:slot generation:generation]){[self tempoChanged:nil];[target setSampleTune:draftTune fine:draftFine bpm10:draftBpm10 sync:draftSync stretch:draftStretch slot:slot];[self finish];}else summary.stringValue=@"The instrument changed while this editor was open. Cancel and reopen it before editing.";}
-(void)cancel:(id)sender {[self finish];}
-(void)close {[self stopPreview:nil];[super close];}
@end
