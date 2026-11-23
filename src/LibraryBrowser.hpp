#pragma once
#import <Cocoa/Cocoa.h>
#import <AVFoundation/AVFoundation.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <cmath>
#include "SampleLibrary.hpp"
@protocol SampleLibraryTarget <NSObject>
-(BOOL)loadLibraryURL:(NSURL*)url instrument:(NSInteger)instrument;
-(NSArray<NSString*>*)instrumentSlotTitles;
@end
@interface LibraryBrowser : NSWindowController<NSTableViewDataSource,NSTableViewDelegate,NSTextFieldDelegate,NSSearchFieldDelegate,NSWindowDelegate> {
    __weak id<SampleLibraryTarget> target;
    NSArray* entries;NSArray* matches;NSMutableSet* favourites;
    NSURL* favouritesURL;BOOL favouritesBlocked;
    NSSearchField* search;NSPopUpButton* packs;NSPopUpButton* kinds;NSPopUpButton* forms;NSPopUpButton* keys;
    NSPopUpButton* character;NSPopUpButton* duration;NSPopUpButton* sorting;NSPopUpButton* track;
    NSTextField* minimum;NSTextField* maximum;NSTextField* summary;NSTextField* details;NSButton* onlyFav;NSButton* fav;NSButton* loadButton;
    NSTableView* table;AVPlayer* preview;NSTimer* previewTimer;NSTimer* searchTimer;
    NSUInteger generation,scanGeneration;NSString* scanReport; NSString* pendingSelection;
    NSString* lastSelectionPath;BOOL restoringSelection;
}
-(id)initWithTarget:(id<SampleLibraryTarget>)owner;
-(void)showForInstrument:(NSInteger)index;
-(void)stopPreview:(id)sender;
@end
@implementation LibraryBrowser
-(NSArray*)instrumentTitles{return [target instrumentSlotTitles];}
-(NSPopUpButton*)popup:(NSArray*)titles frame:(NSRect)frame {
    NSPopUpButton* p=[[NSPopUpButton alloc]initWithFrame:frame pullsDown:NO];[p addItemsWithTitles:titles];p.target=self;p.action=@selector(filter:);[self.window.contentView addSubview:p];return p;
}
-(NSButton*)button:(NSString*)title frame:(NSRect)frame action:(SEL)action {
    NSButton* b=[NSButton buttonWithTitle:title target:self action:action];b.frame=frame;b.bezelStyle=NSBezelStyleRounded;[self.window.contentView addSubview:b];return b;
}
-(NSTextField*)label:(NSString*)title frame:(NSRect)frame {
    NSTextField* label=[NSTextField labelWithString:title];label.frame=frame;label.font=[NSFont systemFontOfSize:12];[self.window.contentView addSubview:label];return label;
}
-(id)initWithTarget:(id<SampleLibraryTarget>)owner {
    NSWindow* window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,1040,700) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
    if(!(self=[super initWithWindow:window]))return nil;
    target=owner;window.title=@"Sample Library — SAMPLES_TO_GO";window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];window.delegate=self;window.releasedWhenClosed=NO;
    entries=@[];matches=@[];scanReport=@"Reading your sample folders…";favourites=[NSMutableSet set];
    NSURL* support=[NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject;
    favouritesURL=[[support URLByAppendingPathComponent:@"Tracker Mac"]URLByAppendingPathComponent:@"Favourites.json"];
    if([NSFileManager.defaultManager fileExistsAtPath:favouritesURL.path]){NSData* data=[NSData dataWithContentsOfURL:favouritesURL];id json=data?[NSJSONSerialization JSONObjectWithData:data options:0 error:nil]:nil;if([json isKindOfClass:NSArray.class]){for(id path in json)if([path isKindOfClass:NSString.class])[favourites addObject:path];else favouritesBlocked=YES;}else favouritesBlocked=YES;}
    [self label:@"1. CHOOSE A SOUND" frame:NSMakeRect(20,660,300,22)];
    [self button:@"Choose file…" frame:NSMakeRect(880,654,140,30) action:@selector(chooseFile:)];
    search=[[NSSearchField alloc]initWithFrame:NSMakeRect(20,617,560,30)];search.placeholderString=@"Search filenames, packs and folders";search.delegate=self;[window.contentView addSubview:search];
    [self button:@"Refresh library" frame:NSMakeRect(600,617,140,30) action:@selector(refresh:)];
    onlyFav=[NSButton checkboxWithTitle:@"Favourites only" target:self action:@selector(filter:)];onlyFav.frame=NSMakeRect(760,620,220,26);[window.contentView addSubview:onlyFav];
    packs=[self popup:@[@"All packs"] frame:NSMakeRect(20,573,310,28)];kinds=[self popup:[@[@"All sounds"] arrayByAddingObjectsFromArray:soundKinds()] frame:NSMakeRect(344,573,205,28)];forms=[self popup:@[@"Loops + one-shots",@"Loops",@"One-shots",@"Untagged"] frame:NSMakeRect(562,573,200,28)];keys=[self popup:@[@"Any key",@"C",@"C♯ / D♭",@"D",@"E♭",@"E",@"F",@"F♯ / G♭",@"G",@"A♭",@"A",@"B♭",@"B"] frame:NSMakeRect(780,573,240,28)];
    character=[self popup:@[@"Any character",@"Dark",@"Bright",@"Tonal"] frame:NSMakeRect(20,530,160,28)];duration=[self popup:@[@"Any duration",@"Under 1s",@"1–5s",@"Over 5s"] frame:NSMakeRect(194,530,145,28)];
    [self label:@"BPM" frame:NSMakeRect(360,533,40,22)];minimum=[[NSTextField alloc]initWithFrame:NSMakeRect(403,530,68,26)];minimum.placeholderString=@"Min";minimum.delegate=self;[window.contentView addSubview:minimum];maximum=[[NSTextField alloc]initWithFrame:NSMakeRect(480,530,68,26)];maximum.placeholderString=@"Max";maximum.delegate=self;[window.contentView addSubview:maximum];
    sorting=[self popup:@[@"Sort: name",@"Sort: pack",@"Sort: BPM",@"Sort: duration"] frame:NSMakeRect(562,530,200,28)];[self button:@"Reset filters" frame:NSMakeRect(780,529,120,28) action:@selector(reset:)];
    summary=[self label:scanReport frame:NSMakeRect(20,493,1000,22)];
    NSScrollView* scroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(20,150,1000,335)];scroll.hasVerticalScroller=YES;scroll.borderType=NSBezelBorder;table=[[NSTableView alloc]initWithFrame:scroll.bounds];table.rowHeight=27;table.usesAlternatingRowBackgroundColors=YES;table.dataSource=self;table.delegate=self;table.allowsMultipleSelection=NO;
    NSArray* ids=@[@"fav",@"name",@"pack",@"form",@"duration",@"bpm",@"pitch"];NSArray* titles=@[@"★",@"Sample",@"Pack",@"Type",@"Seconds",@"BPM",@"Key"];NSArray* widths=@[@30,@340,@230,@105,@80,@70,@70];
    for(NSUInteger i=0;i<ids.count;i++){NSTableColumn* c=[[NSTableColumn alloc]initWithIdentifier:ids[i]];c.title=titles[i];c.editable=NO;c.width=[widths[i]doubleValue];[table addTableColumn:c];}
    scroll.documentView=table;[window.contentView addSubview:scroll];
    [table setDraggingSourceOperationMask:NSDragOperationCopy forLocal:NO];
    details=[self label:@"Select a sound to hear it, then choose an instrument slot below." frame:NSMakeRect(20,95,1000,45)];details.maximumNumberOfLines=2;details.lineBreakMode=NSLineBreakByTruncatingTail;
    [self button:@"▶ Preview" frame:NSMakeRect(20,46,115,32) action:@selector(preview:)];[self button:@"■ Stop preview" frame:NSMakeRect(145,46,140,32) action:@selector(stopPreview:)];fav=[self button:@"☆ Favourite" frame:NSMakeRect(300,46,140,32) action:@selector(favourite:)];
    [self label:@"2. INSTRUMENT SLOT" frame:NSMakeRect(470,78,300,18)];track=[self popup:[self instrumentTitles] frame:NSMakeRect(470,48,320,28)];track.action=@selector(slotChanged:);
    loadButton=[self button:@"Assign to slot" frame:NSMakeRect(800,46,220,32) action:@selector(load:)];loadButton.enabled=NO;
    [self label:@"Selecting a sound previews up to 10 seconds. Musical estimates are labelled; files stay in their original folders." frame:NSMakeRect(20,12,1000,22)];
    [window center];[self refresh:nil];return self;
}
-(void)showForInstrument:(NSInteger)index{[track removeAllItems];[track addItemsWithTitles:[self instrumentTitles]];[track selectItemAtIndex:index];[self slotChanged:nil];[self showWindow:nil];[self.window makeKeyAndOrderFront:nil];}
-(void)slotChanged:(id)sender{loadButton.title=[NSString stringWithFormat:@"Assign to slot %02ld",(long)track.indexOfSelectedItem+1];}
-(void)chooseFile:(id)sender {
    NSOpenPanel* panel=[NSOpenPanel openPanel];panel.allowedContentTypes=@[UTTypeAudio];panel.canChooseDirectories=NO;
    [panel beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse response){if(response!=NSModalResponseOK)return;
        NSURL* url=panel.URL;BOOL exists=NO;for(NSDictionary* e in self->entries)if([e[@"path"]isEqual:url.path]){exists=YES;break;}
        if(!exists){NSString* name=url.lastPathComponent.stringByDeletingPathExtension;NSDictionary* entry=@{@"url":url,@"path":url.path,@"name":name,@"pack":@"Chosen file",@"kinds":[NSSet setWithObject:@"Untagged"],@"form":@"Untagged",@"meta":@{},@"search":name.lowercaseString};self->entries=[self->entries arrayByAddingObject:entry];}
        self->pendingSelection=url.path;[self reset:nil];self->search.stringValue=url.lastPathComponent.stringByDeletingPathExtension;[self filter:nil];
    }];
}
-(void)refresh:(id)sender {
    NSUInteger token=++scanGeneration;++generation;summary.stringValue=@"Reading sample folders and existing Smartscan catalogue…";
    NSURL* root=[NSURL fileURLWithPath:[NSHomeDirectory() stringByAppendingPathComponent:@"Music/SAMPLES_TO_GO"] isDirectory:YES];NSURL* cache=[NSURL fileURLWithPath:[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support/Sample Play/Smartscan/catalogue.json"]];
    __weak LibraryBrowser* weak=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{NSString* report=nil;NSArray* found=readLibrary(root,cache,&report);dispatch_async(dispatch_get_main_queue(),^{LibraryBrowser* self=weak;if(!self||token!=self->scanGeneration)return;
        NSString* previous=self->packs.title;self->entries=found;self->scanReport=report;
        NSMutableSet* names=[NSMutableSet set];for(NSDictionary* e in found)[names addObject:e[@"pack"]];[self->packs removeAllItems];[self->packs addItemWithTitle:@"All packs"];[self->packs addItemsWithTitles:[[names allObjects]sortedArrayUsingSelector:@selector(localizedStandardCompare:)]];if([names containsObject:previous])[self->packs selectItemWithTitle:previous];[self filter:nil];
    });});
}
-(void)controlTextDidChange:(NSNotification*)notification { [searchTimer invalidate];__weak LibraryBrowser* weak=self;searchTimer=[NSTimer scheduledTimerWithTimeInterval:.15 repeats:NO block:^(NSTimer*){[weak filter:nil];}];}
-(void)filter:(id)sender {
    NSUInteger token=++generation;NSArray* input=entries;NSString* q=search.stringValue;NSString* pack=packs.indexOfSelectedItem?packs.title:@"";NSString* kind=kinds.indexOfSelectedItem?kinds.title:@"";NSString* form=forms.indexOfSelectedItem?forms.title:@"";NSString* tone=character.indexOfSelectedItem?character.title:@"";NSString* len=duration.indexOfSelectedItem?duration.title:@"";NSInteger key=keys.indexOfSelectedItem-1;NSInteger order=sorting.indexOfSelectedItem;NSSet* favs=[favourites copy];BOOL only=onlyFav.state==NSControlStateValueOn;
    double low=minimum.doubleValue,high=maximum.doubleValue;
    if(low<0||high<0||(high>0&&low>high)){summary.stringValue=@"BPM minimum must not exceed maximum; use positive numbers or leave blank.";return;}
    __weak LibraryBrowser* weak=self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{NSArray* filtered=filterLibrary(input,q,pack,kind,form,key,low,high,tone,len,only,favs,order);dispatch_async(dispatch_get_main_queue(),^{LibraryBrowser* self=weak;if(!self||token!=self->generation)return;NSString* selected=self->pendingSelection?:[self selected][@"path"];self->pendingSelection=nil;self->restoringSelection=YES;self->matches=filtered;[self->table reloadData];NSInteger found=-1;if(selected)for(NSUInteger i=0;i<filtered.count;i++)if([filtered[i][@"path"]isEqual:selected]){found=i;break;}if(found>=0)[self->table selectRowIndexes:[NSIndexSet indexSetWithIndex:found]byExtendingSelection:NO];else [self->table deselectAll:nil];self->restoringSelection=NO;self->summary.stringValue=[NSString stringWithFormat:@"%lu matches · %@",(unsigned long)filtered.count,self->scanReport];[self tableViewSelectionDidChange:[NSNotification notificationWithName:NSTableViewSelectionDidChangeNotification object:self->table]];});});
}
-(void)reset:(id)sender{search.stringValue=@"";minimum.stringValue=@"";maximum.stringValue=@"";for(NSPopUpButton* p in @[packs,kinds,forms,keys,character,duration,sorting])[p selectItemAtIndex:0];onlyFav.state=NSControlStateValueOff;[self filter:nil];}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)t{return matches.count;}
-(NSDictionary*)selected{return table.selectedRow>=0&&table.selectedRow<(NSInteger)matches.count?matches[table.selectedRow]:nil;}
-(id)tableView:(NSTableView*)t objectValueForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
    NSDictionary* e=matches[row];NSDictionary* m=e[@"meta"];NSString* k=column.identifier;
    if([k isEqual:@"fav"])return [favourites containsObject:e[@"path"]]?@"★":@"";
    if([k isEqual:@"duration"])return m[k]?[NSString stringWithFormat:@"%.2f",[m[k]doubleValue]]:@"—";
    if([k isEqual:@"bpm"])return m[k]?[NSString stringWithFormat:@"%@%.1f",[m[@"bpmSource"]isEqual:@"audio estimate"]?@"≈":@"",[m[k]doubleValue]]:@"—";
    if([k isEqual:@"pitch"])return m[k]?[NSString stringWithFormat:@"%@%@",[m[@"keySource"]isEqual:@"audio estimate"]?@"≈":@"",@[@"C",@"C♯",@"D",@"E♭",@"E",@"F",@"F♯",@"G",@"A♭",@"A",@"B♭",@"B"][[m[k]integerValue]]]:@"—";
    return e[k]?:@"";
}
-(void)tableViewSelectionDidChange:(NSNotification*)n {
    if(restoringSelection)return;
    NSDictionary* e=[self selected];fav.enabled=e!=nil;loadButton.enabled=e!=nil;
    BOOL changed=e&&![(NSString*)e[@"path"] isEqualToString:lastSelectionPath];lastSelectionPath=[e[@"path"] copy];
    if(!e){[self stopPreview:nil];details.stringValue=@"Select a sound to hear it, then choose a slot and click Assign.";return;}
    fav.title=[favourites containsObject:e[@"path"]]?@"★ Favourited":@"☆ Favourite";
    NSDictionary* m=e[@"meta"];NSString* analysis=m.count?[NSString stringWithFormat:@"Tempo: %@ · Key: %@",m[@"bpmSource"]?:@"unknown",m[@"keySource"]?:@"unknown"]:@"No current analysis. Open Sample Play to analyse new or changed files, then Refresh.";
    BOOL tooLong=m[@"duration"]&&[m[@"duration"]doubleValue]>60;
    details.stringValue=[NSString stringWithFormat:@"%@\n%@%@",e[@"path"],analysis,tooLong?@" · Over 60s: preview available; trim before loading.":@""];
    loadButton.enabled=!tooLong&&!m[@"error"];
    if(changed&&self.window.visible)[self preview:nil];
}
-(void)preview:(id)sender {
    NSDictionary* e=[self selected];if(!e)return;[self stopPreview:nil];
    if(![NSFileManager.defaultManager isReadableFileAtPath:e[@"path"]]){details.stringValue=@"This sample is no longer readable. Refresh the library.";return;}
    preview=[AVPlayer playerWithURL:e[@"url"]];preview.volume=.35;[preview play];
    AVPlayer* current=preview;__weak LibraryBrowser* observer=self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{LibraryBrowser* owner=observer;if(owner&&owner->preview==current&&current.currentItem.status==AVPlayerItemStatusFailed)owner->details.stringValue=current.currentItem.error.localizedDescription?:@"This audio format could not be previewed.";});
    __weak LibraryBrowser* weak=self;previewTimer=[NSTimer scheduledTimerWithTimeInterval:10 repeats:NO block:^(NSTimer*){[weak stopPreview:nil];}];
    details.stringValue=[NSString stringWithFormat:@"Previewing %@ (up to 10 seconds).",e[@"name"]];
}
-(void)stopPreview:(id)sender{BOOL wasPlaying=preview!=nil;[previewTimer invalidate];previewTimer=nil;[preview pause];preview=nil;if(wasPlaying)details.stringValue=@"Preview stopped. Choose an instrument slot below, then click Assign.";}
-(void)favourite:(id)sender {
    NSDictionary* e=[self selected];if(!e)return;if(favouritesBlocked){details.stringValue=@"The favourites file could not be read. It has been preserved; no changes were saved.";return;}
    NSMutableSet* next=[favourites mutableCopy];if([next containsObject:e[@"path"]])[next removeObject:e[@"path"]];else [next addObject:e[@"path"]];
    NSError* error=nil;BOOL ok=[NSFileManager.defaultManager createDirectoryAtURL:favouritesURL.URLByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:&error];NSData* data=ok?[NSJSONSerialization dataWithJSONObject:[[next allObjects]sortedArrayUsingSelector:@selector(compare:)] options:NSJSONWritingPrettyPrinted error:&error]:nil;
    if(!data||![data writeToURL:favouritesURL options:NSDataWritingAtomic error:&error]){details.stringValue=error.localizedDescription?:@"Could not save favourites.";return;}favourites=next;[self filter:nil];
}
-(void)load:(id)sender {NSDictionary* e=[self selected];if(!e||!loadButton.enabled)return;[self stopPreview:nil];if([target loadLibraryURL:e[@"url"]instrument:track.indexOfSelectedItem])[self close];}
-(id<NSPasteboardWriting>)tableView:(NSTableView*)t pasteboardWriterForRow:(NSInteger)row{return matches[row][@"url"];}
-(void)windowWillClose:(NSNotification*)n{[self stopPreview:nil];}
@end
