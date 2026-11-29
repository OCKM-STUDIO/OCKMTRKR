#pragma once
// OCKM TRKR projects (.trkr; .trackermac before 26 November 2026) in plain C++: read, find samples, load into the Engine.
// Reads versions 8 to 25, as saved by the Mac app since patterns gained a bank and
// note columns. Older projects: open and save them once on the Mac.
// The checks mirror the Mac's normalizeProject (platform/mac/src/ProjectFormat.hpp).
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "engine/Engine.hpp"
#include "engine/Stretch.hpp"
#include "engine/Loudness.hpp"
#include "project/Json.hpp"
#include "project/Wav.hpp"

namespace tracker {

struct InstrumentSpec {
    std::string type = "sample";   // "sample", "braids", "plaits", "rings", "bss" or "acid" (version 22), "fmkit", "rhodes", "organ", "piano", "stab", "hard" or "mono" (version 23), "midi" (version 25)
    std::string path;              // where the Mac found the sample; empty for demos and synths
    int root = 60, demo = -1;
    bool oneShot = false;
    bool sliceKeys = false;        // notes choose slices instead of transposing ("keys": "slices")
    int tune = 0, fine = 0;        // PITCH of the whole sample: semitones -24..24, cents -50..50
    int bpm10 = 0;                 // the loop's own tempo in tenths of a BPM, 0 if unknown ("bpm": 122.5)
    bool sync = false, stretch = false;   // follow the project's tempo; keep tempo and pitch independent
    InstrumentFX fx;
    SynthPatch synth;
    SampleEdit edit;
    InstrumentTable table;
    bool isSynth() const { return type != "sample"; }
};

struct Project {
    int version = 25, bpm = 120, volume = 80, swing = 50;
    int newPatternLength = DefaultPatternLength;   // the length a new pattern starts at (version 19)
    DelaySettings delay;
    ReverbSettings reverb;
    std::array<TrackMix, Tracks> mixer{};
    std::array<InstrumentSpec, Instruments> instruments{};
    std::vector<PatternData> patterns;
    std::vector<int> patternLengths;
    std::array<int, Tracks> columns{};
    std::vector<int> song;
    std::vector<std::string> patternNames;     // one per pattern, "" for none (version 20)
    std::array<std::string, Tracks> trackNames{};
    std::array<TrackFx, Tracks> trackFx{};      // two effect slots a track (version 21)
    std::array<Motion, Motions> motions{};       // M01..M32 (version 24)
    std::array<std::string, Motions> motionNames{};
    std::vector<std::array<int, Tracks>> patternMotions;   // each pattern's track: the motion it runs, -1 for none
};

// A name as typed: printable ASCII, at most MaxNameLength characters.
inline bool validName(const std::string& s) {
    if (s.size() > size_t(MaxNameLength)) return false;
    for (unsigned char c : s) if (c < 0x20 || c > 0x7e) return false;
    return true;
}

namespace project_detail {
inline bool fail(std::string& error, const std::string& why) { error = why; return false; }
}

inline bool parseProject(const std::string& text, Project& out, std::string& error) {
    using project_detail::fail;
    Json p;
    std::string why;
    if (!parseJson(text, p, why)) return fail(error, "That file isn't valid JSON (" + why + ").");
    if (!p.isObject() || !p["version"].isInt(1, 25)) return fail(error, "That isn't an OCKM TRKR project (supported versions: 8 to 25).");
    const int version = p["version"].toInt();
    if (version < 8) return fail(error, "This project is from an older OCKM TRKR (version " + std::to_string(version) + "). Open it on the Mac and save it once to update it.");
    const int maxEffect = version >= 24 ? LastEffect : version >= 18 ? int(Acid) : version >= 17 ? int(ReverbSend) : version >= 11 ? int(Pitch) : int(Colour);   // 9 was SLC before version 14, K since; R from 17; Q from 18
    Project r;
    r.version = version;

    if (!p["bpm"].isInt(40, 240) || !p["volume"].isInt(0, 100) || !p["swing"].isInt(50, 75)) return fail(error, "The tempo, volume or swing is out of range.");
    r.bpm = p["bpm"].toInt(); r.volume = p["volume"].toInt(); r.swing = p["swing"].toInt();

    const Json& d = p["delay"];
    if (!d["division"].isInt(0, 4) || !d["feedback"].isInt(0, 85) || !d["mix"].isInt(0, 100)) return fail(error, "The delay settings are out of range.");
    r.delay = {d["division"].toInt(), d["feedback"].toInt(), d["mix"].toInt()};
    if (version >= 17) {
        const Json& v = p["reverb"];
        if (!v["size"].isInt(0, 100) || !v["tone"].isInt(0, 100) || !v["mix"].isInt(0, 100)) return fail(error, "The reverb settings are out of range.");
        r.reverb = {v["size"].toInt(), v["tone"].toInt(), v["mix"].toInt()};
    } else r.reverb.mix = 0;   // older projects had no reverb

    const Json& mix = p["mixer"];
    if (!mix.isArray() || mix.size() != size_t(Tracks)) return fail(error, "The mixer needs 16 tracks.");
    for (int t = 0; t < Tracks; t++) {
        const Json& m = mix[size_t(t)];
        if (!m["level"].isInt(0, MaxTrackLevel) || !m["pan"].isInt(0, 100) || !m["mute"].isInt(0, 1) || !m["solo"].isInt(0, 1)) return fail(error, "Mixer track " + std::to_string(t + 1) + " is out of range.");
        r.mixer[size_t(t)] = {m["level"].toInt(), m["pan"].toInt(), m["mute"].toInt() != 0, m["solo"].toInt() != 0};
    }

    const Json& bank = p["instruments"];
    if (!bank.isArray() || bank.size() != size_t(Instruments)) return fail(error, "The project needs 48 instruments.");
    for (int i = 0; i < Instruments; i++) {
        const Json& in = bank[size_t(i)];
        const std::string where = "Instrument " + std::to_string(i + 1);
        InstrumentSpec& s = r.instruments[size_t(i)];
        if (!in["path"].isString() || !in["root"].isInt(0, 127) || !in["oneShot"].isInt(0, 1) || !in["demo"].isInt(-1, 3)) return fail(error, where + " is not valid.");
        if (!in["filter"].isInt(0, 2) || !in["cutoff"].isInt(0, 100) || !in["send"].isInt(0, 100)) return fail(error, where + " has effects out of range.");
        s.path = in["path"].string; s.root = in["root"].toInt(); s.oneShot = in["oneShot"].toInt() != 0; s.demo = in["demo"].toInt();
        if (!s.path.empty() && s.demo != -1) return fail(error, where + " has both a sample and a demo sound.");
        s.fx = {in["filter"].toInt(), in["cutoff"].toInt(), in["send"].toInt()};
        if (version >= 14) {
            const Json& keys = in["keys"];
            if (!keys.isString() || (keys.string != "pitch" && keys.string != "slices")) return fail(error, where + " has an unknown keys setting.");
            if (!in["tune"].isInt(-MaxTune, MaxTune) || !in["fine"].isInt(-MaxFine, MaxFine)) return fail(error, where + " has its tuning out of range.");
            s.sliceKeys = keys.string == "slices"; s.tune = in["tune"].toInt(); s.fine = in["fine"].toInt();
        }
        if (version >= 16) {
            if (!in["level"].isInt(MinLevel, MaxLevel)) return fail(error, where + " has its level out of range.");
            s.fx.level = in["level"].toInt();
        }
        if (version >= 17) {
            const Json& type = in["driveType"];
            int t = -1;
            for (int k = 0; k < DriveTypes; k++) if (type.isString() && type.string == driveTypeKey(k)) t = k;
            if (t < 0 || !in["drive"].isInt(0, 100) || !in["reverb"].isInt(0, 100)) return fail(error, where + " has its drive or reverb out of range.");
            if (!in["eqLow"].isInt(-MaxEqGain, MaxEqGain) || !in["eqMid"].isInt(-MaxEqGain, MaxEqGain) || !in["eqFreq"].isInt(0, 100) || !in["eqHigh"].isInt(-MaxEqGain, MaxEqGain))
                return fail(error, where + " has its EQ out of range.");
            s.fx.drive = in["drive"].toInt(); s.fx.driveType = t; s.fx.reverb = in["reverb"].toInt();
            s.fx.eqLow = in["eqLow"].toInt(); s.fx.eqMid = in["eqMid"].toInt(); s.fx.eqFreq = in["eqFreq"].toInt(); s.fx.eqHigh = in["eqHigh"].toInt();
        }
        if (version >= 18) {
            const Json& t = in["table"];
            if (!t["on"].isInt(0, 1) || !t["speed"].isInt(0, TableSpeeds - 1) || !t["length"].isInt(1, TableRows) || !t["loop"].isInt(-1, TableRows - 1))
                return fail(error, where + " has its table settings out of range.");
            const Json& rows = t["rows"];
            if (!rows.isArray() || rows.size() != size_t(TableRows)) return fail(error, where + "'s table needs 16 rows.");
            s.table.on = t["on"].toInt() != 0; s.table.speed = t["speed"].toInt(); s.table.length = t["length"].toInt(); s.table.loop = t["loop"].toInt();
            for (int r = 0; r < TableRows; r++) {
                const Json& row = rows.array[size_t(r)];
                if (!row.isArray() || row.size() != 6 || !row.array[0].isInt(-MaxTableTranspose, MaxTableTranspose) || !row.array[1].isInt(0, 100) ||
                    !row.array[2].isInt(0, LastTableEffect) || !row.array[4].isInt(0, LastTableEffect) ||
                    !row.array[3].isInt(0, effectMaxValue(row.array[2].toInt())) || !row.array[5].isInt(0, effectMaxValue(row.array[4].toInt())))
                    return fail(error, where + "'s table row " + std::to_string(r + 1) + " is out of range.");
                s.table.rows[size_t(r)] = {row.array[0].toInt(), row.array[1].toInt(), row.array[2].toInt(), row.array[3].toInt(), row.array[4].toInt(), row.array[5].toInt()};
            }
        }
        if (version >= 15) {
            const Json& bpm = in["bpm"];
            if (!bpm.isNumber() || !(bpm.number == 0 || (bpm.number >= 30 && bpm.number <= 300)) || !in["sync"].isInt(0, 1) || !in["stretch"].isInt(0, 1))
                return fail(error, where + " has its tempo settings out of range.");
            s.bpm10 = int(std::lround(bpm.number * 10)); s.sync = in["sync"].toInt() != 0; s.stretch = in["stretch"].toInt() != 0;
        }
        s.type = in["type"].string;
        const bool plaits = s.type == "plaits", braids = s.type == "braids", rings = s.type == "rings", bss = s.type == "bss", acid = s.type == "acid";
        const int controlled = synthEngineOf(s.type);
        const bool hits = controlled >= 0 && (ringsOut(controlled) || controlled == MonoEngine);   // FM Kit, the keys and OCKM Mono
        const bool midi = controlled == MidiEngine;
        if (s.type != "sample" && !braids && !(plaits && version >= 12) && !(rings && version >= 13) && !((bss || acid) && version >= 22) && !(hits && version >= 23) && !(midi && version >= 25)) return fail(error, where + " has an unknown type.");
        const Json& patch = in["synth"];
        if (!patch.isObject() || !patch["model"].isInt(0, (plaits ? PlaitsModels : rings ? RingsModels : SynthModels) - 1)) return fail(error, where + " has an invalid synth model.");
        for (const char* key : {"timbre", "colour", "attack", "decay", "sustain", "release"})
            if (!patch[key].isInt(0, 100)) return fail(error, where + " has synth settings out of range.");
        if (patch.has("harmonics") && !patch["harmonics"].isInt(0, 100)) return fail(error, where + " has synth settings out of range.");
        if (plaits && !patch.has("harmonics")) return fail(error, where + " is missing Plaits harmonics.");
        if (rings && (!patch["harmonics"].isInt(0, 100) || !patch["position"].isInt(0, 100))) return fail(error, where + " is missing Rings settings.");
        if (patch.has("position") && !patch["position"].isInt(0, 100)) return fail(error, where + " has synth settings out of range.");
        if ((braids || plaits || rings || bss || acid || hits || midi) && (!s.path.empty() || s.demo != -1 || s.oneShot || s.root != 60 || s.sliceKeys || s.tune || s.fine || s.bpm10 || s.sync || s.stretch)) return fail(error, where + " mixes a synth with sample settings.");
        SynthPatch& sp = s.synth;
        sp.model = patch["model"].toInt(); sp.timbre = patch["timbre"].toInt(); sp.colour = patch["colour"].toInt();
        sp.attack = patch["attack"].toInt(); sp.decay = patch["decay"].toInt(); sp.sustain = patch["sustain"].toInt(); sp.release = patch["release"].toInt();
        if (patch.has("harmonics")) sp.harmonics = patch["harmonics"].toInt();
        if (patch.has("position")) sp.position = patch["position"].toInt();
        sp.engine = plaits ? PlaitsEngine : rings ? RingsEngine : bss ? BssEngine : acid ? AcidEngine : hits || midi ? controlled : BraidsEngine;
        // BSS, 03 and FM Kit: their controls by id, each one there and in range ("bass" in
        // version 22, "controls" since).
        if (usesControls(sp.engine)) {
            const Json& b = patch[version >= 23 ? "controls" : "bass"];
            if (!b.isObject()) return fail(error, where + " is missing its " + synthEngineName(sp.engine) + " settings.");
            for (int k = 0; k < engineControlCount(sp.engine); k++) {
                const EngineControl& c = engineControls(sp.engine)[k];
                if (!b.has(c.id)) { sp.controls[size_t(k)] = c.def; continue; }   // a control added since: its default
                if (!b[c.id].isInt(c.min, c.max)) return fail(error, where + "'s " + c.name + " is missing or out of range.");
                sp.controls[size_t(k)] = b[c.id].toInt();
            }
        }

        if (version >= 9) {
            const Json& e = in["sampleEdit"];
            if (!e.isObject()) return fail(error, where + " is missing its sample edit.");
            for (const char* key : {"start", "fadeIn", "fadeOut"}) if (!e[key].isInt(0, 2884096)) return fail(error, where + " has a sample edit out of range.");
            if (!e["end"].isInt(-1, 2884096) || !e["reverse"].isInt(0, 1) || !e["normalize"].isInt(0, 1)) return fail(error, where + " has a sample edit out of range.");
            s.edit.start = e["start"].toInt(); s.edit.end = e["end"].toInt(); s.edit.fadeIn = e["fadeIn"].toInt(); s.edit.fadeOut = e["fadeOut"].toInt();
            s.edit.reverse = e["reverse"].toInt() != 0; s.edit.normalize = e["normalize"].toInt() != 0;
            if (version >= 11) {
                const Json& chops = e["chops"];
                if (!chops.isArray() || chops.size() > size_t(MaxChops)) return fail(error, where + " has too many chops.");
                int previous = s.edit.start;
                for (const Json& marker : chops.array) {
                    if (!marker.isInt(previous + 1, s.edit.end == -1 ? 2884096 : s.edit.end - 1)) return fail(error, where + " has chops out of order.");
                    previous = marker.toInt();
                    s.edit.chops.push_back(previous);
                }
            }
            if (s.edit.end != -1 && !validSampleEdit(s.edit, s.edit.end)) return fail(error, where + " has an invalid sample edit.");
            if ((s.isSynth() || (s.path.empty() && s.demo < 0)) && s.edit != SampleEdit{}) return fail(error, where + " has a sample edit but no sample.");
        }
    }

    const Json& patterns = p["patterns"];
    const Json& counts = p["columns"];
    const Json& song = p["song"];
    if (!patterns.isArray() || !patterns.size() || patterns.size() > size_t(MaxPatterns)) return fail(error, "The project needs 1 to 32 patterns.");
    if (!counts.isArray() || counts.size() != size_t(Tracks)) return fail(error, "The project needs note-column counts for 16 tracks.");
    if (!song.isArray() || !song.size() || song.size() > size_t(MaxSong)) return fail(error, "The song needs 1 to 128 entries.");
    for (int t = 0; t < Tracks; t++) {
        if (!counts[size_t(t)].isInt(1, NoteColumns)) return fail(error, "A track has an invalid number of note columns.");
        r.columns[size_t(t)] = counts[size_t(t)].toInt();
    }
    for (const Json& entry : song.array) {
        if (!entry.isInt(0, int(patterns.size()) - 1)) return fail(error, "The song refers to a missing pattern.");
        r.song.push_back(entry.toInt());
    }
    for (const Json& rows : patterns.array) {
        // Version 19 stores 64 rows; older projects 32, and the rest start empty.
        const int stored = version >= 19 ? Rows : LegacyRows;
        if (!rows.isArray() || rows.size() != size_t(stored)) return fail(error, "Each pattern needs " + std::to_string(stored) + " rows.");
        PatternData data{};
        for (int row = 0; row < stored; row++) {
            const Json& tracks = rows[size_t(row)];
            if (!tracks.isArray() || tracks.size() != size_t(Tracks)) return fail(error, "Each row needs 16 tracks.");
            for (int t = 0; t < Tracks; t++) {
                const Json& cols = tracks[size_t(t)];
                if (!cols.isArray() || cols.size() != size_t(NoteColumns)) return fail(error, "Each track needs 4 note columns.");
                for (int col = 0; col < NoteColumns; col++) {
                    const Json& c = cols[size_t(col)];
                    if (!c.isArray() || c.size() != 5 || !c[0].isInt(-2, 127) || !c[1].isInt(1, 127) || !c[2].isInt(-1, Instruments - 1) || !c[3].isInt(0, maxEffect))
                        return fail(error, "A pattern cell is out of range.");
                    int effect = c[3].toInt();
                    // Before version 14 the tenth effect was SLC (slice), now replaced by slices on notes: dropped.
                    const bool oldSlice = version < 14 && effect == 9;
                    if (!c[4].isInt(0, oldSlice ? MaxSlices : effectMaxValue(effect))) return fail(error, "A pattern effect value is out of range.");
                    if (c[0].toInt() >= 0 && c[2].toInt() < 0) return fail(error, "A note has no instrument.");
                    if (col >= r.columns[size_t(t)] && (c[0].toInt() != -1 || c[2].toInt() != -1 || effect != 0)) return fail(error, "A hidden note column holds notes.");
                    data[size_t(row)][size_t(t)][size_t(col)] = {c[0].toInt(), c[1].toInt(), c[2].toInt(), oldSlice ? int(NoEffect) : effect, oldSlice ? 0 : c[4].toInt()};
                }
            }
        }
        r.patterns.push_back(data);
    }
    if (version >= 10) {
        const Json& lengths = p["patternLengths"];
        if (!lengths.isArray() || lengths.size() != patterns.size()) return fail(error, "The pattern lengths don't match the patterns.");
        for (const Json& l : lengths.array) {
            if (!l.isInt(1, version >= 19 ? Rows : LegacyRows)) return fail(error, "A pattern length is out of range.");
            r.patternLengths.push_back(l.toInt());
        }
    } else r.patternLengths.assign(r.patterns.size(), LegacyRows);
    if (version >= 19) {
        if (!p["newPatternLength"].isInt(1, Rows)) return fail(error, "The new pattern length is out of range.");
        r.newPatternLength = p["newPatternLength"].toInt();
    }
    r.patternNames.assign(r.patterns.size(), "");
    if (version >= 20) {
        const Json& names = p["patternNames"];
        if (!names.isArray() || names.size() != r.patterns.size()) return fail(error, "The pattern names don't match the patterns.");
        for (size_t i = 0; i < names.size(); i++) {
            if (!names[i].isString() || !validName(names[i].string)) return fail(error, "A pattern name is too long or has odd characters.");
            r.patternNames[i] = names[i].string;
        }
        const Json& tracks = p["trackNames"];
        if (!tracks.isArray() || tracks.size() != size_t(Tracks)) return fail(error, "The project needs names (or blanks) for 16 tracks.");
        for (int t = 0; t < Tracks; t++) {
            if (!tracks[size_t(t)].isString() || !validName(tracks[size_t(t)].string)) return fail(error, "A track name is too long or has odd characters.");
            r.trackNames[size_t(t)] = tracks[size_t(t)].string;
        }
    }
    if (version >= 21) {   // each track: two slots of [type, three settings]
        const Json& fx = p["trackFx"];
        if (!fx.isArray() || fx.size() != size_t(Tracks)) return fail(error, "The project needs effects (or none) for 16 tracks.");
        for (int t = 0; t < Tracks; t++) {
            const Json& slots = fx[size_t(t)];
            if (!slots.isArray() || slots.size() != size_t(TrackFxSlots)) return fail(error, "Each track needs two effect slots.");
            for (int k = 0; k < TrackFxSlots; k++) {
                const Json& e = slots[size_t(k)];
                const int type = e.isArray() && e.size() == 4 && e[0].isString() ? trackFxFromKey(e[0].string) : -1;
                if (type < 0) return fail(error, "A track effect has an unknown type.");
                for (int n = 0; n < 3; n++) if (!e[size_t(n + 1)].isInt(0, trackFxMax(type, n))) return fail(error, "A track effect setting is out of range.");
                r.trackFx[size_t(t)][size_t(k)] = {type, e[1].toInt(), e[2].toInt(), e[3].toInt()};
            }
        }
    }
    r.patternMotions.assign(r.patterns.size(), [] { std::array<int, Tracks> a{}; a.fill(-1); return a; }());
    if (version >= 24) {   // motions: the ones in use, by slot; then each pattern's track settings
        const Json& list = p["motions"];
        if (!list.isArray()) return fail(error, "The project's motions are missing.");
        for (const Json& m : list.array) {
            if (!m.isObject() || !m["slot"].isInt(0, Motions - 1)) return fail(error, "A motion has no slot.");
            const int slot = m["slot"].toInt();
            const std::string where = "Motion M" + std::to_string(slot + 1);
            Motion& mo = r.motions[size_t(slot)];
            if (mo.used) return fail(error, where + " is there twice.");
            const int engine = m["engine"].isString() ? motionEngineFromKey(m["engine"].string) : -2;
            if (engine == -2 || (engine < 0 && engine != MotionSamples)) return fail(error, where + " is for an unknown instrument.");
            if (!m["name"].isString() || !validName(m["name"].string)) return fail(error, where + "'s name is too long or has odd characters.");
            if (!m["length"].isInt(1, MotionSteps)) return fail(error, where + "'s length is out of range.");
            mo.used = true; mo.engine = engine; mo.length = m["length"].toInt();
            r.motionNames[size_t(slot)] = m["name"].string;
            const Json& lanes = m["lanes"];
            if (!lanes.isArray() || lanes.size() != size_t(MotionLanes)) return fail(error, where + " needs four lanes.");
            for (int l = 0; l < MotionLanes; l++) {
                const Json& lane = lanes[size_t(l)];
                MotionLane& ml = mo.lanes[size_t(l)];
                if (!lane.isObject() || !lane["target"].isString()) return fail(error, where + " has a damaged lane.");
                if (lane["target"].string.empty()) continue;   // unused
                ml.target = motionTargetFromKey(engine, lane["target"].string);
                if (ml.target < 0) return fail(error, where + " moves a control its instrument doesn't have.");
                ml.glide = lane["glide"].isInt(0, 1) && lane["glide"].toInt() == 1;
                const Json& values = lane["values"];
                if (!values.isArray() || values.size() > size_t(MotionSteps)) return fail(error, where + " has damaged steps.");
                for (size_t s = 0; s < values.size(); s++) {
                    if (values[s].type == Json::Null) continue;
                    if (!values[s].isInt(motionTargetMin(engine, ml.target), motionTargetMax(engine, ml.target))) return fail(error, where + " has a step out of range.");
                    ml.values[s] = values[s].toInt();
                }
            }
        }
        const Json& settings = p["patternMotions"];
        if (!settings.isArray() || settings.size() != r.patterns.size()) return fail(error, "The patterns' motion settings don't match the patterns.");
        for (size_t i = 0; i < settings.size(); i++) {
            if (!settings[i].isArray() || settings[i].size() != size_t(Tracks)) return fail(error, "A pattern needs a motion setting (or none) for 16 tracks.");
            for (int t = 0; t < Tracks; t++) {
                if (!settings[i][size_t(t)].isInt(-1, Motions - 1)) return fail(error, "A track's motion is out of range.");
                const int m = settings[i][size_t(t)].toInt();
                if (m >= 0 && !r.motions[size_t(m)].used) return fail(error, "A track runs a motion that isn't there.");
                r.patternMotions[i][size_t(t)] = m;
            }
        }
    }
    out = std::move(r);
    return true;
}

inline bool readProjectFile(const std::string& path, Project& out, std::string& error) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { error = "The project file could not be opened."; return false; }
    std::stringstream text;
    text << in.rdbuf();
    return parseProject(text.str(), out, error);
}

// Finds a project's samples on this machine. Projects store the Mac's absolute
// paths, so a sample is found at that path if it exists, otherwise by its file
// name: first directly in each search folder (the project's own folder first),
// then anywhere under them. That search stops at the first match and carries on
// from there for the next sample, so a big samples folder (tens of thousands of
// files on an SD card) is read only as far as it needs to be.
class SampleFinder {
    std::vector<std::filesystem::path> folders;
    std::map<std::string, std::filesystem::path> byName;   // every file seen so far
    size_t folderAt = 0;                                    // the search: which folder, and where in it
    bool walking = false;
    std::filesystem::recursive_directory_iterator walk;
    std::string seen(const std::string& a, const std::string& b) const {
        auto it = byName.find(a);
        if (it == byName.end()) it = byName.find(b);
        return it == byName.end() ? std::string() : it->second.string();
    }
    // Reads on through the folders until a file called `a` or `b` turns up.
    bool searchFor(const std::string& a, const std::string& b) {
        namespace fs = std::filesystem;
        std::error_code ec;
        while (folderAt < folders.size()) {
            if (!walking) {
                walk = fs::recursive_directory_iterator(folders[folderAt], fs::directory_options::skip_permission_denied, ec);
                walking = !ec;
                if (!walking) { folderAt++; ec.clear(); continue; }
            }
            if (walk == fs::recursive_directory_iterator()) { walking = false; folderAt++; continue; }
            const fs::path path = walk->path();
            const bool file = walk->is_regular_file(ec);
            walk.increment(ec);
            if (ec) { walking = false; folderAt++; ec.clear(); }
            if (!file) continue;
            const std::string name = path.filename().string();
            byName.emplace(name, path);
            if (name == a || name == b) return true;
        }
        return false;
    }
public:
    void addFolder(const std::string& folder) {
        if (!folder.empty()) folders.emplace_back(folder);
        byName.clear(); folderAt = 0; walking = false;
    }
    std::string find(const std::string& macPath) {
        namespace fs = std::filesystem;
        std::error_code ec;
        if (fs::is_regular_file(macPath, ec)) return macPath;
        // An exported project's paths are relative to its folder ("Samples/Kick.wav").
        if (!macPath.empty() && macPath[0] != '/')
            for (const auto& folder : folders) if (fs::is_regular_file(folder / macPath, ec)) return (folder / macPath).string();
        // The Mac saves POSIX paths, so the file name is the text after the last '/'.
        // A sample converted to WAV for this device keeps its name with a .wav ending.
        const std::string name = macPath.substr(macPath.find_last_of('/') + 1), wav = fs::path(name).stem().string() + ".wav";
        if (name.empty()) return {};
        for (const auto& folder : folders)
            for (const auto& n : {name, wav}) if (fs::is_regular_file(folder / n, ec)) return (folder / n).string();
        std::string found = seen(name, wav);
        if (found.empty() && searchFor(name, wav)) found = seen(name, wav);
        return found;
    }
};

// Trim, fade and chop positions are in 48 kHz frames of the decoded sample. This
// decoder can differ from the Mac's by a frame or two, so pull edits that overrun
// the end back inside it.
inline SampleEdit fitEdit(SampleEdit e, int frames) {
    if (e.end > frames) e.end = frames;
    if (e.start >= (e.end == -1 ? frames : e.end)) e.start = 0;
    constrainChops(e, frames);
    int length = (e.end == -1 ? frames : e.end) - e.start;
    e.fadeIn = std::min(e.fadeIn, std::max(0, length - 1));
    e.fadeOut = std::min(e.fadeOut, std::max(0, length - 1));
    return e;
}

// Builds the 48 instruments' sounds: samples from disk, demo sounds, synths.
// Missing samples are reported in `missing` and left silent rather than failing.
inline bool loadProjectSamples(const Project& p, SampleFinder& finder, std::array<Sample, Instruments>& samples,
                               std::vector<std::string>& missing, std::string& error) {
    for (int i = 0; i < Instruments; i++) {
        const InstrumentSpec& spec = p.instruments[size_t(i)];
        Sample s;
        if (spec.isSynth()) s.synth = true;
        else if (!spec.path.empty()) {
            std::string found = finder.find(spec.path), why;
            if (found.empty() || !loadWav(found, s, why)) {
                std::string name = spec.path.substr(spec.path.find_last_of('/') + 1);
                missing.push_back("Instrument " + std::to_string(i + 1) + ": " + name + (found.empty() ? " (not found)" : " (" + why + ")"));
                s = Sample{};
            }
        } else if (spec.demo >= 0) s = demo(spec.demo);
        s.root = spec.root;
        s.oneShot = spec.oneShot;
        s.sliceKeys = spec.sliceKeys; s.tune = spec.tune; s.fine = spec.fine;
        s.bpm10 = spec.bpm10; s.sync = spec.sync; s.stretch = spec.stretch;
        if (!s.synth && !s.pcm.empty() && spec.edit != SampleEdit{}) {
            Sample processed;
            SampleEdit edit = fitEdit(spec.edit, int(s.pcm.size() / 2));
            if (!prepareSampleEdit(s, edit, processed)) { error = "Instrument " + std::to_string(i + 1) + "'s sample edits don't fit its sample."; return false; }
            s = std::move(processed);
        }
        // Stretched to the project's tempo, or pitch-shifted, if its settings ask (slow: a moment each).
        if (!s.synth && !s.pcm.empty() && !stretchIsCurrent(s, p.bpm)) {
            Sample made;
            if (restretch(s, p.bpm, made)) s = std::move(made);
        }
        samples[size_t(i)] = std::move(s);
    }
    return true;
}

// Loads a project into the engine, as the Mac does on open. Audio must be stopped.
// Playback is left stopped; push Command::Play or Command::PlaySong to start.
inline void applyProject(Engine& e, const Project& p, std::array<Sample, Instruments>&& samples) {
    e.push({Command::Stop});
    e.samples = std::move(samples);
    for (int i = 0; i < Instruments; i++) {
        Command c{Command::SynthParameters, i};
        c.patch = p.instruments[size_t(i)].synth;
        e.push(c);
        const auto& fx = p.instruments[size_t(i)].fx;
        e.push({Command::InstrumentEffects, i, fx.filter, fx.cutoff, fx.send});
        e.push({Command::InstrumentLevel, i, fx.level});
        e.push({Command::InstrumentDrive, i, fx.drive, fx.driveType, fx.reverb});
        e.push({Command::InstrumentEQ, i, fx.eqLow, fx.eqMid, fx.eqFreq, fx.eqHigh});
        sendTable(e, i, p.instruments[size_t(i)].table);
    }
    for (int t = 0; t < Tracks; t++)
        for (int k = 0; k < TrackFxSlots; k++) { const TrackFxSlot& f = p.trackFx[size_t(t)][size_t(k)]; e.push({Command::TrackEffect, t, k, f.type, f.a, f.b, f.c}); }
    for (int t = 0; t < Tracks; t++) {
        const auto& m = p.mixer[size_t(t)];
        e.push({Command::TrackMixer, t, m.level, m.pan, int(m.mute), int(m.solo)});
    }
    e.push({Command::DelayEffects, p.delay.division, p.delay.feedback, p.delay.mix});
    e.push({Command::ReverbEffects, p.reverb.size, p.reverb.tone, p.reverb.mix});
    e.installPatterns(p.patterns, p.patternLengths);
    e.installMotions(p.motions, p.patternMotions);
    for (int i = 0; i < int(p.song.size()); i++) e.push({Command::SongEntry, i, p.song[size_t(i)]});
    e.push({Command::SongLength, int(p.song.size())});
    e.push({Command::Swing, p.swing});
    e.push({Command::Tempo, p.bpm});
    e.push({Command::Volume, p.volume});
}

} // namespace tracker
