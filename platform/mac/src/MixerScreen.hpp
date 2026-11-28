// The Mixer area as on the handheld: 16 track strips, the delay and reverb returns, and the master,
// each a fader (in dB, 0 dB marked) with a meter; a track's pan, mute and solo underneath.
//   ← → strip · [ ] four strips · ⌥↑↓ level · ⌥← → pan (a return: its setting) · ↑↓ a return's setting
//   X or M mute · Y or S solo (alone; ⇧ adds or takes out) · ⌫ resets · Space plays · Escape: Pattern
static constexpr int DelayStrip=Tracks,ReverbStrip=Tracks+1,MasterStrip=Tracks+2;
static int faderY(int percent,CGFloat top,CGFloat height){const double db=percent<=0?-40:std::clamp(20*std::log10(percent/100.0),-40.0,12.0);return int(top+height-(db+40)/52*height);}
static NSString* levelDb(int percent){return percent<=0?@"-INF dB":[NSString stringWithFormat:@"%+.1f dB",20*std::log10(percent/100.0)];}
static NSString* panWords(int pan){return pan==50?@"CENTRE":pan<50?[NSString stringWithFormat:@"LEFT %d",(50-pan)*2]:[NSString stringWithFormat:@"RIGHT %d",(pan-50)*2];}
-(void)sendReturns {[self sendDelayEffects];[self sendReverbEffects];[self markChanged];[self syncControls];}
-(void)changeReturn:(int)dx dy:(int)dy {
    const int fine=dx,coarse=-dy;
    if(mixStrip==DelayStrip){DelaySettings& dl=delaySettings;
        if(returnParam==0)dl.mix=std::clamp(dl.mix+(fine?fine:coarse*5),0,100);else if(returnParam==1)dl.division=std::clamp(dl.division+(fine?fine:coarse),0,4);else dl.feedback=std::clamp(dl.feedback+(fine?fine:coarse*5),0,85);}
    else{ReverbSettings& rv=reverbSettings;int& v=returnParam==0?rv.mix:returnParam==1?rv.size:rv.tone;v=std::clamp(v+(fine?fine:coarse*(returnParam==0?5:10)),0,100);}
    [self sendReturns];
}
-(void)setMaster:(int)v {volume.integerValue=std::clamp(v,0,100);[self volume:volume];}
-(void)mixMute {TrackMix& m=trackMix[mixStrip];m.mute=!m.mute;[self sendTrackMix:mixStrip];[self markChanged];[self syncMixerControls];}
-(void)mixSolo:(BOOL)add {
    TrackMix& m=trackMix[mixStrip];int others=0;for(int t=0;t<Tracks;t++)others+=t!=mixStrip&&trackMix[t].solo;
    if(add){m.solo=!m.solo;[self sendTrackMix:mixStrip];}
    else if(m.solo&&!others){m.solo=false;[self sendTrackMix:mixStrip];}
    else for(int t=0;t<Tracks;t++){TrackMix& n=trackMix[t];if(n.solo!=(t==mixStrip)){n.solo=t==mixStrip;[self sendTrackMix:t];}}
    int soloed=0;for(const auto& x:trackMix)soloed+=x.solo;
    [self message:soloed==0?@"Solo off: every track plays":soloed==1&&m.solo?[NSString stringWithFormat:@"Track %02d alone · S: all back · ⇧S: add one",mixStrip+1]:[NSString stringWithFormat:@"%d tracks soloed",soloed]];
    [self markChanged];[self syncMixerControls];
}
-(BOOL)mixerScreenKey:(NSEvent*)event {
    const NSEventModifierFlags flags=event.modifierFlags;if(flags&NSEventModifierFlagCommand)return NO;
    const BOOL option=(flags&NSEventModifierFlagOption)!=0,shift=(flags&NSEventModifierFlagShift)!=0;const unsigned short code=event.keyCode;
    const int dx=code==123?-1:code==124?1:0,dy=code==126?-1:code==125?1:0;NSString* k=event.charactersIgnoringModifiers.lowercaseString;
    const BOOL master=mixStrip==MasterStrip,isReturn=mixStrip==DelayStrip||mixStrip==ReverbStrip;
    if(dx||dy){
        if(option){
            if(isReturn)[self changeReturn:dx dy:dy];
            else if(master){if(dy)[self setMaster:(int)volume.integerValue-dy*5];}
            else{TrackMix& m=trackMix[mixStrip];if(dy)m.level=std::clamp(m.level-dy*5,0,MaxTrackLevel);else m.pan=std::clamp(m.pan+dx*5,0,100);[self sendTrackMix:mixStrip];[self markChanged];[self syncMixerControls];}
        }else if(dx)mixStrip=std::clamp(mixStrip+dx,0,MasterStrip);
        else if(isReturn)returnParam=std::clamp(returnParam+dy,0,2);
        [mixerScreen setNeedsDisplay:YES];return YES;
    }
    if([k isEqual:@"["]){mixStrip=std::max(0,mixStrip-4);[mixerScreen setNeedsDisplay:YES];return YES;}
    if([k isEqual:@"]"]){mixStrip=std::min(MasterStrip,mixStrip+4);[mixerScreen setNeedsDisplay:YES];return YES;}
    if([k isEqual:@" "]){if(engine.playing)[self stop:nil];else [self play:nil];[self.window makeFirstResponder:mixerScreen];return YES;}
    if(code==51||code==117){
        if(mixStrip==DelayStrip){delaySettings=DelaySettings{};[self sendReturns];[self message:@"Delay reset"];}
        else if(mixStrip==ReverbStrip){reverbSettings=ReverbSettings{};[self sendReturns];[self message:@"Reverb reset"];}
        else if(master)[self setMaster:70];
        else{trackMix[mixStrip]=TrackMix{};[self sendTrackMix:mixStrip];[self markChanged];[self syncMixerControls];[self message:[NSString stringWithFormat:@"Track %02d reset",mixStrip+1]];}
        [mixerScreen setNeedsDisplay:YES];return YES;
    }
    if(!master&&!isReturn){
        if([k isEqual:@"x"]||[k isEqual:@"m"]){if(!event.isARepeat)[self mixMute];[mixerScreen setNeedsDisplay:YES];return YES;}
        if([k isEqual:@"y"]||[k isEqual:@"s"]){if(!event.isARepeat)[self mixSolo:shift];[mixerScreen setNeedsDisplay:YES];return YES;}
    }
    return isReturn||master;
}
// Strip geometry, shared by drawing and clicks.
-(CGFloat)stripX:(int)i width:(CGFloat)w {const CGFloat stripW=std::min(52.,(w-40)/(MasterStrip+1)),x0=(w-(MasterStrip+1)*stripW-24)/2;return x0+i*stripW+(i>=DelayStrip?12:0)+(i==MasterStrip?12:0);}
-(void)mixerScreenClick:(NSPoint)p count:(NSInteger)count {
    const NSRect b=mixerScreen.bounds;const CGFloat stripW=std::min(52.,(b.size.width-40)/(MasterStrip+1)),faderTop=ScreenTop+ScreenRow+10,faderH=std::max(160.,b.size.height-faderTop-140);
    for(int i=0;i<=MasterStrip;i++){const CGFloat sx=[self stripX:i width:b.size.width];if(p.x<sx||p.x>=sx+stripW)continue;mixStrip=i;
        const BOOL master=i==MasterStrip,isReturn=i==DelayStrip||i==ReverbStrip;
        if(p.y>=faderTop&&p.y<faderTop+faderH){   // on the fader: that level, in dB
            const double db=(faderTop+faderH-p.y)/faderH*52-40;const int percent=db<=-40?0:int(std::lround(100*std::pow(10,db/20)));
            if(master)[self setMaster:std::min(100,percent)];else if(isReturn){if(i==DelayStrip)delaySettings.mix=std::min(100,percent);else reverbSettings.mix=std::min(100,percent);returnParam=0;[self sendReturns];}
            else{trackMix[i].level=std::clamp(percent,0,MaxTrackLevel);[self sendTrackMix:i];[self markChanged];[self syncMixerControls];}}
        else if(!master&&!isReturn&&p.y>=faderTop+faderH+20){const CGFloat my=faderTop+faderH+22;if(p.y<my+ScreenRow)[self mixMute];else if(p.y<my+ScreenRow*2)[self mixSolo:NO];}
        break;}
    [mixerScreen setNeedsDisplay:YES];
}
-(void)drawMixerScreen:(NSRect)b {
    [color(.045,.06,.075) setFill];NSRectFill(b);
    const CGFloat stripW=std::min(52.,(b.size.width-40)/(MasterStrip+1)),faderTop=ScreenTop+ScreenRow+10,faderH=std::max(160.,b.size.height-faderTop-140);
    NSColor* blue=color(.56,.72,1);NSColor* gold=color(.95,.76,.48);NSColor* red=color(.79,.34,.29);
    BOOL anySolo=NO;for(const auto& m:trackMix)anySolo=anySolo||m.solo;
    for(int i=0;i<=MasterStrip;i++){
        const BOOL master=i==MasterStrip,isReturn=i==DelayStrip||i==ReverbStrip,cur=i==mixStrip;const CGFloat sx=[self stripX:i width:b.size.width];
        if(cur){[selectFill() setFill];NSRectFill(NSMakeRect(sx,ScreenTop-2,stripW-4,faderH+ScreenRow*6));}
        if(i==DelayStrip||master){[color(.14,.18,.2) setFill];NSRectFill(NSMakeRect(sx-7,ScreenTop,1,faderH+ScreenRow*5));}
        NSString* label=master?@"MS":i==DelayStrip?@"DL":i==ReverbStrip?@"RV":[NSString stringWithFormat:@"%02d",i+1];
        text(label,sx+(stripW-4)/2-CellWidth,ScreenTop+3,13,cur?accent():isReturn?gold:dimInk(),true);
        const int level=master?(int)volume.integerValue:i==DelayStrip?delaySettings.mix:i==ReverbStrip?reverbSettings.mix:trackMix[i].level;
        const BOOL silent=!master&&!isReturn&&(trackMix[i].mute||(anySolo&&!trackMix[i].solo));
        const CGFloat fx=sx+(stripW-4)/2-10;const int y=faderY(level,faderTop,faderH);
        [color(.16,.2,.24) setFill];NSRectFill(NSMakeRect(fx,faderTop,10,faderH));
        if(!master&&!isReturn){[dimInk() setFill];NSRectFill(NSMakeRect(fx-3,faderY(100,faderTop,faderH),16,1));}
        const BOOL levelPicked=!isReturn||returnParam==0;
        [(silent?faintInk():cur&&levelPicked?accent():isReturn?gold:blue) setFill];NSRectFill(NSMakeRect(fx,y,10,faderTop+faderH-y));
        if(!isReturn){const float now=master?engine.peak.load():engine.trackPeaks[size_t(i)].load();meterShown[size_t(i)]=std::max(now,meterShown[size_t(i)]*.92f);const float l=meterShown[size_t(i)];
            const double mdb=l>1e-5f?std::clamp(20*std::log10(double(l)),-48.0,0.0):-48;const CGFloat mh=(mdb+48)/48*faderH;
            [color(.09,.12,.14) setFill];NSRectFill(NSMakeRect(fx+14,faderTop,7,faderH));if(mh>0){[(l>.98f?red:l>.5f?color(.95,.64,.23):accent()) setFill];NSRectFill(NSMakeRect(fx+14,faderTop+faderH-mh,7,mh));}}
        const CGFloat py=faderTop+faderH+8;
        if(isReturn){NSString* letters=i==DelayStrip?@"TF":@"ST";for(int k=0;k<2;k++)text([letters substringWithRange:NSMakeRange(k,1)],fx+2,py+14+k*ScreenRow,13,cur&&returnParam==k+1?accent():color(.75,.78,.82),true);}
        else if(!master){const TrackMix& m=trackMix[i];const CGFloat cx=sx+(stripW-4)/2,w=stripW-12,px=sx+4+m.pan*w/100;
            [color(.14,.18,.2) setFill];NSRectFill(NSMakeRect(sx+4,py+4,w,1));[dimInk() setFill];NSRectFill(NSMakeRect(cx,py,1,9));
            if(std::abs(px-cx)>=1){[(cur?accent():color(.75,.78,.82)) setFill];NSRectFill(NSMakeRect(std::min(cx,px),py+2,std::abs(px-cx)+1,5));}
            text(@"M",fx+2,py+14,13,m.mute?red:faintInk(),true);text(@"S",fx+2,py+14+ScreenRow,13,m.solo?accent():faintInk(),true);}
    }
    NSString* info;NSArray* hints=@[@"← →",@"strip",@"⌥↑↓",@"level",@"⌥← →",@"pan",@"M",@"mute",@"S",@"solo",@"⌫",@"reset",@"Space",@"play"];
    static NSString* const divisions[]={@"1/16",@"1/8",@"DOTTED 1/8",@"1/4",@"1/2"};
    if(mixStrip==MasterStrip)info=[NSString stringWithFormat:@"MASTER %ld%% · ⌥↑↓ changes",(long)volume.integerValue];
    else if(mixStrip==DelayStrip){const DelaySettings& dl=delaySettings;NSString* parts[]={[NSString stringWithFormat:@"LEVEL %d%%",dl.mix],[NSString stringWithFormat:@"TIME %@",divisions[std::clamp(dl.division,0,4)]],[NSString stringWithFormat:@"FEEDBACK %d%%",dl.feedback]};
        info=@"DELAY";for(int k=0;k<3;k++)info=[info stringByAppendingFormat:@" · %@%@",k==returnParam?@"▸":@"",parts[k]];hints=@[@"↑↓",@"setting",@"⌥← →",@"change",@"⌫",@"reset",@"← →",@"strip"];}
    else if(mixStrip==ReverbStrip){const ReverbSettings& rv=reverbSettings;NSString* parts[]={[NSString stringWithFormat:@"LEVEL %d%%",rv.mix],[NSString stringWithFormat:@"SIZE %d",rv.size],[NSString stringWithFormat:@"TONE %d",rv.tone]};
        info=@"REVERB";for(int k=0;k<3;k++)info=[info stringByAppendingFormat:@" · %@%@",k==returnParam?@"▸":@"",parts[k]];hints=@[@"↑↓",@"setting",@"⌥← →",@"change",@"⌫",@"reset",@"← →",@"strip"];}
    else{const TrackMix& m=trackMix[mixStrip];NSString* name=mixStrip<(int)trackNames.count&&[trackNames[mixStrip] length]?[@" " stringByAppendingString:trackNames[mixStrip]]:@"";
        info=[NSString stringWithFormat:@"TRACK %02d%@ · %d%% (%@) · %@%@%@",mixStrip+1,name,m.level,levelDb(m.level),panWords(m.pan),m.mute?@" · MUTED":@"",m.solo?@" · SOLO":@""];}
    [self setBarInfo:info hints:hints];
}
