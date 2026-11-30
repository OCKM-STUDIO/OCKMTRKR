#import <Cocoa/Cocoa.h>
#import <AudioToolbox/AudioToolbox.h>
#import <CoreMIDI/CoreMIDI.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "engine/Engine.hpp"
#include "synth/BraidsModelInfo.hpp"
#include "synth/PlaitsModelInfo.hpp"
#include "synth/RingsModelInfo.hpp"
#include "synth/BuiltInPresets.hpp"
#include "engine/MidiParser.hpp"
#include "engine/Stretch.hpp"
#include "engine/PitchDetect.hpp"
#include "engine/Loudness.hpp"
#include "project/Bounce.hpp"
#include <map>
#include <string>
#include <cstdio>
using namespace tracker;
static NSString* noteName(int n){if(n==-2)return @"OFF";if(n<0)return @"···";return [NSString stringWithFormat:@"%s%d",std::array<const char*,12>{"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"}[n%12],n/12-1];}
static NSColor* color(double r,double g,double b){return [NSColor colorWithCalibratedRed:r green:g blue:b alpha:1];}
#include "Palette.hpp"
// The palette, from the colour scheme: text, and the highlight.
static NSColor* ink(){ensureScheme();return palText;}static NSColor* accent(){ensureScheme();return palAmber;}
static NSColor* pal(NSColor* __strong& c){ensureScheme();return c;}
static void text(NSString* s,CGFloat x,CGFloat y,CGFloat size,NSColor* c,bool mono=false){
    // AppKit can return a nil font during background/display transitions. Never put nil in a dictionary literal.
    NSFont* font=mono?[NSFont monospacedSystemFontOfSize:size weight:NSFontWeightMedium]:[NSFont systemFontOfSize:size weight:NSFontWeightMedium];
    if(!font)font=[NSFont systemFontOfSize:size];
    NSMutableDictionary* attributes=[NSMutableDictionary dictionary];
    if(font)attributes[NSFontAttributeName]=font;
    NSColor* foreground=c?:NSColor.labelColor;if(foreground)attributes[NSForegroundColorAttributeName]=foreground;
    [s drawAtPoint:NSMakePoint(x,y) withAttributes:attributes];
}
#include "AudioFile.hpp"
#include "ProjectFormat.hpp"
#include "SampleEditor.hpp"
#include "engine/Automation.hpp"
#include "edit/TrackCopy.hpp"
#include "LibraryBrowser.hpp"
// Always allow keyboard traversal here, independent of macOS Full Keyboard Access.
@interface EffectsWindow : NSWindow
@property(strong) NSArray<NSView*>* effectControls;
@property(weak) NSWindow* trackerWindow;
@property(weak) id cancelTarget;
@property SEL cancelAction;
@end
@implementation EffectsWindow
-(void)sendEvent:(NSEvent*)event {
    if(event.type==NSEventTypeKeyDown&&event.keyCode==48&&!(event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl))){
        id focus=self.firstResponder;if([focus isKindOfClass:NSTextView.class])focus=[focus delegate];
        NSInteger current=[self.effectControls indexOfObjectIdenticalTo:focus];NSInteger count=self.effectControls.count;
        if(count){if(current==NSNotFound)current=(event.modifierFlags&NSEventModifierFlagShift)?0:-1;NSInteger next=current;for(NSInteger tries=0;tries<count;tries++){next=(next+((event.modifierFlags&NSEventModifierFlagShift)?-1:1)+count)%count;NSView* candidate=self.effectControls[next];if(candidate.hidden)continue;if(![candidate isKindOfClass:NSControl.class]||[(NSControl*)candidate isEnabled])break;}[self makeFirstResponder:self.effectControls[next]];if([self.effectControls[next]isKindOfClass:NSTextField.class])[(NSTextField*)self.effectControls[next]selectText:nil];return;}
    }
    if(event.type==NSEventTypeKeyDown&&event.keyCode==53){if(self.cancelTarget&&self.cancelAction){[NSApp sendAction:self.cancelAction to:self.cancelTarget from:self];return;}[self orderOut:nil];[self.trackerWindow makeKeyAndOrderFront:nil];return;}
    [super sendEvent:event];
}
@end
@interface KeyboardSlider : NSSlider
@end
@implementation KeyboardSlider
-(BOOL)acceptsFirstResponder{return YES;}
-(void)keyDown:(NSEvent*)event {
    if(event.keyCode>=123&&event.keyCode<=126){
        double step=(event.modifierFlags&NSEventModifierFlagShift)?10:1;
        if(event.keyCode==123||event.keyCode==125)step=-step;
        self.doubleValue=std::clamp(std::round(self.doubleValue)+step,self.minValue,self.maxValue);
        [self sendAction:self.action to:self.target];return;
    }
    [super keyDown:event];
}
@end
// Return/Escape from the swing slider puts note keys back on the pattern.
@interface PatternSlider : KeyboardSlider
@property(weak) NSView* patternView;
@end
@implementation PatternSlider
-(void)keyDown:(NSEvent*)event {
    if(event.keyCode==36||event.keyCode==53){[self.window makeFirstResponder:self.patternView];return;}
    [super keyDown:event];
}
@end
#include "MixerWindow.hpp"
#include "SynthWindow.hpp"
@interface SongTable : NSTableView
@property(weak) id tracker;
@end
@interface PatternGrid : NSView
@property(weak) id tracker;
@end
// The Motion section (MotionPanel.hpp): its page, top down, and its grid of steps by lanes.
@interface MotionView : NSView
@end
// The Instrument area's right side: its sections, top down.
@interface InstrumentPage : NSView
@end
@interface MotionGrid : NSView
@property(weak) id tracker;
@end
static constexpr CGFloat MotionGridLeft=48,MotionLaneWidth=165,MotionRowHeight=18,MotionGridTop=144;
// The bar along the bottom of every area (BottomBar.hpp).
@interface BottomBar : NSView
@property(weak) id tracker;
@end
// The Instrument area, drawn as on the handheld (InstrumentScreen.hpp).
@interface InstrumentScreen : NSView
@property(weak) id tracker;
@property int area;   // TabInstrument or TabMixer: which area it draws
@end
// The Jam area's clips: tracks across, patterns down (JamPanel.hpp draws and plays it).
@interface JamGrid : NSView
@property(weak) id tracker;
@end
static bool testMode=false;
// The MIDI row left the top bar for Settings (⌘,): the areas below start this much higher.
static constexpr CGFloat HeaderLift=40;
enum TrackerTab { TabProject, TabPattern, TabInstrument, TabMixer, TabJam, TabSong, TrackerTabs };
// The Instrument area's sections: the sound (synth page), effects, table and motion.
enum InstrumentSection { SectionSound, SectionEffects, SectionTable, SectionMotion, InstrumentSections };
@interface TrackerView : NSView <SampleLibraryTarget,NSTextFieldDelegate,TrackMixerTarget,SampleEditTarget,NSTableViewDataSource,NSTableViewDelegate> { @public
    Engine engine; AudioUnit unit; MIDIClientRef midiClient; MIDIPortRef midiPort; MIDIEndpointRef endpoint;
    PatternData cells;
    std::vector<PatternData> patterns;std::vector<int> patternLengths;std::array<int,Tracks> columnCounts;
    int selectedPattern,selectedNoteColumn;
    NSMutableArray<NSNumber*>* songOrder;NSPopUpButton* patternMenu;NSPopUpButton* patternLengthMenu;
    NSScrollView* gridScroll;PatternGrid* grid;
    EffectsWindow* songWindow;NSTableView* songTable;NSPopUpButton* songPatternMenu;NSTextField* songStatus;NSPopUpButton* newLengthMenu;
    int newPatternLength;   // the length new patterns start at (project format 19)
    NSMutableArray<NSString*>* patternNames;NSMutableArray<NSString*>* trackNames;   // "" for none (project format 20)
    std::array<Motion,Motions> motionData;std::array<std::string,Motions> motionNameData;NSArray* patternMotionList;   // the project's motions (format 24) and each pattern's track settings
    std::array<TrackFx,Tracks> trackEffects;   // two effect slots a track (project format 21)
    bool songPlayback;
    int selectedTrack,selectedRow,selectedInstrument,trackPage,octave; bool armed;
    int selectedField,entrySpacing,anchorRow,anchorColumn;
    NSString* numberEntry; NSTimeInterval numberTime;
    NSPopUpButton* spacingMenu; NSTextField* cursorLabel;
    NSArray* blockClipboard; int clipboardColumn;
    EffectsWindow* settingsWindow;NSPopUpButton* colourMenu;
    NSMutableArray<NSString*>* names; NSMutableArray<NSString*>* paths; NSMutableArray<NSNumber*>* demoIDs;
    PatternSlider* swingControl;NSTextField* swingLabel;
    NSPopUpButton* midiMenu; NSSlider* volume; NSStepper* tempo; NSTextField* bpmLabel;
    NSPopUpButton* instrumentMenu; NSSegmentedControl* pages;
    NSPopUpButton* rootMenu; NSButton* oneShot; NSButton* sliceKeys; NSSlider* levelControl; NSTextField* levelLabel; NSButton* recordButton; NSTextField* statusLabel;
    MidiParser parser; std::map<unsigned short,int> heldKeys;
    bool audioOK; BOOL loading; NSTimer* timer;
    NSURL* recoveryURL; NSURL* projectURL; NSDictionary* freshProject; NSURL* openingFolder;
    BOOL changed, recoveryPending, recoveryBlocked;
    NSTimeInterval lastRecovery;
    MIDIUniqueID preferredMidiID; BOOL midiDisabled;
    NSUndoManager* patternUndo;
    LibraryBrowser* libraryBrowser;
    SampleEditor* sampleEditor;NSButton* sampleEditButton;std::array<uint64_t,Instruments> sampleGenerations;
    std::array<InstrumentFX,Instruments> instrumentEffects;
    std::array<InstrumentTable,Instruments> instrumentTables;
    EffectsWindow* trackFxWindow;NSPopUpButton* trackFxTrack;NSArray<NSArray*>* trackFxRows;
    EffectsWindow* tableWindow; NSPopUpButton* shapePresetMenu; NSPopUpButton* tableInstrument; NSButton* tableOn; NSPopUpButton* tableSpeed; NSPopUpButton* tableLength; NSPopUpButton* tableLoop;
    NSArray<NSArray*>* tableCells; NSArray<NSTextField*>* tableRowLabels;
    std::array<SynthPatch,Instruments> synthPatches;
    SynthWindow* synthWindow;NSPopUpButton* synthInstrument;NSPopUpButton* synthModel;NSPopUpButton* synthCategory;
    NSMutableArray<NSDictionary*>* synthPresets;NSMutableArray<NSDictionary*>* plaitsPresets;NSMutableArray<NSDictionary*>* ringsPresets;NSMutableDictionary<NSNumber*,NSString*>* synthPresetOrigins;NSPopUpButton* synthPresetMenu;NSButton* synthSavePreset;NSPopUpButton* synthEnginePage;
    NSMutableIndexSet* synthFavourites;NSMutableIndexSet* plaitsFavourites;NSMutableIndexSet* ringsFavourites;NSUserDefaults* synthPreferences;int synthCategoryIndex,synthBrowserInstrument,synthBrowserModel,synthPage;
    NSButton* synthFavourite;NSButton* synthAuditionButton;NSTextField* synthTimbreHelp;NSTextField* synthColourHelp;NSTextField* synthModelHelp;
    NSArray<NSSlider*>* synthSliders;NSArray<NSTextField*>* synthLabels;NSButton* synthCreate;NSTextField* synthPresetLabel;NSView* sampleSettingsView;NSTextField* sampleInfo;NSArray<NSView*>* sourceViews;NSArray<NSView*>* sampleModeHidden;BOOL soundShort;
    NSSegmentedControl* soundModeBar;NSTextField* soundSlotLabel;NSArray<NSButton*>* engineButtons;NSTableView* soundList;NSArray<NSDictionary*>* soundRows;NSTextField* soundSettingsHead;NSArray<NSView*>* synthSideViews;NSTextField* sampleName;NSButton* sampleChopButton;NSTextField* sampleChopInfo;int soundMode,soundModeSlot;BOOL syncingSoundList;NSTextField* synthDescription;
    // BSS and 03: a slider for every control, shown on their pages instead of the model browser.
    NSArray<NSSlider*>* bassSliders;NSArray<NSTextField*>* bassLabels;NSArray<NSView*>* browserViews;
    std::array<TrackMix,Tracks> trackMix;
    MixerWindow* mixerWindow;
    // The six areas, as on the handheld: a tab bar (Command-1 to 6) over the area below the
    // transport. Pattern is the grid and instrument bank; the others fill tabHost.
    NSSegmentedControl* tabBar;int currentTab;NSView* tabHost;NSArray<NSView*>* patternTabViews;NSSet<NSView*>* patternHidden;NSMutableDictionary<NSNumber*,NSView*>* tabViews;
    NSTableView* patternsTable;NSTableView* tracksTable;NSPopUpButton* projectNewLength;NSTextField* projectPatternLabel;NSTextField* projectPatternName;NSPopUpButton* projectPatternLength;
    NSTextField* projectTrackLabel;NSTextField* projectTrackName;NSPopUpButton* projectTrackMotion;NSArray<NSView*>* projectControls;
    BOOL exporting;   // an audio export is running in the background
    JamGrid* jamGrid;NSPopUpButton* jamQuantiseMenu;NSTextField* jamInfo;NSArray<NSView*>* jamControls;int jamTrack,jamRow,jamQuantise,liveTracks,liveHeld;
    int motionSlot,motionRow,motionLane;NSString* motionEntry;MotionView* motionView;MotionGrid* motionGrid;NSPopUpButton* motionMenu;NSButton* motionDelete;NSTextField* motionName;NSPopUpButton* motionLength;NSTextField* motionNote;
    NSArray<NSPopUpButton*>* motionTargets;NSArray<NSButton*>* motionGlides;NSArray<NSView*>* motionControls;
    NSTableView* instrumentTable;NSSegmentedControl* sectionBar;int currentSection;NSScrollView* sectionScroll;NSMutableDictionary<NSNumber*,NSView*>* sectionViews;
    BottomBar* bottomBar;NSString* barInfo;NSArray<NSString*>* barHints;NSString* barMessage;NSTimeInterval barMessageUntil;
    NSTextField* jamWhen;NSTextField* jamClockLabel;
    InstrumentScreen* projectScreen;int projLevel,projListRow,projListTop,projPatRow,projPatTop,projTrackRow,projFxField,projStripItem;BOOL projOnStrip,projClearArmed;
    InstrumentScreen* songScreen;int songRow,songTop;
    InstrumentScreen* mixerScreen;int mixStrip,returnParam;std::array<float,Tracks+3> meterShown;
    int shapeRow,shapeCol,motionEditing,mRow,mCol,mTop,motionListItem,motionDeleteArmed;BOOL motionListOpen;
    int screenPage,synthRow,controlPage,presetRow,presetTop,heldNote;BOOL presetOpen,presetsFromChooser,synthHeld;SynthPatch presetBefore,backupPatch;id presetBeforeOrigin,backupOrigin;std::shared_ptr<Sample> backupSample;NSString* backupName;NSString* backupPath;NSNumber* backupDemo;
    InstrumentScreen* instrumentScreen;BOOL screenListFocus,screenEqOpen,chooserOpen,screenSubpage;int screenRow,screenListTop,screenFieldTop,chooserItem,chooserFamily;std::map<unsigned short,int> screenHeld;
    InstrumentPage* instrumentPage;NSMutableDictionary<NSNumber*,NSView*>* sectionHeads;NSMutableIndexSet* foldedSections;
    NSArray<KeyboardSlider*>* mixerLevels;NSArray<KeyboardSlider*>* mixerPans;
    NSArray<NSButton*>* mixerMutes;NSArray<NSButton*>* mixerSolos;
    NSArray<NSTextField*>* mixerHeaders;NSArray<NSTextField*>* mixerLevelLabels;NSArray<NSTextField*>* mixerPanLabels;
    NSArray<TrackMeter*>* mixerMeters;KeyboardSlider* mixerMaster;NSTextField* mixerMasterLabel;NSTextField* mixerStatus;
    DelaySettings delaySettings; ReverbSettings reverbSettings;
    NSPopUpButton* driveMenu; NSSlider* driveControl; NSSlider* reverbSendControl; NSSlider* eqLowControl; NSSlider* eqMidControl; NSSlider* eqFreqControl; NSSlider* eqHighControl;
    NSSlider* reverbSizeControl; NSSlider* reverbToneControl; NSSlider* reverbMixControl;
    NSTextField* driveLabel; NSTextField* reverbSendLabel; NSTextField* eqLowLabel; NSTextField* eqMidLabel; NSTextField* eqFreqLabel; NSTextField* eqHighLabel;
    NSTextField* reverbSizeLabel; NSTextField* reverbToneLabel; NSTextField* reverbMixLabel;
    EffectsWindow* effectsWindow; NSPopUpButton* effectsInstrument; NSPopUpButton* filterMenu; NSPopUpButton* delayTime;
    NSSlider* cutoffControl; NSSlider* sendControl; NSSlider* feedbackControl; NSSlider* returnControl;
    EffectsWindow* copyWindow;NSPopUpButton* copyFromPattern;NSPopUpButton* copyFromTrack;NSPopUpButton* copyToPattern;NSPopUpButton* copyToTrack;NSTextField* copySummary;NSButton* copyApply;
    EffectsWindow* fillWindow;NSPopUpButton* fillParameter;NSTextField* fillFrom;NSTextField* fillTo;NSTextField* fillSummary;NSTextField* fillRange;NSButton* fillApply;
    int fillRowStart,fillRowEnd,fillTrackStart,fillTrackEnd;
    NSTextField* cutoffLabel; NSTextField* sendLabel; NSTextField* feedbackLabel; NSTextField* returnLabel;

}
-(void)receiveStatus:(int)s data:(int)a value:(int)b;
-(void)refreshMidi;
-(void)note:(int)n velocity:(int)v;
-(void)shutdown;
-(NSDictionary*)project;
-(BOOL)restoreProject:(id)p;
-(void)markChanged;
-(BOOL)writeRecovery;
-(void)restoreSession;
-(BOOL)saveProject;
-(BOOL)startNewProject;
-(void)syncControls;
-(void)restoreRows:(NSDictionary*)snapshot;
-(void)drawGrid;
-(void)gridClick:(NSPoint)p extending:(BOOL)extend;
-(void)sendCell:(int)row track:(int)track;
-(void)syncSong;
-(int)patternLength;
-(void)setPatternLength:(int)length;
-(void)rememberRows;
-(int)totalColumns;
-(int)laneForTrack:(int)track noteColumn:(int)column;
-(int)trackForLane:(int)lane;
-(int)noteColumnForLane:(int)lane;
-(Cell&)cellAtRow:(int)row lane:(int)lane;
-(void)setCursorColumn:(int)column;
-(int)column;
-(int)usesOfInstrument:(int)instrument;

@end
static BOOL folded(TrackerView* v,int section);   // is that Instrument section folded away?
static OSStatus render(void* ref,AudioUnitRenderActionFlags*,const AudioTimeStamp*,UInt32,UInt32 n,AudioBufferList* b){
    TrackerView* v=(__bridge TrackerView*)ref;
    if(b->mNumberBuffers==1&&b->mBuffers[0].mData)v->engine.render((float*)b->mBuffers[0].mData,n);
    else for(UInt32 i=0;i<b->mNumberBuffers;i++)memset(b->mBuffers[i].mData,0,b->mBuffers[i].mDataByteSize);
    return noErr;
}
@implementation TrackerView
-(BOOL)isFlipped{return YES;}-(BOOL)acceptsFirstResponder{return YES;}
-(NSButton*)button:(NSString*)name x:(double)x y:(double)y width:(double)w action:(SEL)action {
    NSButton* b=[NSButton buttonWithTitle:name target:self action:action];b.frame=NSMakeRect(x,y,w,30);b.bezelStyle=NSBezelStyleRounded;[self addSubview:b];return b;
}
-(void)message:(NSString*)message{statusLabel.stringValue=message;barMessage=message;barMessageUntil=NSDate.timeIntervalSinceReferenceDate+2.5;[bottomBar setNeedsDisplay:YES];}
-(id)initWithFrame:(NSRect)frame {
    if(!(self=[super initWithFrame:frame]))return nil;
    entrySpacing=1;anchorRow=-1;anchorColumn=-1;columnCounts.fill(1);newPatternLength=DefaultPatternLength;patternNames=[NSMutableArray arrayWithObject:@""];trackNames=[NSMutableArray array];for(int t=0;t<Tracks;t++)[trackNames addObject:@""];patterns.resize(1);patternLengths.push_back(DefaultPatternLength);songOrder=[NSMutableArray arrayWithObject:@0];
    synthPreferences=testMode?nil:NSUserDefaults.standardUserDefaults;[self loadSynthFavourites];[self loadSynthPresets];
    patternUndo=[NSUndoManager new];patternUndo.levelsOfUndo=128;
    NSURL* support=[NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject;
    recoveryURL=[[support URLByAppendingPathComponent:@"Tracker Mac" isDirectory:YES] URLByAppendingPathComponent:@"Recovery.trkr"];
    preferredMidiID=(MIDIUniqueID)[NSUserDefaults.standardUserDefaults integerForKey:@"preferredMidiID"];
    midiDisabled=[NSUserDefaults.standardUserDefaults boolForKey:@"midiDisabled"];
    [self registerForDraggedTypes:@[NSPasteboardTypeFileURL]];
    self.wantsLayer=YES;self.layer.backgroundColor=pal(palBg).CGColor;octave=4;
    names=[@[@"Glass • demo",@"Kick • demo",@"Hat • demo",@"Bass • demo"] mutableCopy];paths=[@[@"",@"",@"",@""] mutableCopy];
    demoIDs=[@[@0,@1,@2,@3] mutableCopy];for(int i=0;i<4;i++)engine.samples[i]=demo(i);
    while(names.count<Instruments){[names addObject:@"Empty"];[paths addObject:@""];[demoIDs addObject:@(-1)];}
    [self button:@"▶ Pattern" x:24 y:70 width:90 action:@selector(play:)];
    [self button:@"■ Stop" x:120 y:70 width:85 action:@selector(stop:)];
    recordButton=[self button:@"○ Write notes" x:214 y:70 width:130 action:@selector(record:)];
    [self button:@"Panic" x:350 y:70 width:70 action:@selector(panic:)];
    bpmLabel=[NSTextField labelWithString:@"120 BPM"];bpmLabel.frame=NSMakeRect(445,77,80,22);[self addSubview:bpmLabel];
    tempo=[[NSStepper alloc]initWithFrame:NSMakeRect(526,71,20,28)];tempo.minValue=40;tempo.maxValue=240;tempo.integerValue=120;tempo.target=self;tempo.action=@selector(tempo:);[self addSubview:tempo];
    volume=[[NSSlider alloc]initWithFrame:NSMakeRect(650,74,85,24)];volume.minValue=0;volume.maxValue=100;volume.doubleValue=70;volume.target=self;volume.action=@selector(volume:);[self addSubview:volume];
    [self buildSettingsWindow];
    swingLabel=[NSTextField labelWithString:@"Swing 50% · ⌘G"];swingLabel.frame=NSMakeRect(750,77,110,22);[self addSubview:swingLabel];
    swingControl=[[PatternSlider alloc]initWithFrame:NSMakeRect(860,72,115,28)];swingControl.minValue=50;swingControl.maxValue=75;swingControl.integerValue=50;swingControl.continuous=YES;swingControl.target=self;swingControl.action=@selector(swingChanged:);swingControl.patternView=self;[swingControl setAccessibilityLabel:@"Swing percent (50 is straight)"];[self addSubview:swingControl];
    patternMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(24,144,145,28) pullsDown:NO];patternMenu.target=self;patternMenu.action=@selector(choosePattern:);[self addSubview:patternMenu];
    [self button:@"+ Pattern" x:174 y:143 width:95 action:@selector(newPattern:)];
    [self button:@"Copy… ⇧⌘C" x:274 y:143 width:95 action:@selector(showCopy:)];
    patternLengthMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(754,144,220,28) pullsDown:NO];for(int i=1;i<=Rows;i++)[patternLengthMenu addItemWithTitle:[NSString stringWithFormat:@"Length: %d %@ · ⇧⌘L",i,i==1?@"row":@"rows"]];patternLengthMenu.target=self;patternLengthMenu.action=@selector(patternLengthChanged:);[patternLengthMenu setAccessibilityLabel:@"Pattern length in rows"];patternLengthMenu.toolTip=@"1–32 rows. Shortening keeps later notes for when you extend the pattern again.";[self addSubview:patternLengthMenu];
    [self button:@"+ Column" x:374 y:143 width:100 action:@selector(addColumn:)];
    [self button:@"− Column" x:479 y:143 width:100 action:@selector(removeColumn:)];
    gridScroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(24,180,672,560)];gridScroll.hasHorizontalScroller=YES;gridScroll.hasVerticalScroller=YES;gridScroll.autohidesScrollers=NO;gridScroll.borderType=NSNoBorder;
    grid=[[PatternGrid alloc]initWithFrame:NSMakeRect(0,0,2544,584)];grid.tracker=self;gridScroll.documentView=grid;[self addSubview:gridScroll];
    instrumentMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(720,180,255,28) pullsDown:NO];instrumentMenu.target=self;instrumentMenu.action=@selector(instrument:);   // not shown: Instrument's list and the INS column choose
    rootMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(845,302,130,28) pullsDown:NO];for(int n=0;n<128;n++)[rootMenu addItemWithTitle:[NSString stringWithFormat:@"%@ (%d)",noteName(n),n]];[rootMenu selectItemAtIndex:60];rootMenu.target=self;rootMenu.action=@selector(root:);
    oneShot=[NSButton checkboxWithTitle:@"One-shot" target:self action:@selector(oneShot:)];oneShot.frame=NSMakeRect(720,344,100,26);oneShot.toolTip=@"Plays to the end, ignoring key release.";
    sliceKeys=[NSButton checkboxWithTitle:@"Slices on keys" target:self action:@selector(sliceKeys:)];sliceKeys.frame=NSMakeRect(825,344,150,26);sliceKeys.toolTip=@"Notes choose the sample's slices instead of its pitch: C-4 plays slice 1 (#01), C#4 slice 2.";[sliceKeys setAccessibilityLabel:@"Slices on keys"];
    spacingMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(584,144,165,28) pullsDown:NO];[spacingMenu setAccessibilityLabel:@"Entry spacing"];spacingMenu.toolTip=@"How far the cursor moves down after each note. 0 stays on the row, for chords.";
    for(int n=0;n<=16;n++)[spacingMenu addItemWithTitle:n==0?@"Spacing 0 · chords":[NSString stringWithFormat:@"Spacing %d",n]];
    [spacingMenu selectItemAtIndex:entrySpacing];spacingMenu.target=self;spacingMenu.action=@selector(spacing:);[self addSubview:spacingMenu];
    cursorLabel=[NSTextField labelWithString:@""];cursorLabel.frame=NSMakeRect(24,784,950,45);cursorLabel.maximumNumberOfLines=2;cursorLabel.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];cursorLabel.textColor=ink();cursorLabel.hidden=YES;[self addSubview:cursorLabel];   // its words go to the bottom bar
    statusLabel=[NSTextField labelWithString:@"Ready. Play your keyboard to hear the instrument."];statusLabel.frame=NSMakeRect(24,750,950,35);statusLabel.textColor=accent();statusLabel.font=[NSFont systemFontOfSize:12];statusLabel.hidden=YES;[self addSubview:statusLabel];
    bottomBar=[[BottomBar alloc]initWithFrame:NSMakeRect(0,frame.size.height-52,frame.size.width,52)];bottomBar.tracker=self;bottomBar.autoresizingMask=NSViewWidthSizable|NSViewMinYMargin;[self addSubview:bottomBar];
    for(NSView* v in self.subviews)if(v.frame.origin.y>=140&&v.frame.origin.y<745)[v setFrameOrigin:NSMakePoint(v.frame.origin.x,v.frame.origin.y-HeaderLift)];
    [self buildTabs];
    if(!testMode){
    AudioComponentDescription desc{kAudioUnitType_Output,kAudioUnitSubType_DefaultOutput,kAudioUnitManufacturer_Apple,0,0};
    AudioComponent component=AudioComponentFindNext(nullptr,&desc);OSStatus err=component?AudioComponentInstanceNew(component,&unit):-1;
    AudioStreamBasicDescription fmt{Rate,kAudioFormatLinearPCM,kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked,8,1,8,2,32,0};
    AURenderCallbackStruct cb{render,(__bridge void*)self};
    if(!err)err=AudioUnitSetProperty(unit,kAudioUnitProperty_StreamFormat,kAudioUnitScope_Input,0,&fmt,sizeof(fmt));
    if(!err)err=AudioUnitSetProperty(unit,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&cb,sizeof(cb));
    if(!err)err=AudioUnitInitialize(unit);if(!err)err=AudioOutputUnitStart(unit);audioOK=!err;
    if(err)[self message:[NSString stringWithFormat:@"Audio could not start (%d). Check your Mac’s sound output and reopen the app.",(int)err]];
    __weak TrackerView* weak=self;
    OSStatus me=MIDIClientCreateWithBlock(CFSTR("OCKM TRKR"),&midiClient,^(const MIDINotification*){dispatch_async(dispatch_get_main_queue(),^{[weak refreshMidi];});});
    if(!me)me=MIDIInputPortCreateWithBlock(midiClient,CFSTR("Keyboard input"),&midiPort,^(const MIDIPacketList* list,void* source){
        MIDIEndpointRef from=(MIDIEndpointRef)(uintptr_t)source;
        const MIDIPacket* packet=&list->packet[0];for(UInt32 i=0;i<list->numPackets;i++){
            NSData* bytes=[NSData dataWithBytes:packet->data length:packet->length];
            dispatch_async(dispatch_get_main_queue(),^{TrackerView* strong=weak;if(!strong||strong->endpoint!=from)return;const uint8_t* data=(const uint8_t*)bytes.bytes;for(NSUInteger j=0;j<bytes.length;j++)strong->parser.feed(data[j],[strong](int s,int a,int b){[strong receiveStatus:s data:a value:b];});});
            packet=MIDIPacketNext(packet);
        }
    });
    [self refreshMidi];if(me)[self message:@"MIDI could not start. You can still use the computer keys."];
    timer=[NSTimer scheduledTimerWithTimeInterval:1./30 repeats:YES block:^(NSTimer*){TrackerView* v=weak;if(v){[v setNeedsDisplay:YES];if(v->barMessage&&NSDate.timeIntervalSinceReferenceDate>v->barMessageUntil){v->barMessage=nil;[v->bottomBar setNeedsDisplay:YES];}[v->grid setNeedsDisplay:YES];[v refreshSongStatus];[v refreshMixerMeters];if(v->currentTab==TabMixer)[v->mixerScreen setNeedsDisplay:YES];if(v->currentTab==TabSong&&v->engine.playing)[v->songScreen setNeedsDisplay:YES];[v refreshJam];if(v->currentTab==TabInstrument&&!folded(v,SectionMotion)&&v->engine.playing)[v->motionGrid setNeedsDisplay:YES];if(v->recoveryPending&&NSDate.timeIntervalSinceReferenceDate-v->lastRecovery>2)[v writeRecovery];}}];
    }
    // Snapshot the launch state before any session is restored; New Project returns to it.
    [self syncControls];freshProject=[self project];return self;
}
-(void)refreshMidi {
    MIDIEndpointRef previous=endpoint;[midiMenu removeAllItems];[midiMenu addItemWithTitle:@"No MIDI input"];
    NSInteger pick=0,mpk=0;
    for(ItemCount i=0;i<MIDIGetNumberOfSources();i++){
        MIDIEndpointRef src=MIDIGetSource(i);CFStringRef label=nullptr;MIDIObjectGetStringProperty(src,kMIDIPropertyDisplayName,&label);
        NSString* name=label?CFBridgingRelease(label):@"MIDI keyboard";[midiMenu addItemWithTitle:name];midiMenu.lastItem.representedObject=@(src);
        MIDIUniqueID uid=0;MIDIObjectGetIntegerProperty(src,kMIDIPropertyUniqueID,&uid);
        if((preferredMidiID&&uid==preferredMidiID)||(!preferredMidiID&&src==previous))pick=midiMenu.numberOfItems-1;
        if(!mpk&&[name.lowercaseString containsString:@"mpk"])mpk=midiMenu.numberOfItems-1;
    }
    if(!pick&&!preferredMidiID&&!midiDisabled)pick=mpk;
    if(midiDisabled)pick=0;
    [midiMenu selectItemAtIndex:pick];[self selectMidi:nil];
}
-(void)refreshClicked:(id)sender{[self refreshMidi];}
// Settings (⌘,): what you set once, out of the top bar. For now, the MIDI input.
-(void)buildSettingsWindow {
    settingsWindow=[[EffectsWindow alloc]initWithContentRect:NSMakeRect(0,0,480,110) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:YES];
    settingsWindow.title=@"Settings";settingsWindow.releasedWhenClosed=NO;settingsWindow.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];NSView* content=settingsWindow.contentView;
    NSTextField* label=[NSTextField labelWithString:@"MIDI input"];label.frame=NSMakeRect(20,64,100,22);[content addSubview:label];
    midiMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(120,60,340,28) pullsDown:NO];midiMenu.target=self;midiMenu.action=@selector(selectMidi:);[midiMenu setAccessibilityLabel:@"MIDI input"];[content addSubview:midiMenu];
    NSButton* refresh=[NSButton buttonWithTitle:@"Refresh MIDI" target:self action:@selector(refreshClicked:)];refresh.bezelStyle=NSBezelStyleRounded;refresh.frame=NSMakeRect(334,18,126,32);[content addSubview:refresh];
    // Colours: the handheld's schemes, by the same names.
    [settingsWindow setContentSize:NSMakeSize(480,150)];for(NSView* c in content.subviews)[c setFrameOrigin:NSMakePoint(c.frame.origin.x,c.frame.origin.y+40)];
    NSTextField* colours=[NSTextField labelWithString:@"Colours"];colours.frame=NSMakeRect(20,22,100,22);[content addSubview:colours];
    colourMenu=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(120,18,200,28) pullsDown:NO];for(int i=0;i<MacSchemeCount;i++)[colourMenu addItemWithTitle:@(ui::Schemes[i].name)];
    ensureScheme();[colourMenu selectItemAtIndex:macSchemeIndex];colourMenu.target=self;colourMenu.action=@selector(colourChanged:);[colourMenu setAccessibilityLabel:@"Colours"];[content addSubview:colourMenu];
    settingsWindow.effectControls=@[midiMenu,refresh,colourMenu];settingsWindow.trackerWindow=self.window;
}
-(void)colourChanged:(id)sender {
    useMacScheme((int)colourMenu.indexOfSelectedItem);if(!testMode)[NSUserDefaults.standardUserDefaults setObject:@(ui::Schemes[macSchemeIndex].name) forKey:@"colourScheme"];
    self.layer.backgroundColor=pal(palBg).CGColor;tabHost.layer.backgroundColor=pal(palBg).CGColor;
    void(^redraw)(NSView*)=nil;__block __weak void(^again)(NSView*)=nil;redraw=^(NSView* v){[v setNeedsDisplay:YES];for(NSView* c in v.subviews)again(c);};again=redraw;redraw(self);
    [self message:[NSString stringWithFormat:@"Colours: %s",ui::Schemes[macSchemeIndex].name]];
}
-(void)showSettings:(id)sender {settingsWindow.trackerWindow=self.window;if(!settingsWindow.isVisible)[settingsWindow center];[settingsWindow makeKeyAndOrderFront:nil];[settingsWindow makeFirstResponder:midiMenu];}
-(void)selectMidi:(id)sender {
    MIDIEndpointRef desired=[midiMenu.selectedItem.representedObject unsignedIntValue];
    if(sender){midiDisabled=!desired;preferredMidiID=0;if(desired)MIDIObjectGetIntegerProperty(desired,kMIDIPropertyUniqueID,&preferredMidiID);[NSUserDefaults.standardUserDefaults setInteger:preferredMidiID forKey:@"preferredMidiID"];[NSUserDefaults.standardUserDefaults setBool:midiDisabled forKey:@"midiDisabled"];}
    if(desired==endpoint)return;
    if(endpoint&&midiPort)MIDIPortDisconnectSource(midiPort,endpoint);
    endpoint=0;parser={};engine.push({Command::Panic});
    if(desired&&midiPort){OSStatus e=MIDIPortConnectSource(midiPort,desired,(void*)(uintptr_t)desired);if(!e){endpoint=desired;[self message:[@"MIDI connected: " stringByAppendingString:midiMenu.title]];}else [self message:@"Could not connect to that MIDI input. Try Refresh MIDI."];}
    else if(!midiDisabled)[self message:@"MIDI disconnected. Reconnect your keyboard; it will be picked up automatically."];
}
-(void)receiveStatus:(int)s data:(int)a value:(int)b {
    if(loading||(sampleEditor&&sampleEditor.window.sheetParent))return;
    switch(s&0xf0){case 0x90:if(b)[self note:a velocity:b];else engine.push({Command::Off,0,a});break;case 0x80:engine.push({Command::Off,0,a});break;
    case 0xb0:if(a==64)engine.push({Command::Sustain,b>=64});if(a==120||a==123)engine.push({Command::Panic});break;}
    if(s==0xfa||s==0xfb)[self play:nil];if(s==0xfc)[self stop:nil];
}
-(void)note:(int)n velocity:(int)v {
    if(engine.samples[selectedInstrument].empty()){[self message:@"This slot is empty. Choose a sample (⌘B) or create a Braids or Plaits synth (⇧⌘S)."];return;}
    engine.push({Command::On,selectedTrack,n,v,selectedInstrument});
    if(armed){if(engine.playing&&engine.playingPattern!=selectedPattern)[self selectPattern:engine.playingPattern.load()];[self rememberRows];int r=std::min(engine.playing?engine.row.load():selectedRow,[self patternLength]-1);auto& cell=cells[r][selectedTrack][selectedNoteColumn];cell.note=n;cell.velocity=v;cell.instrument=selectedInstrument;[self sendCell:r track:selectedTrack];if(!engine.playing)selectedRow=(selectedRow+entrySpacing)%[self patternLength];anchorRow=-1;numberEntry=nil;[self markChanged];}
    [self syncControls];[self message:[NSString stringWithFormat:@"%@ · instrument %02d · track %d%@",noteName(n),selectedInstrument+1,selectedTrack+1,armed?@" · written":@""]];
}
-(void)play:(id)sender{songPlayback=false;engine.push({Command::Play,0,selectedPattern});[self.window makeFirstResponder:self];}
-(void)stop:(id)sender{engine.push({Command::Stop});[self message:@"Playback stopped."];[self.window makeFirstResponder:self];}
-(void)panic:(id)sender{engine.push({Command::Panic});heldKeys.clear();[self message:@"All voices stopped."];}
-(void)record:(id)sender{armed=!armed;recordButton.title=armed?@"● Writing notes":@"○ Write notes";[self.window makeFirstResponder:self];[self syncControls];}
-(void)tempo:(id)sender{engine.push({Command::Tempo,(int)tempo.integerValue});bpmLabel.stringValue=[NSString stringWithFormat:@"%ld BPM",tempo.integerValue];[self markChanged];
    // Samples that sync with Stretch on are made again for the new tempo, once the slider settles.
    if(testMode)[self restretchAll];else{[NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(restretchAll) object:nil];[self performSelector:@selector(restretchAll) withObject:nil afterDelay:.3];}}
-(void)restretchAll{for(int i=0;i<Instruments;i++)[self restretchSlot:i];}
// Brings a sample's stretched copy up to date with its settings and the tempo, in the background
// (straight away in tests). If the sample changes meanwhile the result is dropped; that change
// asks for its own.
-(void)restretchSlot:(int)i {
    if(i<0||i>=Instruments)return;const Sample& current=engine.samples[i];if(current.synth||current.empty())return;
    const int bpm=(int)tempo.integerValue;if(stretchIsCurrent(current,bpm))return;
    auto settings=std::make_shared<Sample>(sampleSettings(current));const uint64_t generation=sampleGenerations[i];
    void(^finish)(std::shared_ptr<Sample>)=^(std::shared_ptr<Sample> made){
        if(!made||generation!=self->sampleGenerations[i])return;
        [self pauseAudio];self->engine.samples[i]=std::move(*made);self->sampleGenerations[i]++;[self resumeAudio];[self syncControls];
    };
    if(testMode){auto made=std::make_shared<Sample>();finish(restretch(*settings,bpm,*made)?made:nullptr);return;}
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{auto made=std::make_shared<Sample>();if(!restretch(*settings,bpm,*made))made=nullptr;dispatch_async(dispatch_get_main_queue(),^{finish(made);});});
}
-(void)focusSwing:(id)sender {[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:swingControl];[self message:@"Swing: arrows adjust 50–75%. 50% is straight; 67% is near a triplet feel. Return or Escape goes back to notes."];}
-(void)swingChanged:(id)sender {int value=(int)std::lround(swingControl.doubleValue);swingControl.integerValue=value;swingLabel.stringValue=[NSString stringWithFormat:@"Swing %d%% · ⌘G",value];engine.push({Command::Swing,value});[self markChanged];}
-(void)volume:(id)sender{engine.push({Command::Volume,(int)volume.integerValue});[self markChanged];[self syncMixerControls];}
-(void)pauseAudio {loading=YES;if(unit)AudioOutputUnitStop(unit);engine.resetVoices();}
-(void)resumeAudio {loading=NO;if(unit&&audioOK){OSStatus e=AudioOutputUnitStart(unit);if(e){audioOK=false;[self message:@"Could not restart audio. Reopen the app."];}}}
-(void)root:(id)sender{[self pauseAudio];engine.samples[selectedInstrument].root=(int)rootMenu.indexOfSelectedItem;[self resumeAudio];[self markChanged];[self.window makeFirstResponder:self];}
-(void)sliceKeys:(id)sender{[self pauseAudio];engine.samples[selectedInstrument].sliceKeys=sliceKeys.state==NSControlStateValueOn;[self resumeAudio];[self markChanged];[self syncControls];[self.window makeFirstResponder:self];
    [self message:engine.samples[selectedInstrument].sliceKeys?[NSString stringWithFormat:@"Instrument %02d: notes choose slices. C-4 plays #01, C#4 #02; the pattern shows slice numbers.",selectedInstrument+1]:[NSString stringWithFormat:@"Instrument %02d: notes play the sample higher or lower again.",selectedInstrument+1]];}
-(void)oneShot:(id)sender{[self pauseAudio];engine.samples[selectedInstrument].oneShot=oneShot.state==NSControlStateValueOn;[self resumeAudio];[self markChanged];[self.window makeFirstResponder:self];}
-(void)audition:(id)sender{engine.push({engine.samples[selectedInstrument].synth?Command::Audition:Command::On,selectedTrack,60,100,selectedInstrument});[self.window makeFirstResponder:self];}
-(NSInteger)freeInstrument {for(int i=0;i<Instruments;i++)if(engine.samples[i].empty())return i;return -1;}
-(void)browse:(id)sender {if(!libraryBrowser)libraryBrowser=[[LibraryBrowser alloc]initWithTarget:self];NSInteger slot=engine.samples[selectedInstrument].empty()?selectedInstrument:[self freeInstrument];[libraryBrowser showForInstrument:slot>=0?slot:selectedInstrument];}
-(void)showSampleEditor:(id)sender {
    if(self.window.attachedSheet)return;
    if(engine.samples[selectedInstrument].synth||engine.samples[selectedInstrument].empty()){[self message:@"Choose a loaded sample instrument to edit. Braids and Plaits sounds have their own synth editor."];return;}
    [self stop:nil];[libraryBrowser stopPreview:nil];[libraryBrowser.window orderOut:nil];[synthWindow orderOut:nil];[effectsWindow orderOut:nil];[mixerWindow orderOut:nil];[songWindow orderOut:nil];
    if(!sampleEditor)sampleEditor=[[SampleEditor alloc]initWithTarget:self];
    [sampleEditor showSlot:selectedInstrument sample:engine.samples[selectedInstrument] name:names[selectedInstrument] uses:[self usesOfInstrument:selectedInstrument] generation:sampleGenerations[selectedInstrument] parent:self.window tempo:(int)tempo.integerValue];
}
-(BOOL)applySampleEdit:(SampleEdit)edit slot:(NSInteger)slot generation:(uint64_t)generation {
    if(slot<0||slot>=Instruments||generation!=sampleGenerations[slot]||engine.samples[slot].synth||engine.samples[slot].empty())return NO;
    if(edit==engine.samples[slot].edit)return YES;
    Sample prepared;if(!prepareSampleEdit(engine.samples[slot],edit,prepared))return NO;
    // The first chops switch the instrument to slices on keys: chopping is nearly always for that.
    const bool firstChops=engine.samples[slot].edit.chops.empty()&&!edit.chops.empty()&&!prepared.sliceKeys;if(firstChops)prepared.sliceKeys=true;
    [self pauseAudio];engine.samples[slot]=std::move(prepared);sampleGenerations[slot]++;[self resumeAudio];[self markChanged];[self syncControls];
    int slices=(int)engine.samples[slot].slices.size();
    if(slices&&firstChops){[self message:[NSString stringWithFormat:@"Instrument %02ld has %d slices, and now plays them from notes: C-4 is #01, C#4 #02. Untick Slices on keys to play it by pitch again.",slot+1,slices]];return YES;}
    [self message:slices?[NSString stringWithFormat:@"Instrument %02ld keeps %d slices. With Slices on keys, C-4 plays #01, C#4 #02. The original file is untouched.",slot+1,slices]:[NSString stringWithFormat:@"Sample edits applied to instrument %02ld. Original file untouched; reopen the editor to adjust or reset.",slot+1]];return YES;
}
-(void)setSampleTune:(int)tune fine:(int)fine bpm10:(int)bpm10 sync:(BOOL)sync stretch:(BOOL)stretch slot:(NSInteger)slot {
    if(slot<0||slot>=Instruments||engine.samples[slot].synth)return;
    tune=std::clamp(tune,-MaxTune,MaxTune);fine=std::clamp(fine,-MaxFine,MaxFine);bpm10=bpm10>=300&&bpm10<=3000?bpm10:0;sync=sync&&bpm10>0;
    Sample& s=engine.samples[slot];
    if(tune==s.tune&&fine==s.fine&&bpm10==s.bpm10&&sync==s.sync&&stretch==s.stretch)return;
    [self pauseAudio];s.tune=tune;s.fine=fine;s.bpm10=bpm10;s.sync=sync;s.stretch=stretch;sampleGenerations[slot]++;[self resumeAudio];[self markChanged];[self syncControls];
    [self restretchSlot:(int)slot];
}
-(BOOL)loadInstrumentURL:(NSURL*)url slot:(NSInteger)i {
    if(i<0||i>=Instruments)return NO;
    int uses=[self usesOfInstrument:(int)i];
    if(uses&&!testMode){NSAlert* alert=[NSAlert new];alert.messageText=[NSString stringWithFormat:@"Replace instrument %02ld?",(long)i+1];alert.informativeText=[NSString stringWithFormat:@"%d steps use this instrument. They will all play the new sample. Choose an empty slot to keep the existing sound.",uses];[alert addButtonWithTitle:@"Replace"];[alert addButtonWithTitle:@"Cancel"];if([alert runModal]!=NSAlertFirstButtonReturn)return NO;}
    Sample sample;NSString* error=nil;if(!loadSample(url,sample,&error)){[self message:error];if(!testMode){NSAlert* alert=[NSAlert new];alert.messageText=@"Sample could not be loaded";alert.informativeText=error;[alert runModal];}return NO;}
    sample.oneShot=engine.samples[i].oneShot;   // a new sample starts unsliced and untuned
    // ROOT is the note it really is, so notes are real pitches; no clear pitch (drums, noise): C4.
    const double pitch=detectPitch(sample.pcm);sample.root=pitch<0?60:std::clamp(int(std::lround(pitch)),0,127);
    sample.bpm10=guessBpm10(url.lastPathComponent.UTF8String,int(sample.pcm.size()/2),(int)tempo.integerValue);   // its own tempo, guessed
    [self pauseAudio];engine.samples[i]=std::move(sample);sampleGenerations[i]++;[self resumeAudio];names[i]=url.lastPathComponent;paths[i]=url.path;demoIDs[i]=@(-1);selectedInstrument=(int)i;[self syncControls];[self markChanged];
    [self matchLevel:(int)i];
    [self message:[NSString stringWithFormat:@"Loaded instrument %02ld: %@ (%@). Choose a step, then play with Write notes on or click Use on step.",(long)i+1,url.lastPathComponent,pitch<0?@"no clear pitch: C4 plays it as recorded":[NSString stringWithFormat:@"it's %@",noteName(engine.samples[i].root)]]];
    return YES;
}
-(BOOL)loadLibraryURL:(NSURL*)url instrument:(NSInteger)i {
    if(![self loadInstrumentURL:url slot:i])return NO;
    [self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self];
    // From the Instrument screen: back on it, on CHOP, the next thing you'll want.
    if(currentTab==TabInstrument&&instrumentScreen){chooserOpen=NO;screenPage=0;screenListFocus=NO;auto f=[self screenFields];screenRow=int(std::find(f.begin(),f.end(),IChop)-f.begin());
        [self.window makeFirstResponder:instrumentScreen];[instrumentScreen setNeedsDisplay:YES];[self message:[NSString stringWithFormat:@"Loaded %@ · Return chops it",names[i]]];}
    return YES;
}
-(NSArray<NSString*>*)instrumentSlotTitles {
    NSMutableArray* titles=[NSMutableArray array];for(int i=0;i<Instruments;i++)[titles addObject:[NSString stringWithFormat:@"%02d — %@",i+1,names[i]]];return titles;
}
-(NSURL*)dropURL:(id<NSDraggingInfo>)info {
    NSArray* urls=[info.draggingPasteboard readObjectsForClasses:@[NSURL.class] options:@{NSPasteboardURLReadingFileURLsOnlyKey:@YES}];
    NSURL* url=urls.firstObject;return url.isFileURL&&[libraryExtensions()containsObject:url.pathExtension.lowercaseString]?url:nil;
}
-(NSDragOperation)draggingEntered:(id<NSDraggingInfo>)info{return [self dropURL:info]?NSDragOperationCopy:NSDragOperationNone;}
-(BOOL)performDragOperation:(id<NSDraggingInfo>)info {
    NSURL* url=[self dropURL:info];if(!url)return NO;NSInteger slot=-1;
    for(int i=0;i<Instruments;i++)if([paths[i]isEqual:url.path]){slot=i;break;}
    if(slot<0){slot=[self freeInstrument];if(slot<0){[self message:@"All 48 instrument slots are full. Open Sample Library and choose an instrument slot to replace."];return NO;}if(![self loadInstrumentURL:url slot:slot])return NO;}
    selectedInstrument=(int)slot;NSPoint p=[self convertPoint:info.draggingLocation fromView:nil];
    NSPoint gp=[grid convertPoint:p fromView:self];if(NSPointInRect(p,gridScroll.frame)&&gp.x>=48&&gp.x<48+[self totalColumns]*156&&gp.y>=40&&gp.y<40+[self patternLength]*17){[self gridClick:gp extending:NO];selectedInstrument=(int)slot;[self useInstrument:nil];}
    [self syncControls];return YES;
}
-(void)page:(id)sender {[self resetSelection];trackPage=(int)pages.selectedSegment;selectedTrack=trackPage*4+selectedTrack%4;[self.window makeFirstResponder:self];[self setNeedsDisplay:YES];}
-(void)instrument:(id)sender {selectedInstrument=(int)instrumentMenu.indexOfSelectedItem;[self syncControls];[self.window makeFirstResponder:self];}
-(void)useInstrument:(id)sender {
    if(engine.samples[selectedInstrument].empty()){[self message:@"Choose a sample (⌘B) or create a Braids or Plaits synth (⇧⌘S) in this slot first."];return;}
    [self rememberRows];auto& c=cells[selectedRow][selectedTrack][selectedNoteColumn];if(c.note<0)c.note=60;c.instrument=selectedInstrument;
    [self sendCell:selectedRow track:selectedTrack];[self markChanged];[self.window makeFirstResponder:self];
    [self message:[NSString stringWithFormat:@"Step %02d · track %02d now uses instrument %02d.",selectedRow+1,selectedTrack+1,selectedInstrument+1]];
}
-(void)noteOffStep:(id)sender { [self rememberRows];cells[selectedRow][selectedTrack][selectedNoteColumn]={-2,100,-1};[self sendCell:selectedRow track:selectedTrack];[self markChanged];[self.window makeFirstResponder:self];}
-(void)clear:(id)sender{[self rememberRows];for(int r=0;r<[self patternLength];r++){cells[r][selectedTrack]={};[self sendCell:r track:selectedTrack];}[self markChanged];[self syncControls];[self message:@"All note columns in this track cleared. Command-Z undoes this."];}
-(void)demoPattern:(id)sender {
    [self rememberRows];for(int r=0;r<[self patternLength];r++)cells[r]={};
    for(int r=0;r<[self patternLength];r++)for(int t=0;t<Tracks;t++){int note=-1;if(t==0&&r%4==0)note=std::array<int,8>{60,64,67,72,67,64,62,59}[r/4];if(t==1&&r%4==0)note=60;if(t==2&&r%2==0)note=60;if(t==3&&r%8==0)note=48+(r>=16?5:0);cells[r][t][0]={note,85,note>=0?t:-1};[self sendCell:r track:t];}
    [self markChanged];[self syncControls];[self message:@"Demo pattern ready. Press Play. Instruments 01–04, tracks 01–04."];
}
-(NSDictionary*)project {
    NSMutableArray* instruments=[NSMutableArray array];for(int i=0;i<Instruments;i++){NSString* kind=!engine.samples[i].synth?@"sample":@(synthTypeKey(synthPatches[i].engine));[instruments addObject:@{@"path":paths[i],@"root":@(engine.samples[i].root),@"oneShot":@(engine.samples[i].oneShot),@"demo":demoIDs[i],@"filter":@(instrumentEffects[i].filter),@"cutoff":@(instrumentEffects[i].cutoff),@"send":@(instrumentEffects[i].send),@"level":@(instrumentEffects[i].level),@"drive":@(instrumentEffects[i].drive),@"driveType":@(driveTypeKey(instrumentEffects[i].driveType)),@"reverb":@(instrumentEffects[i].reverb),@"eqLow":@(instrumentEffects[i].eqLow),@"eqMid":@(instrumentEffects[i].eqMid),@"eqFreq":@(instrumentEffects[i].eqFreq),@"eqHigh":@(instrumentEffects[i].eqHigh),@"table":tableDictionary(instrumentTables[i]),@"sampleEdit":sampleEditDictionary(engine.samples[i].edit),@"type":kind,@"synth":synthDictionary(synthPatches[i]),@"keys":engine.samples[i].sliceKeys?@"slices":@"pitch",@"tune":@(engine.samples[i].tune),@"fine":@(engine.samples[i].fine),@"bpm":@(engine.samples[i].bpm10/10.),@"sync":@(engine.samples[i].sync?1:0),@"stretch":@(engine.samples[i].stretch?1:0)}];}
    patterns[selectedPattern]=cells;NSMutableArray* bank=[NSMutableArray array];for(const auto& pattern:patterns)[bank addObject:patternDictionary(pattern)];
    NSMutableArray* counts=[NSMutableArray array];for(int count:columnCounts)[counts addObject:@(count)];
    NSMutableArray* mix=[NSMutableArray array];for(auto m:trackMix)[mix addObject:@{@"level":@(m.level),@"pan":@(m.pan),@"mute":@(m.mute),@"solo":@(m.solo)}];
    NSMutableArray* lengths=[NSMutableArray array];for(int length:patternLengths)[lengths addObject:@(length)];
    NSMutableArray* motionSettings=[NSMutableArray array];
    for(size_t i=0;i<patterns.size();i++){if(i<patternMotionList.count)[motionSettings addObject:patternMotionList[i]];else{NSMutableArray* row=[NSMutableArray array];for(int t=0;t<Tracks;t++)[row addObject:@(-1)];[motionSettings addObject:row];}}
    return @{@"version":@25,@"motions":motionDictionaries(motionData,motionNameData),@"patternMotions":motionSettings,@"trackFx":[self trackFxList],@"patternNames":[self patternNameList],@"trackNames":[trackNames copy],@"newPatternLength":@(newPatternLength),@"reverb":@{@"size":@(reverbSettings.size),@"tone":@(reverbSettings.tone),@"mix":@(reverbSettings.mix)},@"patternLengths":lengths,@"mixer":mix,@"swing":@(swingControl.integerValue),@"delay":@{@"division":@(delaySettings.division),@"feedback":@(delaySettings.feedback),@"mix":@(delaySettings.mix)},@"bpm":@(tempo.integerValue),@"volume":@(volume.integerValue),@"instruments":instruments,@"patterns":bank,@"columns":counts,@"song":songOrder};
}
-(void)markChanged {changed=YES;recoveryPending=YES;self.window.documentEdited=YES;}
-(BOOL)write:(NSDictionary*)p to:(NSURL*)url {
    NSError* error=nil;NSData* data=[NSJSONSerialization dataWithJSONObject:p options:NSJSONWritingPrettyPrinted error:&error];
    if(!data||![data writeToURL:url options:NSDataWritingAtomic error:&error]){[self message:[@"Could not save: " stringByAppendingString:error.localizedDescription?:@"Unknown error"]];return NO;}return YES;
}
-(BOOL)writeRecovery {
    lastRecovery=NSDate.timeIntervalSinceReferenceDate;
    if(recoveryBlocked)return NO;
    NSError* error=nil;
    if(![NSFileManager.defaultManager createDirectoryAtURL:recoveryURL.URLByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:&error]){[self message:[@"Recovery could not be saved: " stringByAppendingString:error.localizedDescription]];return NO;}
    NSMutableDictionary* p=[[self project] mutableCopy];p[@"savedProjectPath"]=projectURL.path?:@"";p[@"hasUnsavedChanges"]=@(changed);
    if(![self write:p to:recoveryURL])return NO;recoveryPending=NO;return YES;
}
-(void)restoreSession {
    // Projects were .trackermac before .trkr: carry an old recovery file over once, keeping the original.
    if(![NSFileManager.defaultManager fileExistsAtPath:recoveryURL.path]){
        NSURL* legacy=[[recoveryURL URLByDeletingPathExtension] URLByAppendingPathExtension:@"trackermac"];
        if([legacy isEqual:recoveryURL]||![NSFileManager.defaultManager fileExistsAtPath:legacy.path]||![NSFileManager.defaultManager copyItemAtURL:legacy toURL:recoveryURL error:nil])return;
    }
    NSData* data=[NSData dataWithContentsOfURL:recoveryURL];id p=data?[NSJSONSerialization JSONObjectWithData:data options:0 error:nil]:nil;
    NSString* lastPath=[p isKindOfClass:NSDictionary.class]?p[@"savedProjectPath"]:nil;openingFolder=[lastPath isKindOfClass:NSString.class]&&lastPath.length?[NSURL fileURLWithPath:lastPath].URLByDeletingLastPathComponent:nil;
    BOOL restored=[self restoreProject:p];openingFolder=nil;
    if(!restored){recoveryBlocked=YES;recoveryPending=NO;[self message:@"Last session could not be restored (a sample may be missing). Recovery is preserved; use Open to load a project."];return;}
    if([p[@"version"]intValue]<12){NSURL* backup=[recoveryURL.URLByDeletingLastPathComponent URLByAppendingPathComponent:[NSString stringWithFormat:@"Recovery-v%d-%@.trkr",[p[@"version"]intValue],NSUUID.UUID.UUIDString]];NSError* error=nil;if(![NSFileManager.defaultManager copyItemAtURL:recoveryURL toURL:backup error:&error]){recoveryBlocked=YES;recoveryPending=NO;[self message:@"Session restored, but the old-format backup could not be saved. Save a new project manually."];return;}}
    NSString* path=p[@"savedProjectPath"];if([path isKindOfClass:NSString.class]&&path.length)projectURL=[NSURL fileURLWithPath:path];
    changed=[p[@"hasUnsavedChanges"] isKindOfClass:NSNumber.class]?[p[@"hasUnsavedChanges"] boolValue]:YES;
    self.window.documentEdited=changed;recoveryPending=NO;
    [self message:@"Your last session is restored. Playback is stopped."];
}
// One name per pattern, "" for none; patterns made since the names were last set have none.
-(NSArray*)trackFxList {NSMutableArray* all=[NSMutableArray array];for(const auto& slots:trackEffects){NSMutableArray* two=[NSMutableArray array];for(const auto& f:slots)[two addObject:@[@(trackFxKey(f.type)),@(f.a),@(f.b),@(f.c)]];[all addObject:two];}return all;}
-(void)sendTrackFx:(int)t slot:(int)k {const TrackFxSlot& f=trackEffects[t][k];engine.push({Command::TrackEffect,t,k,f.type,f.a,f.b,f.c});}
-(NSArray*)patternNameList {NSMutableArray* names=[NSMutableArray array];for(size_t i=0;i<patterns.size();i++)[names addObject:i<patternNames.count?patternNames[i]:@""];return names;}
// Names (project format 20): printable, up to 16 characters, "" clears one.
-(BOOL)setPatternName:(NSString*)name index:(int)i {
    name=[name stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
    if(i<0||i>=(int)patterns.size()||name.length>MaxNameLength)return NO;for(NSUInteger k=0;k<name.length;k++){unichar c=[name characterAtIndex:k];if(c<0x20||c>0x7e)return NO;}
    patternNames=[[self patternNameList]mutableCopy];patternNames[i]=name;[self markChanged];[self syncSong];return YES;
}
-(BOOL)setTrackName:(NSString*)name index:(int)t {
    name=[name stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
    if(t<0||t>=Tracks||name.length>MaxNameLength)return NO;for(NSUInteger k=0;k<name.length;k++){unichar c=[name characterAtIndex:k];if(c<0x20||c>0x7e)return NO;}
    trackNames[t]=name;[self markChanged];[grid setNeedsDisplay:YES];return YES;
}
-(void)askName:(BOOL)track {
    NSAlert* a=[NSAlert new];a.messageText=track?[NSString stringWithFormat:@"Name track %02d",selectedTrack+1]:[NSString stringWithFormat:@"Name pattern %02d",selectedPattern+1];
    a.informativeText=@"Up to 16 letters, numbers and symbols. Leave it empty for no name.";
    NSTextField* f=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,240,24)];f.stringValue=track?trackNames[selectedTrack]:[self patternNameList][selectedPattern];a.accessoryView=f;
    [a addButtonWithTitle:@"Name"];[a addButtonWithTitle:@"Cancel"];a.window.initialFirstResponder=f;
    [a beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r){if(r!=NSAlertFirstButtonReturn)return;
        BOOL ok=track?[self setTrackName:f.stringValue index:self->selectedTrack]:[self setPatternName:f.stringValue index:self->selectedPattern];
        [self message:ok?@"Named.":@"Names are up to 16 letters, numbers and symbols."];[self.window makeFirstResponder:self];}];
}
-(void)namePattern:(id)sender {[self askName:NO];}
-(void)nameTrack:(id)sender {[self askName:YES];}
-(NSString*)patternTitle:(int)i {NSString* n=i<(int)patternNames.count?patternNames[i]:@"";return n.length?[NSString stringWithFormat:@"Pattern %02d · %@",i+1,n]:[NSString stringWithFormat:@"Pattern %02d",i+1];}
-(void)rememberRows {NSDictionary* snapshot=@{@"index":@(selectedPattern),@"length":@([self patternLength]),@"rows":patternDictionary(cells)};[[patternUndo prepareWithInvocationTarget:self]restoreRows:snapshot];[patternUndo setActionName:@"Pattern edit"];}
-(void)restoreRows:(NSDictionary*)snapshot {
    int target=[snapshot[@"index"]intValue];[self selectPattern:target];[self rememberRows];cells=patternFromDictionary(snapshot[@"rows"]);patternLengths[target]=[snapshot[@"length"]intValue];engine.push({Command::PatternLength,target,patternLengths[target]});
    for(const auto& row:cells)for(int t=0;t<Tracks;t++)for(int col=0;col<NoteColumns;col++)if(row[t][col].note!=-1||row[t][col].instrument!=-1||row[t][col].effect)columnCounts[t]=std::max(columnCounts[t],col+1);
    for(int r=0;r<Rows;r++)for(int t=0;t<Tracks;t++)[self sendCell:r track:t];[self markChanged];[self syncControls];
}
-(void)save:(id)sender{[self saveProject];}
-(void)undoPattern:(id)sender{[patternUndo undo];}
-(void)redoPattern:(id)sender{[patternUndo redo];}
-(BOOL)validateMenuItem:(NSMenuItem*)item{if(self.window.attachedSheet)return NO;if(item.action==@selector(undoPattern:))return patternUndo.canUndo;if(item.action==@selector(redoPattern:))return patternUndo.canRedo;return YES;}

-(BOOL)saveProject {
    NSSavePanel* panel=[NSSavePanel savePanel];panel.nameFieldStringValue=projectURL?[[projectURL.lastPathComponent stringByDeletingPathExtension] stringByAppendingPathExtension:@"trkr"]:@"My pattern.trkr";if(projectURL)panel.directoryURL=projectURL.URLByDeletingLastPathComponent;
    if([panel runModal]!=NSModalResponseOK)return NO;
    if(![self write:[self project] to:panel.URL])return NO;
    projectURL=panel.URL;changed=NO;self.window.documentEdited=NO;
    if(!recoveryBlocked)[self writeRecovery];
    [self message:@"Project saved. Keep its sample files in place."];return YES;
}
-(BOOL)restoreProject:(id)input {
    NSDictionary* p=normalizeProject(input);if(!p){[self message:@"That is not a valid OCKM TRKR project (supported versions: 1–16)."];return NO;}
    std::array<Sample,Instruments> samples;NSMutableArray* newNames=[NSMutableArray array];NSMutableArray* newPaths=[NSMutableArray array];NSMutableArray* newDemos=[NSMutableArray array];
    for(int i=0;i<Instruments;i++){
        id inst=p[@"instruments"][i];NSString* path=inst[@"path"];int demoID=[inst[@"demo"]intValue];NSString* error=nil;
        if(synthEngineOf([inst[@"type"]UTF8String])>=0){samples[i].synth=true;const int kind=synthEngineOf([inst[@"type"]UTF8String]);int model=[inst[@"synth"][@"model"]intValue];[newNames addObject:usesControls(kind)?@(synthEngineName(kind)):[NSString stringWithFormat:@"%s · %s",synthEngineName(kind),kind==PlaitsEngine?plaitsModelNames[model]:kind==RingsEngine?ringsModelNames[model]:synthModelNames[model]]];}
        else if(path.length){NSString* found=findSampleFile(path,openingFolder?openingFolder:projectURL.URLByDeletingLastPathComponent);if(found)path=found;
            if(!loadSample([NSURL fileURLWithPath:path],samples[i],&error)){[self message:[NSString stringWithFormat:@"Could not load %@. %@",path.lastPathComponent,error]];return NO;}[newNames addObject:path.lastPathComponent];}
        else if(demoID>=0){samples[i]=demo(demoID);[newNames addObject:@[@"Glass • demo",@"Kick • demo",@"Hat • demo",@"Bass • demo"][demoID]];}
        else [newNames addObject:@"Empty"];
        samples[i].root=[inst[@"root"]intValue];samples[i].oneShot=[inst[@"oneShot"]boolValue];
        if(!samples[i].synth){samples[i].sliceKeys=[inst[@"keys"]isEqual:@"slices"];samples[i].tune=[inst[@"tune"]intValue];samples[i].fine=[inst[@"fine"]intValue];
            samples[i].bpm10=int(std::lround([inst[@"bpm"]doubleValue]*10));samples[i].sync=[inst[@"sync"]boolValue];samples[i].stretch=[inst[@"stretch"]boolValue];}
        SampleEdit edit=sampleEditFromDictionary(inst[@"sampleEdit"]);if(edit!=SampleEdit{}){Sample processed;if(!prepareSampleEdit(samples[i],edit,processed)){[self message:[NSString stringWithFormat:@"Sample edits no longer fit instrument %02d. Its source file may have changed.",i+1]];return NO;}samples[i]=std::move(processed);}
        if(!samples[i].synth&&!samples[i].empty()&&!stretchIsCurrent(samples[i],[p[@"bpm"]intValue])){Sample made;if(restretch(samples[i],[p[@"bpm"]intValue],made))samples[i]=std::move(made);}
        [newPaths addObject:path];[newDemos addObject:@(demoID)];
    }
    engine.push({Command::Stop});[self pauseAudio];engine.samples=std::move(samples);for(auto& generation:sampleGenerations)generation++;names=newNames;paths=newPaths;demoIDs=newDemos;
    for(int i=0;i<Instruments;i++){id fx=p[@"instruments"][i];SynthPatch patch=synthFromDictionary(fx[@"synth"]);if(synthEngineOf([fx[@"type"]UTF8String])>=0)patch.engine=synthEngineOf([fx[@"type"]UTF8String]);synthPatches[i]=patch;[self sendSynthPatch:i];{InstrumentFX& e=instrumentEffects[i];e={[fx[@"filter"]intValue],[fx[@"cutoff"]intValue],[fx[@"send"]intValue],[fx[@"level"]intValue]};
        e.drive=[fx[@"drive"]intValue];e.driveType=DriveSoft;for(int t=0;t<DriveTypes;t++)if([fx[@"driveType"]isEqual:@(driveTypeKey(t))])e.driveType=t;e.reverb=[fx[@"reverb"]intValue];
        e.eqLow=[fx[@"eqLow"]intValue];e.eqMid=[fx[@"eqMid"]intValue];e.eqFreq=[fx[@"eqFreq"]intValue];e.eqHigh=[fx[@"eqHigh"]intValue];}
        instrumentTables[i]=tableFromDictionary(fx[@"table"]);sendTable(engine,i,instrumentTables[i]);[self sendInstrumentEffects:i];}
    for(int t=0;t<Tracks;t++){id m=p[@"mixer"][t];trackMix[t]={[m[@"level"]intValue],[m[@"pan"]intValue],[m[@"mute"]boolValue],[m[@"solo"]boolValue]};[self sendTrackMix:t];}
    id d=p[@"delay"];delaySettings={[d[@"division"]intValue],[d[@"feedback"]intValue],[d[@"mix"]intValue]};[self sendDelayEffects];
    id rv=p[@"reverb"];reverbSettings={[rv[@"size"]intValue],[rv[@"tone"]intValue],[rv[@"mix"]intValue]};[self sendReverbEffects];
    newPatternLength=[p[@"newPatternLength"]intValue];patternNames=[p[@"patternNames"]mutableCopy];trackNames=[p[@"trackNames"]mutableCopy];
    for(int t=0;t<Tracks;t++)for(int k=0;k<TrackFxSlots;k++){NSArray* e=p[@"trackFx"][t][k];trackEffects[t][k]={trackFxFromKey([e[0]UTF8String]),[e[1]intValue],[e[2]intValue],[e[3]intValue]};[self sendTrackFx:t slot:k];}
    patterns.clear();for(id pattern in p[@"patterns"])patterns.push_back(patternFromDictionary(pattern));patternLengths.clear();for(NSNumber* length in p[@"patternLengths"])patternLengths.push_back(length.intValue);selectedPattern=0;selectedNoteColumn=0;cells=patterns[0];
    for(int t=0;t<Tracks;t++)columnCounts[t]=[p[@"columns"][t]intValue];songOrder=[p[@"song"]mutableCopy];engine.installPatterns(patterns,patternLengths);[self sendSong];
    patternMotionList=p[@"patternMotions"];motionData={};motionNameData={};
    {std::array<Motion,Motions> motions;std::vector<std::array<int,Tracks>> byPattern;if(motionsFromProject(p,patterns.size(),motions,byPattern)){motionData=motions;for(NSDictionary* d in p[@"motions"])motionNameData[size_t([d[@"slot"]intValue])]=[d[@"name"]UTF8String];engine.installMotions(motions,byPattern);}}
    swingControl.integerValue=[p[@"swing"]intValue];[self swingChanged:nil];
    tempo.integerValue=[p[@"bpm"]intValue];[self tempo:nil];volume.integerValue=[p[@"volume"]intValue];[self volume:nil];selectedTrack=0;selectedRow=0;selectedInstrument=0;trackPage=0;pages.selectedSegment=0;selectedField=0;anchorRow=-1;numberEntry=nil;
    [synthPresetOrigins removeAllObjects];[self resumeAudio];[self syncControls];[patternUndo removeAllActions];changed=NO;self.window.documentEdited=NO;return YES;
}
-(BOOL)keepChangesBefore:(NSString*)action {
    if(!changed)return YES;
    NSAlert* alert=[NSAlert new];alert.messageText=@"Keep your current pattern?";alert.informativeText=[action stringByAppendingString:@" replaces this session. Save a project file to keep it."];[alert addButtonWithTitle:@"Save…"];[alert addButtonWithTitle:@"Cancel"];[alert addButtonWithTitle:@"Discard changes"];NSModalResponse choice=[alert runModal];
    if(choice==NSAlertSecondButtonReturn)return NO;if(choice==NSAlertFirstButtonReturn&&![self saveProject])return NO;return YES;
}
// A failed recovery is retained separately before a new session replaces it.
-(BOOL)preserveBlockedRecovery {
    if(!recoveryBlocked)return YES;
    NSURL* backup=[recoveryURL.URLByDeletingLastPathComponent URLByAppendingPathComponent:[NSString stringWithFormat:@"Unrestored-%@.trkr",NSUUID.UUID.UUIDString]];NSError* error=nil;
    if(![NSFileManager.defaultManager copyItemAtURL:recoveryURL toURL:backup error:&error])return NO;recoveryBlocked=NO;return YES;
}
-(void)open:(id)sender {
    if(![self keepChangesBefore:@"Opening another project"])return;
    NSOpenPanel* panel=[NSOpenPanel openPanel];if([panel runModal]!=NSModalResponseOK)return;
    NSData* d=[NSData dataWithContentsOfURL:panel.URL];id p=d?[NSJSONSerialization JSONObjectWithData:d options:0 error:nil]:nil;
    openingFolder=panel.URL.URLByDeletingLastPathComponent;BOOL opened=[self restoreProject:p];openingFolder=nil;
    if(!opened)return;projectURL=panel.URL;
    if(![self preserveBlockedRecovery]){[self message:@"Project opened, but the previous recovery could not be backed up. Save this project manually."];return;}
    [self writeRecovery];[self message:@"Project opened."];
}
-(void)newProject:(id)sender {
    if(![self keepChangesBefore:@"Starting a new project"])return;
    [self startNewProject];
}
-(BOOL)startNewProject {
    if(![self restoreProject:freshProject])return NO;projectURL=nil;
    if(![self preserveBlockedRecovery]){[self message:@"New project started, but the previous recovery could not be backed up. Save this project manually."];return YES;}
    [self writeRecovery];[self message:@"New project. Instruments 01–04 hold the demo sounds; the pattern is empty."];return YES;
}
-(void)syncControls {
    [instrumentMenu removeAllItems];for(int i=0;i<Instruments;i++)[instrumentMenu addItemWithTitle:[NSString stringWithFormat:@"%02d  %@",i+1,names[i]]];[instrumentMenu selectItemAtIndex:selectedInstrument];
    [rootMenu selectItemAtIndex:engine.samples[selectedInstrument].root];oneShot.state=engine.samples[selectedInstrument].oneShot?NSControlStateValueOn:NSControlStateValueOff;
    sampleEditButton.enabled=!engine.samples[selectedInstrument].synth&&!engine.samples[selectedInstrument].empty();
    rootMenu.enabled=!engine.samples[selectedInstrument].synth;oneShot.enabled=rootMenu.enabled;
    sliceKeys.state=engine.samples[selectedInstrument].sliceKeys?NSControlStateValueOn:NSControlStateValueOff;sliceKeys.enabled=rootMenu.enabled&&!engine.samples[selectedInstrument].empty();
    selectedRow=std::min(selectedRow,[self patternLength]-1);trackPage=selectedTrack/4;selectedNoteColumn=std::min(selectedNoteColumn,columnCounts[selectedTrack]-1);[self syncSong];[self layoutGrid];
    NSString* field=@[@"NOTE",@"INSTRUMENT",@"VELOCITY",@"EFFECT",@"FX VALUE"][selectedField];
    NSString* hint=@[@"A W S E D F… notes · . note off · Return toggles writing · ⌘K pitches this step (K)",@"Type 01–48 · Option-arrows change slot",@"Type 001–127 · Option-arrows adjust loudness",@"P PAN · O OFFSET · C CHANCE · L LOW-PASS · H HIGH-PASS · D DELAY · T TIMBRE · B COLOUR · K PITCH",@"000–100: pan / chance / filter / delay / synth · OFF 000–099% · PIT: semitones 00–24, minus for down"][selectedField];
    cursorLabel.stringValue=[NSString stringWithFormat:@"P%02d%@ / ROW %02d / TRACK %02d.%d / %@%@ · %@\n%@",selectedPattern+1,[[self patternNameList][selectedPattern] length]?[@" " stringByAppendingString:[self patternNameList][selectedPattern]]:@"",selectedRow+1,selectedTrack+1,selectedNoteColumn+1,field,anchorRow>=0?@" · BLOCK SELECTED":@"",armed?@"WRITING NOTES":@"AUDITION ONLY",hint];
    if(currentTab==TabPattern)[self setBarInfo:[NSString stringWithFormat:@"P%02d · ROW %02d · TRACK %02d.%d · %@%@ · %@",selectedPattern+1,selectedRow+1,selectedTrack+1,selectedNoteColumn+1,field,anchorRow>=0?@" · BLOCK":@"",hint] hints:@[@"A W S E…",@"notes",@"Return",armed?@"stop writing":@"write notes",@"⌥ arrows",@"change",@"⇧ arrows",@"select",@"Space",@"play",@"Tab",@"column",@"?",@"all keys"]];
    [self syncEffectsControls];[self syncTableControls];[self syncSynthControls];[self syncMixerControls];[self syncInstrumentList];[self syncProjectTab];if(currentTab==TabInstrument&&motionGrid)[self syncMotionSection];[grid setNeedsDisplay:YES];[instrumentScreen setNeedsDisplay:YES];[projectScreen setNeedsDisplay:YES];[songScreen setNeedsDisplay:YES];[mixerScreen setNeedsDisplay:YES];[self setNeedsDisplay:YES];
}
-(void)followStepInstrument {int i=cells[selectedRow][selectedTrack][selectedNoteColumn].instrument;if(i>=0)selectedInstrument=i;[self syncControls];}
-(void)mouseDown:(NSEvent*)event {[self.window makeFirstResponder:self];}
#include "SongPanel.hpp"
#include "PatternGrid.hpp"
#include "PatternEditing.hpp"
#include "EffectsPanel.hpp"
#include "FillPanel.hpp"
#include "CopyPanel.hpp"
#include "TablePanel.hpp"
#include "TrackFxPanel.hpp"
#include "SynthPanel.hpp"
#include "SoundChooser.hpp"
#include "InstrumentScreen.hpp"
#include "BottomBar.hpp"
#include "MixerScreen.hpp"
#include "SongScreen.hpp"
#include "ProjectScreen.hpp"
#include "MixerPanel.hpp"
#include "ProjectPanel.hpp"
#include "JamPanel.hpp"
#include "MotionPanel.hpp"
#include "ExportPanel.hpp"
// ---- The six areas ----
-(void)buildTabs {
    tabViews=[NSMutableDictionary dictionary];currentTab=TabPattern;jamQuantise=2;liveTracks=0xFFFF;motionSlot=-1;
    NSMutableArray* area=[NSMutableArray array];for(NSView* v in self.subviews)if(v.frame.origin.y>=140-HeaderLift&&v.frame.origin.y<745)[area addObject:v];
    // As on the handheld, no buttons above the grid: a line saying where you are (drawn in drawRect),
    // and the keys do the rest ([ ] spacing, Z X octave, ⌘[ ] columns, ⇧⌘C copy; patterns on Project).
    for(NSView* v in [area copy])if(v!=gridScroll&&v.frame.origin.y<140-HeaderLift+35){v.hidden=YES;[area removeObject:v];}
    patternTabViews=area;
    tabBar=[NSSegmentedControl segmentedControlWithLabels:@[@"Project ⌘1",@"Pattern ⌘2",@"Instrument ⌘3",@"Mixer ⌘4",@"Jam ⌘5",@"Song ⌘6"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(tabClicked:)];
    tabBar.frame=NSMakeRect(190,20,785,28);tabBar.segmentDistribution=NSSegmentDistributionFillEqually;tabBar.selectedSegment=TabPattern;[tabBar setAccessibilityLabel:@"Area"];[self addSubview:tabBar];
    tabHost=[[NSView alloc]initWithFrame:NSMakeRect(0,140-HeaderLift,std::max(1000.,self.bounds.size.width),self.bounds.size.height-52-(140-HeaderLift))];tabHost.wantsLayer=YES;tabHost.layer.backgroundColor=pal(palBg).CGColor;tabHost.hidden=YES;tabHost.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[self addSubview:tabHost];
}
// A panel's contents, moved out of its old window into its tab (top left of the area).
-(void)adoptTab:(int)tab from:(NSWindow*)window {
    if(tabViews[@(tab)]||!window)return;
    NSView* v=window.contentView;window.contentView=[NSView new];[self dropReturnKeys:v];
    v.frame=NSMakeRect(0,tabHost.bounds.size.height-v.frame.size.height,v.frame.size.width,v.frame.size.height);v.autoresizingMask=NSViewMinYMargin;
    if(tab==TabSong){v.frame=tabHost.bounds;v.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;}   // Song is laid out to fill the area
    [tabHost addSubview:v];tabViews[@(tab)]=v;
}
// Project, Instrument and Jam until they're built: what's coming, and where those things are now.
-(NSView*)placeholderTab:(NSString*)title text:(NSString*)body buttons:(NSArray<NSArray*>*)buttons {
    NSView* v=[[NSView alloc]initWithFrame:NSMakeRect(0,0,1000,605)];v.autoresizingMask=NSViewMinYMargin;
    NSTextField* head=[NSTextField labelWithString:title];head.frame=NSMakeRect(24,560,900,24);head.font=[NSFont monospacedSystemFontOfSize:13 weight:NSFontWeightBold];head.textColor=accent();[v addSubview:head];
    NSTextField* words=[NSTextField wrappingLabelWithString:body];words.frame=NSMakeRect(24,470,900,80);words.textColor=ink();[v addSubview:words];
    CGFloat x=24;for(NSArray* b in buttons){NSButton* button=[NSButton buttonWithTitle:b[0] target:self action:NSSelectorFromString(b[1])];button.bezelStyle=NSBezelStyleRounded;[button sizeToFit];button.frame=NSMakeRect(x,420,button.frame.size.width+16,32);[v addSubview:button];x+=button.frame.size.width+10;}
    return v;
}
-(NSView*)tabView:(int)tab {
    NSView* v=tabViews[@(tab)];if(v)return v;
    if(tab==TabProject)v=[self buildProjectTab];
    else if(tab==-1)v=[self placeholderTab:@"PROJECT" text:@"The overview of patterns and their tracks comes here next, as on the handheld: each pattern's name and length, each track's name, note columns, motion and effects. Until then, these are where they were:" buttons:@[@[@"Patterns & Song… ⌘6",@"showSong:"],@[@"Track Effects… ⇧⌘T",@"showTrackFx:"],@[@"Name Pattern…",@"namePattern:"],@[@"Name Track…",@"nameTrack:"]]];
    else if(tab==TabInstrument)v=[self buildInstrumentTab];
    else if(tab==TabJam)v=[self buildJamTab];
    else if(tab==-2)v=[self placeholderTab:@"JAM" text:@"Jam comes to the Mac in a later step: each track plays its own pattern as a clip, launched on the beat or bar, with the live effects. Until then, jam on the handheld." buttons:@[]];
    if(!v)return nil;
    v.frame=NSMakeRect(0,tabHost.bounds.size.height-v.frame.size.height,v.frame.size.width,v.frame.size.height);[tabHost addSubview:v];tabViews[@(tab)]=v;return v;
}
// The Instrument area: the 48 instruments down the left; on the right one page that reads top
// down: Sound, Effects, Shape, Motion (they were windows of their own). The bar jumps to a section.
-(NSView*)buildInstrumentTab {
    const CGFloat width=std::max(1000.,tabHost.bounds.size.width),height=tabHost.bounds.size.height;
    NSView* v=[[NSView alloc]initWithFrame:NSMakeRect(0,0,width,height)];v.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    NSScrollView* list=[[NSScrollView alloc]initWithFrame:NSMakeRect(20,8,230,height-15)];list.hasVerticalScroller=YES;list.autoresizingMask=NSViewHeightSizable;
    instrumentTable=[[NSTableView alloc]initWithFrame:list.bounds];instrumentTable.rowHeight=20;instrumentTable.headerView=nil;instrumentTable.allowsEmptySelection=NO;
    NSTableColumn* column=[[NSTableColumn alloc]initWithIdentifier:@"instrument"];column.width=210;[instrumentTable addTableColumn:column];
    instrumentTable.dataSource=self;instrumentTable.delegate=self;[instrumentTable setAccessibilityLabel:@"Instruments"];list.documentView=instrumentTable;[v addSubview:list];
    sectionBar=[NSSegmentedControl segmentedControlWithLabels:@[@"Sound",@"Effects",@"Shape",@"Motion"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(sectionClicked:)];
    sectionBar.frame=NSMakeRect(266,height-37,420,28);sectionBar.segmentDistribution=NSSegmentDistributionFillEqually;[sectionBar setAccessibilityLabel:@"Jump to section"];sectionBar.autoresizingMask=NSViewMinYMargin;[v addSubview:sectionBar];
    NSButton* audition=[NSButton buttonWithTitle:@"▶ Audition C4" target:self action:@selector(audition:)];audition.bezelStyle=NSBezelStyleRounded;audition.frame=NSMakeRect(700,height-39,130,32);audition.autoresizingMask=NSViewMinYMargin;[v addSubview:audition];
    NSButton* edit=[NSButton buttonWithTitle:@"Edit Sample… ⇧⌘E" target:self action:@selector(showSampleEditor:)];edit.bezelStyle=NSBezelStyleRounded;edit.frame=NSMakeRect(835,height-39,165,32);edit.autoresizingMask=NSViewMinYMargin;[v addSubview:edit];
    NSButton* library=[NSButton buttonWithTitle:@"Library… ⌘B" target:self action:@selector(browse:)];library.bezelStyle=NSBezelStyleRounded;library.frame=NSMakeRect(1005,height-39,120,32);library.autoresizingMask=NSViewMinYMargin;[v addSubview:library];
    sectionScroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(262,8,width-272,height-52)];sectionScroll.hasVerticalScroller=YES;sectionScroll.hasHorizontalScroller=YES;sectionScroll.autohidesScrollers=YES;sectionScroll.drawsBackground=NO;sectionScroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[v addSubview:sectionScroll];
    instrumentPage=[[InstrumentPage alloc]initWithFrame:NSMakeRect(0,0,720,100)];sectionScroll.documentView=instrumentPage;
    sectionViews=[NSMutableDictionary dictionary];sectionHeads=[NSMutableDictionary dictionary];foldedSections=[NSMutableIndexSet indexSet];currentSection=-1;
    if(synthPreferences)for(NSNumber* n in [synthPreferences arrayForKey:@"foldedInstrumentSections"]?:@[])if(n.intValue>SectionSound&&n.intValue<InstrumentSections)[foldedSections addIndex:n.intValue];
    for(int s=0;s<InstrumentSections;s++){
        NSView* head=[[NSView alloc]initWithFrame:NSMakeRect(0,0,700,30)];
        NSTextField* title=[NSTextField labelWithString:@[@"SOUND",@"EFFECTS",@"SHAPE",@"MOTION"][s]];title.frame=NSMakeRect(0,6,200,18);title.font=[NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightBold];title.textColor=accent();[head addSubview:title];
        if(s>SectionSound){NSButton* fold=[NSButton buttonWithTitle:@"" target:self action:@selector(foldSection:)];fold.bezelStyle=NSBezelStyleDisclosure;[fold setButtonType:NSButtonTypePushOnPushOff];fold.frame=NSMakeRect(80,4,22,22);fold.tag=s;[fold setAccessibilityLabel:[NSString stringWithFormat:@"Show %@",title.stringValue.capitalizedString]];[head addSubview:fold];}
        sectionHeads[@(s)]=head;[instrumentPage addSubview:head];[instrumentPage addSubview:[self sectionView:s]];
    }
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(instrumentPageScrolled:) name:NSViewBoundsDidChangeNotification object:sectionScroll.contentView];sectionScroll.contentView.postsBoundsChangedNotifications=YES;
    [self layoutInstrumentPage];[self syncEffectsControls];[self syncTableControls];   // every section shows at once now
    tabViews[@(TabInstrument)]=v;[tabHost addSubview:v];
    [instrumentTable reloadData];[instrumentTable selectRowIndexes:[NSIndexSet indexSetWithIndex:selectedInstrument] byExtendingSelection:NO];
    [self showSection:SectionSound];
    // On top: the handheld's Instrument screen. Its SOUND, SHAPE and MOTION open the page below.
    instrumentScreen=[[InstrumentScreen alloc]initWithFrame:v.bounds];instrumentScreen.tracker=self;instrumentScreen.area=TabInstrument;instrumentScreen.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[instrumentScreen setAccessibilityLabel:@"Instrument"];
    screenListFocus=YES;chooserFamily=-1;[v addSubview:instrumentScreen];
    return v;
}
// Each section's height on the page: its panel, less the old window's bottom row of buttons.
static CGFloat sectionTrim(int section){return section==SectionMotion?0:52;}
-(void)layoutInstrumentPage {
    CGFloat y=4,widest=0;
    for(int s=0;s<InstrumentSections;s++){
        NSView* head=sectionHeads[@(s)];NSView* body=sectionViews[@(s)];const BOOL folded=[foldedSections containsIndex:s];
        for(NSView* c in head.subviews)if([c isKindOfClass:NSButton.class])[(NSButton*)c setState:folded?NSControlStateValueOff:NSControlStateValueOn];
        [head setFrameOrigin:NSMakePoint(8,y)];y+=30;body.hidden=folded;
        if(s==SectionSound){
            // A sample's Sound is short: show the panel's top part only (it's drawn from the bottom up).
            const CGFloat full=1000,shown=soundShort?330:full;
            [body setFrameSize:NSMakeSize(body.frame.size.width,shown)];[body setBoundsOrigin:NSMakePoint(0,full-shown)];
        }
        if(!folded){const CGFloat h=body.frame.size.height-(s==SectionSound&&soundShort?0:sectionTrim(s));[body setFrameOrigin:NSMakePoint(0,y)];/* the trimmed strip is the panel's bottom: the next heading covers it */y+=h+16;widest=std::max(widest,body.frame.size.width);}
        else y+=6;
    }
    // Room to bring the last section to the top, so the jump bar can land on it.
    const CGFloat visible=sectionScroll.contentView.bounds.size.height;y+=std::max(0.,visible-30-(folded(self,InstrumentSections-1)?36:sectionViews[@(InstrumentSections-1)].frame.size.height-sectionTrim(InstrumentSections-1)+46));
    [instrumentPage setFrameSize:NSMakeSize(std::max(widest,sectionScroll.contentSize.width),y)];
}
static BOOL folded(TrackerView* v,int section){return [v->foldedSections containsIndex:section];}
-(void)foldSection:(NSButton*)sender {
    const int s=(int)sender.tag;if(s<=SectionSound||s>=InstrumentSections)return;
    if([foldedSections containsIndex:s])[foldedSections removeIndex:s];else [foldedSections addIndex:s];
    if(synthPreferences){NSMutableArray* list=[NSMutableArray array];[foldedSections enumerateIndexesUsingBlock:^(NSUInteger i,BOOL*){[list addObject:@(i)];}];[synthPreferences setObject:list forKey:@"foldedInstrumentSections"];}
    [self layoutInstrumentPage];
}
// A section's view: a panel's contents, moved out of its old window. The old window's own
// instrument menu, Audition and Silence go: the list and the bar above do those now.
-(NSView*)sectionView:(int)section {
    NSView* v=sectionViews[@(section)];if(v)return v;
    NSWindow* from=nil;
    if(section==SectionSound){[self buildSynthWindow];from=synthWindow;}
    else if(section==SectionEffects){[self buildEffectsWindow];from=effectsWindow;}
    else if(section==SectionTable){[self buildTableWindow];from=tableWindow;}
    if(from){v=from.contentView;from.contentView=[NSView new];[self dropReturnKeys:v];}
    else v=[self buildMotionSection];
    for(NSView* c in v.subviews)if([c isKindOfClass:NSButton.class]&&([[(NSButton*)c title]hasPrefix:@"Audition C4"]||[[(NSButton*)c title]isEqual:@"Silence"]))c.hidden=YES;
    synthInstrument.hidden=effectsInstrument.hidden=tableInstrument.hidden=YES;
    sectionViews[@(section)]=v;return v;
}
// A window's contents, now in an area: Return no longer sends you back, and "Back to pattern" goes (Escape and ⌘2 do that).
-(void)dropReturnKeys:(NSView*)v {for(NSView* c in v.subviews){if([c isKindOfClass:NSButton.class]){NSButton* b=(NSButton*)c;if([b.keyEquivalent isEqual:@"\r"])b.keyEquivalent=@"";if([b.title isEqual:@"Back to pattern"])b.hidden=YES;}[self dropReturnKeys:c];}}
-(void)showSection:(int)section {
    section=std::clamp(section,0,InstrumentSections-1);
    if(!tabViews[@(TabInstrument)]){[self tabView:TabInstrument];}
    if([foldedSections containsIndex:section]){[foldedSections removeIndex:section];[self layoutInstrumentPage];}
    sectionBar.selectedSegment=section;currentSection=section;
    [instrumentPage scrollPoint:NSMakePoint(0,sectionHeads[@(section)].frame.origin.y-4)];
    if(section==SectionEffects)[self syncEffectsControls];else if(section==SectionTable)[self syncTableControls];else if(section==SectionSound)[self syncSynthControls];else if(section==SectionMotion)[self syncMotionSection];
}
// Scrolling the page lights the section at the top in the bar.
-(void)instrumentPageScrolled:(NSNotification*)n {
    const CGFloat top=sectionScroll.contentView.bounds.origin.y+40;int at=SectionSound;
    for(int s=0;s<InstrumentSections;s++)if(sectionHeads[@(s)].frame.origin.y<=top)at=s;
    currentSection=at;sectionBar.selectedSegment=at;
}
-(void)sectionClicked:(id)sender {[self showSection:(int)sectionBar.selectedSegment];}
// Into the Instrument area at a section, the window in front.
-(void)showInstrumentSection:(int)section {[self showTab:TabInstrument];[self openSubpage:section];[self.window makeKeyAndOrderFront:nil];}
-(void)chooseInstrumentSlot:(int)i {
    i=std::clamp(i,0,Instruments-1);if(i==selectedInstrument)return;
    selectedInstrument=i;[instrumentMenu selectItemAtIndex:i];[self syncControls];
}
-(void)tableViewSelectionDidChange:(NSNotification*)n {if(n.object==soundList){[self soundListChose];return;}if(n.object==instrumentTable&&instrumentTable.selectedRow>=0)[self chooseInstrumentSlot:(int)instrumentTable.selectedRow];else if(n.object==patternsTable||n.object==tracksTable)[self projectSelectionChanged:n.object];}
-(void)syncInstrumentList {
    if(!instrumentTable)return;[instrumentTable reloadData];
    if(instrumentTable.selectedRow!=selectedInstrument){[instrumentTable selectRowIndexes:[NSIndexSet indexSetWithIndex:selectedInstrument] byExtendingSelection:NO];[instrumentTable scrollRowToVisible:selectedInstrument];}
}
-(NSString*)instrumentListTitle:(int)i {
    NSString* kind=engine.samples[i].synth?@(synthEngineName(synthPatches[i].engine)):engine.samples[i].empty()?@"":@"Sample";
    return [NSString stringWithFormat:@"%02d  %@%@",i+1,names[i],kind.length&&![names[i] containsString:kind]?[NSString stringWithFormat:@"  · %@",kind]:@""];
}
// The synth's own keys, in the Instrument area: Option-Command-1, 2, 3 focus Category, Model and
// Preset (Command-1 to 6 are the areas now); Option-Command-4 to 9 put that engine in the slot, as
// Source does; Shift-Command-F stars the model, Shift-Command-P saves a preset, Command-P auditions.
-(BOOL)synthKeyEquivalent:(NSEvent*)event inWindow:(NSWindow*)w {
    const NSEventModifierFlags flags=event.modifierFlags;if(!(flags&NSEventModifierFlagCommand))return NO;
    const BOOL shift=(flags&NSEventModifierFlagShift)!=0,option=(flags&NSEventModifierFlagOption)!=0;NSString* key=event.charactersIgnoringModifiers.lowercaseString;
    if(option){
        const unsigned short codes[]={18,19,20,21,23,22,26,28,25};int digit=0;for(int d=0;d<9;d++)if(event.keyCode==codes[d])digit=d+1;
        if(digit>=1&&digit<=3){NSView* control=digit==1?synthCategory:digit==2?synthModel:synthPresetMenu;if(![control isKindOfClass:NSControl.class]||[(NSControl*)control isEnabled])[w makeFirstResponder:control];return YES;}
        static const SEL uses[]={@selector(useBraidsEngine:),@selector(usePlaitsEngine:),@selector(useRingsEngine:),@selector(useBssEngine:),@selector(useAcidEngine:),@selector(useFmKitEngine:)};
        if(digit>=4){[NSApp sendAction:uses[digit-4] to:self from:self];return YES;}   // with or without Shift: Source
        return NO;
    }
    if([key isEqual:@"f"]&&shift){[self toggleSynthFavourite:nil];return YES;}
    if([key isEqual:@"p"]&&shift){[self saveSynthPreset:nil];return YES;}
    if([key isEqual:@"p"]&&!shift){[self synthAudition:nil];return YES;}
    return NO;
}
-(void)showTab:(int)tab {
    tab=std::clamp(tab,0,TrackerTabs-1);
    if(currentTab==TabJam&&tab!=TabJam&&liveHeld)[self setLive:0];   // live effects let go with the area
    if(currentTab==TabPattern&&tab!=TabPattern){NSMutableSet* hidden=[NSMutableSet set];for(NSView* v in patternTabViews){if(v.hidden)[hidden addObject:v];v.hidden=YES;}patternHidden=hidden;}
    else if(currentTab!=TabPattern&&tab==TabPattern)for(NSView* v in patternTabViews)v.hidden=[patternHidden containsObject:v];
    currentTab=tab;tabBar.selectedSegment=tab;tabHost.hidden=tab==TabPattern;[self setBarForTab];
    if(tab!=TabPattern){NSView* shown=[self tabView:tab];for(NSView* v in tabHost.subviews)v.hidden=v!=shown;}
    if(tab==TabProject)[self syncProjectTab];
    if(tab==TabJam)[self refreshJam];
    [self setNeedsDisplay:YES];
}
// Command-1 to 6, or a click on the bar: the area, with the keyboard in it.
-(void)chooseTab:(int)tab {
    if(tab==TabMixer){[self showMixer:nil];return;}
    if(tab==TabSong){[self showSong:nil];return;}
    [self showTab:tab];
    NSView* first=nil;if(tab==TabInstrument){[self tabView:tab];if(screenSubpage)[self closeSubpage];first=instrumentScreen;}else if(tab==TabProject){[self tabView:tab];first=projectScreen;}else if(tab==TabJam){[self tabView:tab];first=jamGrid;}else if(tab!=TabPattern)for(NSView* v in [self tabView:tab].subviews)if([v isKindOfClass:NSButton.class]){first=v;break;}
    [self.window makeFirstResponder:first?:self];
}
-(void)tabClicked:(id)sender {[self chooseTab:(int)tabBar.selectedSegment];}
-(void)showTabFromMenu:(NSMenuItem*)item {[self chooseTab:(int)item.tag];}
// The controls Tab moves through in the area showing (the pattern's own keys handle Pattern).
-(NSArray<NSView*>*)tabControls {
    if(currentTab==TabMixer)return mixerScreen?@[mixerScreen]:@[];
    if(currentTab==TabSong)return songScreen?@[songScreen]:@[];
    if(currentTab==TabProject)return projectScreen?@[projectScreen]:@[];
    if(currentTab==TabJam)return jamControls;
    if(currentTab==TabInstrument&&!screenSubpage)return instrumentScreen?@[instrumentScreen]:@[];
    if(currentTab==TabInstrument){NSMutableArray* list=[NSMutableArray arrayWithObjects:instrumentTable,sectionBar,nil];NSArray* own=currentSection==SectionSound?synthWindow.effectControls:currentSection==SectionEffects?effectsWindow.effectControls:currentSection==SectionTable?tableWindow.effectControls:motionControls;if(own)[list addObjectsFromArray:own];return list;}
    NSMutableArray* list=[NSMutableArray array];for(NSView* v in [self tabView:currentTab].subviews)if([v isKindOfClass:NSControl.class]&&[(NSControl*)v isEnabled]&&![v isKindOfClass:NSTextField.class])[list addObject:v];return list;
}
-(void)drawRect:(NSRect)dirty {
    [pal(palBg) setFill];NSRectFill(self.bounds);
    text(@"OCKM TRKR",24,20,24,ink());
    NSString* transport=engine.playing?[NSString stringWithFormat:@"%@ · P%02d · ROW %02d",engine.songPosition>=0?[NSString stringWithFormat:@"SONG %02d",engine.songPosition.load()+1]:@"PATTERN",engine.playingPattern.load()+1,engine.row.load()+1]:@"STOPPED";text(transport,26,50,10,accent(),true);
    text(@"LEVEL",590,79,11,ink(),true);
    if(currentTab==TabPattern){NSString* name=[self patternNameList][selectedPattern];
        text([NSString stringWithFormat:@"P%02d%@",selectedPattern+1,name.length?[@" " stringByAppendingString:name]:@""],24,110,14,accent(),true);
        text([NSString stringWithFormat:@"%d STEPS  ·  SPACING %d  ·  OCTAVE %d  ·  %@",[self patternLength],entrySpacing,octave,armed?@"WRITING NOTES":@"AUDITION ONLY"],24+(name.length+5)*8.6,111,13,armed?accent():ink(),true);}

}
-(void)shutdown{if(fillWindow.sheetParent)[fillWindow.sheetParent endSheet:fillWindow];if(copyWindow.sheetParent)[copyWindow.sheetParent endSheet:copyWindow];[copyWindow close];[fillWindow close];[effectsWindow close];[settingsWindow close];[synthWindow close];[mixerWindow close];[songWindow close];[sampleEditor close];[libraryBrowser stopPreview:nil];[libraryBrowser close];[timer invalidate];if(midiPort)MIDIPortDispose(midiPort);if(midiClient)MIDIClientDispose(midiClient);if(unit){AudioOutputUnitStop(unit);AudioUnitUninitialize(unit);AudioComponentInstanceDispose(unit);unit=nullptr;}}
@end
@implementation SongTable
-(void)keyDown:(NSEvent*)event {
    if(event.keyCode==36){[self.tracker editSongPattern:nil];return;}
    if([event.charactersIgnoringModifiers isEqual:@" "]){TrackerView* v=self.tracker;if(v->engine.playing)[v stop:nil];else [v playSong:nil];return;}
    if(event.keyCode==51){[self.tracker removeSong:nil];return;}
    [super keyDown:event];
}
@end
@implementation InstrumentPage
-(BOOL)isFlipped{return YES;}
@end
@implementation MotionView
-(BOOL)isFlipped{return YES;}
@end
@implementation MotionGrid
-(BOOL)isFlipped{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)becomeFirstResponder{[self setNeedsDisplay:YES];return YES;}
-(BOOL)resignFirstResponder{[self setNeedsDisplay:YES];return YES;}
-(void)drawRect:(NSRect)rect{[(TrackerView*)self.tracker drawMotionGrid:self.bounds];}
-(void)mouseDown:(NSEvent*)event{[self.window makeFirstResponder:self];[(TrackerView*)self.tracker motionPick:[self convertPoint:event.locationInWindow fromView:nil]];}
-(void)mouseDragged:(NSEvent*)event{[(TrackerView*)self.tracker motionDraw:[self convertPoint:event.locationInWindow fromView:nil]];}
-(void)keyDown:(NSEvent*)event{if(![(TrackerView*)self.tracker motionKey:event])[super keyDown:event];}
@end
@implementation BottomBar
-(BOOL)isFlipped{return YES;}
-(void)drawRect:(NSRect)rect{[(TrackerView*)self.tracker drawBottomBar:self.bounds];}
@end
@implementation InstrumentScreen
-(BOOL)isFlipped{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(void)drawRect:(NSRect)rect{if(self.area==TabProject)[(TrackerView*)self.tracker drawProjectScreen:self.bounds];else if(self.area==TabSong)[(TrackerView*)self.tracker drawSongScreen:self.bounds];else if(self.area==TabMixer)[(TrackerView*)self.tracker drawMixerScreen:self.bounds];else [(TrackerView*)self.tracker drawInstrumentScreen:self.bounds];}
-(void)mouseDown:(NSEvent*)event{[self.window makeFirstResponder:self];NSPoint p=[self convertPoint:event.locationInWindow fromView:nil];if(self.area==TabProject)[(TrackerView*)self.tracker projectScreenClick:p count:event.clickCount];else if(self.area==TabSong)[(TrackerView*)self.tracker songScreenClick:p count:event.clickCount];else if(self.area==TabMixer)[(TrackerView*)self.tracker mixerScreenClick:p count:event.clickCount];else [(TrackerView*)self.tracker instrumentScreenClick:p count:event.clickCount];}
-(void)keyDown:(NSEvent*)event{if(![(TrackerView*)self.tracker instrumentScreenKey:event])[super keyDown:event];}
-(void)keyUp:(NSEvent*)event{if(![(TrackerView*)self.tracker instrumentScreenKeyUp:event])[super keyUp:event];}
-(void)mouseDragged:(NSEvent*)event{NSPoint p=[self convertPoint:event.locationInWindow fromView:nil];if(self.area==TabMixer)[(TrackerView*)self.tracker mixerScreenClick:p count:1];else [(TrackerView*)self.tracker synthBarDrag:p];}
@end
@implementation JamGrid
-(BOOL)isFlipped{return YES;}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)becomeFirstResponder{[self setNeedsDisplay:YES];return YES;}
-(void)drawRect:(NSRect)rect{[(TrackerView*)self.tracker drawJam:self.bounds];}
-(void)mouseDown:(NSEvent*)event{[self.window makeFirstResponder:self];[(TrackerView*)self.tracker jamClickAt:[self convertPoint:event.locationInWindow fromView:nil] flags:event.modifierFlags];}
-(void)rightMouseDown:(NSEvent*)event{[(TrackerView*)self.tracker jamClickAt:[self convertPoint:event.locationInWindow fromView:nil] flags:NSEventModifierFlagControl];}
-(void)keyDown:(NSEvent*)event{if(![(TrackerView*)self.tracker jamKey:event])[super keyDown:event];}
-(void)keyUp:(NSEvent*)event{if(![(TrackerView*)self.tracker jamKeyUp:event])[super keyUp:event];}
@end
@implementation PatternGrid
-(BOOL)isFlipped{return YES;}
-(void)drawRect:(NSRect)rect{[self.tracker drawGrid];}
-(void)mouseDown:(NSEvent*)event{[self.tracker gridClick:[self convertPoint:event.locationInWindow fromView:nil] extending:(event.modifierFlags&NSEventModifierFlagShift)!=0];}
@end
// The main window: outside the Pattern area, Tab moves through the area's controls, Escape
// goes back to the pattern, and the Mixer keeps its keys (M, S, [ ], Space), as its own window did.
@interface TrackerWindow : NSWindow
@property(weak) TrackerView* tracker;
@end
@implementation TrackerWindow
-(BOOL)performKeyEquivalent:(NSEvent*)event {
    TrackerView* v=self.tracker;
    if(v&&v->currentTab==TabInstrument&&[v synthKeyEquivalent:event inWindow:self])return YES;
    return [super performKeyEquivalent:event];
}
-(void)sendEvent:(NSEvent*)event {
    TrackerView* v=self.tracker;
    if(event.type==NSEventTypeKeyDown&&v&&v->currentTab!=TabPattern&&!(event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl))){
        id focus=self.firstResponder;const BOOL typing=[focus isKindOfClass:NSTextView.class];
        if(event.keyCode==53&&!typing){if(v->currentTab==TabInstrument&&[v instrumentEscape])return;if(v->currentTab==TabProject&&[v projectEscape])return;[v showTab:TabPattern];[self makeFirstResponder:v];return;}
        if(event.keyCode==48&&!typing){
            NSArray<NSView*>* order=[v tabControls];NSInteger count=order.count;
            if(count){NSInteger at=[order indexOfObjectIdenticalTo:focus];const BOOL back=(event.modifierFlags&NSEventModifierFlagShift)!=0;
                if(at==NSNotFound)at=back?0:-1;
                for(NSInteger tries=0;tries<count;tries++){at=(at+(back?-1:1)+count)%count;NSView* next=order[at];if(!next.hidden&&(![next isKindOfClass:NSControl.class]||[(NSControl*)next isEnabled])){[self makeFirstResponder:next];break;}}
                return;}
        }
    }
    [super sendEvent:event];
}
@end
@interface Delegate:NSObject<NSApplicationDelegate,NSWindowDelegate>
@property(strong)NSWindow* window;@property(strong)TrackerView* view;
@end
@implementation Delegate
-(void)applicationDidFinishLaunching:(NSNotification*)n{
    NSString* iconPath=[NSBundle.mainBundle pathForResource:@"TrackerMac" ofType:@"icns"];
    if(iconPath)NSApp.applicationIconImage=[[NSImage alloc]initWithContentsOfFile:iconPath];
    self.window=[[TrackerWindow alloc]initWithContentRect:NSMakeRect(0,0,1000,840) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];self.window.title=@"OCKM TRKR";self.window.delegate=self;self.window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];self.view=[[TrackerView alloc]initWithFrame:NSMakeRect(0,0,1000,840)];self.window.contentView=self.view;((TrackerWindow*)self.window).tracker=self.view;self.window.contentMinSize=NSMakeSize(1000,840);[self.window setContentSize:NSMakeSize(1360,880)];[self.window setFrameAutosaveName:@"OCKM TRACKR workspace"];
    for(NSString* title in @[@"File",@"Edit",@"View"]){NSMenuItem* top=[NSMenuItem new];top.title=title;NSMenu* menu=[[NSMenu alloc]initWithTitle:title];top.submenu=menu;[NSApp.mainMenu addItem:top];
        if([title isEqual:@"File"]){NSMenuItem* fresh=[menu addItemWithTitle:@"New Project" action:@selector(newProject:) keyEquivalent:@"n"];fresh.target=self.view;NSMenuItem* sample=[menu addItemWithTitle:@"Sample Editor…" action:@selector(showSampleEditor:) keyEquivalent:@"e"];sample.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;sample.target=self.view;NSMenuItem* song=[menu addItemWithTitle:@"Patterns & Song…" action:@selector(showSong:) keyEquivalent:@"p"];song.target=self.view;NSMenuItem* save=[menu addItemWithTitle:@"Save Project…" action:@selector(save:) keyEquivalent:@"s"];save.target=self.view;NSMenuItem* open=[menu addItemWithTitle:@"Open Project…" action:@selector(open:) keyEquivalent:@"o"];open.target=self.view;NSMenuItem* exportItem=[menu addItemWithTitle:@"Export Audio…" action:@selector(exportAudio:) keyEquivalent:@"r"];exportItem.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;exportItem.target=self.view;NSMenuItem* browser=[menu addItemWithTitle:@"Sample Library…" action:@selector(browse:) keyEquivalent:@"b"];browser.target=self.view;NSMenuItem* fx=[menu addItemWithTitle:@"Effects…" action:@selector(showEffects:) keyEquivalent:@"e"];fx.target=self.view;NSMenuItem* table=[menu addItemWithTitle:@"Shape…" action:@selector(showTable:) keyEquivalent:@"t"];table.target=self.view;NSMenuItem* trackFx=[menu addItemWithTitle:@"Track Effects…" action:@selector(showTrackFx:) keyEquivalent:@"t"];trackFx.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;trackFx.target=self.view;NSMenuItem* synth=[menu addItemWithTitle:@"Synth…" action:@selector(showSynth:) keyEquivalent:@"s"];synth.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;synth.target=self.view;NSMenuItem* length=[menu addItemWithTitle:@"Pattern Length" action:@selector(focusPatternLength:) keyEquivalent:@"l"];length.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;length.target=self.view;NSMenuItem* swing=[menu addItemWithTitle:@"Adjust Swing" action:@selector(focusSwing:) keyEquivalent:@"g"];swing.target=self.view;NSMenuItem* mixer=[menu addItemWithTitle:@"Track Mixer…" action:@selector(showMixer:) keyEquivalent:@"m"];mixer.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;mixer.target=self.view;}
        else if([title isEqual:@"View"]){
            NSArray* areas=@[@"Project",@"Pattern",@"Instrument",@"Mixer",@"Jam",@"Song"];
            for(NSUInteger a=0;a<areas.count;a++){NSMenuItem* area=[menu addItemWithTitle:areas[a] action:@selector(showTabFromMenu:) keyEquivalent:[NSString stringWithFormat:@"%lu",(unsigned long)a+1]];area.tag=(NSInteger)a;area.target=self.view;}
            }
        else{NSMenuItem* undo=[menu addItemWithTitle:@"Undo Pattern Edit" action:@selector(undoPattern:) keyEquivalent:@"z"];undo.target=self.view;NSMenuItem* redo=[menu addItemWithTitle:@"Redo Pattern Edit" action:@selector(redoPattern:) keyEquivalent:@"z"];redo.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;redo.target=self.view;
            NSMenuItem* fill=[menu addItemWithTitle:@"Fill From/To…" action:@selector(showFill:) keyEquivalent:@"f"];fill.target=self.view;
            NSMenuItem* copyTo=[menu addItemWithTitle:@"Copy Track or Pattern…" action:@selector(showCopy:) keyEquivalent:@"c"];copyTo.keyEquivalentModifierMask=NSEventModifierFlagCommand|NSEventModifierFlagShift;copyTo.target=self.view;
            NSMenuItem* namePattern=[menu addItemWithTitle:@"Name Pattern…" action:@selector(namePattern:) keyEquivalent:@""];namePattern.target=self.view;
            NSMenuItem* nameTrack=[menu addItemWithTitle:@"Name Track…" action:@selector(nameTrack:) keyEquivalent:@""];nameTrack.target=self.view;
            NSMenuItem* clearTrack=[menu addItemWithTitle:@"Clear Track" action:@selector(clear:) keyEquivalent:@""];clearTrack.target=self.view;
            NSMenuItem* demo=[menu addItemWithTitle:@"Demo Pattern" action:@selector(demoPattern:) keyEquivalent:@""];demo.target=self.view;
            [menu addItem:NSMenuItem.separatorItem];
            for(NSArray* spec in @[@[@"Cut",@"cut:",@"x"],@[@"Copy",@"copy:",@"c"],@[@"Paste",@"paste:",@"v"],@[@"Select Track",@"selectAll:",@"a"],@[@"Duplicate Below",@"duplicate:",@"d"]]){[menu addItemWithTitle:spec[0] action:NSSelectorFromString(spec[1]) keyEquivalent:spec[2]];}
        }}
    NSMenu* appMenu=NSApp.mainMenu.itemArray.firstObject.submenu;NSMenuItem* settings=[[NSMenuItem alloc]initWithTitle:@"Settings…" action:@selector(showSettings:) keyEquivalent:@","];settings.target=self.view;[appMenu insertItem:settings atIndex:0];[appMenu insertItem:NSMenuItem.separatorItem atIndex:1];
    [self.view restoreSession];[self.window center];[self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self.view];[NSApp activateIgnoringOtherApps:YES];
}
-(void)windowDidResignKey:(NSNotification*)n{[self.view setLive:0];for(auto key:self.view->heldKeys)self.view->engine.push({Command::Off,0,key.second});self.view->heldKeys.clear();}
-(BOOL)windowShouldClose:(NSWindow*)window{return [self canClose];}
-(BOOL)canClose {
    if([self.view writeRecovery])return YES;
    if(!self.view->changed)return YES;
    NSAlert* alert=[NSAlert new];alert.messageText=@"Your session could not be saved automatically.";alert.informativeText=@"Save a project before closing to keep your changes.";[alert addButtonWithTitle:@"Save…"];[alert addButtonWithTitle:@"Cancel"];[alert addButtonWithTitle:@"Close without saving"];NSModalResponse r=[alert runModal];return r==NSAlertThirdButtonReturn||(r==NSAlertFirstButtonReturn&&[self.view saveProject]);
}
-(NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)app{return (!self.window.visible||[self canClose])?NSTerminateNow:NSTerminateCancel;}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
-(void)applicationWillTerminate:(NSNotification*)n{[self.view shutdown];}
@end

#ifndef TRACKER_TEST_MAIN
int main(int argc,const char** argv){@autoreleasepool {
    if(argc>1&&std::string(argv[1])=="--list-midi"){MIDIClientRef c;MIDIClientCreate(CFSTR("Tracker probe"),nullptr,nullptr,&c);for(ItemCount i=0;i<MIDIGetNumberOfSources();i++){CFStringRef s=nullptr;MIDIObjectGetStringProperty(MIDIGetSource(i),kMIDIPropertyDisplayName,&s);NSString* name=CFBridgingRelease(s);printf("%s\n",name.UTF8String);}MIDIClientDispose(c);return 0;}
    [NSApplication sharedApplication];NSApp.activationPolicy=NSApplicationActivationPolicyRegular;NSMenu* menu=[NSMenu new];NSMenuItem* item=[NSMenuItem new];[menu addItem:item];NSMenu* app=[NSMenu new];[app addItemWithTitle:@"Quit OCKM TRKR" action:@selector(terminate:) keyEquivalent:@"q"];item.submenu=app;NSApp.mainMenu=menu;Delegate* delegate=[Delegate new];NSApp.delegate=delegate;[NSApp run];
}return 0;}

#endif
