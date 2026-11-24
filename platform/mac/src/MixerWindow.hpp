// Small AppKit views for the mixer; audio state stays in Engine.
@protocol TrackMixerTarget <NSObject>
-(void)mixerKey:(NSString*)key track:(int)track;
@end
@interface MixerWindow : EffectsWindow
@property(weak) id<TrackMixerTarget> mixerTarget;
@property int activeTrack;
@end
@implementation MixerWindow
-(void)sendEvent:(NSEvent*)event {
    if(event.type==NSEventTypeKeyDown){
        id focus=self.firstResponder;
        if([focus isKindOfClass:NSControl.class]){NSInteger tag=[focus tag];if(tag>=0&&tag<Tracks)self.activeTrack=(int)tag;}
        NSString* key=event.charactersIgnoringModifiers.lowercaseString;
        if(!(event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl))&&[@[@"m",@"s",@"[",@"]",@" "]containsObject:key]){
            if(!event.isARepeat)[self.mixerTarget mixerKey:key track:self.activeTrack];return;
        }
    }
    [super sendEvent:event];
}
@end
@interface TrackMeter : NSView
@property float level;
@end
@implementation TrackMeter
-(void)drawRect:(NSRect)dirty {
    [color(.08,.12,.14)setFill];NSRectFill(self.bounds);
    // -48 dB .. 0 dB gives quieter tracks useful visible movement.
    float height=self.level>0?std::clamp((20*std::log10(self.level)+48)/48.f,0.f,1.f):0;
    [(self.level>=1?NSColor.systemOrangeColor:accent())setFill];
    NSRectFill(NSMakeRect(0,0,self.bounds.size.width,self.bounds.size.height*height));
}
@end
