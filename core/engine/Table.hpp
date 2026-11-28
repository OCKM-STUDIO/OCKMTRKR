#pragma once
// Tables: each instrument can have one. A short list of rows that runs by itself on every note
// the instrument plays, each note its own copy: arpeggios, gates, wobbles, pitch drops and
// auto-pan from a single step. A row transposes the note, sets its volume, and can carry two
// step effects (the pattern's letters). The table moves on at SPEED, uses LENGTH rows, then
// loops back to LOOP FROM, or stays on its last row when LOOP is off.
#include <algorithm>
#include <array>
#include <initializer_list>
#include <vector>

namespace tracker {

constexpr int TableRows = 16, MaxTableTranspose = 48;
// Speeds, as note lengths: 1/64, 1/48, 1/32, 1/24, 1/16, 1/12, 1/8, 1/4.
constexpr int TableSpeeds = 8;
inline double tableSpeedBeats(int speed) { constexpr double beats[] = {1. / 16, 1. / 12, 1. / 8, 1. / 6, 1. / 4, 1. / 3, 1. / 2, 1.}; return beats[std::clamp(speed, 0, TableSpeeds - 1)]; }
inline const char* tableSpeedName(int speed) { static const char* n[] = {"1/64", "1/48", "1/32", "1/24", "1/16", "1/12", "1/8", "1/4"}; return n[std::clamp(speed, 0, TableSpeeds - 1)]; }

struct TableRow {
    int transpose = 0, volume = 100;     // semitones from the note; percent
    int fx1 = 0, value1 = 0, fx2 = 0, value2 = 0;   // step effects (Effect), as in the pattern
    bool operator==(const TableRow& o) const { return transpose == o.transpose && volume == o.volume && fx1 == o.fx1 && value1 == o.value1 && fx2 == o.fx2 && value2 == o.value2; }
    bool operator!=(const TableRow& o) const { return !(*this == o); }
};
struct InstrumentTable {
    bool on = false;
    int speed = 4, length = 4, loop = 0;   // speed: index into the speeds; loop: a row, or -1 for off
    std::array<TableRow, TableRows> rows{};
    bool operator==(const InstrumentTable& o) const { return on == o.on && speed == o.speed && length == o.length && loop == o.loop && rows == o.rows; }
    bool operator!=(const InstrumentTable& o) const { return !(*this == o); }
};

// Ready-made shapes (what the apps call a table): picking one fills the table, ready to tweak.
// The note sets the root and how long it runs (to its OFF or the next note); an arp moves one held
// note's pitch, so it suits sounds that sustain.
struct ShapePreset { const char* name; InstrumentTable table; };
namespace shape_detail {
inline InstrumentTable rows(int speed, int loop, std::initializer_list<TableRow> list) {
    InstrumentTable t; t.on = true; t.speed = speed; t.length = int(list.size()); t.loop = loop;
    int r = 0; for (const TableRow& row : list) t.rows[size_t(r++)] = row;
    return t;
}
inline TableRow tsp(int semitones) { return {semitones, 100, 0, 0, 0, 0}; }
inline TableRow vol(int volume) { return {0, volume, 0, 0, 0, 0}; }
inline TableRow fx(int effect, int value) { return {0, 100, effect, value, 0, 0}; }   // effects by number: 1 pan, 4 low-pass (Engine.hpp)
}
inline const std::vector<ShapePreset>& shapePresets() {
    using namespace shape_detail;
    static const std::vector<ShapePreset> list = {
        {"Arp major", rows(2, 0, {tsp(0), tsp(4), tsp(7)})},
        {"Arp minor", rows(2, 0, {tsp(0), tsp(3), tsp(7)})},
        {"Arp 7th", rows(2, 0, {tsp(0), tsp(4), tsp(7), tsp(10)})},
        {"Arp minor 7th", rows(2, 0, {tsp(0), tsp(3), tsp(7), tsp(10)})},
        {"Arp up and down", rows(2, 0, {tsp(0), tsp(4), tsp(7), tsp(12), tsp(7), tsp(4)})},
        {"Octaves", rows(2, 0, {tsp(0), tsp(12)})},
        {"Gate 1/16", rows(4, 0, {vol(100), vol(0)})},
        {"Gate 1/32", rows(2, 0, {vol(100), vol(0)})},
        {"Gate stab", rows(4, 0, {vol(100), vol(0), vol(0), vol(0)})},
        {"Gate trance", rows(4, 0, {vol(100), vol(0), vol(100), vol(100), vol(0), vol(100), vol(0), vol(100)})},
        {"Pitch drop", rows(0, -1, {tsp(12), tsp(7), tsp(4), tsp(2), tsp(1), tsp(0)})},
        {"Wobble", rows(2, 0, {fx(4, 15), fx(4, 35), fx(4, 60), fx(4, 80), fx(4, 60), fx(4, 35)})},
        {"Auto-pan", rows(4, 0, {fx(1, 0), fx(1, 50), fx(1, 100), fx(1, 50)})},
    };
    return list;
}
// The preset a table is, if it's one unchanged (-1 if not).
inline int shapePresetOf(const InstrumentTable& t) {
    for (size_t i = 0; i < shapePresets().size(); i++) {
        const InstrumentTable& p = shapePresets()[i].table;
        bool same = t.on == p.on && t.speed == p.speed && t.length == p.length && t.loop == p.loop;
        for (int r = 0; same && r < p.length; r++) same = t.rows[size_t(r)] == p.rows[size_t(r)];
        if (same) return int(i);
    }
    return -1;
}

} // namespace tracker
