// Plain C++ project reading: JSON, the .trkr project format, WAV samples, finding
// samples by name, and playing a loaded project in the engine.
// tests/fixtures/demo-v18.trkr is checked on the Mac by platform/mac/tests/persistence.mm.
#include "project/Project.hpp"
#include "project/ProjectWriter.hpp"
#include "edit/PatternEdit.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <unistd.h>
using namespace tracker;
namespace fs = std::filesystem;

static std::string readText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

static void writeInt16Wav(const std::string& path, int rate, int channels, const std::vector<int16_t>& data) {
    FILE* f = fopen(path.c_str(), "wb");
    assert(f);
    auto put32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto put16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    uint32_t bytes = uint32_t(data.size() * 2);
    fwrite("RIFF", 1, 4, f); put32(36 + bytes + 12); fwrite("WAVE", 1, 4, f);
    fwrite("LIST", 1, 4, f); put32(4); fwrite("INFO", 1, 4, f);   // a chunk to skip
    fwrite("fmt ", 1, 4, f); put32(16); put16(1); put16(uint16_t(channels)); put32(uint32_t(rate));
    put32(uint32_t(rate * channels * 2)); put16(uint16_t(channels * 2)); put16(16);
    fwrite("data", 1, 4, f); put32(bytes);
    fwrite(data.data(), 2, data.size(), f);
    fclose(f);
}

static double energy(Engine& e, int frames) {
    std::vector<float> b(size_t(frames) * 2);
    e.render(b.data(), unsigned(frames));
    double sum = 0;
    for (float x : b) { assert(std::isfinite(x) && std::abs(x) <= 1); sum += double(x) * x; }
    return sum / b.size();
}

int main() {
    // JSON: escapes, Unicode, numbers, nesting and errors.
    {
        Json j;
        std::string error;
        assert(parseJson(R"({"a":[1,-2.5,3e2,true,false,null],"s":"x\"\\\/\né🎵","o":{}})", j, error));
        assert(j["a"].size() == 6 && j["a"][1].number == -2.5 && j["a"][2].number == 300 && j["a"][3].boolean && j["a"][5].type == Json::Null);
        assert(j["s"].string == "x\"\\/\n\xC3\xA9\xF0\x9F\x8E\xB5");
        assert(j["o"].isObject() && !j["o"].size() && j["missing"]["deeper"].type == Json::Null);
        assert(j["a"][0].isInt(0, 1) && !j["a"][1].isInt(-5, 5) && j["a"][3].isInt(1, 1));
        for (const char* bad : {"", "{", "[1,]", "{\"a\" 1}", "\"unterminated", "[1] x", "tru", "01x", "{\"a\":\"\x01\"}"})
            assert(!parseJson(bad, j, error) && !error.empty());
        std::string deep(100, '[');
        assert(!parseJson(deep, j, error));
        printf("PASS: JSON reader\n");
    }

    // The shared fixture, saved in the Mac's format.
    Project p;
    std::string error;
    const std::string fixture = readText("tests/fixtures/demo-v18.trkr");
    assert(!fixture.empty());
    assert(parseProject(fixture, p, error));
    assert(p.reverb.size == 70 && p.reverb.tone == 55 && p.reverb.mix == 40);
    assert(p.instruments[0].fx.reverb == 30 && p.instruments[1].fx.drive == 40 && p.instruments[1].fx.driveType == DriveHard && p.instruments[1].fx.eqLow == 3 && p.instruments[1].fx.eqHigh == -2);
    assert(p.instruments[3].fx.driveType == DriveFold && p.instruments[3].fx.eqMid == -6 && p.instruments[3].fx.eqFreq == 70);
    assert(p.patterns[0][4][1][0].effect == ReverbSend && p.patterns[0][4][1][0].value == 60);
    {const InstrumentTable& t=p.instruments[4].table;assert(t.on&&t.speed==2&&t.length==3&&t.loop==0&&t.rows[1].transpose==4&&t.rows[2].fx1==LowPass&&t.rows[2].value1==40);
     const InstrumentTable& g=p.instruments[1].table;assert(g.on&&g.loop==-1&&g.rows[1].transpose==-12&&g.rows[1].volume==0&&g.rows[1].fx1==Pitch&&g.rows[1].value1==30&&g.rows[1].fx2==Pan);
     assert(!p.instruments[0].table.on&&p.instruments[0].table.rows[0].volume==100);}
    assert(p.version == 18 && p.bpm == 124 && p.volume == 80 && p.swing == 56);
    assert(p.delay.division == 1 && p.delay.feedback == 35 && p.delay.mix == 40);
    assert(p.mixer[1].level == 80 && p.mixer[1].pan == 30 && p.mixer[3].level == 120 && !p.mixer[0].mute);
    assert(p.patterns.size() == 2 && (p.patternLengths == std::vector<int>{32, 16}) && (p.song == std::vector<int>{0, 1, 0, 1}));
    assert(p.columns[3] == 2 && p.columns[0] == 1);
    assert(p.instruments[0].demo == 0 && p.instruments[0].edit.normalize && (p.instruments[0].edit.chops == std::vector<int>{21600, 43200, 64800}));
    assert(p.instruments[3].fx.filter == 1 && p.instruments[3].fx.cutoff == 55 && p.instruments[3].fx.send == 30);
    assert(p.instruments[4].type == "braids" && p.instruments[4].synth.model == 9 && p.instruments[4].synth.engine == BraidsEngine);
    assert(p.instruments[5].type == "plaits" && p.instruments[5].synth.model == 12 && p.instruments[5].synth.harmonics == 70 && p.instruments[5].synth.engine == PlaitsEngine);
    const Cell& kick = p.patterns[0][0][0][0];
    assert(kick.note == 36 && kick.velocity == 120 && kick.instrument == 1);
    assert(p.patterns[0][0][3][1].note == 64 && p.patterns[0][30][3][0].note == -2);
    assert(p.instruments[0].sliceKeys && p.instruments[0].tune == 2 && p.instruments[0].fine == 0 && !p.instruments[1].sliceKeys);
    assert(p.patterns[1][2][5][0].note == SliceBaseNote && p.patterns[1][2][5][0].effect == NoEffect);           // #01
    assert(p.patterns[1][14][5][0].note == SliceBaseNote + 3 && p.patterns[1][14][5][0].effect == Pitch && p.patterns[1][14][5][0].value == PitchCentre + 7);   // #04, K+07
    assert(p.instruments[6].type == "rings" && p.instruments[6].synth.engine == RingsEngine && p.instruments[6].synth.model == 1 && p.instruments[6].synth.position == 30 && p.instruments[6].synth.release == 75);
    assert(p.instruments[0].bpm10 == 1200 && p.instruments[0].sync && p.instruments[0].stretch && p.instruments[1].bpm10 == 0 && !p.instruments[1].stretch);
    assert(p.instruments[1].fx.level == -3 && p.instruments[0].fx.level == 0);
    printf("PASS: reads the version 18 fixture field for field: Rings, slices on keys, pitch, K, BPM, sync, stretch and level\n");

    // Projects the reader must refuse, with a reason.
    auto refuses = [&](std::string text, const char* from, const char* to, const char* expect) {
        size_t at = text.find(from);
        assert(at != std::string::npos);
        text.replace(at, strlen(from), to);
        Project q;
        std::string why;
        assert(!parseProject(text, q, why));
        if (why.find(expect) == std::string::npos) printf("unexpected reason: %s\n", why.c_str());
        assert(why.find(expect) != std::string::npos);
    };
    refuses(fixture, "\"version\": 18", "\"version\": 7", "Open it on the Mac");
    refuses(fixture, "\"bpm\": 124", "\"bpm\": 300", "tempo");
    refuses(fixture, "\"song\": [", "\"song\": [9,", "missing pattern");
    refuses(fixture, "\"type\": \"plaits\"", "\"type\": \"organ\"", "unknown type");
    refuses(fixture, "\"version\": 18", "\"version\": 11", "unknown type");   // Plaits needs version 12
    refuses(fixture, "\"version\": 18", "\"version\": 12", "unknown type");   // Rings needs version 13
    refuses(fixture, "\"keys\": \"slices\"", "\"keys\": \"drums\"", "keys setting");
    refuses(fixture, "\"tune\": 2", "\"tune\": 25", "tuning");
    refuses(fixture, "\"bpm\": 120", "\"bpm\": 12", "tempo settings");
    refuses(fixture, "\"level\": -3", "\"level\": 13", "level out of range");
    refuses(fixture, "\"driveType\": \"hard\"", "\"driveType\": \"fuzz\"", "drive or reverb");
    refuses(fixture, "\"eqLow\": 3", "\"eqLow\": 13", "EQ out of range");
    refuses(fixture, "\"size\": 70", "\"size\": 170", "reverb settings");
    refuses(fixture, "[7, 80, 4, 40, 0, 0]", "[7, 80, 4, 140, 0, 0]", "table row 3");
    refuses(fixture, "\"loop\": -1", "\"loop\": 16", "table settings");
    refuses(fixture, "\"position\": 30", "\"position\": 101", "Rings settings");
    { Project q; std::string why; assert(!parseProject("[1, 2]", q, why) && why.find("isn't an OCKM TRKR project") != std::string::npos); }
    refuses(fixture, "\"bpm\"", "\"bpm\" ,", "valid JSON");
    printf("PASS: refuses old, damaged and out-of-range projects\n");

    // WAV: a 44.1 kHz mono 16-bit file converts to 48 kHz stereo at the right length.
    const fs::path dir = fs::temp_directory_path() / ("ockm-project-test-" + std::to_string(::getpid()));
    fs::create_directories(dir / "kit" / "drums");
    {
        std::vector<int16_t> ramp(44100);
        for (size_t i = 0; i < ramp.size(); i++) ramp[i] = int16_t(std::lround(16000 * std::sin(i * 0.05)));
        writeInt16Wav((dir / "kit" / "drums" / "tone.wav").string(), 44100, 1, ramp);
        Sample s;
        std::string why;
        assert(loadWav((dir / "kit" / "drums" / "tone.wav").string(), s, why));
        assert(s.pcm.size() == 48000 * 2);
        assert(std::abs(s.pcm[0]) < 1e-6 && s.pcm[2 * 100] == s.pcm[2 * 100 + 1]);
        assert(std::abs(s.pcm[2 * 480] - 16000 / 32768.f * std::sin(441 * 0.05)) < .01);
        // Float round trip through writeWav.
        std::vector<float> stereo = {0.f, .5f, -.25f, 1.f};
        assert(writeWav((dir / "f.wav").string(), stereo));
        Sample back;
        assert(loadWav((dir / "f.wav").string(), back, why) && back.pcm == stereo);
        // Not a WAV.
        { std::ofstream((dir / "x.aif").string()) << "FORM...."; }
        assert(!loadWav((dir / "x.aif").string(), back, why) && why.find("WAV") != std::string::npos);
        printf("PASS: WAV loading, 44.1 kHz mono to 48 kHz stereo, float round trip\n");
    }

    // Samples are found by name under the project's folder when the Mac path doesn't exist.
    {
        SampleFinder finder;
        finder.addFolder(dir.string());
        assert(finder.find("/Users/someone/Music/Samples/tone.wav") == (dir / "kit" / "drums" / "tone.wav").string());
        assert(finder.find("/Users/someone/Music/nothing.wav").empty());
        assert(finder.find("/Users/someone/Music/tone.aif") == (dir / "kit" / "drums" / "tone.wav").string());   // converted copy
        Project q = p;
        q.instruments[8].path = "/Users/someone/Music/Samples/tone.wav";
        q.instruments[8].edit.end = 48002;   // two frames past the end: pulled back in
        q.instruments[9].path = "/Users/someone/Music/missing.wav";
        std::array<Sample, Instruments> samples;
        std::vector<std::string> missing;
        assert(loadProjectSamples(q, finder, samples, missing, error));
        assert(samples[8].pcm.size() == 48000 * 2 && samples[8].edit.end == 48000);
        assert(missing.size() == 1 && missing[0].find("missing.wav") != std::string::npos && samples[9].empty());
        printf("PASS: finds samples by file name, fits edits, reports missing files\n");
    }
    // A sample beside the project is found without searching; the search stops at a match and
    // carries on from there; a second folder is searched after the first.
    {
        namespace fs = std::filesystem;
        const fs::path top = dir / "finder";
        fs::create_directories(top / "deep" / "er");
        fs::create_directories(top / "other");
        for (const char* f : {"near.wav", "deep/near.wav", "deep/a.wav", "deep/er/b.wav", "other/c.wav"}) std::ofstream((top / f).string()) << "x";
        SampleFinder finder;
        finder.addFolder((top / "deep").string());
        finder.addFolder((top / "other").string());
        assert(finder.find("/Mac/near.wav") == (top / "deep" / "near.wav").string());
        assert(finder.find("/Mac/b.wav") == (top / "deep" / "er" / "b.wav").string());
        assert(finder.find("/Mac/c.wav") == (top / "other" / "c.wav").string());
        assert(finder.find("/Mac/a.wav") == (top / "deep" / "a.wav").string());
        assert(finder.find("/Mac/gone.wav").empty() && finder.find("/Mac/gone.wav").empty());
        assert(finder.find("/Mac/b.aif") == (top / "deep" / "er" / "b.wav").string());
        printf("PASS: finds samples beside the project first, and searches only as far as it needs\n");
    }

    // The fixture plays: demo sounds, slices and all three synths, through the song order.
    {
        SampleFinder finder;
        std::array<Sample, Instruments> samples;
        std::vector<std::string> missing;
        assert(loadProjectSamples(p, finder, samples, missing, error) && missing.empty());
        assert(samples[0].slices.size() == 4 && samples[4].synth && samples[5].synth);
        Engine e;
        applyProject(e, p, std::move(samples));
        e.push({Command::PlaySong, 0, 0});
        double first = energy(e, 4800);
        assert(e.bpm == 124 && first > 1e-5 && e.playing && e.songPosition == 0);
        // One pattern of 32 sixteenth notes at 124 BPM is about 3.9 s; the second is 16 rows.
        energy(e, int(Rate * 4.2));
        assert(e.songPosition == 1 && e.playingPattern == 1);
        double second = energy(e, int(Rate * 1.5));
        assert(second > 1e-5);
        printf("PASS: the fixture plays through its song order (%.2e, %.2e)\n", first, second);
    }

    fs::remove_all(dir);
    // Writing: a project written and read back is the same project, field for field, and
    // writing it again gives the same text; the file is replaced safely.
    {
        Project p0;
        std::string why;
        assert(parseProject(readText("tests/fixtures/demo-v18.trkr"), p0, why));
        const std::string text = writeProject(p0);
        Project p1;
        assert(parseProject(text, p1, why));
        assert(writeProject(p1) == text);
        assert(p1.bpm == p0.bpm && p1.volume == p0.volume && p1.swing == p0.swing && p1.song == p0.song && p1.patternLengths == p0.patternLengths && p1.columns == p0.columns);
        for (int i = 0; i < Instruments; i++) {
            const InstrumentSpec &a = p0.instruments[size_t(i)], &b = p1.instruments[size_t(i)];
            assert(a.type == b.type && a.path == b.path && a.root == b.root && a.demo == b.demo && a.edit == b.edit && a.sliceKeys == b.sliceKeys && a.tune == b.tune);
            assert(a.bpm10 == b.bpm10 && a.sync == b.sync && a.stretch == b.stretch && a.fx.level == b.fx.level && samePatch(a.synth, b.synth));
        }
        for (size_t pi = 0; pi < p0.patterns.size(); pi++)
            for (int r = 0; r < Rows; r++) for (int t = 0; t < Tracks; t++) for (int c = 0; c < NoteColumns; c++) {
                const Cell &x = p0.patterns[pi][size_t(r)][size_t(t)][size_t(c)], &y = p1.patterns[pi][size_t(r)][size_t(t)][size_t(c)];
                assert(x.note == y.note && x.velocity == y.velocity && x.instrument == y.instrument && x.effect == y.effect && x.value == y.value);
            }
        // Drive, EQ and the reverb survive.
        {Project q=p1;q.reverb={12,34,56};auto& fx=q.instruments[5].fx;fx.drive=70;fx.driveType=DriveFold;fx.reverb=40;fx.eqLow=-6;fx.eqMid=9;fx.eqFreq=77;fx.eqHigh=12;
         q.patterns[0][3][2][0]={60,100,5,ReverbSend,80};
         Project r;assert(parseProject(writeProject(q),r,why));const auto& g=r.instruments[5].fx;
         assert(r.reverb.size==12&&r.reverb.tone==34&&r.reverb.mix==56&&g.drive==70&&g.driveType==DriveFold&&g.reverb==40&&g.eqLow==-6&&g.eqMid==9&&g.eqFreq==77&&g.eqHigh==12);
         assert(r.instruments[4].table==q.instruments[4].table&&r.instruments[1].table==q.instruments[1].table);
         assert(r.patterns[0][3][2][0].effect==ReverbSend&&r.patterns[0][3][2][0].value==80);}
        // Odd names and paths survive.
        p1.instruments[9].path = "/userdata/samples/Odd \"quoted\" name\\with\tbits.wav";
        Project p2; assert(parseProject(writeProject(p1), p2, why) && p2.instruments[9].path == p1.instruments[9].path);
        const auto file = (std::filesystem::temp_directory_path() / ("ockm-write-test-" + std::to_string(::getpid()) + ".trkr")).string();
        assert(writeProjectFile(file, p0, why) && writeProjectFile(file, p1, why));
        Project p3; assert(readProjectFile(file, p3, why) && p3.instruments[9].path == p1.instruments[9].path);
        assert(!std::filesystem::exists(file + ".saving"));
        std::filesystem::remove(file);
        printf("PASS: a written project reads back field for field; saving replaces the file safely\n");
    }
    // Export with samples: the samples are copied beside the project, paths made relative, and
    // the exported project opens from its own folder alone.
    {
        namespace fs = std::filesystem;
        const fs::path root = fs::temp_directory_path() / ("ockm-export-test-" + std::to_string(::getpid()));
        fs::remove_all(root);
        fs::create_directories(root / "a"); fs::create_directories(root / "b");
        std::vector<float> tone(48000 * 2);
        for (size_t i = 0; i < tone.size(); i++) tone[i] = .3f * float(std::sin(double(i / 2) * .05));
        assert(writeWav((root / "a" / "Kick.wav").string(), tone) && writeWav((root / "b" / "Kick.wav").string(), tone));
        Project p = newProject();
        p.instruments[0].type = "sample"; p.instruments[0].path = (root / "a" / "Kick.wav").string(); p.instruments[0].demo = -1;
        p.instruments[1].type = "sample"; p.instruments[1].path = (root / "b" / "Kick.wav").string(); p.instruments[1].demo = -1;
        p.instruments[2].type = "sample"; p.instruments[2].path = (root / "a" / "Kick.wav").string(); p.instruments[2].demo = -1;
        p.instruments[3].type = "sample"; p.instruments[3].path = "/nowhere/Gone.wav"; p.instruments[3].demo = -1;
        SampleFinder finder;
        std::vector<std::string> missing; std::string why;
        assert(exportProject(p, finder, (root / "out").string(), "My Song", missing, why));
        assert(missing.size() == 1 && missing[0] == "Gone.wav");
        Project e; assert(readProjectFile((root / "out" / "My Song.trkr").string(), e, why));
        assert(e.instruments[0].path == "Samples/Kick.wav" && e.instruments[1].path == "Samples/Kick 2.wav" && e.instruments[2].path == "Samples/Kick.wav");
        assert(fs::exists(root / "out" / "Samples" / "Kick.wav") && fs::exists(root / "out" / "Samples" / "Kick 2.wav"));
        fs::remove_all(root / "a"); fs::remove_all(root / "b");
        SampleFinder there; there.addFolder((root / "out").string());
        std::array<Sample, Instruments> samples; std::vector<std::string> gone;
        assert(loadProjectSamples(e, there, samples, gone, why) && samples[0].pcm.size() == tone.size() && samples[1].pcm.size() == tone.size());
        assert(gone.size() == 1);
        fs::remove_all(root);
        printf("PASS: export copies samples beside the project, and it opens from there\n");
    }
    {   // Version 19: 64 stored rows and the new-pattern length. Older projects keep their 32 rows, the rest empty.
        std::string why;Project old;assert(parseProject(readText("tests/fixtures/demo-v18.trkr"), old, why));
        assert(old.newPatternLength == DefaultPatternLength);
        for (const auto& pat : old.patterns) for (int r = LegacyRows; r < Rows; r++) for (const auto& t : pat[size_t(r)]) for (const auto& c : t) assert(c.note == -1 && c.effect == 0);
        for (int l : old.patternLengths) assert(l <= LegacyRows);
        Project q = old;q.newPatternLength = 16;q.patternLengths[0] = 64;q.patterns[0][63][0][0] = {67, 100, 0, NoEffect, 0};
        Project back;assert(parseProject(writeProject(q), back, why));
        assert(back.version == 25 && back.newPatternLength == 16 && back.patternLengths[0] == 64 && back.patterns[0][63][0][0].note == 67);
        assert(writeProject(back) == writeProject(q));
        std::string text = writeProject(q);const auto at = text.find("\"newPatternLength\": 16");assert(at != std::string::npos);
        text.replace(at, 22, "\"newPatternLength\": 65");assert(!parseProject(text, back, why));
        // Version 20: pattern and track names. Older projects have none.
        assert(old.patternNames.size() == old.patterns.size() && old.patternNames[0].empty() && old.trackNames[3].empty());
        q.patternNames[1] = "VERSE \"B\"";q.trackNames[0] = "KICK";q.trackNames[15] = "PAD";
        assert(parseProject(writeProject(q), back, why) && back.patternNames[1] == "VERSE \"B\"" && back.trackNames[0] == "KICK" && back.trackNames[15] == "PAD" && back.patternNames[0].empty());
        Project bad = q;bad.trackNames[2] = std::string(MaxNameLength + 1, 'A');assert(!parseProject(writeProject(bad), back, why));
        bad = q;bad.patternNames[0] = "TAB\there";assert(!parseProject(writeProject(bad), back, why));
        // Version 21: track effects. Older projects have none.
        assert(old.trackFx[0][0].type == TFOff && old.trackFx[15][1].type == TFOff);
        q.trackFx[3][0] = {TFChorus, 35, 50, 60}; q.trackFx[3][1] = {TFDelay, 5, 40, 30}; q.trackFx[15][1] = {TFFilter, 2, 70, 10};
        assert(parseProject(writeProject(q), back, why) && back.trackFx[3][0] == q.trackFx[3][0] && back.trackFx[3][1] == q.trackFx[3][1] && back.trackFx[15][1] == q.trackFx[15][1]);
        bad = q; bad.trackFx[2][0] = {TFDelay, 9, 0, 0}; assert(!parseProject(writeProject(bad), back, why));   // only 8 delay times
        {std::string text = writeProject(q); const auto at = text.find("\"chorus\""); text.replace(at, 8, "\"wobble\""); assert(!parseProject(text, back, why));}
        printf("PASS: version 19 to 21: 64 rows, the new-pattern length, names, track effects, older projects padded\n");
        // Version 22: BSS and 03 instruments, their controls by id, and the A effect on steps.
        q.instruments[10].type = "bss"; q.instruments[10].synth = builtInPresets(BssEngine)[4].patch;
        q.instruments[11].type = "acid"; q.instruments[11].synth = builtInPresets(AcidEngine)[3].patch;
        q.patterns[0][1][2][0] = {40, 100, 11, Acid, AcidBoth};
        assert(parseProject(writeProject(q), back, why));
        assert(back.instruments[10].synth.engine == BssEngine && back.instruments[10].synth.controls == q.instruments[10].synth.controls);
        assert(back.instruments[11].synth.engine == AcidEngine && back.instruments[11].synth.controls[7] == 28 && back.patterns[0][1][2][0].effect == Acid && back.patterns[0][1][2][0].value == AcidBoth);
        assert(writeProject(back) == writeProject(q));
        {std::string text = writeProject(q); const auto at = text.find("\"grit\": 28"); text.replace(at, 11, "\"grit\": 101"); assert(!parseProject(text, back, why));}
        {std::string text = writeProject(q); const auto at = text.find("\"grit\": 28"); text.replace(at, 6, "\"grip\""); assert(parseProject(text, back, why) && back.instruments[11].synth.controls[7] == 0);}   // a control missing (added since): its default
        printf("PASS: version 22: BSS and 03 instruments and the A effect\n");
        // Version 23: FM Kit drums; the engines' controls saved as "controls" (version 22: "bass").
        q.instruments[12].type = "fmkit"; q.instruments[12].synth = builtInPresets(FmKitEngine)[8 * 2 + 3].patch;   // Warehouse Closed Hat
        assert(parseProject(writeProject(q), back, why));
        assert(back.instruments[12].synth.engine == FmKitEngine && back.instruments[12].synth.controls == q.instruments[12].synth.controls && back.instruments[12].synth.controls[0] == 3);
        q.instruments[13].type = "rhodes"; q.instruments[13].synth = builtInPresets(RhodesEngine)[1].patch;
        q.instruments[14].type = "hard"; q.instruments[14].synth = builtInPresets(HardEngine)[2].patch;
        q.instruments[15].type = "mono"; q.instruments[15].synth = builtInPresets(MonoEngine)[17].patch;   // DX Bell
        assert(parseProject(writeProject(q), back, why) && back.instruments[15].synth.engine == MonoEngine && back.instruments[15].synth.controls == q.instruments[15].synth.controls && back.instruments[15].synth.controls[0] == 5);
        assert(parseProject(writeProject(q), back, why) && back.instruments[13].synth.engine == RhodesEngine && back.instruments[14].synth.controls == q.instruments[14].synth.controls && back.instruments[14].synth.controls[4] == -2);
        assert(writeProject(back) == writeProject(q));
        {std::string text = writeProject(q); const auto at = text.find("\"bark\": 80"); text.replace(at, 11, "\"bark\": 180"); assert(!parseProject(text, back, why));}
        {std::string text = writeProject(q); const auto at = text.find("\"velmorph\": "); text.replace(at, 13, "\"velmorph\": 200, \"x\": "); assert(!parseProject(text, back, why));}
        {   // a version 22 file keeps its basses under "bass"
            std::string text = writeProject(q); text.replace(text.find("\"version\": 25"), 13, "\"version\": 22");
            const auto fm = text.find("\"fmkit\""); text.replace(fm, 7, "\"acid\""); assert(!parseProject(text, back, why));   // no FM Kit before 23
            text = writeProject(q); text.replace(text.find("\"version\": 25"), 13, "\"version\": 22");
            for (size_t at = text.find("\"controls\""); at != std::string::npos; at = text.find("\"controls\"")) text.replace(at, 10, "\"bass\"");
            assert(!parseProject(text, back, why));   // FM Kit isn't a version 22 type
            q.instruments[12] = q.instruments[13] = q.instruments[14] = q.instruments[15] = InstrumentSpec{}; text = writeProject(q); text.replace(text.find("\"version\": 25"), 13, "\"version\": 22");
            for (size_t at = text.find("\"controls\""); at != std::string::npos; at = text.find("\"controls\"")) text.replace(at, 10, "\"bass\"");
            if (!parseProject(text, back, why)) printf("v22: %s\n", why.c_str());
            assert(parseProject(text, back, why) && back.instruments[10].synth.controls == q.instruments[10].synth.controls);
        }
        {   // version 23, before motions: opens with none
            std::string text = writeProject(q); text.replace(text.find("\"version\": 25"), 13, "\"version\": 23");
            assert(parseProject(text, back, why) && !back.motions[0].used && back.patternMotions.size() == back.patterns.size() && back.patternMotions[0][0] == -1);
        }
        printf("PASS: version 23: FM Kit drums and the keys, and version 22's basses still read\n");
        // Version 25: MIDI out, its out and channel saved as controls; not readable as version 24.
        q.instruments[20].type = "midi"; q.instruments[20].synth = builtInPresets(MidiEngine)[5].patch;   // out 2, channel 2
        assert(parseProject(writeProject(q), back, why) && back.instruments[20].synth.engine == MidiEngine && back.instruments[20].synth.controls[0] == 1 && back.instruments[20].synth.controls[1] == 2);
        assert(writeProject(back) == writeProject(q));
        {std::string text = writeProject(q); text.replace(text.find("\"version\": 25"), 13, "\"version\": 24"); assert(!parseProject(text, back, why));}
        {std::string text = writeProject(q); const auto at = text.find("\"channel\": 2"); text.replace(at, 13, "\"channel\": 17"); assert(!parseProject(text, back, why));}
        printf("PASS: version 25: MIDI out instruments\n");
    }
    return 0;
}
