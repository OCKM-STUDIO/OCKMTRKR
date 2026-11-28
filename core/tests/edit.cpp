// Pattern editing rules: fields, insert, clear and OFF, blocks, and engine sync.
#include "edit/PatternEdit.hpp"
#include <cassert>
#include <cstdio>
using namespace tracker;

int main() {
    // New project matches the Mac's New.
    Project p = newProject();
    assert(p.bpm == 120 && p.volume == 70 && p.swing == 50 && p.patterns.size() == 1 && p.song == std::vector<int>{0});
    assert(p.instruments[0].demo == 0 && p.instruments[3].demo == 3 && p.instruments[4].demo == -1);
    assert(p.instruments[1].oneShot && p.instruments[2].oneShot && !p.instruments[0].oneShot);
    assert(projectLanes(p).size() == size_t(Tracks));
    p.columns[2] = 3;
    auto lanes = projectLanes(p);
    assert(lanes.size() == size_t(Tracks + 2) && lanes[2].track == 2 && lanes[4].column == 2 && lanes[5].track == 3);
    printf("PASS: new project and lanes\n");

    // Insert and adjust.
    Cell c;
    assert(!adjustField(c, Field::Note, 1));             // empty notes don't move
    assert(insertNote(c, 64, 5) && c.note == 64 && c.instrument == 5);
    assert(!insertNote(c, 60, 1) && c.note == 64);      // only empty cells
    assert(adjustField(c, Field::Note, 12) && c.note == 76);
    assert(adjustField(c, Field::Note, 100) && c.note == 127 && !adjustField(c, Field::Note, 1));
    assert(adjustField(c, Field::Instrument, 10) && c.instrument == 15 && adjustField(c, Field::Instrument, 99) && c.instrument == 47);
    assert(adjustField(c, Field::Velocity, -200) && c.velocity == 1);
    assert(!adjustField(c, Field::Value, 1));            // no effect yet
    assert(adjustField(c, Field::Effect, 1) && c.effect == Pan && effectLetter(c.effect) == 'P');
    assert(adjustField(c, Field::Effect, -1) && c.effect == NoEffect);
    assert(adjustField(c, Field::Effect, -1) && c.effect == ShapeFx && effectLetter(ShapeFx) == 'S');   // wraps, to S
    assert(adjustField(c, Field::Effect, -1) && c.effect == MotionFx && effectLetter(MotionFx) == 'M');
    assert(adjustField(c, Field::Effect, -1) && c.effect == Acid && effectLetter(Acid) == 'A' && c.value == 0);
    assert(adjustField(c, Field::Value, 9) && c.value == AcidBoth);
    assert(adjustField(c, Field::Effect, -1) && c.effect == Chord && effectLetter(Chord) == 'Q' && c.value == AcidBoth);   // the value carries over, within range
    assert(adjustField(c, Field::Value, 100) && c.value == ChordCount - 1);
    assert(adjustField(c, Field::Effect, -1) && c.effect == ReverbSend && effectLetter(ReverbSend) == 'R');
    assert(adjustField(c, Field::Effect, -1) && c.effect == Pitch && effectLetter(Pitch) == 'K');
    assert(c.value == PitchCentre);                                                                 // K starts at no change
    assert(adjustField(c, Field::Value, 100) && c.value == 2 * PitchCentre);                        // +24 at most
    assert(adjustField(c, Field::Effect, -1) && c.effect == Colour && c.value == 0);                 // leaving K resets
    c.effect = Pitch; c.value = 0;
    assert(adjustField(c, Field::Effect, -1) && adjustField(c, Field::Effect, -1) && adjustField(c, Field::Effect, -1));
    assert(c.effect == DelaySend);
    c.effect = HighPass; c.value = 100; assert(adjustField(c, Field::Effect, -1) && adjustField(c, Field::Effect, -1) && c.effect == Chance && c.value == 100);
    c.effect = Chance; assert(adjustField(c, Field::Effect, -1) && c.effect == Offset && c.value == 99);   // Offset tops out at 99
    printf("PASS: insert, step changes, ranges and effect cycling\n");

    // Clear and OFF.
    Cell d; d.note = 60; d.instrument = 2; d.velocity = 80; d.effect = LowPass; d.value = 40;
    assert(clearField(d, Field::Velocity) && d.velocity == 100);
    assert(clearField(d, Field::Value) && d.effect == NoEffect && d.value == 0);
    assert(clearField(d, Field::Instrument) && d.note == -1 && d.instrument == -1);
    assert(clearField(d, Field::Note) && d.note == -2);                       // empty -> OFF
    assert(clearField(d, Field::Note) && d.note == -1);                       // OFF -> empty
    assert(adjustField(d, Field::Note, 1) == false);
    d.note = -2; assert(adjustField(d, Field::Note, 1) && d.note == 60);      // OFF becomes a note
    printf("PASS: clearing, OFF notes\n");

    // Blocks: copy, cut, paste (clipped), transpose.
    Project q = newProject();
    auto ql = projectLanes(q);
    PatternData& pat = q.patterns[0];
    for (int r = 0; r < 4; r++) for (int l = 0; l < 2; l++) { Cell& x = cellAt(pat, r, ql[size_t(l)]); x.note = 48 + r + l; x.instrument = l; }
    Block b = copyBlock(pat, ql, {3, 0, 1, 0});                 // reversed corners
    assert(b.rows.size() == 4 && b.rows[0].size() == 2 && b.rows[3][1].note == 52);
    int changes = 0;
    pasteBlock(pat, ql, Rows - 2, 15, b, Rows, [&](int, int) { changes++; });
    assert(changes == 2);                                        // 2 rows left, 1 lane left
    assert(cellAt(pat, Rows - 2, ql[15]).note == 48 && cellAt(pat, Rows - 1, ql[15]).note == 49);
    changes = 0;
    pasteBlock(pat, ql, 8, 4, b, 10, [&](int, int) { changes++; });
    assert(changes == 4 && cellAt(pat, 9, ql[5]).note == 50);    // stops at the pattern's length of 10
    changes = 0;
    transposeBlock(pat, ql, {0, 3, 0, 1}, 12, [&](int, int) { changes++; });
    assert(changes == 8 && cellAt(pat, 0, ql[0]).note == 60);
    cellAt(pat, 1, ql[0]).note = -2;
    changes = 0;
    transposeBlock(pat, ql, {0, 3, 0, 0}, -1, [&](int, int) { changes++; });
    assert(changes == 3 && cellAt(pat, 1, ql[0]).note == -2);    // OFF untouched
    changes = 0;
    clearBlock(pat, ql, {0, 3, 0, 1}, [&](int, int) { changes++; });
    assert(changes == 8 && cellAt(pat, 2, ql[1]).note == -1);
    changes = 0;
    clearBlock(pat, ql, {0, 3, 0, 1}, [&](int, int) { changes++; });
    assert(changes == 0);
    printf("PASS: block copy, paste with clipping, transpose, cut\n");

    // Engine sync: an edit command makes the stored cell play.
    Project e = newProject();
    auto el = projectLanes(e);
    std::array<Sample, Instruments> samples;
    SampleFinder finder;
    std::vector<std::string> missing;
    std::string error;
    assert(loadProjectSamples(e, finder, samples, missing, error));
    Engine engine;
    applyProject(engine, e, std::move(samples));
    Cell& kick = cellAt(e.patterns[0], 0, el[0]);
    insertNote(kick, 60, 1);
    assert(engine.push(editCommand(0, 0, el[0], kick)));
    engine.push({Command::Play, 0, 0});
    std::vector<float> out(2 * 2400);
    engine.render(out.data(), 2400);
    double energy = 0;
    for (float x : out) energy += double(x) * x;
    assert(energy > 1e-3);
    printf("PASS: edit commands reach the engine\n");

    // Cueing: pattern 2 takes over exactly when pattern 1 ends, and leaves song mode.
    {
        Project c = newProject();
        c.patterns.push_back(PatternData{});
        c.patternLengths = {16, 16};
        std::array<Sample, Instruments> cs;
        std::vector<std::string> cm;
        assert(loadProjectSamples(c, finder, cs, cm, error));
        Engine ce;
        applyProject(ce, c, std::move(cs));
        ce.push({Command::Tempo, 120});
        ce.push({Command::Play, 0, 0});
        std::vector<float> buf(2 * 480);
        ce.render(buf.data(), 480);                       // 10 ms: row 0 of pattern 1
        ce.push({Command::Cue, 0, 1});
        ce.render(buf.data(), 480);
        assert(ce.cuedPattern == 1 && ce.playingPattern == 0);
        // 16 rows at 120 BPM = 2 s. Just before the end it's still pattern 1...
        for (int i = 0; i < 196; i++) ce.render(buf.data(), 480);
        assert(ce.playingPattern == 0 && ce.row == 15 && ce.cuedPattern == 1);
        // ...and the first row after it is pattern 2, row 0.
        for (int i = 0; i < 4; i++) ce.render(buf.data(), 480);
        assert(ce.playingPattern == 1 && ce.row == 0 && ce.cuedPattern == -1);
        // Cancelling: cue then un-cue; the pattern keeps looping.
        ce.push({Command::Cue, 0, 0});
        ce.push({Command::Cue, 0, -1});
        for (int i = 0; i < 210; i++) ce.render(buf.data(), 480);
        assert(ce.playingPattern == 1);
        // Stop clears a cue.
        ce.push({Command::Cue, 0, 0});
        ce.push({Command::Stop});
        ce.render(buf.data(), 480);
        assert(ce.cuedPattern == -1 && !ce.playing);
        printf("PASS: a cued pattern takes over at the end of the current one\n");
    }
    // The Copy page: one track with all its note columns, or a whole pattern.
    {
        Project q = newProject();
        q.patterns.resize(3); q.patternLengths = {16, 32, 8};
        q.columns[1] = 3;
        q.patterns[0][0][1][0] = {60, 100, 2, Pan, 10};
        q.patterns[0][31][1][2] = {67, 90, 2, NoEffect, 0};   // a hidden row past the length comes too
        q.patterns[0][4][5][0] = {48, 100, 1, NoEffect, 0};
        q.patterns[1][2][7][0] = {50, 100, 3, NoEffect, 0};
        int count = 0;
        TrackCopy one{0, 1, 1, 7};
        assert(copyOverwrites(q.patterns, one));                  // track 8 of pattern 2 has a note
        assert(!copyOverwrites(q.patterns, {0, 1, 1, 8}));
        assert(copyTracks(q.patterns, q.patternLengths, q.columns, one, [&](int, int t, int) { assert(t == 7); count++; }));
        assert(count == 3);                                       // two notes in, one cleared
        assert(q.patterns[1][0][7][0].note == 60 && q.patterns[1][31][7][2].note == 67 && q.patterns[1][2][7][0].note == -1);
        assert(q.columns[7] == 3 && q.patternLengths[1] == 32);    // columns widen; the length stays
        assert(q.patterns[1][4][5][0].note == -1);                // other tracks untouched
        TrackCopy all{0, AllTracks, 2, AllTracks};
        assert(!copyOverwrites(q.patterns, all));
        assert(copyTracks(q.patterns, q.patternLengths, q.columns, all, [](int, int, int) {}));
        assert(q.patternLengths[2] == 16 && q.patterns[2][4][5][0].note == 48 && q.patterns[2][0][1][0].effect == Pan);
        assert(copyOverwrites(q.patterns, all));
        count = 0;
        assert(copyTracks(q.patterns, q.patternLengths, q.columns, all, [&](int, int, int) { count++; }) && count == 0);   // nothing new
        assert(!copyTracks(q.patterns, q.patternLengths, q.columns, {0, AllTracks, 1, 3}, [](int, int, int) {}));       // ALL onto one track
        assert(!copyTracks(q.patterns, q.patternLengths, q.columns, {0, 1, 3, 1}, [](int, int, int) {}));             // no pattern 4
        assert(copyTracks(q.patterns, q.patternLengths, q.columns, {0, 1, 0, 2}, [](int, int, int) {}) && q.patterns[0][0][2][0].note == 60);   // within one pattern
        printf("PASS: copy a track or a pattern\n");
    }
    return 0;
}
