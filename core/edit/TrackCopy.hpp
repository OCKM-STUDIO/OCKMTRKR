#pragma once
// Copying a track or a whole pattern to another place, shared by the handheld's
// Copy page and the Mac's Copy sheet. Works on the raw pattern bank so both
// front ends can use it; the caller sends Command::Edit for each changed cell.
#include <algorithm>
#include <array>
#include <vector>
#include "engine/Engine.hpp"

namespace tracker {

// The Copy page: one track (all its note columns, all 32 stored rows) or a
// whole pattern (every track and its length), from one place to another.
constexpr int AllTracks = -1;
struct TrackCopy { int fromPattern = 0, fromTrack = AllTracks, toPattern = 0, toTrack = AllTracks; };

inline bool sameCell(const Cell& a, const Cell& b) {
    return a.note == b.note && a.velocity == b.velocity && a.instrument == b.instrument && a.effect == b.effect && a.value == b.value;
}
inline bool cellUsed(const Cell& c) { return c.note != -1 || c.instrument != -1 || c.effect != NoEffect; }

// Whether the copy would replace anything already there (so the page asks first).
inline bool copyOverwrites(const std::vector<PatternData>& patterns, const TrackCopy& c) {
    if (c.toPattern < 0 || c.toPattern >= int(patterns.size())) return false;
    const PatternData& to = patterns[size_t(c.toPattern)];
    for (int r = 0; r < Rows; r++)
        for (int t = 0; t < Tracks; t++) {
            if (c.toTrack != AllTracks && t != c.toTrack) continue;
            for (int col = 0; col < NoteColumns; col++) if (cellUsed(to[size_t(r)][size_t(t)][size_t(col)])) return true;
        }
    return false;
}

// Does the copy: both patterns must exist. A whole pattern brings its length; one
// track keeps the destination's length. The destination track shows at least as
// many note columns as the source, so nothing copied is hidden. Calls
// `changed(row, track, column)` for every cell that changes. False if the copy
// doesn't make sense (ALL to one track, or out of range).
template <class F>
inline bool copyTracks(std::vector<PatternData>& patterns, std::vector<int>& lengths, std::array<int, Tracks>& columns,
                       const TrackCopy& c, F changed) {
    const int n = int(patterns.size());
    if (c.fromPattern < 0 || c.fromPattern >= n || c.toPattern < 0 || c.toPattern >= n) return false;
    if ((c.fromTrack == AllTracks) != (c.toTrack == AllTracks)) return false;
    if (c.fromTrack != AllTracks && (c.fromTrack < 0 || c.fromTrack >= Tracks || c.toTrack < 0 || c.toTrack >= Tracks)) return false;
    const PatternData from = patterns[size_t(c.fromPattern)];   // a copy, so a pattern onto itself is safe
    PatternData& to = patterns[size_t(c.toPattern)];
    for (int t = 0; t < Tracks; t++) {
        if (c.fromTrack != AllTracks && t != c.fromTrack) continue;
        const int dest = c.fromTrack == AllTracks ? t : c.toTrack;
        for (int r = 0; r < Rows; r++)
            for (int col = 0; col < NoteColumns; col++) {
                const Cell& s = from[size_t(r)][size_t(t)][size_t(col)];
                Cell& d = to[size_t(r)][size_t(dest)][size_t(col)];
                if (!sameCell(s, d)) { d = s; changed(r, dest, col); }
            }
        columns[size_t(dest)] = std::max(columns[size_t(dest)], columns[size_t(t)]);
    }
    if (c.fromTrack == AllTracks) lengths[size_t(c.toPattern)] = lengths[size_t(c.fromPattern)];
    return true;
}

} // namespace tracker
