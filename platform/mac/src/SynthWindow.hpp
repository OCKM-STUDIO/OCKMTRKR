// Synth-only keyboard accelerators leave the pattern editor's commands unchanged.
@protocol SynthKeys <NSObject>
-(BOOL)synthKeyEquivalent:(NSEvent*)event inWindow:(NSWindow*)window;
@end
@interface SynthWindow : EffectsWindow
@property(weak) id synthTarget;
@property(weak) NSView* categoryControl;
@property(weak) NSView* modelControl;
@property(weak) NSView* presetControl;
@end
@implementation SynthWindow
-(BOOL)performKeyEquivalent:(NSEvent*)event {
    if([self.synthTarget respondsToSelector:@selector(synthKeyEquivalent:inWindow:)]&&[(id<SynthKeys>)self.synthTarget synthKeyEquivalent:event inWindow:self])return YES;
    return [super performKeyEquivalent:event];
}
@end
