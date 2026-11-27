// Synth-only keyboard accelerators leave the pattern editor's commands unchanged.
@interface SynthWindow : EffectsWindow
@property(weak) id synthTarget;
@property(weak) NSView* categoryControl;
@property(weak) NSView* modelControl;
@property(weak) NSView* presetControl;
@end
@implementation SynthWindow
-(BOOL)performKeyEquivalent:(NSEvent*)event {
    if(event.modifierFlags&NSEventModifierFlagCommand){NSString* key=event.charactersIgnoringModifiers.lowercaseString;BOOL shift=(event.modifierFlags&NSEventModifierFlagShift)!=0;
        if([key isEqual:@"1"]||[key isEqual:@"2"]||[key isEqual:@"3"]){NSView* control=[key isEqual:@"1"]?self.categoryControl:[key isEqual:@"2"]?self.modelControl:self.presetControl;if(![control isKindOfClass:NSControl.class]||[(NSControl*)control isEnabled])[self makeFirstResponder:control];return YES;}
        // Shift is not stripped, so Shift-Command-4 arrives as "$" (key code 21), not "4".
        if(event.keyCode==21||[key isEqual:@"4"]){[NSApp sendAction:shift?@selector(useBraidsEngine:):@selector(showBraidsPage:) to:self.synthTarget from:self];return YES;}
        if(event.keyCode==23||[key isEqual:@"5"]){[NSApp sendAction:shift?@selector(usePlaitsEngine:):@selector(showPlaitsPage:) to:self.synthTarget from:self];return YES;}
        if(event.keyCode==22||[key isEqual:@"6"]){[NSApp sendAction:shift?@selector(useRingsEngine:):@selector(showRingsPage:) to:self.synthTarget from:self];return YES;}
        if(event.keyCode==26||[key isEqual:@"7"]){[NSApp sendAction:shift?@selector(useBssEngine:):@selector(showBssPage:) to:self.synthTarget from:self];return YES;}
        if(event.keyCode==28||[key isEqual:@"8"]){[NSApp sendAction:shift?@selector(useAcidEngine:):@selector(showAcidPage:) to:self.synthTarget from:self];return YES;}
        if(event.keyCode==25||[key isEqual:@"9"]){[NSApp sendAction:shift?@selector(useFmKitEngine:):@selector(showFmKitPage:) to:self.synthTarget from:self];return YES;}
        if([key isEqual:@"f"]&&shift){[NSApp sendAction:@selector(toggleSynthFavourite:) to:self.synthTarget from:self];return YES;}
        if([key isEqual:@"p"]&&shift){[NSApp sendAction:@selector(saveSynthPreset:) to:self.synthTarget from:self];return YES;}
        if([key isEqual:@"p"]){[NSApp sendAction:@selector(synthAudition:) to:self.synthTarget from:self];return YES;}
    }return [super performKeyEquivalent:event];
}
@end
