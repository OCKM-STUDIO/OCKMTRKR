#include "../src/SampleLibrary.hpp"
#include <cassert>
#include <cstdio>
int main(){@autoreleasepool {
    NSDate* date=[NSDate dateWithTimeIntervalSince1970:1234];
    NSDictionary* valid=@{@"version":@1,@"fingerprint":@{@"size":@100,@"modified":@1234},@"duration":@.5,@"bpm":@120,@"pitch":@2};
    assert(usableMetadata(valid,@100,date).count==3);assert(!usableMetadata(valid,@101,date).count);assert(!usableMetadata(valid,@100,[date dateByAddingTimeInterval:1]).count);assert(!usableMetadata(@[],@100,date).count);
    assert([classifyKinds(libraryTags(@"808 kick warm"))containsObject:@"Kick"]);assert([classifyKinds(libraryTags(@"Top Loops"))containsObject:@"Top Loops"]);assert([classifyForm(libraryTags(@"one shot"))isEqual:@"One-shots"]);
    NSArray* entries=@[
      @{@"name":@"Kick 2",@"pack":@"A",@"path":@"a",@"search":@"kick warm a",@"kinds":[NSSet setWithObject:@"Kick"],@"form":@"One-shots",@"meta":@{@"duration":@.5,@"brightness":@500}},
      @{@"name":@"Loop 1",@"pack":@"B",@"path":@"b",@"search":@"loop b",@"kinds":[NSSet setWithObject:@"Top Loops"],@"form":@"Loops",@"meta":@{@"duration":@4,@"bpm":@124,@"pitch":@2,@"brightness":@3000}},
      @{@"name":@"Loop 2",@"pack":@"B",@"path":@"c",@"search":@"loop b",@"kinds":[NSSet setWithObject:@"Top Loops"],@"form":@"Loops",@"meta":@{}}];
    NSSet* favourites=[NSSet setWithObject:@"a"];
    assert(filterLibrary(entries,@"warm kick",@"",@"Kick",@"One-shots",-1,0,0,@"Dark",@"Under 1s",NO,favourites,0).count==1);
    assert(filterLibrary(entries,@"",@"B",@"",@"Loops",2,120,125,@"Bright",@"1–5s",NO,favourites,0).count==1);
    assert(filterLibrary(entries,@"",@"",@"",@"",-1,0,0,@"",@"",YES,favourites,0).count==1);
    NSArray* sorted=filterLibrary(entries,@"",@"",@"",@"",-1,0,0,@"",@"",NO,favourites,2);assert([sorted[0][@"path"]isEqual:@"b"]);
    // Isolated scan verifies new files remain browsable without a cached analysis.
    NSURL* dir=[[NSURL fileURLWithPath:NSTemporaryDirectory()]URLByAppendingPathComponent:[@"TrackerLibraryTest-" stringByAppendingString:NSUUID.UUID.UUIDString]];
    NSURL* pack=[dir URLByAppendingPathComponent:@"Kicks"];[NSFileManager.defaultManager createDirectoryAtURL:pack withIntermediateDirectories:YES attributes:nil error:nil];
    [NSData.data writeToURL:[pack URLByAppendingPathComponent:@"kick.wav"] atomically:YES];NSString* report=nil;
    NSArray* scanned=readLibrary(dir,[dir URLByAppendingPathComponent:@"none.json"],&report);assert(scanned.count==1);assert([scanned[0][@"kinds"]containsObject:@"Kick"]);assert([scanned[0][@"meta"]count]==0);
    [NSFileManager.defaultManager removeItemAtURL:dir error:nil];
    // Optional local integration check; the portable suite needs no personal library.
    if(getenv("TRACKR_TEST_LIBRARY")){
        NSURL* root=[NSURL fileURLWithPath:@(getenv("TRACKR_TEST_LIBRARY"))];
        NSURL* cache=[NSURL fileURLWithPath:[NSHomeDirectory()stringByAppendingPathComponent:@"Library/Application Support/Sample Play/Smartscan/catalogue.json"]];
        NSArray* real=readLibrary(root,cache,&report);assert(real.count>0);
        printf("Library scan: %lu files\n",(unsigned long)real.count);
    }
    puts("PASS: metadata freshness, classification, combined filters, unknown metadata, favourites, sorting, uncached files");
}return 0;}
