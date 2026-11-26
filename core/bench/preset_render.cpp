// Renders every built-in synth preset to WAV, for listening before they ship.
//   preset_render <out-folder>
// Writes <out>/plaits/, <out>/braids/ and <out>/rings/NN Name.wav (a short phrase
// suited to the preset's group), plus plaits-all.wav and braids-all.wav with
// every preset in turn and a list of where each one starts.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include "engine/Engine.hpp"
#include "project/Wav.hpp"
#include "synth/BuiltInPresets.hpp"

using namespace tracker;
namespace fs = std::filesystem;

struct Hit { double at, length; int note; };

// The phrase for a group, relative to the preset's own note.
static std::vector<Hit> phrase(int group, int note) {
    switch (group) {
    case PresetBass: return {{0, .22, note}, {.25, .22, note}, {.5, .22, note + 3}, {.75, .45, note - 5}, {1.25, .22, note}, {1.5, .45, note + 7}};
    case PresetPad: return {{0, 2.2, note}, {0, 2.2, note + 3}, {0, 2.2, note + 7}, {0, 2.2, note + 10}};
    case PresetDrums: return {{0, .1, note}, {.5, .1, note}, {1, .1, note}, {1.25, .1, note}, {1.5, .1, note}};
    case PresetBell: case PresetPluck: return {{0, .2, note}, {.3, .2, note + 4}, {.6, .2, note + 7}, {.9, .2, note + 12}, {1.4, .6, note + 7}};
    default: return {{0, .3, note}, {.35, .3, note + 3}, {.7, .3, note + 7}, {1.05, .9, note + 12}};
    }
}

static std::vector<float> render(const BuiltInPreset& p) {
    auto e = std::make_unique<Engine>();
    e->samples[0].synth = true;
    Command c{Command::SynthParameters, 0};
    c.patch = p.patch;
    e->push(c);
    auto hits = phrase(p.group, p.note);
    double end = 0;
    for (auto& h : hits) end = std::max(end, h.at + h.length);
    const double seconds = end + 1.6;   // room for the release
    const int total = int(seconds * Rate), block = 240;
    std::vector<float> out(size_t(total) * 2), buf(size_t(block) * 2);
    std::vector<bool> started(hits.size()), stopped(hits.size());
    for (int at = 0; at < total; at += block) {
        double t = double(at) / Rate;
        for (size_t i = 0; i < hits.size(); i++) {
            if (!started[i] && t >= hits[i].at) { e->push({Command::On, int(i) % Tracks, hits[i].note, 100, 0}); started[i] = true; }
            if (started[i] && !stopped[i] && t >= hits[i].at + hits[i].length) { e->push({Command::Off, 0, hits[i].note}); stopped[i] = true; }
        }
        int n = std::min(block, total - at);
        e->render(buf.data(), n);
        std::copy(buf.begin(), buf.begin() + n * 2, out.begin() + size_t(at) * 2);
    }
    return out;
}

static std::string fileName(const char* name) {
    std::string s(name);
    for (auto& ch : s) if (ch == '/' || ch == ':') ch = '-';
    return s;
}

int main(int argc, char** argv) {
    // --rings-modes N: Rings only, its Modal resonator limited to N modes (as the handheld may be).
    bool ringsOnly = false;
    if (argc == 4 && !strcmp(argv[1], "--rings-modes")) { setRingsModalModes(atoi(argv[2])); ringsOnly = true; argv[1] = argv[3]; argc = 2; }
    if (argc != 2) { fprintf(stderr, "usage: %s [--rings-modes N] <out-folder>\n", argv[0]); return 2; }
    fs::path out = argv[1];
    for (int kind = ringsOnly ? 2 : 0; kind < 3; kind++) {
        int engine = kind == 0 ? PlaitsEngine : kind == 1 ? BraidsEngine : RingsEngine;
        const char* label = kind == 0 ? "plaits" : kind == 1 ? "braids" : "rings";
        fs::create_directories(out / label);
        std::vector<float> all;
        std::string list;
        for (int i = 0; i < builtInPresetCount(engine); i++) {
            const BuiltInPreset& p = builtInPresets(engine)[i];
            auto audio = render(p);
            char num[8]; snprintf(num, sizeof num, "%02d", i + 1);
            std::string base = std::string(num) + " " + fileName(p.name);
            if (!writeWav((out / label / (base + ".wav")).string(), audio)) { fprintf(stderr, "could not write %s\n", base.c_str()); return 1; }
            double start = double(all.size() / 2) / Rate;
            char line[160];
            const char* modelName = engine == PlaitsEngine ? plaitsModelNames[p.patch.model] : engine == RingsEngine ? ringsModelNames[p.patch.model] : synthModelNames[p.patch.model];
            snprintf(line, sizeof line, "%d:%04.1f  %s  %-16s %-6s  %s\n", int(start) / 60, start - 60 * (int(start) / 60), num, p.name, presetGroupNames[p.group], modelName);
            list += line;
            all.insert(all.end(), audio.begin(), audio.end());
            all.insert(all.end(), size_t(Rate) / 2 * 2, 0.f);   // half a second between presets
        }
        writeWav((out / (std::string(label) + "-all.wav")).string(), all);
        FILE* f = fopen((out / (std::string(label) + "-all.txt")).string().c_str(), "w");
        if (f) { fputs(list.c_str(), f); fclose(f); }
        printf("%s: %d presets\n%s\n", label, builtInPresetCount(engine), list.c_str());
    }
    return 0;
}
