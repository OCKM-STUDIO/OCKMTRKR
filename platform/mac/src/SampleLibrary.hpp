#pragma once
#import <Foundation/Foundation.h>
#include <cmath>

// Reads Sample Play's Smartscan v1 catalogue without modifying it.
static NSArray<NSString*>* soundKinds(){return @[@"Kick",@"Snare",@"Clap",@"Hat / cymbal",@"Percussion",@"Top Loops",@"Drum break / kit",@"Bass",@"Melodic",@"Vocal",@"FX",@"Untagged"];}
static NSSet* libraryExtensions(){return [NSSet setWithArray:@[@"wav",@"wave",@"aif",@"aiff",@"caf",@"mp3",@"m4a",@"flac"]];}
static NSSet* libraryTags(NSString* text){NSArray* words=[text.lowercaseString componentsSeparatedByCharactersInSet:NSCharacterSet.alphanumericCharacterSet.invertedSet];return [NSSet setWithArray:words];}
static BOOL matchesWords(NSSet* tags,NSString* words){return [tags intersectsSet:[NSSet setWithArray:[words componentsSeparatedByString:@" "]]];}
static NSSet* classifyKinds(NSSet* tags){
    NSArray* words=@[@"kick kicks bd kickdrum",@"snare snares sd rim rimshot",@"clap claps handclap handclaps",@"hat hats hihat hihats closedhat openhat cymbal cymbals ride crash ch oh",@"perc percussion tom toms shaker conga cowbell tambourine",@"tops toploop toploops",@"break breaks drumloop drumloops kit kits drum drums",@"bass basses sub subbass",@"synth synths keys piano chords lead pluck stab stabs strings organ guitar melody melodic",@"vocal vocals vox voice acapella",@"fx sfx riser sweep impact foley"];
    NSMutableSet* result=[NSMutableSet set];for(NSUInteger i=0;i<words.count;i++)if(matchesWords(tags,words[i]))[result addObject:soundKinds()[i]];
    if([tags containsObject:@"top"]&&matchesWords(tags,@"loop loops"))[result addObject:@"Top Loops"];return result;
}
static NSString* classifyForm(NSSet* tags){if(matchesWords(tags,@"oneshot oneshots oneshott singles")||([tags containsObject:@"one"]&&matchesWords(tags,@"shot shots shott")))return @"One-shots";if(matchesWords(tags,@"loop loops drumloop drumloops break breaks"))return @"Loops";return nil;}
static NSDictionary* usableMetadata(id record,NSNumber* size,NSDate* modified){
    if(![record isKindOfClass:NSDictionary.class]||![record[@"version"] isKindOfClass:NSNumber.class]||[record[@"version"] intValue]!=1)return @{};
    id fp=record[@"fingerprint"];if(![fp isKindOfClass:NSDictionary.class]||![fp[@"size"] isKindOfClass:NSNumber.class]||![fp[@"modified"] isKindOfClass:NSNumber.class]||![size isEqualToNumber:fp[@"size"]]||fabs(modified.timeIntervalSince1970-[fp[@"modified"] doubleValue])>.001)return @{};
    NSMutableDictionary* safe=[NSMutableDictionary dictionary];
    for(NSString* k in @[@"duration",@"bpm",@"pitch",@"brightness",@"tonalStrength",@"bpmConfidence",@"keyConfidence"])if([record[k] isKindOfClass:NSNumber.class]&&std::isfinite([record[k] doubleValue]))safe[k]=record[k];
    if(safe[@"pitch"]&&([safe[@"pitch"] intValue]<0||[safe[@"pitch"] intValue]>11))[safe removeObjectForKey:@"pitch"];
    for(NSString* k in @[@"bpmSource",@"keySource",@"mode",@"error"])if([record[k] isKindOfClass:NSString.class])safe[k]=record[k];
    return safe;
}
static NSArray<NSDictionary*>* readLibrary(NSURL* root,NSURL* catalogue,NSString** report){
    NSData* data=[NSData dataWithContentsOfURL:catalogue];id json=data?[NSJSONSerialization JSONObjectWithData:data options:0 error:nil]:nil;
    NSDictionary* records=[json isKindOfClass:NSDictionary.class]&&[json[@"records"] isKindOfClass:NSDictionary.class]?json[@"records"]:@{};
    NSMutableArray* result=[NSMutableArray array];__block NSUInteger errors=0;NSUInteger cached=0;
    NSArray* keys=@[NSURLIsRegularFileKey,NSURLFileSizeKey,NSURLContentModificationDateKey];
    NSDirectoryEnumerator* files=[NSFileManager.defaultManager enumeratorAtURL:root includingPropertiesForKeys:keys options:NSDirectoryEnumerationSkipsHiddenFiles|NSDirectoryEnumerationSkipsPackageDescendants errorHandler:^BOOL(NSURL*,NSError*){errors++;return YES;}];
    for(NSURL* url in files){@autoreleasepool {
        if(![libraryExtensions() containsObject:url.pathExtension.lowercaseString])continue;
        NSDictionary* resource=[url resourceValuesForKeys:keys error:nil];if(![resource[NSURLIsRegularFileKey] boolValue])continue;
        NSArray* parts=url.pathComponents;NSUInteger depth=root.pathComponents.count;if(parts.count<=depth)continue;
        NSString* pack=parts.count>depth+1?parts[depth]:@"Loose samples";
        NSString* folders=[[parts subarrayWithRange:NSMakeRange(depth,parts.count-depth-1)] componentsJoinedByString:@" "];
        NSString* name=url.lastPathComponent.stringByDeletingPathExtension;
        NSSet* nt=libraryTags(name);NSSet* ft=libraryTags(folders);NSMutableSet* kinds=[classifyKinds(nt) mutableCopy];
        NSMutableSet* specific=[kinds mutableCopy];[specific removeObject:@"Drum break / kit"];if(!specific.count)[kinds unionSet:classifyKinds(ft)];
        if([classifyKinds(ft) containsObject:@"Top Loops"])[kinds addObject:@"Top Loops"];if(!kinds.count)[kinds addObject:@"Untagged"];
        NSDictionary* meta=usableMetadata(records[url.path],resource[NSURLFileSizeKey],resource[NSURLContentModificationDateKey]);if(meta.count)cached++;
        NSString* form=[kinds containsObject:@"Top Loops"]?@"Loops":classifyForm(nt)?:classifyForm(ft);
        if(!form&&meta[@"duration"]){double duration=[meta[@"duration"] doubleValue];if(duration<1)form=@"One-shots";else if(duration>=2&&[meta[@"bpmSource"] isEqual:@"audio estimate"]&&[meta[@"bpmConfidence"] doubleValue]>.65)form=@"Loops";}
        [result addObject:@{@"url":url,@"path":url.path,@"name":name,@"pack":pack,@"kinds":kinds,@"form":form?:@"Untagged",@"meta":meta,@"search":[[name stringByAppendingFormat:@" %@ %@",pack,folders] lowercaseString]}];
    }}
    *report=[NSString stringWithFormat:@"%lu samples · %lu with current Smartscan data%@",(unsigned long)result.count,(unsigned long)cached,errors?@" · some folders could not be read":(records.count?@"":@" · no readable catalogue; filename browsing available")];
    return result;
}
static NSArray* filterLibrary(NSArray* entries,NSString* query,NSString* pack,NSString* kind,NSString* form,NSInteger key,double minBPM,double maxBPM,NSString* character,NSString* length,BOOL onlyFavourites,NSSet* favourites,NSInteger sort){
    NSArray* terms=[query.lowercaseString componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];NSMutableArray* result=[NSMutableArray array];
    for(NSDictionary* entry in entries){NSDictionary* m=entry[@"meta"];BOOL match=YES;for(NSString* term in terms)if(term.length&&![entry[@"search"] containsString:term]){match=NO;break;}
        if(!match||(pack.length&&![entry[@"pack"] isEqual:pack])||(kind.length&&![entry[@"kinds"] containsObject:kind])||(form.length&&![entry[@"form"] isEqual:form])||(onlyFavourites&&![favourites containsObject:entry[@"path"]]))continue;
        if(key>=0&&(!m[@"pitch"]||[m[@"pitch"] integerValue]!=key))continue;
        if((minBPM>0||maxBPM>0)&&(!m[@"bpm"]||[m[@"bpm"] doubleValue]<minBPM||(maxBPM>0&&[m[@"bpm"] doubleValue]>maxBPM)))continue;
        if([character isEqual:@"Dark"]&&(!m[@"brightness"]||[m[@"brightness"] doubleValue]>=1200))continue;
        if([character isEqual:@"Bright"]&&(!m[@"brightness"]||[m[@"brightness"] doubleValue]<2500))continue;
        if([character isEqual:@"Tonal"]&&(!m[@"tonalStrength"]||[m[@"tonalStrength"] doubleValue]<=.3))continue;
        if(length.length){if(!m[@"duration"])continue;double d=[m[@"duration"] doubleValue];if(([length isEqual:@"Under 1s"]&&d>=1)||([length isEqual:@"1–5s"]&&(d<1||d>5))||([length isEqual:@"Over 5s"]&&d<=5))continue;}
        [result addObject:entry];
    }
    [result sortUsingComparator:^NSComparisonResult(NSDictionary* a,NSDictionary* b){NSComparisonResult order=NSOrderedSame;
        if(sort==1)order=[a[@"pack"] localizedStandardCompare:b[@"pack"]];
        if(sort==2||sort==3){NSString* key=sort==2?@"bpm":@"duration";NSNumber* x=a[@"meta"][key];NSNumber* y=b[@"meta"][key];if(!x&&y)return NSOrderedDescending;if(x&&!y)return NSOrderedAscending;if(x&&y)order=[x compare:y];}
        return order==NSOrderedSame?[a[@"name"] localizedStandardCompare:b[@"name"]]:order;
    }];return result;
}
