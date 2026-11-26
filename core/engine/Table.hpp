#pragma once
// Tables: each instrument can have one. A short list of rows that runs by itself on every note
// the instrument plays, each note its own copy: arpeggios, gates, wobbles, pitch drops and
// auto-pan from a single step. A row transposes the note, sets its volume, and can carry two
// step effects (the pattern's letters). The table moves on at SPEED, uses LENGTH rows, then
// loops back to LOOP FROM, or stays on its last row when LOOP is off.
#include <algorithm>
#include <array>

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

} // namespace tracker
