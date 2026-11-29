#pragma once
// MIDI out on the handheld: the USB MIDI devices plugged in (an M-VAVE FM-1, say), found as ALSA's
// raw MIDI ports under /dev/snd and written to directly, so no library is needed. Ports are
// numbered in the order the kernel lists them (card, then device): OUT 1 is the first found.
//
// The engine stamps each event with the frame it belongs to. A thread of its own sends it when
// that frame is heard: the frame's place after the start of the buffer it was rendered in, plus
// the buffer the device plays first, plus a delay you can set (MENU > MIDI delay) to line the
// synth up with TRKR's own sound. Elsewhere (a Mac running the handheld build) there are no ports.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>
#include "engine/Engine.hpp"

namespace tracker {

class MidiOut {
public:
    struct Port { std::string path, name; int card = 0, device = 0, fd = -1; };

    explicit MidiOut(Engine& e) : engine(e) { scan(); thread = std::thread([this] { run(); }); }
    ~MidiOut() {
        running = false;
        if (thread.joinable()) thread.join();
        // What's left (the last notes' ends, a Stop) goes now.
        std::lock_guard<std::mutex> lock(portsLock);
        Engine::MidiEvent e;
        while (engine.popMidi(e)) write(e);
        for (auto& p : ports) if (p.fd >= 0) ::close(p.fd);
    }

    // The audio callback, before it renders: the frame it's about to render, and when.
    void stampBuffer(uint64_t frame) {
        const uint64_t s = seq.load(std::memory_order_relaxed);
        seq.store(s + 1, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);
        frame0.store(frame, std::memory_order_relaxed);
        time0.store(nowNs(), std::memory_order_relaxed);
        seq.store(s + 2, std::memory_order_release);
    }
    // How late after rendering a frame is heard: the device's buffer, plus the delay set (ms, may be negative).
    void setLatency(int bufferFrames, int delayMs) { latencyNs.store(int64_t(bufferFrames / Rate * 1e9) + int64_t(delayMs) * 1000000); }

    // Looks for devices plugged in or taken out. Cheap: call it every second or two.
    // Returns whether the list changed.
    bool scan() {
        std::vector<Port> found;
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator("/dev/snd", ec)) {
            const std::string name = entry.path().filename().string();
            int card = 0, device = 0;
            if (std::sscanf(name.c_str(), "midiC%dD%d", &card, &device) != 2) continue;
            Port p; p.path = entry.path().string(); p.card = card; p.device = device;
            std::ifstream id("/proc/asound/card" + std::to_string(card) + "/id");
            std::getline(id, p.name);
            if (p.name.empty()) p.name = "card " + std::to_string(card);
            found.push_back(p);
        }
        std::sort(found.begin(), found.end(), [](const Port& a, const Port& b) { return a.card != b.card ? a.card < b.card : a.device < b.device; });
        std::lock_guard<std::mutex> lock(portsLock);
        bool same = found.size() == ports.size();
        for (size_t i = 0; same && i < found.size(); i++) same = found[i].path == ports[i].path && ports[i].fd >= 0;
        if (same) return false;
        for (auto& p : ports) if (p.fd >= 0) ::close(p.fd);
        for (auto& p : found) {
            p.fd = ::open(p.path.c_str(), O_WRONLY | O_NONBLOCK | O_CLOEXEC);
            if (p.fd < 0) std::printf("MIDI: %s (%s) could not be opened\n", p.path.c_str(), p.name.c_str());
            else std::printf("MIDI out %d: %s (%s)\n", int(&p - found.data()) + 1, p.name.c_str(), p.path.c_str());
        }
        ports = std::move(found);
        return true;
    }
    // OUT n's device (0-based), "" if nothing is there.
    std::string name(int out) {
        std::lock_guard<std::mutex> lock(portsLock);
        return out >= 0 && out < int(ports.size()) && ports[size_t(out)].fd >= 0 ? ports[size_t(out)].name : std::string();
    }
    int count() { std::lock_guard<std::mutex> lock(portsLock); return int(ports.size()); }

private:
    Engine& engine;
    std::vector<Port> ports;
    std::mutex portsLock;
    std::atomic<bool> running{true};
    std::thread thread;
    std::atomic<uint64_t> seq{0}, frame0{0};
    std::atomic<int64_t> time0{0}, latencyNs{0};

    static int64_t nowNs() { return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    // When a frame is heard, from the latest stamp.
    int64_t dueNs(uint64_t frame) {
        for (;;) {
            const uint64_t s1 = seq.load(std::memory_order_acquire);
            if (s1 & 1) continue;
            const uint64_t f = frame0.load(std::memory_order_relaxed);
            const int64_t t = time0.load(std::memory_order_relaxed);
            std::atomic_thread_fence(std::memory_order_acquire);
            if (seq.load(std::memory_order_relaxed) != s1) continue;
            return t + int64_t((double(int64_t(frame - f))) / Rate * 1e9) + latencyNs.load(std::memory_order_relaxed);
        }
    }
    void write(const Engine::MidiEvent& e) {   // portsLock held
        if (e.port >= ports.size() || ports[e.port].fd < 0) return;
        Port& p = ports[e.port];
        if (::write(p.fd, e.data, e.size) < 0 && errno != EAGAIN) { ::close(p.fd); p.fd = -1; }   // unplugged: the next scan finds out
    }
    void run() {
        Engine::MidiEvent e;
        bool waiting = false;
        while (running) {
            if (!waiting) {
                if (!engine.popMidi(e)) { std::this_thread::sleep_for(std::chrono::microseconds(500)); continue; }
                waiting = true;
            }
            const int64_t wait = dueNs(e.frame) - nowNs();
            if (wait > 100000) {   // more than 0.1 ms away: sleep towards it, then look again (the stamp moves on)
                std::this_thread::sleep_for(std::chrono::nanoseconds(std::min<int64_t>(wait, 2000000)));
                continue;
            }
            std::lock_guard<std::mutex> lock(portsLock);
            write(e);
            waiting = false;
        }
    }
};

} // namespace tracker
