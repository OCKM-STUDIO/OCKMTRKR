// TrackerView's Export Audio: the song, or this pattern looped, as a mixed track and/or a stem a
// track, in WAV or FLAC (24-bit, 48 kHz), into a folder you choose. It renders on its own engine in
// the background, so playing and editing carry on (what's exported is the project as it was when
// you clicked Export).
static NSString* exportSafe(NSString* s){NSMutableString* m=[s mutableCopy];for(NSString* bad in @[@"/",@":",@"\\"])[m replaceOccurrencesOfString:bad withString:@"-" options:0 range:NSMakeRange(0,m.length)];return m;}
// The files an export makes: (file name, track) pairs, track -1 for the mix.
-(NSArray<NSArray*>*)exportPlan:(const Project&)p settings:(const BounceSettings&)b mix:(BOOL)mix stems:(BOOL)stems flac:(BOOL)flac base:(NSString*)base {
    NSMutableArray* plan=[NSMutableArray array];NSString* ext=flac?@"flac":@"wav";
    if(mix)[plan addObject:@[[NSString stringWithFormat:@"%@ – Mix.%@",base,ext],@(-1)]];
    if(stems)for(int t:bounceTracks(p,b)){NSString* name=trackNames[t].length?trackNames[t]:@"Track";
        [plan addObject:@[[NSString stringWithFormat:@"%@ – %02d %@.%@",base,t+1,exportSafe(name),ext],@(t)]];}
    return plan;
}
// The export itself; any thread. Returns the files written, or nil (and says why) if it couldn't.
-(NSArray<NSURL*>*)exportProject:(Project)p samples:(std::array<Sample,Instruments>)samples to:(NSURL*)folder settings:(BounceSettings)b plan:(NSArray<NSArray*>*)plan flac:(BOOL)flac
                           progress:(void(^)(NSString*))progress error:(NSString**)error {
    NSMutableArray* written=[NSMutableArray array];
    for(NSUInteger i=0;i<plan.count;i++){
        NSString* file=plan[i][0];b.track=[plan[i][1]intValue];
        if(progress)progress([NSString stringWithFormat:@"Exporting %lu of %lu: %@…",(unsigned long)i+1,(unsigned long)plan.count,file]);
        const std::vector<float> audio=bounce(p,samples,b);
        NSURL* url=[folder URLByAppendingPathComponent:file];
        const bool ok=!audio.empty()&&(flac?writeFlac(url,audio):writeWav24(url.path.UTF8String,audio));
        if(!ok){if(error)*error=[NSString stringWithFormat:@"Couldn't write %@.",file];return nil;}
        [written addObject:url];
    }
    return written;
}
// The project as it stands, as core sees it, for an export.
-(BOOL)exportSnapshot:(Project&)p samples:(std::array<Sample,Instruments>&)samples {
    patterns[selectedPattern]=cells;
    NSData* json=[NSJSONSerialization dataWithJSONObject:[self project] options:0 error:nil];std::string why;
    if(!json||!parseProject(std::string((const char*)json.bytes,json.length),p,why)){[self message:@"The project couldn't be prepared for export."];return NO;}
    samples=engine.samples;return YES;
}
-(void)exportAudio:(id)sender {
    if(exporting){[self message:@"An export is already running."];return;}
    NSView* box=[[NSView alloc]initWithFrame:NSMakeRect(0,0,360,150)];
    auto label=[&](NSString* s,NSRect f){NSTextField* l=[NSTextField labelWithString:s];l.frame=f;[box addSubview:l];return l;};
    label(@"Export",NSMakeRect(0,122,70,20));
    NSPopUpButton* what=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(75,118,285,26) pullsDown:NO];
    [what addItemWithTitle:[NSString stringWithFormat:@"The song (%lu %@)",(unsigned long)songOrder.count,songOrder.count==1?@"entry":@"entries"]];
    for(int loops:{1,2,4,8})[what addItemWithTitle:[NSString stringWithFormat:@"Pattern %02d, %d %@",selectedPattern+1,loops,loops==1?@"time":@"times"]];[box addSubview:what];
    NSButton* mix=[NSButton checkboxWithTitle:@"The mix: one file, as you hear it" target:nil action:nil];mix.frame=NSMakeRect(75,88,285,22);mix.state=NSControlStateValueOn;[box addSubview:mix];
    NSButton* stems=[NSButton checkboxWithTitle:@"Stems: a file a track, with its sends" target:nil action:nil];stems.frame=NSMakeRect(75,62,285,22);[box addSubview:stems];
    label(@"Format",NSMakeRect(0,28,70,20));
    NSPopUpButton* format=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(75,24,285,26) pullsDown:NO];[format addItemsWithTitles:@[@"WAV, 24-bit, 48 kHz",@"FLAC, 24-bit, 48 kHz (lossless, smaller)"]];[box addSubview:format];
    label(@"Muted tracks are left out. The tail rings on to silence.",NSMakeRect(0,0,360,18)).font=[NSFont systemFontOfSize:11];
    NSAlert* a=[NSAlert new];a.messageText=@"Export Audio";a.accessoryView=box;[a addButtonWithTitle:@"Choose Folder…"];[a addButtonWithTitle:@"Cancel"];
    [a beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r){
        if(r!=NSAlertFirstButtonReturn)return;
        if(mix.state!=NSControlStateValueOn&&stems.state!=NSControlStateValueOn){[self message:@"Choose the mix, the stems or both."];return;}
        BounceSettings b;const NSInteger pick=what.indexOfSelectedItem;b.song=pick==0;b.pattern=self->selectedPattern;b.loops=pick==0?1:1<<(pick-1);
        const BOOL flac=format.indexOfSelectedItem==1,withMix=mix.state==NSControlStateValueOn,withStems=stems.state==NSControlStateValueOn;
        NSOpenPanel* panel=[NSOpenPanel openPanel];panel.canChooseDirectories=YES;panel.canChooseFiles=NO;panel.canCreateDirectories=YES;panel.prompt=@"Export Here";
        if(self->projectURL)panel.directoryURL=self->projectURL.URLByDeletingLastPathComponent;
        [panel beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse chosen){
            if(chosen!=NSModalResponseOK)return;
            Project p;std::array<Sample,Instruments> samples;if(![self exportSnapshot:p samples:samples])return;
            NSString* base=self->projectURL?[self->projectURL.lastPathComponent stringByDeletingPathExtension]:@"Untitled";
            NSArray* plan=[self exportPlan:p settings:b mix:withMix stems:withStems flac:flac base:exportSafe(base)];
            if(!plan.count){[self message:@"Nothing to export: no unmuted track has notes there."];return;}
            NSURL* folder=panel.URL;self->exporting=YES;
            __weak TrackerView* weak=self;
            dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
                NSString* error=nil;
                NSArray* files=[weak exportProject:p samples:samples to:folder settings:b plan:plan flac:flac progress:^(NSString* s){dispatch_async(dispatch_get_main_queue(),^{[weak message:s];});} error:&error];
                dispatch_async(dispatch_get_main_queue(),^{TrackerView* v=weak;if(!v)return;v->exporting=NO;
                    if(!files){[v message:error?:@"The export didn't finish."];return;}
                    [v message:[NSString stringWithFormat:@"Exported %lu %@ to %@.",(unsigned long)files.count,files.count==1?@"file":@"files",folder.lastPathComponent]];
                    [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:files];});
            });
        }];
    }];
}
