// MIDI out: an instrument whose notes go to a synth over MIDI, and clock, Start and Stop.
#include "engine/Engine.hpp"
#include "synth/BuiltInPresets.hpp"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>
using namespace tracker;

struct Ev { uint64_t frame; int port, a, b, c, size; };
static std::vector<Ev> drain(Engine& e) {
    std::vector<Ev> out; Engine::MidiEvent m;
    while (e.popMidi(m)) out.push_back({m.frame, m.port, m.data[0], m.data[1], m.data[2], m.size});
    return out;
}
static std::vector<Ev> notes(const std::vector<Ev>& all) { std::vector<Ev> n; for (const auto& e : all) if (e.size == 3) n.push_back(e); return n; }
static bool isOn(const Ev& e, int ch, int note) { return (e.a & 0xF0) == 0x90 && (e.a & 15) == ch && e.b == note && e.c > 0; }
static bool isOff(const Ev& e, int ch, int note) { return (e.a & 0xF0) == 0x80 && (e.a & 15) == ch && e.b == note; }

// Instrument 0: MIDI out to `out` (0-based), channel `channel` (1-16).
static std::unique_ptr<Engine> midiEngine(int out, int channel) {
    auto e = std::make_unique<Engine>();
    e->samples[0].synth = true;
    Command c{Command::SynthParameters, 0};
    c.patch = newSynthPatch(MidiEngine);
    c.patch.controls[0] = out; c.patch.controls[1] = channel;
    e->push(c);
    e->push({Command::Tempo, 120});
    e->push({Command::PatternLength, 0, 16});
    return e;
}
static void step(Engine& e, int row, int note, int effect = NoEffect, int value = 0, int track = 0, int velocity = 100) {
    Command c{Command::Edit, row, track, note, velocity, note >= 0 ? 0 : -1, effect, value}; c.pattern = 0; c.column = 0; e.push(c);
}
static void render(Engine& e, int frames) { std::vector<float> b(size_t(frames) * 2); e.render(b.data(), unsigned(frames)); }
constexpr int Step = 6000;   // frames a step at 120 BPM

int main() {
    // The engine and its pieces know MIDI out.
    assert(synthEngineOf("midi") == MidiEngine && usesControls(MidiEngine) && engineControlCount(MidiEngine) == 2);
    assert(builtInPresetCount(MidiEngine) == 8 && builtInPresets(MidiEngine)[4].patch.controls[0] == 1);

    {   // Notes go out at their steps on the instrument's channel; a new note lets the last go first; OFF lets go.
        auto e = midiEngine(1, 3);
        step(*e, 0, 60); step(*e, 4, 62); step(*e, 8, -2);
        e->push({Command::Play, 0, 0});
        std::vector<float> b(size_t(Step) * 10 * 2); e->render(b.data(), unsigned(Step * 10));
        for (float s : b) assert(s == 0);   // no sound of its own
        auto n = notes(drain(*e));
        assert(n.size() == 4);
        assert(isOn(n[0], 2, 60) && n[0].c == 100 && n[0].frame == 0 && n[0].port == 1);
        assert(isOff(n[1], 2, 60) && n[1].frame == uint64_t(4 * Step));
        assert(isOn(n[2], 2, 62) && n[2].frame == uint64_t(4 * Step));
        assert(isOff(n[3], 2, 62) && n[3].frame == uint64_t(8 * Step));
        printf("PASS: MIDI notes at their steps, on the channel and out chosen, no sound\n");
    }
    {   // The same note twice: its end goes before the new note, so the synth isn't left silent.
        auto e = midiEngine(0, 1);
        step(*e, 0, 48); step(*e, 1, 48, NoEffect, 0, 0, 64);
        e->push({Command::Play, 0, 0});
        render(*e, Step * 2);
        auto n = notes(drain(*e));
        assert(n.size() == 3 && isOn(n[0], 0, 48) && isOff(n[1], 0, 48) && isOn(n[2], 0, 48) && n[2].c == 64);
        printf("PASS: a repeated note ends before it starts again\n");
    }
    {   // A chord (Q) is a note each; K moves the note; Stop lets every note go.
        auto e = midiEngine(0, 1);
        step(*e, 0, 60, Chord, 0);   // major
        step(*e, 1, 60, Pitch, PitchCentre + 12, 1);
        e->push({Command::Play, 0, 0});
        render(*e, Step * 2);
        auto n = notes(drain(*e));
        assert(n.size() == 4 && isOn(n[0], 0, 60) && isOn(n[1], 0, 64) && isOn(n[2], 0, 67) && isOn(n[3], 0, 72));
        e->push({Command::Stop});
        render(*e, 64);
        n = notes(drain(*e));
        int offs = 0; for (const auto& ev : n) offs += (ev.a & 0xF0) == 0x80;
        assert(offs == 4 && n.size() == 4);
        printf("PASS: chords, K and Stop\n");
    }
    {   // A muted track sends nothing, and muting a held note lets it go.
        auto e = midiEngine(0, 1);
        step(*e, 0, 60); step(*e, 0, 64, NoEffect, 0, 1);
        e->push({Command::TrackMixer, 1, 100, 50, 1, 0});
        e->push({Command::Play, 0, 0});
        render(*e, Step);
        auto n = notes(drain(*e));
        assert(n.size() == 1 && isOn(n[0], 0, 60));
        e->push({Command::TrackMixer, 0, 100, 50, 1, 0});
        render(*e, 64);
        n = notes(drain(*e));
        assert(n.size() == 1 && isOff(n[0], 0, 60));
        printf("PASS: mute\n");
    }
    {   // A shape arps the note: each new pitch a new note, its last let go first.
        auto e = midiEngine(0, 1);
        int arp = -1;
        for (size_t i = 0; i < shapePresets().size(); i++) { int moves = 0; const auto& t = shapePresets()[i].table; for (int r = 0; r < t.length; r++) moves += t.rows[size_t(r)].transpose != 0; if (moves >= 2 && arp < 0) arp = int(i); }
        assert(arp >= 0);
        step(*e, 0, 60, ShapeFx, arp + 1);
        e->push({Command::Play, 0, 0});
        render(*e, Step * 4);
        auto n = notes(drain(*e));
        int ons = 0, sounding = 0, most = 0, pitches = 0, last = -1;
        for (const auto& ev : n) {
            if ((ev.a & 0xF0) == 0x90) { ons++; sounding++; if (ev.b != last) pitches++; last = ev.b; }
            else sounding--;
            most = std::max(most, sounding);
        }
        assert(ons >= 3 && pitches >= 2 && most == 1);
        printf("PASS: a shape arps a MIDI note (%d notes from one step, %s)\n", ons, shapePresets()[size_t(arp)].name);
    }
    {   // Clock: 24 a beat to the chosen outputs, running while stopped too; Start with the
        // first tick as playback starts, Stop as it stops. Notes after the Start in the same frame.
        auto e = midiEngine(0, 1);
        e->push({Command::MidiClock, 0b10});
        render(*e, 1000 * 3);
        auto all = drain(*e);
        assert(all.size() == 3);
        for (const auto& ev : all) assert(ev.size == 1 && ev.a == 0xF8 && ev.port == 1);
        step(*e, 0, 60);
        e->push({Command::Play, 0, 0});
        render(*e, 48000);   // a second: two beats, 48 ticks
        all = drain(*e);
        const uint64_t start = 3000;
        assert(all[0].a == 0xFA && all[0].frame == start && all[0].port == 1);
        assert(all[1].a == 0xF8 && all[1].frame == start);
        int ticks = 0; for (const auto& ev : all) if (ev.a == 0xF8) { assert((ev.frame - start) % 1000 == 0); ticks++; }
        assert(ticks == 48);
        e->push({Command::Stop});
        render(*e, 10);
        all = drain(*e);
        bool stopped = false; for (const auto& ev : all) stopped |= ev.a == 0xFC;
        assert(stopped);
        e->push({Command::MidiClock, 0});
        render(*e, 5000);
        assert(drain(*e).empty());
        printf("PASS: clock, Start and Stop\n");
    }
    {   // framesDone tracks the frames rendered, which events are stamped against.
        auto e = midiEngine(0, 1);
        render(*e, 256); render(*e, 256);
        assert(e->framesDone.load() == 512);
        printf("PASS: frames counted\n");
    }
    return 0;
}
