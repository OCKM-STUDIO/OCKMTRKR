#pragma once
// The colour schemes, the handheld's own (core/ui/Schemes.hpp: MENU > Colours there), so the Mac
// looks the same and offers the same choice (Settings, ⌘,). NEON unless you pick another.
#include "ui/Schemes.hpp"
static constexpr int MacSchemeCount=ui::SchemeCount;
static NSColor* palBg;static NSColor* palPanel;static NSColor* palBar;static NSColor* palLine;static NSColor* palKey;static NSColor* palText;static NSColor* palSoft;static NSColor* palDim;
static NSColor* palFaint;static NSColor* palAmber;static NSColor* palGold;static NSColor* palGreen;static NSColor* palBlue;static NSColor* palSelect;static NSColor* palBeat;static NSColor* palRed;
static int macSchemeIndex=-1;
static int defaultScheme(){for(int i=0;i<MacSchemeCount;i++)if(!strcmp(ui::Schemes[i].name,"NEON"))return i;return 0;}
static void useMacScheme(int i){
    if(i<0||i>=MacSchemeCount)i=defaultScheme();macSchemeIndex=i;
    const ui::Scheme& s=ui::Schemes[i];auto c=[](ui::SchemeColour x){return [NSColor colorWithSRGBRed:x.r/255. green:x.g/255. blue:x.b/255. alpha:1];};
    palBg=c(s.bg);palPanel=c(s.panel);palBar=c(s.bar);palLine=c(s.line);palKey=c(s.key);palText=c(s.text);palSoft=c(s.soft);palDim=c(s.dim);
    palFaint=c(s.faint);palAmber=c(s.amber);palGold=c(s.gold);palGreen=c(s.green);palBlue=c(s.blue);palSelect=c(s.select);palBeat=c(s.beat);palRed=c(s.red);
}
static void ensureScheme(){if(macSchemeIndex<0){int saved=-1;NSString* name=[NSUserDefaults.standardUserDefaults stringForKey:@"colourScheme"];for(int i=0;i<MacSchemeCount;i++)if([name isEqual:@(ui::Schemes[i].name)])saved=i;useMacScheme(saved);}}
