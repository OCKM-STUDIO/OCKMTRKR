#pragma once
// Pattern editing rules shared by the front ends: step changes to a field,
// inserting, clearing and OFF notes, and block copy, cut, paste and transpose.
// Pure functions on project data; the caller sends Command::Edit for each
// changed cell (editCommand) so the engine plays what is shown.
#include <algorithm>
#include <vector>
#include "project/Project.hpp"
#include "edit/TrackCopy.hpp"

namespace tracker {

enum class Field { Note, Instrument, Velocity, Effect, Value };

// One note column of one track: the unit the cursor moves across.
struct Lane { int track = 0, column = 0; };

// The lanes a project shows: each track's note columns in order.
inline std::vector<Lane> projectLanes(const Project& p) {
    std::vector<Lane> lanes;
    for (int t = 0; t < Tracks; t++)
        for (int c = 0; c < std::clamp(p.columns[size_t(t)], 1, NoteColumns); c++) lanes.push_back({t, c});
    return lanes;
}

// One letter per effect, as the Mac types them: P O C L H D T B K R Q A M S.
inline char effectLetter(int effect) {
    static const char letters[] = "-POCLHDTBKRQAMS";
    return effect >= 0 && effect <= LastEffect ? letters[effect] : '?';
}

inline int maxEffectValue(int effect) { return effectMaxValue(effect); }
// What an effect starts at when chosen: K at no change.
inline int defaultEffectValue(int effect) { return effect == Pitch ? PitchCentre : effect == MotionFx || effect == ShapeFx ? 1 : 0; }   // M01, S01

inline Cell& cellAt(PatternData& p, int row, const Lane& l) { return p[size_t(row)][size_t(l.track)][size_t(l.column)]; }
inline const Cell& cellAt(const PatternData& p, int row, const Lane& l) { return p[size_t(row)][size_t(l.track)][size_t(l.column)]; }

// A on a cell: an empty note gets the last note and instrument used.
inline bool insertNote(Cell& c, int lastNote, int lastInstrument) {
    if (c.note != -1) return false;
    c.note = std::clamp(lastNote, 0, 127);
    if (c.instrument < 0) c.instrument = std::clamp(lastInstrument, 0, Instruments - 1);
    return true;
}

// A + direction: change one field by `delta`. Notes move in semitones (the UI
// passes 12 for an octave); effects cycle through their types one at a time.
inline bool adjustField(Cell& c, Field f, int delta) {
    const Cell before = c;
    switch (f) {
    case Field::Note:
        if (c.note == -1) return false;
        c.note = c.note == -2 ? 60 : std::clamp(c.note + delta, 0, 127);
        break;
    case Field::Instrument:
        c.instrument = c.instrument < 0 ? 0 : std::clamp(c.instrument + delta, 0, Instruments - 1);
        break;
    case Field::Velocity:
        c.velocity = std::clamp(c.velocity + delta, 1, 127);
        break;
    case Field::Effect: {
        int n = LastEffect + 1, step = delta > 0 ? 1 : -1;
        const int was = c.effect;
        c.effect = ((c.effect + step) % n + n) % n;
        // K's middle is "no change", so arriving at or leaving K resets the value.
        if (c.effect == Pitch || was == Pitch) c.value = defaultEffectValue(c.effect);
        c.value = c.effect == NoEffect ? 0 : std::clamp(c.value, 0, maxEffectValue(c.effect));
        break;
    }
    case Field::Value:
        if (c.effect == NoEffect) return false;
        c.value = std::clamp(c.value + delta, 0, maxEffectValue(c.effect));
        break;
    }
    return c.note != before.note || c.instrument != before.instrument || c.velocity != before.velocity ||
           c.effect != before.effect || c.value != before.value;
}

// B + A: clear the field. The note and instrument go together. Clearing an
// empty note writes an OFF note; clearing an OFF note empties it.
inline bool clearField(Cell& c, Field f) {
    const Cell before = c;
    switch (f) {
    case Field::Note:
    case Field::Instrument:
        if (f == Field::Note && c.note == -1) { c.note = -2; c.instrument = -1; break; }
        c.note = -1; c.instrument = -1; c.velocity = 100;
        break;
    case Field::Velocity: c.velocity = 100; break;
    case Field::Effect:
    case Field::Value: c.effect = NoEffect; c.value = 0; break;
    }
    return c.note != before.note || c.instrument != before.instrument || c.velocity != before.velocity ||
           c.effect != before.effect || c.value != before.value;
}

// A rectangle of cells: rows by lanes.
struct Block {
    std::vector<std::vector<Cell>> rows;
    bool empty() const { return rows.empty() || rows[0].empty(); }
};

struct Region { int row0 = 0, row1 = 0, lane0 = 0, lane1 = 0; };   // inclusive

inline Region normalised(Region r) {
    if (r.row0 > r.row1) std::swap(r.row0, r.row1);
    if (r.lane0 > r.lane1) std::swap(r.lane0, r.lane1);
    return r;
}

inline Block copyBlock(const PatternData& p, const std::vector<Lane>& lanes, Region r) {
    r = normalised(r);
    Block b;
    for (int row = std::max(0, r.row0); row <= std::min(Rows - 1, r.row1); row++) {
        std::vector<Cell> line;
        for (int l = std::max(0, r.lane0); l <= std::min(int(lanes.size()) - 1, r.lane1); l++) line.push_back(cellAt(p, row, lanes[size_t(l)]));
        b.rows.push_back(line);
    }
    return b;
}

// Calls `changed(row, lane)` for every cell it alters.
template <class F> void clearBlock(PatternData& p, const std::vector<Lane>& lanes, Region r, F changed) {
    r = normalised(r);
    for (int row = std::max(0, r.row0); row <= std::min(Rows - 1, r.row1); row++)
        for (int l = std::max(0, r.lane0); l <= std::min(int(lanes.size()) - 1, r.lane1); l++) {
            Cell& c = cellAt(p, row, lanes[size_t(l)]);
            if (c.note != -1 || c.instrument != -1 || c.velocity != 100 || c.effect || c.value) { c = Cell{}; changed(row, l); }
        }
}

// Pastes with the block's top-left at (row, lane), stopping at the pattern's
// active length and the last lane. Nothing wraps.
template <class F> void pasteBlock(PatternData& p, const std::vector<Lane>& lanes, int row, int lane, const Block& b, int length, F changed) {
    for (size_t r = 0; r < b.rows.size(); r++) {
        int to = row + int(r);
        if (to < 0 || to >= std::min(length, Rows)) break;
        for (size_t l = 0; l < b.rows[r].size(); l++) {
            int at = lane + int(l);
            if (at < 0 || at >= int(lanes.size())) break;
            cellAt(p, to, lanes[size_t(at)]) = b.rows[r][l];
            changed(to, at);
        }
    }
}

// Moves every note in the region by `semitones`; empty and OFF steps stay.
template <class F> void transposeBlock(PatternData& p, const std::vector<Lane>& lanes, Region r, int semitones, F changed) {
    r = normalised(r);
    for (int row = std::max(0, r.row0); row <= std::min(Rows - 1, r.row1); row++)
        for (int l = std::max(0, r.lane0); l <= std::min(int(lanes.size()) - 1, r.lane1); l++) {
            Cell& c = cellAt(p, row, lanes[size_t(l)]);
            if (c.note < 0) continue;
            int n = std::clamp(c.note + semitones, 0, 127);
            if (n != c.note) { c.note = n; changed(row, l); }
        }
}

// The engine command that makes a stored cell audible.
inline Command editCommand(int pattern, int row, const Lane& l, const Cell& c) {
    Command cmd{Command::Edit, row, l.track, c.note, c.velocity, c.instrument, c.effect, c.value};
    cmd.pattern = pattern;
    cmd.column = l.column;
    return cmd;
}

// A new project, matching the Mac's New: one empty 32-step pattern (64 stored), 120 BPM,
// volume 70, straight swing, default mixer and effects, the four demo sounds
// in instruments 01-04 and one note column per track.
inline Project newProject() {
    Project p;
    p.version = 12; p.bpm = 120; p.volume = 70; p.swing = 50;
    p.delay = DelaySettings{};
    for (auto& m : p.mixer) m = TrackMix{};
    for (int i = 0; i < Instruments; i++) p.instruments[size_t(i)] = InstrumentSpec{};
    for (int d = 0; d < 4; d++) { p.instruments[size_t(d)].demo = d; p.instruments[size_t(d)].oneShot = d == 1 || d == 2; }
    p.patterns.assign(1, PatternData{});
    p.patternLengths.assign(1, p.newPatternLength);
    p.patternNames.assign(1, "");
    p.columns.fill(1);
    p.song = {0};
    return p;
}

} // namespace tracker
