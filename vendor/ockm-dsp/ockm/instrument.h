// ockm/instrument.h - the one shape every OCKM instrument has, so any front end can host any
// instrument without custom glue: named parameters, timed note events, and render.
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 OCKM
//
// A front end (an MPC plugin shell, OCKM GENERATOR's engine) owns the instrument and calls,
// all on the audio thread:
//     prepare(sampleRate, maxBlock)                      once, before anything plays
//     setParam(index, plainValue)                        between blocks, as knobs move
//     process(events, numEvents, out, n)                 every block: ADDS mono audio into out
// Events carry a sample offset inside the block; process() splits rendering at each one,
// so every note lands on its exact sample. Instruments are mono; the host pans them.
// Parameters are found by id (saved in projects, never renamed); values are plain
// (the unit the knob shows: %, st, dB...), never normalised.
#pragma once
#include <cstdint>
#include <cstring>

namespace ockm {

struct Param
{
    const char* id;      // permanent: projects save by this
    const char* name;    // shown on screen
    float min, max, def;
    const char* unit;    // "%", "st", "dB", "" ...
    int choices = 0;     // > 0: a switch with this many positions (min 0, max choices - 1)
    const char* options = "";   // a switch's position names, "|" between: "saw|square"
};

// A page of controls as a screen shows them: a name and up to six parameter ids, in order.
// Synth panels show four per page; a drum slot shows its first page's rows (up to six).
// Parameters on no page are set by the host itself (a drum's type, a sample's file).
struct Page
{
    const char* name;
    const char* ids[6];
};

// A preset: a name and the values it changes from the defaults (by parameter id).
struct PresetValue { const char* id; float value; };
struct Preset
{
    const char* name;
    const PresetValue* values;
    int count;
};

struct Event
{
    enum Type : uint8_t { NoteOn, NoteOff, AllOff };
    int offset = 0;            // sample inside the block
    Type type = NoteOn;
    uint8_t note = 60;         // MIDI note
    float velocity = 0.8f;     // 0..1
    bool accent = false;       // a step accent (velocity is still applied)
    bool slide = false;        // glide from the previous note without retriggering
    int8_t voice = -1;         // a poly instrument: which of its voices plays it (-1: the instrument picks)
    bool tie = false;          // a sequencer's note held into the next (which slides from it): it doesn't let go by itself
};

class Instrument
{
public:
    static constexpr int kMaxParams = 32;
    virtual ~Instrument() = default;

    virtual const char* id() const = 0;            // permanent engine name, e.g. "acid"
    virtual const char* name() const = 0;          // shown on screen
    virtual int numParams() const = 0;
    virtual const Param& param(int i) const = 0;

    // which parts of a groovebox it suits, space separated: "bass lead", "chord", "drum"
    virtual const char* parts() const = 0;
    virtual int numPages() const { return 0; }
    virtual const Page& page(int i) const { static const Page none{"", {}}; (void)i; return none; }
    virtual int numPresets() const { return 0; }
    virtual const Preset& preset(int i) const { static const Preset none{"", nullptr, 0}; (void)i; return none; }

    // Every parameter back to its default, then the preset's values (control thread, between blocks).
    void applyPreset(int i)
    {
        if (i < 0 || i >= numPresets()) return;
        const int keep = findParam("type") >= 0 ? (int)values_[findParam("type")] : -1;   // a drum keeps its type
        resetParams();
        if (keep >= 0) values_[findParam("type")] = (float)keep;
        const Preset& p = preset(i);
        for (int k = 0; k < p.count; ++k) setParam(p.values[k].id, p.values[k].value);
    }

    int findParam(const char* pid) const
    {
        for (int i = 0; i < numParams(); ++i) if (!std::strcmp(param(i).id, pid)) return i;
        return -1;
    }
    float get(int i) const { return values_[i]; }
    void setParam(int i, float plain)
    {
        if (i < 0 || i >= numParams()) return;
        const Param& p = param(i);
        values_[i] = plain < p.min ? p.min : plain > p.max ? p.max : plain;
        dirty_ = true;
    }
    void setParam(const char* pid, float plain) { setParam(findParam(pid), plain); }
    void resetParams() { for (int i = 0; i < numParams(); ++i) values_[i] = param(i).def; dirty_ = true; }

    void prepare(double sampleRate, int maxBlock) { sr_ = (float)sampleRate; maxBlock_ = maxBlock; onPrepare(); dirty_ = true; }

    // Adds n samples of mono audio into out, applying each event at its offset.
    void process(const Event* ev, int numEvents, float* out, int n)
    {
        if (dirty_) { applyParams(); dirty_ = false; }
        int pos = 0;
        for (int e = 0; e < numEvents; ++e)
        {
            const int at = ev[e].offset < pos ? pos : ev[e].offset > n ? n : ev[e].offset;
            if (at > pos) { render(out + pos, at - pos); pos = at; }
            onEvent(ev[e]);
        }
        if (n > pos) render(out + pos, n - pos);
    }

protected:
    virtual void onPrepare() = 0;                     // set up voices for sr_
    virtual void applyParams() = 0;                   // values_ -> the voice's knobs
    virtual void onEvent(const Event& e) = 0;
    virtual void render(float* out, int n) = 0;       // ADD into out

    float sr_ = 48000.0f;
    int maxBlock_ = 48;
    float values_[kMaxParams] = {};
    bool dirty_ = true;
};

} // namespace ockm
