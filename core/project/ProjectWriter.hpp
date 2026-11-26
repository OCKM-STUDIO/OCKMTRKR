#pragma once
// Writes a Project as a .trkr file (version 16), the same keys and shapes the Mac writes,
// so the Mac opens what the handheld saves and the handheld reads it back unchanged.
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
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
    o << "{\n \"version\": 16,\n \"bpm\": " << p.bpm << ",\n \"volume\": " << p.volume << ",\n \"swing\": " << p.swing << ",\n";
    o << " \"delay\": {\"division\": " << p.delay.division << ", \"feedback\": " << p.delay.feedback << ", \"mix\": " << p.delay.mix << "},\n";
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
    o << "],\n \"instruments\": [\n";
    for (int i = 0; i < Instruments; i++) {
        const InstrumentSpec& s = p.instruments[size_t(i)];
        const SynthPatch& y = s.synth;
        const SampleEdit& e = s.edit;
        o << "  {\"type\": " << quoted(s.type) << ", \"path\": " << quoted(s.path) << ", \"root\": " << s.root << ", \"oneShot\": " << (s.oneShot ? 1 : 0)
          << ", \"demo\": " << s.demo << ", \"filter\": " << s.fx.filter << ", \"cutoff\": " << s.fx.cutoff << ", \"send\": " << s.fx.send << ", \"level\": " << s.fx.level
          << ", \"keys\": " << quoted(s.sliceKeys ? "slices" : "pitch") << ", \"tune\": " << s.tune << ", \"fine\": " << s.fine
          << ", \"bpm\": " << number(s.bpm10 / 10.0) << ", \"sync\": " << (s.sync ? 1 : 0) << ", \"stretch\": " << (s.stretch ? 1 : 0)
          << ",\n   \"synth\": {\"engine\": " << quoted(y.engine == PlaitsEngine ? "plaits" : y.engine == RingsEngine ? "rings" : "braids") << ", \"model\": " << y.model
          << ", \"timbre\": " << y.timbre << ", \"colour\": " << y.colour << ", \"harmonics\": " << y.harmonics << ", \"position\": " << y.position
          << ", \"attack\": " << y.attack << ", \"decay\": " << y.decay << ", \"sustain\": " << y.sustain << ", \"release\": " << y.release << "}"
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
    o << " ]\n}\n";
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

} // namespace tracker
