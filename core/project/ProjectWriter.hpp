#pragma once
// Writes a Project as a .trkr file (version 25), the same keys and shapes the Mac writes,
// so the Mac opens what the handheld saves and the handheld reads it back unchanged.
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <map>
#include <vector>
#include <sstream>
#include <string>
#include "project/Project.hpp"

namespace tracker {

namespace project_writer {
inline std::string quoted(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); out += b; }
        else out += char(c);
    }
    return out + "\"";
}
inline std::string number(double v) {
    if (v == std::floor(v) && std::fabs(v) < 1e9) return std::to_string(long(v));
    char b[32]; snprintf(b, sizeof b, "%.6g", v); return b;
}
}

inline std::string writeProject(const Project& p) {
    using namespace project_writer;
    std::ostringstream o;
    o << "{\n \"version\": 25,\n \"bpm\": " << p.bpm << ",\n \"volume\": " << p.volume << ",\n \"swing\": " << p.swing << ",\n \"newPatternLength\": " << p.newPatternLength << ",\n";
    o << " \"delay\": {\"division\": " << p.delay.division << ", \"feedback\": " << p.delay.feedback << ", \"mix\": " << p.delay.mix << "},\n";
    o << " \"reverb\": {\"size\": " << p.reverb.size << ", \"tone\": " << p.reverb.tone << ", \"mix\": " << p.reverb.mix << "},\n";
    o << " \"mixer\": [";
    for (int t = 0; t < Tracks; t++) {
        const TrackMix& m = p.mixer[size_t(t)];
        o << (t ? ", " : "") << "{\"level\": " << m.level << ", \"pan\": " << m.pan << ", \"mute\": " << (m.mute ? 1 : 0) << ", \"solo\": " << (m.solo ? 1 : 0) << "}";
    }
    o << "],\n \"columns\": [";
    for (int t = 0; t < Tracks; t++) o << (t ? ", " : "") << p.columns[size_t(t)];
    o << "],\n \"song\": [";
    for (size_t i = 0; i < p.song.size(); i++) o << (i ? ", " : "") << p.song[i];
    o << "],\n \"patternLengths\": [";
    for (size_t i = 0; i < p.patternLengths.size(); i++) o << (i ? ", " : "") << p.patternLengths[i];
    o << "],\n \"patternNames\": [";
    for (size_t i = 0; i < p.patterns.size(); i++) o << (i ? ", " : "") << quoted(i < p.patternNames.size() ? p.patternNames[i] : std::string());
    o << "],\n \"trackNames\": [";
    for (int t = 0; t < Tracks; t++) o << (t ? ", " : "") << quoted(p.trackNames[size_t(t)]);
    o << "],\n \"trackFx\": [";
    for (int t = 0; t < Tracks; t++) {
        o << (t ? ", " : "") << "[";
        for (int k = 0; k < TrackFxSlots; k++) {
            const TrackFxSlot& f = p.trackFx[size_t(t)][size_t(k)];
            o << (k ? ", " : "") << "[" << quoted(trackFxKey(f.type)) << ", " << f.a << ", " << f.b << ", " << f.c << "]";
        }
        o << "]";
    }
    o << "],\n \"instruments\": [\n";
    for (int i = 0; i < Instruments; i++) {
        const InstrumentSpec& s = p.instruments[size_t(i)];
        const SynthPatch& y = s.synth;
        const SampleEdit& e = s.edit;
        o << "  {\"type\": " << quoted(s.type) << ", \"path\": " << quoted(s.path) << ", \"root\": " << s.root << ", \"oneShot\": " << (s.oneShot ? 1 : 0)
          << ", \"demo\": " << s.demo << ", \"filter\": " << s.fx.filter << ", \"cutoff\": " << s.fx.cutoff << ", \"send\": " << s.fx.send << ", \"level\": " << s.fx.level
          << ", \"keys\": " << quoted(s.sliceKeys ? "slices" : "pitch") << ", \"tune\": " << s.tune << ", \"fine\": " << s.fine
          << ", \"bpm\": " << number(s.bpm10 / 10.0) << ", \"sync\": " << (s.sync ? 1 : 0) << ", \"stretch\": " << (s.stretch ? 1 : 0)
          << ", \"drive\": " << s.fx.drive << ", \"driveType\": " << quoted(driveTypeKey(s.fx.driveType)) << ", \"reverb\": " << s.fx.reverb
          << ", \"eqLow\": " << s.fx.eqLow << ", \"eqMid\": " << s.fx.eqMid << ", \"eqFreq\": " << s.fx.eqFreq << ", \"eqHigh\": " << s.fx.eqHigh
          << ",\n   \"synth\": {\"engine\": " << quoted(synthTypeKey(y.engine)) << ", \"model\": " << y.model
          << ", \"timbre\": " << y.timbre << ", \"colour\": " << y.colour << ", \"harmonics\": " << y.harmonics << ", \"position\": " << y.position
          << ", \"attack\": " << y.attack << ", \"decay\": " << y.decay << ", \"sustain\": " << y.sustain << ", \"release\": " << y.release;
        if (usesControls(y.engine)) {
            o << ", \"controls\": {";
            for (int k = 0; k < engineControlCount(y.engine); k++) o << (k ? ", " : "") << quoted(engineControls(y.engine)[k].id) << ": " << y.controls[size_t(k)];
            o << "}";
        }
        o << "}"
          << ",\n   \"table\": {\"on\": " << (s.table.on ? 1 : 0) << ", \"speed\": " << s.table.speed << ", \"length\": " << s.table.length << ", \"loop\": " << s.table.loop << ", \"rows\": [";
        for (int r = 0; r < TableRows; r++) {
            const TableRow& t = s.table.rows[size_t(r)];
            o << (r ? ", " : "") << "[" << t.transpose << ", " << t.volume << ", " << t.fx1 << ", " << t.value1 << ", " << t.fx2 << ", " << t.value2 << "]";
        }
        o << "]}"
          << ",\n   \"sampleEdit\": {\"start\": " << e.start << ", \"end\": " << e.end << ", \"fadeIn\": " << e.fadeIn << ", \"fadeOut\": " << e.fadeOut
          << ", \"reverse\": " << (e.reverse ? 1 : 0) << ", \"normalize\": " << (e.normalize ? 1 : 0) << ", \"chops\": [";
        for (size_t c = 0; c < e.chops.size(); c++) o << (c ? ", " : "") << e.chops[c];
        o << "]}}" << (i + 1 < Instruments ? "," : "") << "\n";
    }
    o << " ],\n \"patterns\": [\n";
    for (size_t pi = 0; pi < p.patterns.size(); pi++) {
        o << "  [\n";
        for (int r = 0; r < Rows; r++) {
            o << "   [";
            for (int t = 0; t < Tracks; t++) {
                o << (t ? ", " : "") << "[";
                for (int c = 0; c < NoteColumns; c++) {
                    const Cell& x = p.patterns[pi][size_t(r)][size_t(t)][size_t(c)];
                    o << (c ? ", " : "") << "[" << x.note << ", " << x.velocity << ", " << x.instrument << ", " << x.effect << ", " << x.value << "]";
                }
                o << "]";
            }
            o << "]" << (r + 1 < Rows ? "," : "") << "\n";
        }
        o << "  ]" << (pi + 1 < p.patterns.size() ? "," : "") << "\n";
    }
    o << " ],\n \"motions\": [";
    bool first = true;
    for (int m = 0; m < Motions; m++) {
        const Motion& mo = p.motions[size_t(m)];
        if (!mo.used) continue;
        o << (first ? "\n" : ",\n") << "  {\"slot\": " << m << ", \"name\": " << quoted(p.motionNames[size_t(m)]) << ", \"engine\": " << quoted(motionEngineKey(mo.engine))
          << ", \"length\": " << mo.length << ", \"lanes\": [";
        first = false;
        for (int l = 0; l < MotionLanes; l++) {
            const MotionLane& lane = mo.lanes[size_t(l)];
            o << (l ? ", " : "") << "{\"target\": " << quoted(lane.target >= 0 ? motionTargetKey(mo.engine, lane.target) : "") << ", \"glide\": " << (lane.glide ? 1 : 0) << ", \"values\": [";
            for (int s = 0; s < mo.length; s++) {
                const int v = lane.values[size_t(s)];
                o << (s ? ", " : "");
                if (v == MotionBlank) o << "null"; else o << v;
            }
            o << "]}";
        }
        o << "]}";
    }
    o << (first ? "" : "\n ") << "],\n \"patternMotions\": [";
    for (size_t pi = 0; pi < p.patterns.size(); pi++) {
        o << (pi ? ", " : "") << "[";
        for (int t = 0; t < Tracks; t++) o << (t ? ", " : "") << (pi < p.patternMotions.size() ? p.patternMotions[pi][size_t(t)] : -1);
        o << "]";
    }
    o << "]\n}\n";
    return o.str();
}

// Writes the file safely: to a temporary file beside it, then renamed over the old one, so a
// flat battery mid-save never leaves a half-written project.
inline bool writeProjectFile(const std::string& path, const Project& p, std::string& error) {
    namespace fs = std::filesystem;
    const std::string temp = path + ".saving";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) { error = "Can't write " + path; return false; }
        out << writeProject(p);
        out.flush();
        if (!out) { error = "Couldn't finish writing " + path; return false; }
    }
    std::error_code ec;
    fs::rename(temp, path, ec);
    if (ec) { error = "Couldn't save " + path + ": " + ec.message(); fs::remove(temp, ec); return false; }
    return true;
}

// Export with samples: the project and a copy of every sample it uses, in one folder that can
// be copied to another machine. Writes <folder>/<name>.trkr and <folder>/Samples/, with the
// project's sample paths made relative ("Samples/Kick.wav"); the Mac and the handheld look
// next to the project for them. Two samples with the same file name from different folders
// get " 2", " 3" added. Samples that can't be found are left out and listed in `missing`.
inline bool exportProject(Project p, SampleFinder& finder, const std::string& folder, const std::string& name,
                          std::vector<std::string>& missing, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path samplesDir = fs::path(folder) / "Samples";
    fs::create_directories(samplesDir, ec);
    if (ec) { error = "Can't make " + samplesDir.string() + ": " + ec.message(); return false; }
    std::map<std::string, std::string> copied;   // where a sample was found -> its name in Samples/
    for (int i = 0; i < Instruments; i++) {
        InstrumentSpec& s = p.instruments[size_t(i)];
        if (s.isSynth() || s.path.empty()) continue;
        const std::string found = finder.find(s.path);
        if (found.empty()) { missing.push_back(s.path.substr(s.path.find_last_of('/') + 1)); continue; }
        auto it = copied.find(found);
        if (it == copied.end()) {
            const fs::path f(found);
            std::string file = f.filename().string();
            for (int n = 2; std::any_of(copied.begin(), copied.end(), [&](const auto& c) { return c.second == file; }); n++)
                file = f.stem().string() + " " + std::to_string(n) + f.extension().string();
            fs::copy_file(f, samplesDir / file, fs::copy_options::overwrite_existing, ec);
            if (ec) { error = "Couldn't copy " + f.filename().string() + ": " + ec.message(); return false; }
            it = copied.emplace(found, file).first;
        }
        s.path = "Samples/" + it->second;
    }
    return writeProjectFile((fs::path(folder) / (name + ".trkr")).string(), p, error);
}

} // namespace tracker
