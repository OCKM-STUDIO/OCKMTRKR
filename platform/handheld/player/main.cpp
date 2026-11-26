// ockm-play: plays an OCKM TRKR project through SDL2 audio. The first handheld
// program, before the real UI: no editing, just playback, meters and a log.
//
//   ockm-play [options] <project.trkr | folder>
//     --samples DIR     another folder to search for samples by file name (repeatable)
//     --budget rg40xxv  apply the RG40XXV voice budget (default: none)
//     --buffer N        audio buffer in frames (default 256)
//     --seconds N       stop after N seconds
//     --wav FILE        render to a WAV file instead of playing (needs --seconds)
//     --no-window       audio only
//
// Quit: the menu (guide) key, Start + Select, holding any button for 2 seconds,
// Escape, closing the window, or --seconds running out. Buttons are read
// directly every frame, so quitting doesn't depend on SDL's events.
// Every button, hat and stick event is logged, for building the button map.

#include "project/Project.hpp"
#include <SDL.h>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

using namespace tracker;
namespace fs = std::filesystem;

namespace {

std::atomic<bool> quit{false};
void onSignal(int) { quit = true; }

struct Audio {
    Engine* engine = nullptr;
    unsigned buffer = 256;
    std::atomic<float> worstLoad{0};   // highest callback time / buffer time since last read
};

void callback(void* user, Uint8* stream, int bytes) {
    auto* a = static_cast<Audio*>(user);
    auto start = std::chrono::steady_clock::now();
    unsigned frames = unsigned(bytes / int(sizeof(float) * 2));
    a->engine->render(reinterpret_cast<float*>(stream), frames);
    double spent = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    float load = float(spent / (frames / Rate));
    float seen = a->worstLoad.load(std::memory_order_relaxed);
    while (load > seen && !a->worstLoad.compare_exchange_weak(seen, load)) {}
}

std::string findProject(const std::string& arg) {
    std::error_code ec;
    if (!fs::is_directory(arg, ec)) return arg;
    std::vector<fs::path> found;
    for (const auto& entry : fs::directory_iterator(arg, ec))
        if (entry.path().extension() == ".trkr" || entry.path().extension() == ".trackermac") found.push_back(entry.path());
    std::sort(found.begin(), found.end());
    return found.empty() ? std::string() : found.front().string();
}

void draw(SDL_Renderer* r, const Engine& e, float budgetLoad, int w, int h) {
    SDL_SetRenderDrawColor(r, 12, 12, 16, 255);
    SDL_RenderClear(r);
    // Row position in the pattern.
    int row = e.row.load(), length = Rows;
    SDL_SetRenderDrawColor(r, 40, 40, 52, 255);
    SDL_Rect lane{20, 20, w - 40, 16};
    SDL_RenderFillRect(r, &lane);
    SDL_SetRenderDrawColor(r, 240, 160, 40, 255);
    SDL_Rect pos{20 + (w - 40) * row / length, 20, std::max(4, (w - 40) / length), 16};
    if (e.playing) SDL_RenderFillRect(r, &pos);
    // Sixteen track meters.
    int top = 60, bottom = h - 70, bar = (w - 40) / Tracks;
    for (int t = 0; t < Tracks; t++) {
        float peak = std::min(1.f, e.trackPeaks[size_t(t)].load());
        int height = int((bottom - top) * std::sqrt(peak));
        SDL_SetRenderDrawColor(r, 30, 30, 40, 255);
        SDL_Rect back{20 + t * bar + 2, top, bar - 4, bottom - top};
        SDL_RenderFillRect(r, &back);
        SDL_SetRenderDrawColor(r, 90, 200, 140, 255);
        SDL_Rect level{20 + t * bar + 2, bottom - height, bar - 4, height};
        SDL_RenderFillRect(r, &level);
    }
    // Voice budget load: green, then orange, then red as it fills.
    SDL_SetRenderDrawColor(r, 40, 40, 52, 255);
    SDL_Rect meter{20, h - 40, w - 40, 16};
    SDL_RenderFillRect(r, &meter);
    float load = std::min(1.f, budgetLoad);
    if (load < .7f) SDL_SetRenderDrawColor(r, 90, 200, 140, 255);
    else if (load < .9f) SDL_SetRenderDrawColor(r, 240, 160, 40, 255);
    else SDL_SetRenderDrawColor(r, 230, 60, 60, 255);
    SDL_Rect fill{20, h - 40, int((w - 40) * load), 16};
    SDL_RenderFillRect(r, &fill);
    SDL_RenderPresent(r);
}

int usage(const char* name) {
    fprintf(stderr, "usage: %s [--samples DIR] [--budget rg40xxv] [--buffer N] [--seconds N] [--wav FILE] [--no-window] <project.trkr | folder>\n", name);
    return 2;
}

} // namespace

int main(int argc, char** argv) {
    std::vector<std::string> sampleFolders;
    std::string projectArg, wavOut, budgetName;
    unsigned buffer = 256;
    double seconds = 0;
    bool window = true;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
        if (a == "--samples") sampleFolders.push_back(next());
        else if (a == "--budget") budgetName = next();
        else if (a == "--buffer") buffer = unsigned(std::clamp(std::atoi(next().c_str()), 32, 4096));
        else if (a == "--seconds") seconds = std::atof(next().c_str());
        else if (a == "--wav") wavOut = next();
        else if (a == "--no-window") window = false;
        else if (!a.empty() && a[0] != '-' && projectArg.empty()) projectArg = a;
        else return usage(argv[0]);
    }
    if (projectArg.empty() || (!wavOut.empty() && seconds <= 0) || (!budgetName.empty() && budgetName != "rg40xxv")) return usage(argv[0]);
    setvbuf(stdout, nullptr, _IOLBF, 0);

    std::string path = findProject(projectArg), error;
    if (path.empty()) { printf("No .trkr project found in %s\n", projectArg.c_str()); return 1; }
    Project project;
    if (!readProjectFile(path, project, error)) { printf("Could not open %s: %s\n", path.c_str(), error.c_str()); return 1; }
    printf("Project: %s (version %d, %d BPM, %zu patterns, song of %zu)\n", path.c_str(), project.version, project.bpm, project.patterns.size(), project.song.size());

    SampleFinder finder;
    finder.addFolder(fs::path(path).parent_path().string());
    for (const auto& folder : sampleFolders) finder.addFolder(folder);
    std::array<Sample, Instruments> samples;
    std::vector<std::string> missing;
    if (!loadProjectSamples(project, finder, samples, missing, error)) { printf("Could not load samples: %s\n", error.c_str()); return 1; }
    for (const auto& m : missing) printf("Missing sample, left silent. %s\n", m.c_str());

    auto engine = std::make_unique<Engine>();
    if (budgetName == "rg40xxv") { engine->budget = rg40xxvBudget(); setRingsModalModes(rg40xxvRingsModes); printf("Voice budget: RG40XXV\n"); }
    applyProject(*engine, project, std::move(samples));
    engine->push(project.song.size() > 1 ? Command{Command::PlaySong, 0, 0} : Command{Command::Play, 0, project.song[0]});

    // Offline render: no audio device needed.
    if (!wavOut.empty()) {
        std::vector<float> out(size_t(seconds * Rate) * 2);
        for (size_t at = 0; at < out.size() / 2; at += buffer)
            engine->render(&out[at * 2], unsigned(std::min<size_t>(buffer, out.size() / 2 - at)));
        if (!writeWav(wavOut, out)) { printf("Could not write %s\n", wavOut.c_str()); return 1; }
        printf("Rendered %.1f s to %s\n", seconds, wavOut.c_str());
        return 0;
    }

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    // Ask SDL for a real-time audio thread, as the benchmark showed is needed.
    SDL_SetHint("SDL_THREAD_FORCE_REALTIME_TIME_CRITICAL", "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER | (window ? SDL_INIT_VIDEO : 0)) != 0) {
        printf("SDL could not start: %s\n", SDL_GetError());
        return 1;
    }
    SDL_version v;
    SDL_GetVersion(&v);
    printf("SDL %d.%d.%d, audio driver %s, video driver %s\n", v.major, v.minor, v.patch,
           SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "none", window && SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "none");

    Audio audio;
    audio.engine = engine.get();
    audio.buffer = buffer;
    SDL_AudioSpec want{}, have{};
    want.freq = int(Rate);
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = Uint16(buffer);
    want.callback = callback;
    want.userdata = &audio;
    SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    // SDL's ALSA driver opens the output named in AUDIODEV. If that's busy or
    // missing, try ALSA's default output rather than giving up.
    if (!device && getenv("AUDIODEV")) {
        printf("Output %s could not be opened (%s); trying the default output.\n", getenv("AUDIODEV"), SDL_GetError());
        unsetenv("AUDIODEV");
        device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    }
    if (!device) { printf("No audio device: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    const char* output = getenv("AUDIODEV");
    printf("Audio: %d Hz, %d channels, %d-frame buffer, output %s\n", have.freq, have.channels, have.samples, output ? output : "default");

    SDL_Window* win = nullptr;
    SDL_Renderer* renderer = nullptr;
    int w = 640, h = 480;
    if (window) {
        win = SDL_CreateWindow("OCKM TRKR", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, SDL_WINDOW_SHOWN);
        if (win) renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC);
        if (!renderer) printf("No screen (%s); playing audio only.\n", SDL_GetError());
        else SDL_GetRendererOutputSize(renderer, &w, &h);
    }

    // Open every controller, and log its events.
    std::vector<SDL_GameController*> pads;
    std::vector<SDL_Joystick*> sticks;   // every device, mapped or not, for reading raw buttons
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            if (auto* c = SDL_GameControllerOpen(i)) { pads.push_back(c); sticks.push_back(SDL_GameControllerGetJoystick(c)); printf("Controller %d: %s\n", i, SDL_GameControllerName(c)); }
        } else if (auto* j = SDL_JoystickOpen(i)) {
            sticks.push_back(j);
            printf("Joystick %d: %s (%d buttons, %d axes, %d hats, no controller mapping)\n", i, SDL_JoystickName(j), SDL_JoystickNumButtons(j), SDL_JoystickNumAxes(j), SDL_JoystickNumHats(j));
        }
    }

    SDL_PauseAudioDevice(device, 0);
    printf("Playing. Quit with the menu key, Start + Select, or hold any button for 2 seconds.\n");
    auto started = std::chrono::steady_clock::now(), lastStatus = started;
    std::map<int, std::chrono::steady_clock::time_point> held;   // device * 256 + raw button -> when first seen down
    while (!quit) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
            case SDL_QUIT: quit = true; break;
            case SDL_KEYDOWN: if (ev.key.keysym.sym == SDLK_ESCAPE) quit = true; break;
            case SDL_CONTROLLERBUTTONDOWN:
            case SDL_CONTROLLERBUTTONUP: {
                bool down = ev.type == SDL_CONTROLLERBUTTONDOWN;
                printf("Button %s %s\n", SDL_GameControllerGetStringForButton(SDL_GameControllerButton(ev.cbutton.button)), down ? "down" : "up");
                break;
            }
            case SDL_JOYBUTTONDOWN: printf("Joystick %d button %d down\n", ev.jbutton.which, ev.jbutton.button); break;
            case SDL_JOYHATMOTION: printf("Joystick %d hat %d -> %d\n", ev.jhat.which, ev.jhat.hat, ev.jhat.value); break;
            case SDL_CONTROLLERAXISMOTION:
                if (std::abs(ev.caxis.value) > 16000) printf("Axis %s %d\n", SDL_GameControllerGetStringForAxis(SDL_GameControllerAxis(ev.caxis.axis)), ev.caxis.value);
                break;
            }
        }
        auto now = std::chrono::steady_clock::now();
        if (seconds > 0 && std::chrono::duration<double>(now - started).count() >= seconds) quit = true;
        // Read the buttons' state directly.
        SDL_GameControllerUpdate();
        for (auto* c : pads) {
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_GUIDE)) { printf("Menu key: quitting.\n"); quit = true; }
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_START) && SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_BACK)) { printf("Start + Select: quitting.\n"); quit = true; }
        }
        for (size_t d = 0; d < sticks.size(); d++)
            for (int b = 0; b < SDL_JoystickNumButtons(sticks[d]); b++) {
                int key = int(d) * 256 + b;
                if (!SDL_JoystickGetButton(sticks[d], b)) { held.erase(key); continue; }
                auto it = held.emplace(key, now).first;
                if (now - it->second >= std::chrono::seconds(2)) { printf("Button %d held for 2 seconds: quitting.\n", b); quit = true; }
            }
        if (now - lastStatus >= std::chrono::seconds(1)) {
            lastStatus = now;
            printf("Song %d pattern %d row %2d | voices %2d | budget %3.0f%% | worst audio buffer %3.0f%%\n", engine->songPosition.load(), engine->playingPattern.load(),
                   engine->row.load(), engine->voicesSounding.load(), 100 * engine->voiceLoad.load(), 100 * audio.worstLoad.exchange(0));
        }
        if (renderer) draw(renderer, *engine, engine->voiceLoad, w, h);
        else SDL_Delay(30);
    }
    printf("Stopping.\n");
    SDL_CloseAudioDevice(device);
    for (auto* c : pads) SDL_GameControllerClose(c);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (win) SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
