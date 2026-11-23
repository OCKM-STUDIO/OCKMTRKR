#pragma once
#include <cstdint>
// Retains running status across packets; real-time bytes never disturb a message.
struct MidiParser {
    uint8_t status=0,data[2]{};int count=0;bool sysex=false;
    template<class F> void feed(uint8_t b,F emit) {
        if(b>=0xf8){emit(b,0,0);return;}
        if(b&0x80){count=0;if(b==0xf0){sysex=true;status=0;return;}if(b==0xf7){sysex=false;status=0;return;}sysex=false;status=b;return;}
        if(sysex||!status)return;
        int size=(status<0xf0?((status&0xe0)==0xc0?1:2):(status==0xf2?2:1));
        data[count++]=b;
        if(count==size){emit(status,data[0],size==2?data[1]:0);count=0;if(status>=0xf0)status=0;}
    }
};
