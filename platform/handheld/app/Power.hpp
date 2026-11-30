#pragma once
// Saving the battery. While anything sounds, or the buttons are in use, the processor runs at
// full speed (the "performance" governor): at Knulli's own setting the clock drops when the load
// is light and the audio stutters as it speeds up again. Three seconds after the last button with
// nothing sounding, it goes back to the system's own setting, and the screen is drawn ten times a
// second rather than sixty. A button puts it back to full speed before the press is acted on, so
// the first note is on time. On a Mac, or without permission to change the governor, only the
// screen part applies.
#include <SDL.h>
#include <fstream>
#include <string>

namespace ui {

class Power {
    std::string path = "/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor";
    std::string quiet;    // the governor the system had when the app started
    bool canSet = false, fast = false;
    Uint32 lastBusy = 0;
    bool write(const std::string& g) { std::ofstream out(path); out << g << "\n"; out.flush(); return bool(out); }

public:
    static constexpr Uint32 RestAfter = 3000, RestFrameMs = 100;
    Power() {
        std::ifstream in(path);
        if (!(in >> quiet)) return;
        if (quiet == "performance") quiet = "schedutil";   // left at full speed by a previous run: the usual setting
        canSet = write("performance");
        fast = canSet;
        lastBusy = SDL_GetTicks();
        printf("Power: %s while idle, performance while busy%s\n", quiet.c_str(), canSet ? "" : " (can't change it here)");
    }
    ~Power() { if (canSet) write(quiet); }
    // Each frame, before acting on the buttons: is anything happening?
    void update(bool busy) {
        const Uint32 now = SDL_GetTicks();
        if (busy) lastBusy = now;
        const bool want = busy || !SDL_TICKS_PASSED(now, lastBusy + RestAfter);
        if (canSet && want != fast) { fast = want; write(fast ? "performance" : quiet); }
    }
    bool resting() const { return SDL_TICKS_PASSED(SDL_GetTicks(), lastBusy + RestAfter); }
};

} // namespace ui
