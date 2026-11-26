// Built-in synth presets: valid values, unique names, every group covered,
// and each one actually makes a sound that stays in range. Covers Plaits, Braids and Rings.
#include "engine/Engine.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <vector>
using namespace tracker;

static std::string lower(std::string s) { for (auto& c : s) c = char(tolower(c)); return s; }

int main() {
    for (int engine : {PlaitsEngine, BraidsEngine, RingsEngine}) {
        std::set<std::string> names;
        std::set<int> groups;
        for (int i = 0; i < builtInPresetCount(engine); i++) {
            const BuiltInPreset& p = builtInPresets(engine)[i];
            assert(p.patch.engine == engine);
            assert(samePatch(p.patch, clampPatch(p.patch)));             // every value in range
            assert(p.group >= 0 && p.group < PresetGroups);
            assert(p.note >= 24 && p.note <= 96);
            std::string n = p.name;
            assert(!n.empty() && n.size() <= 16);                          // fits the handheld's list
            assert(names.insert(lower(n)).second);                         // unique, ignoring case
            groups.insert(p.group);
        }
        if (engine != RingsEngine) assert(int(groups.size()) == PresetGroups);   // every group has something
        else assert(groups.size() >= 6);                                    // Rings: no leads or voices
    }
    printf("PASS: presets are valid, named uniquely and cover every group\n");

    // samePatch ignores harmonics on Braids, where it does nothing.
    SynthPatch a = braidsPresets[0].patch, b = a;
    b.harmonics = 7;
    assert(samePatch(a, b));
    b.timbre++;
    assert(!samePatch(a, b));

    // Every preset sounds, and stays finite and below clipping.
    int quiet = 0;
    for (int engine : {PlaitsEngine, BraidsEngine, RingsEngine})
        for (int i = 0; i < builtInPresetCount(engine); i++) {
            const BuiltInPreset& p = builtInPresets(engine)[i];
            auto e = std::make_unique<Engine>();
            e->samples[0].synth = true;
            Command c{Command::SynthParameters, 0};
            c.patch = p.patch;
            e->push(c);
            e->push({Command::On, 0, p.note, 100, 0});
            std::vector<float> buf(2 * 480);
            double energy = 0, peak = 0;
            for (int k = 0; k < 40; k++) {   // 0.4 s
                e->render(buf.data(), 480);
                for (float x : buf) { assert(std::isfinite(x)); energy += double(x) * x; peak = std::max(peak, double(std::fabs(x))); }
            }
            if (energy < 1e-4) { printf("  silent: %s %s\n", engine == PlaitsEngine ? "Plaits" : engine == RingsEngine ? "Rings" : "Braids", p.name); quiet++; }
            assert(peak <= 1.0);
        }
    assert(quiet == 0);
    printf("PASS: every preset makes a sound within range\n");
    return 0;
}
