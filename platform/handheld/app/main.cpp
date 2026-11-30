// ockm-trkr: OCKM TRKR on the handheld. 640x480, buttons only.
//
//   ockm-trkr [--budget rg40xxv] [--layout nintendo|xbox] [--zoom N] [--samples DIR] [project.trkr | folder]
//
// So far: the screen framework, the Pattern screen, and the Instrument screen
// with its sample browser. Song, Synth, Sample editor, Mixer and Project
// screens are placeholders. Button map: docs/dev/HANDHELD_PLAN.md and the
// approved design canvas. Saving comes later.

#include <SDL.h>
#include <algorithm>
#include <ctime>
#include <sys/stat.h>
#include <atomic>
#include <cmath>
#include <chrono>
#include <csignal>
#include <cstring>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Draw.hpp"
#include "Input.hpp"
#include "MidiOut.hpp"
#include "Power.hpp"
#include "edit/PatternEdit.hpp"
#include "synth/BuiltInPresets.hpp"
#include "engine/Stretch.hpp"
#include "engine/PitchDetect.hpp"
#include "engine/Loudness.hpp"
#include "project/ProjectWriter.hpp"
#include "synth/PlaitsModelInfo.hpp"
#include "synth/RingsModelInfo.hpp"

using namespace tracker;
using namespace ui;
namespace fs = std::filesystem;

namespace {

std::atomic<bool> stopRequested{false};
void onSignal(int) { stopRequested = true; }

// Only the font's characters: '·' becomes its dot, other non-ASCII becomes '?'.
std::string plain(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { out += char(c); continue; }
        if (c == 0xC2 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0xB7) { out += '\x06'; i++; continue; }
        if (c == 0xE2 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x80) { out += '-'; i += 2; continue; }
        while (i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) i++;
        out += '?';
    }
    return out;
}

std::string fit(std::string s, size_t width) {
    s = plain(s);
    if (s.size() > width) s = s.substr(0, width ? width - 1 : 0) + ".";
    return s + std::string(width > s.size() ? width - s.size() : 0, ' ');
}

std::string two(int v) { char b[8]; snprintf(b, sizeof b, "%02d", v); return b; }
std::string three(int v) { char b[8]; snprintf(b, sizeof b, "%03d", v); return b; }

// An EQ band's gain: "0 dB", "+6 dB", "-3 dB".
std::string gainText(int dB) { return dB ? (dB > 0 ? "+" : "") + std::to_string(dB) + " dB" : "0 dB"; }

// K's value as semitones: +07, -12, 00.
std::string signedTwo(int v) {
    char b[8];
    if (v == 0) snprintf(b, sizeof b, " 00"); else snprintf(b, sizeof b, "%+03d", v);
    return b;
}

std::string noteName(int n) {
    if (n == -1) return "---";
    if (n == -2) return "OFF";
    static const char* names[] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
    return std::string(names[n % 12]) + std::to_string(n / 12 - 1).substr(0, 1);
}

// A chord shape in the FX value's three characters: MAJ, MI7, 5+8.
// The acid effect's three: accent, slide, both.
std::string acidTag(int value) { return value == AcidAccent ? "ACC" : value == AcidSlide ? "SLD" : "BTH"; }
std::string chordTag(int value) {
    std::string t = ChordShapes[std::clamp(value, 0, ChordCount - 1)].tag;
    return t + std::string(3 - t.size(), ' ');
}

const char* effectName(int e) {
    static const char* names[] = {"NO EFFECT", "PAN", "SAMPLE OFFSET", "CHANCE", "LOW-PASS CUTOFF", "HIGH-PASS CUTOFF", "DELAY SEND", "TIMBRE", "COLOUR / MORPH", "PITCH", "REVERB SEND", "CHORD", "ACID: ACCENT / SLIDE", "MOTION", "SHAPE"};
    return e >= 0 && e <= LastEffect ? names[e] : "?";
}

// The synth engines: Braids 0, Plaits 1, Rings 2, BSS 3, 03 4, FM Kit 5, the keys 6 to 10, OCKM Mono 11.
int engineOf(const std::string& type) { return std::max(0, synthEngineOf(type)); }
const char* engineType(int engine) { return synthTypeKey(engine); }
const char* engineTitle(int engine) { return synthEngineName(engine); }
int modelCount(int engine) { return engine == PlaitsEngine ? PlaitsModels : engine == RingsEngine ? RingsModels : usesControls(engine) ? 1 : SynthModels; }
const char* modelName(int engine, int model) {
    if (engine == BssEngine) return "Soft bass";
    if (engine == AcidEngine) return "Acid bass";
    if (engine == FmKitEngine) return "FM drums";
    if (isKeysEngine(engine)) return "Keys";
    if (engine == MonoEngine) return "Basses and leads";
    if (engine == MidiEngine) return "To a synth";
    model = std::clamp(model, 0, modelCount(engine) - 1);
    return engine == PlaitsEngine ? plaitsModelNames[model] : engine == RingsEngine ? ringsModelNames[model] : synthModelNames[model];
}
std::string upper(std::string s) { for (auto& c : s) c = char(toupper(static_cast<unsigned char>(c))); return s; }

// The tabs are Song, Pattern, Instrument, Mixer, Project and Live. The sound editor (sample or
// synth) and the table are opened from the Instrument screen and belong to its tab.
enum Screen { ScrSong, ScrPattern, ScrInstrument, ScrSound, ScrMixer, ScrProject, ScrJam, ScrTable, ScrCopy, ScrMotion };
constexpr Screen TabOrder[] = {ScrProject, ScrPattern, ScrInstrument, ScrMixer, ScrJam, ScrSong};   // the project, a pattern, the sounds, the mix, the jam, and last the song (the most formal)
constexpr int Tabs = 6;
inline Screen tabOf(Screen s) { return s == ScrSound || s == ScrTable || s == ScrMotion ? ScrInstrument : s == ScrCopy ? ScrSong : s; }

struct Audio {
    Engine* engine = nullptr;
    std::atomic<float> worst{0};
    // A sample preview from the browser, mixed after the engine. Changed only
    // with the audio device locked.
    std::vector<float> preview;
    size_t previewPos = 0;
    float previewLevel = 1;   // the level the previewed sample would be matched to
    // The sample editor's playback: the instrument's original audio, read in place from
    // playFrame up to playEnd. playFrame is the playhead (-1 when stopped). playSource and
    // playEnd change only with the device locked; playFrame is read by the screen.
    std::shared_ptr<const std::vector<float>> playSource;
    int playEnd = 0;
    float playLevel = 1;   // the instrument's LEVEL
    std::atomic<int> playFrame{-1};
    MidiOut* midi = nullptr;   // told when each buffer is rendered, to time the MIDI it makes
    std::atomic<bool> extraSounding{false};   // a preview or the sample editor playing, past the engine
};

void audioCallback(void* user, Uint8* stream, int bytes) {
    auto* a = static_cast<Audio*>(user);
    Uint64 start = SDL_GetPerformanceCounter();
    unsigned frames = unsigned(bytes / int(sizeof(float) * 2));
    float* out = reinterpret_cast<float*>(stream);
    if (a->midi) a->midi->stampBuffer(a->engine->framesDone.load(std::memory_order_acquire));
    a->engine->render(out, frames);
    // Previews play at the level a note will: through the master volume, at the default velocity (100).
    const float gain = a->engine->masterVolume() * (100.f / 127.f);
    for (unsigned i = 0; i < frames && a->previewPos + 1 < a->preview.size(); i++, a->previewPos += 2) {
        out[i * 2] = std::tanh(out[i * 2] + gain * a->previewLevel * a->preview[a->previewPos]);
        out[i * 2 + 1] = std::tanh(out[i * 2 + 1] + gain * a->previewLevel * a->preview[a->previewPos + 1]);
    }
    int pf = a->playFrame.load(std::memory_order_relaxed);
    if (pf >= 0 && a->playSource) {
        const std::vector<float>& src = *a->playSource;
        const int end = std::min(a->playEnd, int(src.size() / 2));
        for (unsigned i = 0; i < frames && pf < end; i++, pf++) {
            out[i * 2] = std::tanh(out[i * 2] + gain * a->playLevel * src[size_t(pf) * 2]);
            out[i * 2 + 1] = std::tanh(out[i * 2 + 1] + gain * a->playLevel * src[size_t(pf) * 2 + 1]);
        }
        a->playFrame.store(pf >= end ? -1 : pf, std::memory_order_relaxed);
    }
    a->extraSounding.store(a->previewPos + 1 < a->preview.size() || a->playFrame.load(std::memory_order_relaxed) >= 0, std::memory_order_relaxed);
    double spent = double(SDL_GetPerformanceCounter() - start) / double(SDL_GetPerformanceFrequency());
    float load = float(spent / (frames / Rate)), seen = a->worst.load();
    while (load > seen && !a->worst.compare_exchange_weak(seen, load)) {}
    a->engine->reportLoad(load);   // a late buffer lowers the voice budget for a while
}

struct Hint { const char* key; const char* text; };

// The app's settings sit beside it, one folder up from the projects.
inline std::string settingsPathFor(const std::string& projectsDir) {
    return projectsDir.empty() ? std::string() : (fs::path(projectsDir).parent_path() / "settings.txt").string();
}
// The colour scheme in the settings file (0, AMBER, if there's none).
// The audio buffer in frames: 512 unless the settings say 256. A bigger buffer rides out the
// moments the handheld holds TRKR's audio up (3-4 ms), at about 5 ms more delay.
inline int readBufferSetting(const std::string& file) {
    std::ifstream in(file);
    for (std::string line; std::getline(in, line);) if (line == "buffer=256") return 256;
    return 512;
}
inline int readSchemeSetting(const std::string& file) {
    std::ifstream in(file);
    for (std::string line; std::getline(in, line);)
        if (line.rfind("colours=", 0) == 0)
            for (int i = 0; i < SchemeCount; i++) if (line.substr(8) == Schemes[i].name) return i;
    return 0;
}

class App {
public:
    Project project;
    std::string name = "New project";
    std::unique_ptr<Engine> engine;
    std::vector<Lane> lanes;

    Screen screen = ScrPattern;
    int pat = 0, row = 0, lane = 0, field = 0, topRow = 0, firstLane = 0;
    int lastNote = 60, lastInstrument = 0, lastNoteInstrument = -1;
    // How each sample's ROOT was set this session: by hand, detected, or found to have no pitch.
    enum RootFrom { RootByHand, RootDetected, RootUnpitched };
    std::array<RootFrom, Instruments> rootFrom{};
    std::array<bool, Instruments> levelMatched{};   // LEVEL set by matching (shown as MATCHED until changed by hand)   // lastNoteInstrument: whose note lastNote was
    std::array<int, Instruments> lastSlice{};   // per sliced instrument: the slice last written (-1: none)
    bool selecting = false;
    Region sel;
    Block clip;
    bool helpOpen = false, menuOpen = false, quit = false;
    int menuItem = 0;
    std::string message;
    Uint32 messageUntil = 0;
    // Whether a held modifier has been used in a combination, so its release isn't a tap.
    bool selectUsed = false, bUsed = false, aUsed = false, aOpensShape = false;   // held as part of a combination
    bool aOpensPresets = false;   // A went down on PRESET in the Synth editor: letting go opens the list
    SDL_AudioDeviceID device = 0;
    // While playing, the view pages with the playhead until the cursor is used;
    // then it stays with the cursor until Select + A turns following back on.
    bool follow = false;
    Audio* audio = nullptr;
    std::string samplesRoot, projectDir;   // the browser's top folder; the open project's folder

    // Instrument screen
    enum InstField { IType, ISound, ILevel, ITable, IKeys, IRoot, ITune, IFine, IOneShot, IFilter, ICutoff, IDrive, IDriveType, IEqLow, IEqMid, IEqFreq, IEqHigh, ISend, IReverb, IEq, IMotion };
    int inst = 0, instTop = 0, instRow = 0, instFieldTop = 0;
    static constexpr int VisibleFields = 11;
    bool instList = false;   // cursor on the slot list (left) or the settings (right)

    // Synth editor (the Sound screen for a Braids, Plaits or Rings instrument)
    // BSS and 03 controls are SControl + their number; ◀▶ turns their pages.
    enum SynthField { SPreset, SModel, SHarmonics, STimbre, SColour, SPosition, SAttack, SDecay, SSustain, SRelease, SControl = 100, SControlLast = SControl + EngineControlCount };
    int controlPage = 0;
    int synthRow = 0;
    bool synthHeld = false;   // X is held on a synth: its note sounds until X is let go
    int heldTrack = 0, heldNote = 60;
    // The built-in preset each instrument was last set from (-1: none). Shown as
    // "edited" once the sound no longer matches it.
    std::array<int, Instruments> presetOf{};
    bool presetOpen = false;   // the preset list, over the Synth editor
    int presetRow = 0, presetTop = 0, presetBeforeIndex = -1;
    SynthPatch presetBefore;   // put back if the list is left with B
    // Y + A copies a whole instrument, Y + X pastes it into another slot.
    std::optional<InstrumentSpec> copiedSpec;
    Sample copiedSample;
    int copiedPreset = -1;

    // The "what goes here?" menu: A on the instrument list.
    // The synths come in families, so the menu stays short: A on a family lists its engines
    // (straight to the presets when it has only one), B goes back up.
    enum Choice { CEdit, CSample, CSynth, CBass, CDrums, CKeys, CEmpty, CPlaits, CBraids, CRings, CBss, CAcid, CFmKit, CRhodes, COrgan, CPiano, CStab, CHard, CMono, CMidi };
    bool chooserOpen = false;
    bool eqOpen = false; int eqRow = 0;   // the EQ box, from the Instrument screen's EQ row
    // Motion: the list of this instrument's motions (from its MOTION row), and the editor.
    // motionRow -2 is the settings line (NAME, LENGTH), -1 the lanes' controls, then the steps.
    bool motionListOpen = false; int motionListItem = 0, motionDeleteArmed = -1;
    int motionSlot = 0, motionRow = 0, motionCol = 0, motionTop = 0;
    Screen motionReturn = ScrInstrument;
    int chooserItem = 0;
    int chooserFamily = -1;   // the family whose engines are listed, -1 for the top
    // While a sample or preset is being chosen from that menu, B returns to it,
    // and leaving the preset list puts the slot back exactly as it was.
    bool browseFromChooser = false, presetsFromChooser = false;
    InstrumentSpec backupSpec;
    Sample backupSample;
    int backupPreset = -1;

    // Sample editor (the Sound screen for a sample instrument)
    enum SampleRow { RChops, RAuto, RToPattern, RBpm, RSync, RStretch, RTune, RFine, RStart, REnd, RFadeIn, RFadeOut, RReverse, RNormalise, SampleRows };
    int sampleRow = 0, sampleTop = 0, selectedMarker = -1;   // marker: index into the chops; -1 is the start
    int viewStart = 0, viewEnd = 0, editorSlot = -1;
    bool autoTransients = false;
    int autoCount = 8, autoSensitivity = 50;
    std::vector<SampleEdit> undoEdits;
    bool editPending = false;   // a trim, fade, reverse or normalise waiting to be rendered
    Uint32 editChangedAt = 0;
    bool aInSampleEditor = false;   // A went down here: letting go without a direction acts on the row
    int latencyFrames = 256;   // the audio buffer: R1 chops where you heard it, not where the playhead is now

    // Stretching runs on a worker thread. Each change to a sample bumps its version; a finished
    // stretch is used only if the sample hasn't changed since (a newer one is on its way).
    struct Restretch { int slot = 0; uint64_t version = 0; int tempo = 120; Sample settings, made; bool ok = false; };
    std::array<uint64_t, Instruments> sampleVersion{};
    std::array<bool, Instruments> stretching{};
    std::mutex stretchMutex;
    std::condition_variable stretchWake;
    std::deque<std::shared_ptr<Restretch>> stretchQueue, stretchDone;
    bool stretchStop = false;
    std::thread stretchThread;
    int stretchTempo = 0;          // the tempo samples were last made for
    bool tuningPending = false;    // pitch changed: stretch once the buttons rest
    Uint32 tuningChangedAt = 0;

    // Saving. Projects live in projectsDir (the launcher's projects folder). Every few seconds,
    // if anything changed, the project is written to a recovery file there, reopened at launch,
    // so work survives a flat battery. Save writes the project's own file (projectPath); a new
    // project is named "Song 001" and so on until it's renamed.
    std::string projectsDir, projectPath, savedText, autosavedText;
    Uint32 lastAutosave = 0;
    bool unsaved = false, keepRecovery = false;   // keepRecovery: only when given the projects folder
    static constexpr const char* RecoveryName = ".recovery.trkr";
    static constexpr const char* SessionName = ".session";

    // The naming keyboard (QWERTY): A types, B deletes, Y case, L1/R1 move the cursor, X quick
    // words, Start done, Select cancel.
    bool keyboardOpen = false, keyboardUpper = true;
    std::string keyboardText;
    int keyboardCursor = 0, keyRow = 1, keyCol = 0, quickWord = 0;
    static constexpr const char* KeyRows[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL-", "ZXCVBNM_.(", " "};   // the last is the space bar
    static constexpr int MaxProjectName = 32;
    enum KeyboardFor { KProject, KPattern, KTrack, KMotion };
    KeyboardFor keyboardFor = KProject;
    int keyboardIndex = 0;   // the pattern or track being named
    int keyboardLimit() const { return keyboardFor == KProject ? MaxProjectName : tracker::MaxNameLength; }

    // Song screen: the order patterns play in.
    int songRow = 0, songTop = 0;
    bool aOnSong = false;   // A went down on the Song screen: letting go without a direction opens the pattern

    // The PROJECT overview: a strip of settings over the patterns. A goes into a pattern (its
    // name, length and tracks), A again into one of its tracks; B comes back out. X edits.
    enum StripItem { STempo, SSwing, SMaster, SNewLength, StripItems };
    bool onStrip = false;           // the cursor is on the strip, not the list
    bool onTitle = false;           // Pattern: the cursor is up on the track titles (A: the track's page in PROJECT)
    int stripItem = STempo;
    int projLevel = 0;              // 0 the patterns, 1 one pattern, 2 one of its tracks
    int projPattern = 0, projTrack = 0;
    int listRow = 0, listTop = 0;   // the patterns: one past the last is "+ NEW PATTERN"
    int patRow = 0, patTop = 0;     // in a pattern: NAME, LENGTH, then its 16 tracks
    int trackRow = 0;               // in a track: NAME, NOTE COLUMNS, FX 1, FX 2, COPY, CLEAR
    bool aOnList = false;           // A went down on a pattern: letting go without a direction goes into it
    int deleteArmed = -1;           // B+A once on an unused pattern; again deletes it
    bool clearArmed = false;        // A once on CLEAR; again clears the track in this pattern

    // Mixer: strips 0-15 are the tracks, 16 the master. Meters fall back slowly, as meters do.
    int mixStrip = 0;
    std::array<float, Tracks + 3> meterShown{};
    int returnParam = 0;   // on a return strip: 0 level, 1 time or size, 2 feedback or tone

    // Sample browser, opened from the Instrument screen
    struct Entry { std::string name, path; bool dir = false, wav = false; std::string meta; };
    bool browsing = false;
    std::string browseDir;
    std::vector<Entry> entries;
    int browseRow = 0, browseTop = 0;
    std::string previewing;

    static constexpr int VisibleRows = 16, VisibleLanes = 3, LaneW = 16, GridX = 40, GridY = 72;

    explicit App(Project p, std::string projectName, std::unique_ptr<Engine> e)
        : project(std::move(p)), name(std::move(projectName)), engine(std::move(e)) {
        lanes = projectLanes(project); presetOf.fill(-1); lastSlice.fill(-1);
        stretchTempo = project.bpm;
        stretchThread = std::thread([this] {
            for (;;) {
                std::shared_ptr<Restretch> job;
                {
                    std::unique_lock<std::mutex> lock(stretchMutex);
                    stretchWake.wait(lock, [this] { return stretchStop || !stretchQueue.empty(); });
                    if (stretchStop) return;
                    job = stretchQueue.front(); stretchQueue.pop_front();
                }
                job->ok = restretch(job->settings, job->tempo, job->made);
                std::lock_guard<std::mutex> lock(stretchMutex);
                stretchDone.push_back(job);
            }
        });
    }
    ~App() {
        { std::lock_guard<std::mutex> lock(stretchMutex); stretchStop = true; }
        stretchWake.notify_all();
        if (stretchThread.joinable()) stretchThread.join();
    }
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    int length() const { return project.patternLengths[size_t(pat)]; }
    PatternData& pattern() { return project.patterns[size_t(pat)]; }
    Cell& cell() { return cellAt(pattern(), row, lanes[size_t(lane)]); }

    void say(const std::string& s) { message = s; messageUntil = SDL_GetTicks() + 2200; }

    // ---- MIDI out ----
    MidiOut* midi = nullptr;
    int midiClock = 0;   // the outs sent clock, Start and Stop: a bit each (MENU > MIDI clock)
    int midiDelay = 0;   // ms added to (or taken from) when MIDI goes out, to line a synth up with TRKR
    // A MIDI out instrument's out and channel ("OUT 1 CH 3"), and the device there if asked.
    std::string midiTarget(const SynthPatch& p, bool device = true) const {
        const int out = std::clamp(p.controls[0], 0, MidiOuts - 1);
        std::string t = "OUT " + std::to_string(out + 1) + " CH " + std::to_string(p.controls[1]);
        if (!device) return t;
        const std::string there = midi ? midi->name(out) : std::string();
        return t + " \x06 " + (there.empty() ? std::string("unplugged") : there);
    }
    std::string midiClockName() const {
        if (!midiClock) return "OFF";
        if (midiClock == (1 << MidiOuts) - 1) return "ALL";
        std::string t;
        for (int o = 0; o < MidiOuts; o++) if (midiClock >> o & 1) t += (t.empty() ? "" : "+") + std::to_string(o + 1);
        return t.size() == 1 ? "OUT " + t : t;   // OUT 1, or 1+2
    }

    std::string instrumentName(int i) const {
        if (i < 0 || i >= Instruments) return "";
        const InstrumentSpec& s = project.instruments[size_t(i)];
        if (s.isSynth() && isMidiEngine(s.synth.engine)) return "MIDI " + std::to_string(std::clamp(s.synth.controls[0], 0, MidiOuts - 1) + 1) + " \x06 ch " + std::to_string(s.synth.controls[1]);
        if (s.isSynth()) return std::string(engineTitle(s.synth.engine)) + " \x06 " + modelName(s.synth.engine, s.synth.model);
        if (!s.path.empty()) { std::string f = s.path.substr(s.path.find_last_of('/') + 1); return f.substr(0, f.find_last_of('.')); }
        static const char* demos[] = {"Glass (demo)", "Kick (demo)", "Hat (demo)", "Bass (demo)"};
        if (s.demo >= 0 && s.demo < 4) return demos[s.demo];
        return "Empty";
    }

    // ---- slices on keys ----
    bool sliced(int instrument) const {
        if (instrument < 0 || instrument >= Instruments) return false;
        const InstrumentSpec& s = project.instruments[size_t(instrument)];
        return !s.isSynth() && s.sliceKeys;
    }
    int sliceCount(int instrument) const {
        const auto& chops = project.instruments[size_t(instrument)].edit.chops;
        return chops.empty() ? 1 : int(chops.size()) + 1;
    }
    // A note on a sliced instrument as its slice: #01 for C-4.
    // The notes a chord step plays, as names: "C-4 E-4 G-4".
    std::string chordNotes(const Cell& c) const {
        if (c.note < 0) return "(on a note)";
        const ChordShape& shape = ChordShapes[std::clamp(c.value, 0, ChordCount - 1)];
        std::string out;
        for (int i = 0; i < shape.count; i++) if (c.note + shape.notes[i] <= 127) out += (i ? " " : "") + noteName(c.note + shape.notes[i]);
        return out;
    }
    std::string noteText(const Cell& c) const {
        if (c.note >= 0 && sliced(c.instrument)) return "#" + two(c.note - SliceBaseNote + 1);
        return noteName(c.note);
    }
    // The slice to continue from: the nearest one above in this column, else the last written.
    int previousSlice(int instrument) const {
        for (int r = row - 1; r >= 0; r--) {
            const Cell& above = cellAt(project.patterns[size_t(pat)], r, lanes[size_t(lane)]);
            if (above.note >= 0 && above.instrument == instrument) return above.note - SliceBaseNote;
        }
        return lastSlice[size_t(instrument)];
    }
    bool sliceMissing(const Cell& c) const {
        if (c.note < 0 || !sliced(c.instrument)) return false;
        int slice = c.note - SliceBaseNote;
        return slice < 0 || slice >= sliceCount(c.instrument);
    }

    // What A writes on an empty step for the current instrument: the last note, or this
    // instrument's own note if the last note was another instrument's.
    int nextNote() const { return lastInstrument == lastNoteInstrument ? lastNote : hearNote(lastInstrument); }

    // ---- names (project format 20) ----
    const std::string& patternName(int p) const { static const std::string none; return p >= 0 && p < int(project.patternNames.size()) ? project.patternNames[size_t(p)] : none; }
    std::string patternLabel(int p) const { return patternName(p).empty() ? "" : " \x06 " + patternName(p); }   // " · VERSE", or nothing
    std::string trackLabel(int t) const { const std::string& n = project.trackNames[size_t(t)]; return n.empty() ? "" : " \x06 " + n; }

    // ---- editing ----
    void sendCell(int r, int l) { engine->push(editCommand(pat, r, lanes[size_t(l)], cellAt(pattern(), r, lanes[size_t(l)]))); }
    void audition(const Cell& c, int track) {
        if (c.note >= 0 && c.instrument >= 0) engine->push({Command::Audition, track, c.note, 100, c.instrument, c.effect, c.value});   // a chord step plays its chord
    }
    void remember(const Cell& c) {
        if (c.note >= 0 && !sliced(c.instrument)) { lastNote = c.note; lastNoteInstrument = c.instrument; }
        if (c.instrument >= 0) lastInstrument = c.instrument;
        if (c.note >= 0 && sliced(c.instrument)) lastSlice[size_t(c.instrument)] = c.note - SliceBaseNote;
    }
    Field currentField() const { return static_cast<Field>(field); }

    void adjust(int dx, int dy) {
        if (selecting) {
            int semis = dx ? dx : -dy * 12;
            transposeBlock(pattern(), lanes, sel, semis, [&](int r, int l) { sendCell(r, l); });
            return;
        }
        Field f = currentField();
        Cell& c = cell();
        const bool slices = f == Field::Note && c.note >= 0 && sliced(c.instrument);
        int big = f == Field::Note && !slices ? 12 : 10;
        int delta = dx ? dx : -dy * big;
        if (slices) {   // slices step by 1 and 10, within the slices the sample has
            int slice = std::clamp(c.note - SliceBaseNote + delta, 0, sliceCount(c.instrument) - 1);
            if (slice == c.note - SliceBaseNote) return;
            c.note = SliceBaseNote + slice;
            sendCell(row, lane);
            remember(c);
            if (!engine->playing) audition(c, lanes[size_t(lane)].track);
            return;
        }
        if (adjustField(c, f, delta)) {
            sendCell(row, lane);
            remember(c);
            if (!engine->playing && (f == Field::Note || f == Field::Instrument)) audition(c, lanes[size_t(lane)].track);
        }
    }

    void pressA() {
        Cell& c = cell();
        Field f = currentField();
        // On a sliced instrument, A lays down the next slice: #01, #02, #03...
        int note = lastNote;
        const int instrument = c.instrument >= 0 ? c.instrument : lastInstrument;
        if (sliced(instrument)) note = SliceBaseNote + (previousSlice(instrument) + 1) % sliceCount(instrument);
        else if (instrument != lastNoteInstrument) note = hearNote(instrument);   // another instrument's note: start from this one's own
        if ((f == Field::Note || f == Field::Instrument) && insertNote(c, note, lastInstrument)) {
            remember(c);
            sendCell(row, lane);
            if (!engine->playing) audition(c, lanes[size_t(lane)].track);
        }
    }

    void clearAtCursor() {
        if (selecting) {
            clearBlock(pattern(), lanes, sel, [&](int r, int l) { sendCell(r, l); });
            selecting = false;
            say("Block cleared");
            return;
        }
        if (clearField(cell(), currentField())) sendCell(row, lane);
    }

    Region cursorRegion() const { return selecting ? sel : Region{row, row, lane, lane}; }
    void copy(bool cut) {
        Region r = normalised(cursorRegion());
        clip = copyBlock(pattern(), lanes, r);
        int cells = int(clip.rows.size() * clip.rows[0].size());
        if (cut) clearBlock(pattern(), lanes, r, [&](int rr, int l) { sendCell(rr, l); });
        selecting = false;
        row = r.row0; lane = r.lane0;
        say(std::string(cut ? "Cut " : "Copied ") + std::to_string(cells) + (cells == 1 ? " cell" : " cells"));
    }
    void paste() {
        if (clip.empty()) { say("Nothing copied yet"); return; }
        pasteBlock(pattern(), lanes, row, lane, clip, length(), [&](int r, int l) { sendCell(r, l); });
        say("Pasted");
    }

    void move(int dx, int dy) {
        if (dy) row = std::clamp(row + dy, 0, length() - 1);
        if (dx) {
            int pos = lane * 5 + field + dx;
            pos = std::clamp(pos, 0, int(lanes.size()) * 5 - 1);
            lane = pos / 5; field = pos % 5;
        }
    }
    void jumpTrack(int dir) {
        int track = std::clamp(lanes[size_t(lane)].track + dir, 0, Tracks - 1);
        for (size_t l = 0; l < lanes.size(); l++) if (lanes[l].track == track) { lane = int(l); break; }
    }
    void changePattern(int dir) {
        int next = pat + dir;
        if (next < 0) return;
        if (next >= int(project.patterns.size())) {
            if (int(project.patterns.size()) >= MaxPatterns) { say("32 patterns is the most"); return; }
            project.patterns.push_back(PatternData{});
            project.patternLengths.push_back(project.newPatternLength);
            project.patternNames.resize(project.patterns.size());
            engine->push({Command::PatternLength, next, project.newPatternLength});
            noMotions(next);
            say("New pattern " + two(next + 1));
        }
        pat = next;
        row = std::min(row, length() - 1);
        selecting = false;
    }

    // Start: play this pattern; on the playing pattern, stop; on another
    // pattern while playing, cue it to take over at the end of the current one.
    // Select + Start plays the song; B + Start switches now, from the cursor's row.
    void startPressed(bool song, bool now) {
        if (song) { engine->push({Command::PlaySong, 0, 0}); follow = true; say("Song"); return; }
        if (now) { engine->push({Command::Play, row, pat}); follow = false; return; }
        if (!engine->playing) { engine->push({Command::Play, 0, pat}); follow = true; return; }
        // A jam has no cueing (each track plays its own clip): START stops it, from any screen but JAM.
        if (engine->jamActive) { engine->push({Command::Stop}); say("Jam stopped"); return; }
        int playing = engine->playingPattern, cued = engine->cuedPattern;
        if (playing == pat) {
            if (cued >= 0) { engine->push({Command::Cue, 0, -1}); say("Cue cancelled; pattern " + two(pat + 1) + " keeps playing"); }
            else engine->push({Command::Stop});
            return;
        }
        if (cued == pat) { engine->push({Command::Cue, 0, -1}); say("Cue cancelled"); return; }
        engine->push({Command::Cue, 0, pat});
        say("Pattern " + two(pat + 1) + " plays next");
    }

    // ---- instrument screen ----
    InstrumentSpec& spec() { return project.instruments[size_t(inst)]; }
    std::vector<InstField> instFields() const {
        static const std::vector<InstField> effects = {IFilter, ICutoff, IDrive, IDriveType, IEq, ISend, IReverb};
        const InstrumentSpec& here = project.instruments[size_t(inst)];
        if (here.isSynth() && isMidiEngine(here.synth.engine)) return {IType, ISound, ITable};   // no sound here: where it goes, and its shape
        std::vector<InstField> f = project.instruments[size_t(inst)].isSynth() ? std::vector<InstField>{IType, ISound, ILevel, ITable, IMotion}
                                                                                : std::vector<InstField>{IType, ISound, ILevel, ITable, IMotion, IKeys, IRoot, ITune, IFine, IOneShot};
        f.insert(f.end(), effects.begin(), effects.end());
        return f;
    }
    template <class F> void withAudioPaused(F f) {
        if (device) SDL_LockAudioDevice(device);
        f();
        if (device) SDL_UnlockAudioDevice(device);
    }
    void sendEffects(int i) {
        const auto& fx = project.instruments[size_t(i)].fx;
        engine->push({Command::InstrumentEffects, i, fx.filter, fx.cutoff, fx.send});
        engine->push({Command::InstrumentDrive, i, fx.drive, fx.driveType, fx.reverb});
        engine->push({Command::InstrumentEQ, i, fx.eqLow, fx.eqMid, fx.eqFreq, fx.eqHigh});
        sendTable(*engine, i, project.instruments[size_t(i)].table);
    }
    void sendSynth(int i) { Command c{Command::SynthParameters, i}; c.patch = project.instruments[size_t(i)].synth; engine->push(c); }
    int usedSteps(int i) const {
        int n = 0;
        for (const auto& pdata : project.patterns) for (const auto& r : pdata) for (const auto& t : r) for (const auto& c : t) n += c.note >= 0 && c.instrument == i;
        return n;
    }

    // Switch the slot between sample, Braids, Plaits and Rings. A sample slot starts empty.
    void setType(const std::string& type) {
        InstrumentSpec& s = spec();
        if (s.type == type) return;
        s.type = type; s.path.clear(); s.demo = -1; s.oneShot = false; s.root = 60; s.edit = SampleEdit{};
        s.sliceKeys = false; s.tune = 0; s.fine = 0; s.bpm10 = 0; s.sync = false; s.stretch = false;
        s.synth = SynthPatch{};
        presetOf[size_t(inst)] = -1;
        s.synth = newSynthPatch(engineOf(type));
        Sample fresh;
        fresh.synth = type != "sample";
        withAudioPaused([&] { engine->resetVoices(); engine->samples[size_t(inst)] = std::move(fresh); });
        if (type != "sample") sendSynth(inst);
    }

    // B + A on the list: an empty sample slot, keeping its filter and send.
    void emptySlot() {
        InstrumentSpec& s = spec();
        InstrumentFX fx = s.fx;
        InstrumentTable table = s.table;   // effects and the table stay with the slot
        s = InstrumentSpec{};
        s.fx = fx; s.table = table;
        presetOf[size_t(inst)] = -1;
        withAudioPaused([&] { engine->resetVoices(); engine->samples[size_t(inst)] = Sample{}; });
    }

    void editInstrument(InstField f, int dx, int dy) {
        InstrumentSpec& s = spec();
        int step = dx ? dx : -dy;   // +1 / -1 for cycling fields
        switch (f) {
        case IType: {
            static const char* types[] = {"sample", "braids", "plaits", "rings", "bss", "acid", "fmkit", "rhodes", "organ", "piano", "stab", "hard", "mono", "midi"};
            constexpr int n = int(sizeof types / sizeof types[0]);
            int t = 0;
            for (int k = 0; k < n; k++) if (s.type == types[k]) t = k;
            setType(types[(t + step + n) % n]);
            break;
        }
        case ISound:
            if (!s.isSynth()) break;
            {
                int count = modelCount(s.synth.engine);
                s.synth.model = std::clamp(s.synth.model + (dx ? dx : -dy * 10), 0, count - 1);
                sendSynth(inst);
            }
            break;
        case IRoot:
            s.root = std::clamp(s.root + (dx ? dx : -dy * 12), 0, 127);
            rootFrom[size_t(inst)] = RootByHand;
            withAudioPaused([&] { engine->samples[size_t(inst)].root = s.root; });
            break;
        case ILevel:
            s.fx.level = std::clamp(s.fx.level + (dx ? dx : -dy * 6), MinLevel, MaxLevel);
            levelMatched[size_t(inst)] = false;
            engine->push({Command::InstrumentLevel, inst, s.fx.level});
            break;
        case ITable: {   // the row picks by name: Off, the ready-made shapes, and Custom when the rows are your own
            const int n = int(shapePresets().size()), at = s.table.on ? shapePresetOf(s.table) : -1;
            const bool custom = s.table.on && at < 0;
            // Positions: -1 Off, 0..n-1 the presets, n Custom (only reachable while it's custom).
            int pos = s.table.on ? (custom ? n : at) : -1;
            const int last = custom ? n : n - 1;
            pos += step; if (pos > last) pos = -1; if (pos < -1) pos = last;
            if (pos < 0) s.table.on = false;
            else if (pos < n) s.table = shapePresets()[size_t(pos)].table;
            sendEffects(inst);
            say(pos < 0 ? "No shape" : pos < n ? std::string(shapePresets()[size_t(pos)].name) + " on every note \x06 S on a step picks another" : "Your own shape");
            break;
        }
        case IKeys:
            s.sliceKeys = !s.sliceKeys;
            withAudioPaused([&] { engine->samples[size_t(inst)].sliceKeys = s.sliceKeys; });
            break;
        case ITune: s.tune = std::clamp(s.tune + (dx ? dx : -dy * 12), -MaxTune, MaxTune); tempoSettingsChanged(false); break;
        case IFine: s.fine = std::clamp(s.fine + (dx ? dx : -dy * 10), -MaxFine, MaxFine); tempoSettingsChanged(false); break;
        case IOneShot:
            s.oneShot = !s.oneShot;
            withAudioPaused([&] { engine->samples[size_t(inst)].oneShot = s.oneShot; });
            break;
        case IFilter: s.fx.filter = (s.fx.filter + step + 3) % 3; sendEffects(inst); break;
        case ICutoff: s.fx.cutoff = std::clamp(s.fx.cutoff + (dx ? dx : -dy * 10), 0, 100); sendEffects(inst); break;
        case ISend: s.fx.send = std::clamp(s.fx.send + (dx ? dx : -dy * 10), 0, 100); sendEffects(inst); break;
        case IReverb: s.fx.reverb = std::clamp(s.fx.reverb + (dx ? dx : -dy * 10), 0, 100); sendEffects(inst); break;
        case IDrive: s.fx.drive = std::clamp(s.fx.drive + (dx ? dx : -dy * 10), 0, 100); sendEffects(inst); break;
        case IDriveType: s.fx.driveType = (s.fx.driveType + step + DriveTypes) % DriveTypes; sendEffects(inst); break;
        case IEqLow: s.fx.eqLow = std::clamp(s.fx.eqLow + (dx ? dx : -dy * 6), -MaxEqGain, MaxEqGain); sendEffects(inst); break;
        case IEqMid: s.fx.eqMid = std::clamp(s.fx.eqMid + (dx ? dx : -dy * 6), -MaxEqGain, MaxEqGain); sendEffects(inst); break;
        case IEqFreq: s.fx.eqFreq = std::clamp(s.fx.eqFreq + (dx ? dx : -dy * 10), 0, 100); sendEffects(inst); break;
        case IEqHigh: s.fx.eqHigh = std::clamp(s.fx.eqHigh + (dx ? dx : -dy * 6), -MaxEqGain, MaxEqGain); sendEffects(inst); break;
        case IEq: case IMotion: break;   // edited in their own boxes
        }
    }

    void hearInstrument() { engine->push({Command::Audition, lanes[size_t(lane)].track, hearNote(), 100, inst}); }

    // The EQ box: ▲▼ picks a band, A+◀▶ changes it (A+▲▼ by 6 dB, or 10 for MID AT), B+A makes it
    // flat, X plays, B closes.
    static constexpr InstField eqFields[] = {IEqLow, IEqMid, IEqFreq, IEqHigh};
    void eqButton(Btn b, Input& in) {
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        if (dx || dy) {
            if (in.held(A)) { aUsed = true; editInstrument(eqFields[eqRow], dx, dy); }
            else if (dy) eqRow = std::clamp(eqRow + dy, 0, 3);
            return;
        }
        if (b == A && in.held(B)) { bUsed = true; auto& fx = spec().fx; fx.eqLow = fx.eqMid = fx.eqHigh = 0; fx.eqFreq = InstrumentFX{}.eqFreq; sendEffects(inst); say("EQ flat"); }
        else if (b == X) hearInstrument();
    }
    std::string eqSummary(const InstrumentFX& fx) const {
        if (!fx.eqLow && !fx.eqMid && !fx.eqHigh) return "FLAT";
        auto band = [](const char* n, int dB) { return std::string(n) + (dB > 0 ? "+" : dB < 0 ? "" : "") + std::to_string(dB); };
        return band("L", fx.eqLow) + " " + band("M", fx.eqMid) + " " + band("H", fx.eqHigh);
    }
    void instrumentButton(Btn b, Input& in) {
        if (eqOpen) { eqButton(b, in); return; }
        if (motionListOpen) { motionListButton(b, in); return; }
        if (chooserOpen) { chooserButton(b); return; }
        if (browsing) { browserButton(b, in); return; }
        int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        auto fields = instFields();
        instRow = std::clamp(instRow, 0, int(fields.size()) - 1);
        if (dx || dy) {
            if (in.held(A) && !instList) { aUsed = true; editInstrument(fields[size_t(instRow)], dx, dy); }
            else if (in.held(B)) { bUsed = true; if (dy) inst = std::clamp(inst + dy * 16, 0, Instruments - 1); }
            else if (dx) instList = dx < 0;
            else if (instList) inst = std::clamp(inst + dy, 0, Instruments - 1);
            else instRow = std::clamp(instRow + dy, 0, int(fields.size()) - 1);
            return;
        }
        switch (b) {
        case A:
            if (in.held(Y)) { copyInstrument(); break; }
            if (in.held(B)) { bUsed = true; emptySlot(); say("Instrument " + two(inst + 1) + " is empty"); break; }
            if (instList) { openChooser(); break; }
            if (fields[size_t(instRow)] == ISound) {
                if (spec().isSynth()) { screen = ScrSound; synthRow = 0; }
                else if (!spec().path.empty() || spec().demo >= 0) { screen = ScrSound; sampleRow = RChops; }   // the sample editor
                else openBrowser();
            }
            else if (fields[size_t(instRow)] == IEq) { eqOpen = true; aUsed = true; }
            else if (fields[size_t(instRow)] == IMotion) { motionListOpen = true; motionListItem = 0; motionDeleteArmed = -1; aUsed = true; }
            else if (fields[size_t(instRow)] == ITable) aOpensShape = true;   // a tap opens the rows; A+◀▶ picks a shape
            else if (fields[size_t(instRow)] == IOneShot || fields[size_t(instRow)] == IKeys) editInstrument(fields[size_t(instRow)], 1, 0);
            else if (fields[size_t(instRow)] == ILevel) { matchLevel(inst); say("Level matched: " + std::string(spec().fx.level > 0 ? "+" : "") + std::to_string(spec().fx.level) + " dB"); }
            else if (fields[size_t(instRow)] == IRoot) { detectRoot(inst); say(rootFrom[size_t(inst)] == RootDetected ? "It's " + noteName(spec().root) : "No clear pitch: C-4 plays it as recorded"); }
            break;
        case B: if (in.held(Y)) { bUsed = true; pasteInstrument(); } break;   // Y+B pastes
        case X: hearInstrument(); break;
        case L1: inst = std::max(0, inst - 1); break;
        case R1: inst = std::min(Instruments - 1, inst + 1); break;
        default: break;
        }
    }

    // ---- the "what goes here?" menu ----
    bool slotUsed() const {
        const InstrumentSpec& s = project.instruments[size_t(inst)];
        return s.isSynth() || !s.path.empty() || s.demo >= 0;
    }
    static std::vector<Choice> familyOf(Choice family) {
        if (family == CSynth) return {CPlaits, CBraids, CRings};
        if (family == CBass) return {CBss, CAcid, CMono};
        if (family == CDrums) return {CFmKit};
        if (family == CKeys) return {CRhodes, COrgan, CPiano, CStab, CHard};
        return {};
    }
    static int engineOfChoice(Choice c) {
        return c == CPlaits ? PlaitsEngine : c == CBraids ? BraidsEngine : c == CRings ? RingsEngine : c == CBss ? BssEngine : c == CAcid ? AcidEngine
            : c == CRhodes ? RhodesEngine : c == COrgan ? OrganEngine : c == CPiano ? PianoEngine : c == CStab ? StabEngine : c == CHard ? HardEngine : c == CMono ? MonoEngine : FmKitEngine;
    }
    std::vector<Choice> choices() const {
        if (chooserFamily >= 0) return familyOf(Choice(chooserFamily));
        if (!slotUsed()) return {CSample, CSynth, CBass, CDrums, CKeys, CMidi};
        return {CEdit, CSample, CSynth, CBass, CDrums, CKeys, CMidi, CEmpty};
    }
    void openChooser() { chooserOpen = true; chooserItem = 0; chooserFamily = -1; }
    // B in the menu: up from a family's engines, else closed.
    void chooserBack() {
        if (chooserFamily < 0) { chooserOpen = false; return; }
        const Choice family = Choice(chooserFamily);
        chooserFamily = -1;
        const auto top = choices();
        chooserItem = int(std::find(top.begin(), top.end(), family) - top.begin());
    }
    void chooserButton(Btn b) {
        auto items = choices();
        int n = int(items.size());
        if (b == Up) chooserItem = (chooserItem + n - 1) % n;
        else if (b == Down) chooserItem = (chooserItem + 1) % n;
        else if (b == X) hearInstrument();
        else if (b == A) {
            Choice picked = items[size_t(std::clamp(chooserItem, 0, n - 1))];
            const auto members = familyOf(picked);
            if (members.size() > 1) {   // its engines, on the slot's own if it's one of them
                chooserFamily = picked; chooserItem = 0;
                for (size_t i = 0; i < members.size(); i++) if (spec().isSynth() && engineOfChoice(members[i]) == spec().synth.engine) chooserItem = int(i);
                return;
            }
            if (members.size() == 1) picked = members[0];
            chooserOpen = false;
            switch (picked) {
            case CEdit:
                if (spec().isSynth()) { screen = ScrSound; synthRow = 0; }
                else { screen = ScrSound; sampleRow = RChops; }   // the sample editor
                break;
            case CSample: browseFromChooser = true; openBrowser(); if (!browsing) chooserOpen = true; break;
            case CPlaits: choosePreset(PlaitsEngine); break;
            case CBraids: choosePreset(BraidsEngine); break;
            case CRings: choosePreset(RingsEngine); break;
            case CBss: choosePreset(BssEngine); break;
            case CAcid: choosePreset(AcidEngine); break;
            case CFmKit: case CRhodes: case COrgan: case CPiano: case CStab: case CHard: case CMono: choosePreset(engineOfChoice(picked)); break;
            case CMidi: choosePreset(MidiEngine); break;   // its presets are where its notes go
            case CSynth: case CBass: case CDrums: case CKeys: break;
            case CEmpty: emptySlot(); say("Instrument " + two(inst + 1) + " is empty"); break;
            }
        }
        // B closes it: handled as "back" when B is let go.
    }
    // Plaits, Braids or Rings from the menu: make the slot that synth for now and open
    // its presets; B puts the slot back as it was.
    void choosePreset(int engineKind) {
        backupSpec = spec();
        backupSample = engine->samples[size_t(inst)];
        backupPreset = presetOf[size_t(inst)];
        const std::string type = engineType(engineKind);
        bool same = spec().type == type;
        if (!same) setType(type);
        presetsFromChooser = true;
        screen = ScrSound;
        synthRow = 0;
        openPresets();
        if (!same) { presetRow = 0; loadPreset(0, true); }   // start on a real sound
    }
    void restoreBackup() {
        stopHeld();
        Sample s = backupSample;
        spec() = backupSpec;
        presetOf[size_t(inst)] = backupPreset;
        withAudioPaused([&] { engine->resetVoices(); engine->samples[size_t(inst)] = std::move(s); });
        if (spec().isSynth()) sendSynth(inst);
        sendEffects(inst);
    }

    void copyInstrument() {
        copiedSpec = spec();
        copiedSample = engine->samples[size_t(inst)];   // only this thread writes samples
        copiedPreset = presetOf[size_t(inst)];
        say("Copied instrument " + two(inst + 1) + ": Y+B pastes it into another slot");
    }
    void pasteInstrument() {
        if (!copiedSpec) { say("Nothing copied yet: Y+A copies an instrument"); return; }
        stopHeld();
        Sample s = copiedSample;
        spec() = *copiedSpec;
        presetOf[size_t(inst)] = copiedPreset;
        withAudioPaused([&] { engine->resetVoices(); engine->samples[size_t(inst)] = std::move(s); });
        if (spec().isSynth()) sendSynth(inst);
        sendEffects(inst);
        say("Pasted into instrument " + two(inst + 1));
    }

    // ---- synth editor ----
    std::vector<SynthField> synthFields() const {
        const int engineKind = project.instruments[size_t(inst)].synth.engine;
        if (usesControls(engineKind)) {
            const EnginePage& pg = enginePages(engineKind)[std::clamp(controlPage, 0, enginePageCount(engineKind) - 1)];
            std::vector<SynthField> f{SPreset};
            for (int k = 0; k < pg.count; k++) f.push_back(SynthField(SControl + pg.controls[k]));
            return f;
        }
        if (engineKind == RingsEngine) return {SPreset, SModel, SHarmonics, STimbre, SColour, SPosition, SAttack, SDecay, SSustain, SRelease};
        if (engineKind == PlaitsEngine) return {SPreset, SModel, SHarmonics, STimbre, SColour, SAttack, SDecay, SSustain, SRelease};
        return {SPreset, SModel, STimbre, SColour, SAttack, SDecay, SSustain, SRelease};
    }
    static int& synthValue(SynthPatch& p, SynthField f) {
        if (f >= SControl) return p.controls[size_t(std::clamp(int(f) - SControl, 0, EngineControlCount - 1))];
        switch (f) {
        case SHarmonics: return p.harmonics;
        case STimbre: return p.timbre;
        case SColour: return p.colour;
        case SPosition: return p.position;
        case SAttack: return p.attack;
        case SDecay: return p.decay;
        case SSustain: return p.sustain;
        case SRelease: return p.release;
        default: return p.model;
        }
    }
    static std::string synthLabel(SynthField f, const SynthPatch& p) {
        const int engineKind = p.engine;
        if (f >= SControl) return upper(engineControlName(engineKind, p.controls.data(), int(f) - SControl));
        const bool rings = engineKind == RingsEngine, plaits = engineKind == PlaitsEngine;
        switch (f) {
        case SPreset: return "PRESET";
        case SModel: return "MODEL";
        case SHarmonics: return rings ? "STRUCTURE" : "HARMONICS";
        case STimbre: return rings ? "BRIGHTNESS" : "TIMBRE";
        case SColour: return rings ? "DAMPING" : plaits ? "MORPH" : "COLOUR";
        case SPosition: return "POSITION";
        case SAttack: return "ATTACK";
        case SDecay: return "DECAY";
        case SSustain: return "SUSTAIN";
        case SRelease: return "RELEASE";
        }
        return "";
    }
    std::string synthHelp(SynthField f) const {
        const SynthPatch& p = project.instruments[size_t(inst)].synth;
        if (isMidiEngine(p.engine) && f != SPreset) return f >= SControl ? engineHelp(p.engine, int(f) - SControl) : f == SModel ? "No sound of its own: its notes play a synth plugged in over USB." : "";
        if (isKeysEngine(p.engine)) {
            if (f >= SControl) return engineHelp(p.engine, int(f) - SControl);
            if (f == SPreset) return "OCKM GENERATOR's sounds. A+\x03\x01 steps through them, A opens the list.";
            return "Each note rings out by itself; a chord goes across the note columns.";
        }
        if (isDrumEngine(p.engine)) {
            if (f >= SControl) return engineHelp(p.engine, int(f) - SControl);
            if (f == SPreset) return "OCKM FM Kit's eight kits, a preset for each drum. A+\x03\x01 steps through them, A opens the list.";
            return "FM Kit: one drum, ringing out by itself. The note tunes it from C-4; T moves Tone, B Morph.";
        }
        if (p.engine == MonoEngine) {
            if (f >= SControl) return engineHelp(p.engine, int(f) - SControl);
            if (f == SPreset) return "OCKM GENERATOR's sounds for each engine. A+\x03\x01 steps through them, A opens the list.";
            return monoDescriptions[std::clamp(p.controls[0], 0, MonoModels - 1)];
        }
        if (isBassEngine(p.engine)) {
            if (f >= SControl) return engineHelp(p.engine, int(f) - SControl);
            if (f == SPreset) return "Built-in sounds from the OCKM " + std::string(p.engine == BssEngine ? "BSS" : "03") + " app. A+\x03\x01 steps through them, A opens the list.";
            return std::string(p.engine == BssEngine ? "BSS soft bass" : "03 acid bass") + ", one note at a time per track. A on a step: ACC accent, SLD slide, BTH both.";
        }
        bool plaits = p.engine == PlaitsEngine;
        if (p.engine == RingsEngine && f != SPreset && f < SAttack) {
            const RingsModelInfo& r = ringsModelInfo[std::clamp(p.model, 0, RingsModels - 1)];
            switch (f) {
            case SModel: return r.character;
            case SHarmonics: return r.structure;
            case STimbre: return r.brightness;
            case SColour: return r.damping;
            case SPosition: return r.position;
            default: return "";
            }
        }
        switch (f) {
        case SPreset: if (isMidiEngine(p.engine)) return "Where its notes go: an out (the USB MIDI devices plugged in, in order) and a channel. A+\x03\x01 steps through them, A opens the list.";
            return "Built-in sounds. A+\x03\x01 steps through them, A+\x04\x05 jumps a group, A opens the list. Each sets the model, controls and envelope.";
        case SModel: return plaits ? plaitsModelInfo[p.model].character : synthModelInfo[p.model].character;
        case SHarmonics: return plaits ? plaitsModelInfo[p.model].harmonics : "";
        case STimbre: return plaits ? plaitsModelInfo[p.model].timbre : synthModelInfo[p.model].timbre;
        case SColour: return plaits ? plaitsModelInfo[p.model].morph : synthModelInfo[p.model].colour;
        case SPosition: return "";
        case SAttack: return "Attack - how long the note takes to reach full level.";
        case SDecay: return "Decay - how long it takes to fall to the sustain level.";
        case SSustain: return "Sustain - the level held while the note is on.";
        case SRelease: return "Release - how long it fades after the note ends.";
        }
        return "";
    }
    void editSynth(SynthField f, int delta) {
        if (f == SPreset) {
            int at = presetOf[size_t(inst)];
            if (delta == 1 || delta == -1) loadPreset(at < 0 ? (delta > 0 ? 0 : builtInPresetCount(spec().synth.engine) - 1) : at + delta, true);
            else loadPreset(groupStep(at, delta > 0 ? 1 : -1), true);
            return;
        }
        SynthPatch& p = spec().synth;
        if (f == SModel) p.model = std::clamp(p.model + delta, 0, modelCount(p.engine) - 1);
        else if (f >= SControl) {
            const EngineControl& c = engineControls(p.engine)[int(f) - SControl];
            synthValue(p, f) = std::clamp(synthValue(p, f) + (c.options[0] ? (delta > 0 ? 1 : -1) : delta), c.min, c.max);   // a switch a position at a time
            // A new drum starts from the Init kit's settings for it, as on OCKM FM Kit.
            if (isDrumEngine(p.engine) && f == SControl) for (int k = 0; k < 5; k++) p.controls[size_t(1 + k)] = fmKits[0][p.controls[0]][k];
            // A new OCKM Mono engine starts from its own knobs, as in OCKM GENERATOR.
            if (p.engine == MonoEngine && f == SControl) for (int k = 0; k < 4; k++) p.controls[size_t(1 + k)] = monoDefaults[p.controls[0]][k];
        }
        else synthValue(p, f) = std::clamp(synthValue(p, f) + delta, 0, 100);
        sendSynth(inst);
        if (f == SModel && synthHeld) startHeld();   // a sounding note keeps the model it started with
    }
    // B + A: back to the value a new synth starts with.
    void resetSynth(SynthField f) {
        if (f == SModel || f == SPreset) return;
        SynthPatch fresh = newSynthPatch(spec().synth.engine);
        synthValue(spec().synth, f) = synthValue(fresh, f);
        sendSynth(inst);
    }
    // The note to hear an instrument on: its preset's, while it still sounds like one.
    // The note an instrument is heard on, everywhere: a synth preset's own note (drums are tuned
    // by the note), a sample's ROOT (as recorded), or #01 for a sliced sample; else C-4.
    int hearNote(int i) const {
        const InstrumentSpec& s = project.instruments[size_t(i)];
        if (!s.isSynth()) return s.sliceKeys ? SliceBaseNote : s.root;
        int at = presetOf[size_t(i)];
        return at >= 0 && at < builtInPresetCount(s.synth.engine) ? builtInPresets(s.synth.engine)[at].note : 60;
    }
    int hearNote() const { return hearNote(inst); }
    void startHeld() {
        stopHeld();
        heldTrack = lanes[size_t(lane)].track;
        heldNote = hearNote();
        engine->push({Command::On, heldTrack, heldNote, 100, inst});
        synthHeld = true;
    }
    void stopHeld() {
        if (synthHeld) engine->push({Command::Off, heldTrack, heldNote});
        synthHeld = false;
    }

    // ---- presets ----
    // A blank sound: what a new Braids or Plaits starts as.
    static SynthPatch initPatch(int engineKind) { return newSynthPatch(engineKind); }
    void loadPreset(int i, bool hear) {
        SynthPatch& p = spec().synth;
        int count = builtInPresetCount(p.engine);
        if (i < 0) {   // Init
            p = initPatch(p.engine);
            presetOf[size_t(inst)] = -1;
            sendSynth(inst);
            matchLevel(inst);
            if (synthHeld) startHeld();
            else if (hear) engine->push({Command::Audition, lanes[size_t(lane)].track, 60, 100, inst});
            return;
        }
        i = std::clamp(i, 0, count - 1);
        const BuiltInPreset& b = builtInPresets(p.engine)[i];
        p = b.patch;
        presetOf[size_t(inst)] = i;
        sendSynth(inst);
        matchLevel(inst);   // each preset at the common loudness
        if (synthHeld) startHeld();   // the new model needs a new note
        else if (hear) engine->push({Command::Audition, lanes[size_t(lane)].track, b.note, 100, inst});
    }
    // The first preset of the next (+1) or this-or-previous (-1) group.
    int groupStep(int at, int dir) const {
        int engineKind = project.instruments[size_t(inst)].synth.engine, count = builtInPresetCount(engineKind);
        const BuiltInPreset* list = builtInPresets(engineKind);
        if (at < 0) return dir > 0 ? 0 : count - 1;
        int g = list[at].group;
        if (dir > 0) { int i = at; while (i < count && list[i].group == g) i++; return i < count ? i : at; }
        int i = at;
        while (i > 0 && list[i - 1].group == g) i--;            // start of this group
        if (i == at && i > 0) { g = list[i - 1].group; while (i > 0 && list[i - 1].group == g) i--; }   // already there: previous group
        return i;
    }
    void openPresets() {
        presetBefore = spec().synth;
        presetBeforeIndex = presetOf[size_t(inst)];
        presetRow = presetBeforeIndex;   // -1 is Init, at the top
        presetOpen = true;
    }
    void closePresets(bool putBack) {
        if (putBack && presetsFromChooser) {   // back to the menu, the slot as it was
            restoreBackup();
            presetsFromChooser = false;
            presetOpen = false;
            screen = ScrInstrument;
            instList = true;
            chooserOpen = true;
            return;
        }
        presetsFromChooser = false;
        if (putBack) {
            spec().synth = presetBefore;
            presetOf[size_t(inst)] = presetBeforeIndex;
            sendSynth(inst);
            if (synthHeld) startHeld();
            say("Back to the sound you had");
        }
        presetOpen = false;
    }
    void presetButton(Btn b, Input& in) {
        int count = builtInPresetCount(spec().synth.engine);
        if (b == Up || b == Down) {
            int dy = b == Up ? -1 : 1;
            if (in.held(B)) { bUsed = true; presetRow = presetRow < 0 ? (dy > 0 ? 0 : -1) : (dy < 0 && groupStep(presetRow, -1) == presetRow ? -1 : groupStep(presetRow, dy)); }
            else presetRow = std::clamp(presetRow + dy, -1, count - 1);
            loadPreset(presetRow, true);
        } else if (b == A) {
            if (presetOf[size_t(inst)] != presetRow) loadPreset(presetRow, false);
            closePresets(false);
            say("Instrument " + two(inst + 1) + ": " + (presetRow < 0 ? std::string("Init") : builtInPresets(spec().synth.engine)[presetRow].name));
        } else if (b == X) startHeld();   // held: it sounds while you step through presets
    }
    void synthButton(Btn b, Input& in) {
        if (presetOpen) { presetButton(b, in); return; }
        const InstrumentSpec& here = spec();
        if (!here.isSynth() && (!here.path.empty() || here.demo >= 0)) {
            if (b == B && in.held(Y)) { bUsed = true; pasteInstrument(); return; }
            sampleButton(b, in);
            return;
        }
        if (b == L1 || b == R1) { stopHeld(); inst = std::clamp(inst + (b == L1 ? -1 : 1), 0, Instruments - 1); return; }
        if (!spec().isSynth()) { if (b == B && in.held(Y)) { bUsed = true; pasteInstrument(); } return; }
        auto fields = synthFields();
        synthRow = std::clamp(synthRow, 0, int(fields.size()) - 1);
        SynthField f = fields[size_t(synthRow)];
        int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        if (dx || dy) {
            if (in.held(A)) editSynth(f, dx ? dx : -dy * 10);
            else if (dy) synthRow = std::clamp(synthRow + dy, 0, int(fields.size()) - 1);
            else if (usesControls(spec().synth.engine)) {   // ◀▶: the next page of controls
                const int n = enginePageCount(spec().synth.engine);
                controlPage = (std::clamp(controlPage, 0, n - 1) + dx + n) % n;
                synthRow = std::min(synthRow, int(synthFields().size()) - 1);
            }
            return;
        }
        switch (b) {
        case A:
            if (in.held(Y)) copyInstrument();
            else if (in.held(B)) { bUsed = true; resetSynth(f); }
            break;
        case B:
            if (in.held(Y)) { bUsed = true; pasteInstrument(); }
            break;
        case X: startHeld(); break;   // sounds while X is held
        default: break;
        }
    }

    // ---- sample editor ----
    // The original audio the chops and trims refer to, shared with the engine (made once).
    std::shared_ptr<const std::vector<float>> sampleSourceOf(int i) {
        Sample& engineSample = engine->samples[size_t(i)];
        if (!engineSample.original && !engineSample.pcm.empty()) {
            auto copy = std::make_shared<const std::vector<float>>(engineSample.pcm);
            withAudioPaused([&] { engineSample.original = copy; });
        }
        return engineSample.original;
    }
    int sourceFrames() { auto src = sampleSourceOf(inst); return src ? int(src->size() / 2) : 0; }
    int trimEnd() { const SampleEdit& e = spec().edit; return e.end < 0 ? sourceFrames() : e.end; }
    // Where marker m sits (-1: the trimmed start).
    int markerFrame(int m) { const SampleEdit& e = spec().edit; return m < 0 ? e.start : e.chops[size_t(m)]; }
    int markerEnd(int m) { const SampleEdit& e = spec().edit; return m + 1 < int(e.chops.size()) ? e.chops[size_t(m + 1)] : trimEnd(); }
    void openSampleEditor() {
        if (editorSlot == inst) return;
        editorSlot = inst; selectedMarker = -1; undoEdits.clear(); sampleRow = 0;
        viewStart = 0; viewEnd = std::max(1, sourceFrames());
    }
    void keepMarkerInView() {
        int f = markerFrame(selectedMarker), span = viewEnd - viewStart;
        if (f < viewStart || f >= viewEnd) { viewStart = std::clamp(f - span / 2, 0, std::max(0, sourceFrames() - span)); viewEnd = viewStart + span; }
    }
    void pushUndo() { undoEdits.push_back(spec().edit); if (undoEdits.size() > 64) undoEdits.erase(undoEdits.begin()); }

    // LEVEL that brings instrument i to the common loudness (engine/Loudness.hpp).
    void matchLevel(int i) {
        InstrumentSpec& sp = project.instruments[size_t(i)];
        const Sample& es = engine->samples[size_t(i)];
        if (es.empty()) return;
        sp.fx.level = matchedLevel(sp.isSynth() ? synthLoudness(sp.synth, hearNote(i)) : sampleLoudness(es));
        levelMatched[size_t(i)] = true;
        engine->push({Command::InstrumentLevel, i, sp.fx.level});
    }

    // ROOT from the sample's real pitch: its nearest note if it has one, else C-4 (unpitched).
    void detectRoot(int i) {
        InstrumentSpec& sp = project.instruments[size_t(i)];
        if (sp.isSynth()) return;
        const double pitch = detectPitch(sampleSource(engine->samples[size_t(i)]));
        sp.root = pitch < 0 ? 60 : std::clamp(int(std::lround(pitch)), 0, 127);
        rootFrom[size_t(i)] = pitch < 0 ? RootUnpitched : RootDetected;
        withAudioPaused([&] { engine->samples[size_t(i)].root = sp.root; });
    }
    std::string rootText(int i) const {
        const InstrumentSpec& sp = project.instruments[size_t(i)];
        return noteName(sp.root) + (rootFrom[size_t(i)] == RootDetected ? " \x06 DETECTED" : rootFrom[size_t(i)] == RootUnpitched ? " \x06 UNPITCHED" : "");
    }

    // The loop's tempo as guessed from its file name or length (tenths of a BPM, 0: no guess).
    int guessedBpm10() {
        const InstrumentSpec& sp = spec();
        const std::string file = sp.path.empty() ? instrumentName(inst) : sp.path.substr(sp.path.find_last_of('/') + 1);
        return guessBpm10(file, sourceFrames(), engine->bpm.load());
    }

    // ---- stretching ----
    // Asks the worker to make instrument i again if its stretch no longer matches its settings and
    // the tempo. Any change to the sample makes an older stretch stale (its version moves on).
    void requestRestretch(int i) {
        const Sample& current = engine->samples[size_t(i)];
        sampleVersion[size_t(i)]++;
        if (current.synth || current.empty() || stretchIsCurrent(current, engine->bpm.load())) { stretching[size_t(i)] = false; return; }
        auto job = std::make_shared<Restretch>();
        job->slot = i; job->version = sampleVersion[size_t(i)]; job->tempo = engine->bpm.load(); job->settings = sampleSettings(current);
        {
            std::lock_guard<std::mutex> lock(stretchMutex);
            stretchQueue.erase(std::remove_if(stretchQueue.begin(), stretchQueue.end(), [&](auto& q) { return q->slot == i; }), stretchQueue.end());
            stretchQueue.push_back(job);
        }
        stretching[size_t(i)] = true;
        stretchWake.notify_one();
    }
    // Each frame: use finished stretches that are still current; follow tempo changes.
    void collectStretches() {
        std::deque<std::shared_ptr<Restretch>> done;
        { std::lock_guard<std::mutex> lock(stretchMutex); done.swap(stretchDone); }
        for (auto& job : done) {
            if (!job->ok || job->version != sampleVersion[size_t(job->slot)]) continue;
            withAudioPaused([&] { engine->samples[size_t(job->slot)] = std::move(job->made); });
            stretching[size_t(job->slot)] = false;
        }
        if (engine->bpm.load() != stretchTempo) {   // the project's tempo moved: synced samples follow
            stretchTempo = engine->bpm.load();
            for (int i = 0; i < Instruments; i++) if (engine->samples[size_t(i)].sync) requestRestretch(i);
        }
        if (tuningPending && SDL_TICKS_PASSED(SDL_GetTicks(), tuningChangedAt + 300)) { tuningPending = false; requestRestretch(inst); }
    }
    // A pitch or tempo setting changed on instrument `inst`: copy it to the engine, then stretch
    // again once the buttons rest (straight away when it's a switch).
    void tempoSettingsChanged(bool now) {
        const InstrumentSpec& sp = spec();
        withAudioPaused([&] { Sample& es = engine->samples[size_t(inst)]; es.tune = sp.tune; es.fine = sp.fine; es.bpm10 = sp.bpm10; es.sync = sp.sync; es.stretch = sp.stretch; });
        sampleVersion[size_t(inst)]++;
        if (now) { tuningPending = false; requestRestretch(inst); }
        else { tuningPending = true; tuningChangedAt = SDL_GetTicks(); }
    }

    // Chop changes are cheap: the audio stays, only the slices are rebuilt.
    void applyChops() {
        auto src = sampleSourceOf(inst);
        if (!src) return;
        InstrumentSpec& sp = spec();
        constrainChops(sp.edit, int(src->size() / 2));
        Sample shape;
        const Sample& now = engine->samples[size_t(inst)];
        shape.original = src; shape.edit = sp.edit;
        shape.stretched = now.stretched; shape.stretchedRatio = now.stretchedRatio; shape.stretchedSemitones = now.stretchedSemitones;
        buildSampleSlices(shape);
        const bool firstChops = !sp.edit.chops.empty() && !sp.sliceKeys && engine->samples[size_t(inst)].edit.chops.empty();
        if (firstChops) sp.sliceKeys = true;   // chopping is nearly always for playing slices
        withAudioPaused([&] {
            Sample& es = engine->samples[size_t(inst)];
            es.edit.chops = sp.edit.chops; es.slices = std::move(shape.slices); es.sliceKeys = sp.sliceKeys;
        });
        sampleVersion[size_t(inst)]++;
        if (stretching[size_t(inst)]) requestRestretch(inst);   // a stretch on its way would undo these chops
        if (firstChops) say("Notes now choose slices: C-4 plays #01");
    }
    // Trim, fades, reverse and normalise re-render the sample: done a moment after the last change.
    void markEdited() { editPending = true; editChangedAt = SDL_GetTicks(); }
    void applyEdit() {
        editPending = false;
        Sample prepared;
        if (!prepareSampleEdit(engine->samples[size_t(inst)], spec().edit, prepared)) { say("That edit doesn't fit this sample"); return; }
        prepared.sliceKeys = spec().sliceKeys; prepared.tune = spec().tune; prepared.fine = spec().fine;
        prepared.bpm10 = spec().bpm10; prepared.sync = spec().sync; prepared.stretch = spec().stretch;
        withAudioPaused([&] { engine->resetVoices(); engine->samples[size_t(inst)] = std::move(prepared); });
        sampleVersion[size_t(inst)]++;
        if (stretching[size_t(inst)]) requestRestretch(inst);
    }
    void undoEdit() {
        if (undoEdits.empty()) { say("Nothing to undo"); return; }
        spec().edit = undoEdits.back(); undoEdits.pop_back();
        selectedMarker = std::min(selectedMarker, int(spec().edit.chops.size()) - 1);
        applyEdit(); say("Undone");
    }

    // Playback with a playhead: from the selected marker to the trimmed end, or just one slice.
    bool sampleIsPlaying() const { return audio && audio->playFrame.load() >= 0; }
    void playFrom(int from, int to) {
        auto src = sampleSourceOf(inst);
        if (!audio || !src) return;
        stopPreview();
        withAudioPaused([&] { audio->playSource = src; audio->playEnd = to; audio->playLevel = engine->instrumentGain(inst); audio->playFrame.store(from); });
    }
    void stopPlaying() { if (audio && audio->playFrame.load() >= 0) withAudioPaused([&] { audio->playFrame.store(-1); }); }

    void chopAt(int frame) {
        auto src = sampleSourceOf(inst);
        SampleEdit& e = spec().edit;
        if (!src) return;
        if (int(e.chops.size()) >= MaxChops) { say("That's the most chops a sample can have (63)"); return; }
        frame = snapToZero(*src, frame);
        if (frame <= e.start + 48 || frame >= trimEnd() - 48) return;
        for (int c : e.chops) if (std::abs(c - frame) < 48) return;   // already one there
        pushUndo();
        e.chops.insert(std::upper_bound(e.chops.begin(), e.chops.end(), frame), frame);
        selectedMarker = int(std::find(e.chops.begin(), e.chops.end(), frame) - e.chops.begin());
        applyChops();
    }
    // R1: while it plays, chop where you heard it; stopped, cut the selected slice in half.
    void pressChop() {
        if (sampleIsPlaying()) chopAt(audio->playFrame.load() - latencyFrames);
        else chopAt((markerFrame(selectedMarker) + markerEnd(selectedMarker)) / 2);
    }
    void removeMarker() {
        SampleEdit& e = spec().edit;
        if (selectedMarker < 0 || e.chops.empty()) { say("Pick a chop with L2/R2 to remove it"); return; }
        pushUndo();
        e.chops.erase(e.chops.begin() + selectedMarker);
        selectedMarker = std::min(selectedMarker, int(e.chops.size()) - 1);
        applyChops();
    }
    void nudgeMarker(int frames) {
        SampleEdit& e = spec().edit;
        if (selectedMarker < 0) { say("The start moves with TRIM START"); return; }
        int lo = selectedMarker ? e.chops[size_t(selectedMarker - 1)] : e.start, hi = markerEnd(selectedMarker);
        int to = std::clamp(e.chops[size_t(selectedMarker)] + frames, lo + 1, hi - 1);
        if (to == e.chops[size_t(selectedMarker)]) return;
        if (undoEdits.empty() || undoEdits.back().chops != e.chops) pushUndo();
        e.chops[size_t(selectedMarker)] = to;
        keepMarkerInView();
        applyChops();
    }
    void zoom(int dir) {
        int frames = sourceFrames(), span = viewEnd - viewStart;
        int centre = sampleIsPlaying() ? audio->playFrame.load() : markerFrame(selectedMarker);
        span = std::clamp(dir > 0 ? span / 2 : span * 2, 600, std::max(600, frames));
        viewStart = std::clamp(centre - span / 2, 0, std::max(0, frames - span));
        viewEnd = std::min(frames, viewStart + span);
    }
    void autoChop() {
        auto src = sampleSourceOf(inst);
        if (!src) return;
        SampleEdit next = spec().edit;
        if (autoTransients) {
            next.chops = findTransients(*src, next.start, trimEnd(), autoSensitivity);
            if (next.chops.empty()) { say("No transients found: try a higher sensitivity"); return; }
        } else if (!setEvenChops(next, int(src->size() / 2), autoCount)) { say("Too short to cut into " + std::to_string(autoCount)); return; }
        pushUndo();
        spec().edit.chops = next.chops;
        selectedMarker = -1;
        applyChops();
        say(std::to_string(spec().edit.chops.size() + 1) + " slices");
    }
    // Write each slice on its own step of this pattern's current column, evenly spaced.
    void slicesToPattern() {
        InstrumentSpec& sp = spec();
        const int count = sp.edit.chops.empty() ? 1 : int(sp.edit.chops.size()) + 1, len = length();
        if (!sp.sliceKeys) { sp.sliceKeys = true; withAudioPaused([&] { engine->samples[size_t(inst)].sliceKeys = true; }); }
        const int step = std::max(1, len / count), written = std::min(count, len);
        for (int r = 0; r < len; r++) { cellAt(pattern(), r, lanes[size_t(lane)]) = Cell{}; sendCell(r, lane); }
        for (int i = 0; i < written; i++) {
            Cell& c = cellAt(pattern(), i * step, lanes[size_t(lane)]);
            c = Cell{SliceBaseNote + i, 100, inst, NoEffect, 0};
            sendCell(i * step, lane);
        }
        lastSlice[size_t(inst)] = written - 1;
        say("#01-#" + two(written) + " on pattern " + two(pat + 1) + ", track " + two(lanes[size_t(lane)].track + 1) + (step > 1 ? ", every " + std::to_string(step) + " rows" : ""));
    }

    void editSampleRow(int dx, int dy) {
        InstrumentSpec& sp = spec();
        SampleEdit& e = sp.edit;
        const int frames = sourceFrames(), fine = std::max(1, (viewEnd - viewStart) / 600);
        switch (SampleRow(sampleRow)) {
        case RChops: nudgeMarker(dx ? dx * fine : -dy * fine * 10); break;
        case RAuto:
            if (dy) autoTransients = !autoTransients;
            else if (autoTransients) autoSensitivity = std::clamp(autoSensitivity + dx * 5, 0, 100);
            else { static const int counts[] = {2, 4, 8, 16, 32, 64}; int i = 0; while (i < 5 && counts[i] < autoCount) i++; autoCount = counts[std::clamp(i + dx, 0, 5)]; }
            break;
        case RStart: case REnd: {
            if (undoEdits.empty() || undoEdits.back() != e) pushUndo();
            const int delta = dx ? dx * fine : -dy * fine * 10;
            if (sampleRow == RStart) e.start = std::clamp(e.start + delta, 0, trimEnd() - 48);
            else { int end = std::clamp(trimEnd() + delta, e.start + 48, frames); e.end = end >= frames ? -1 : end; }
            constrainChops(e, frames);
            selectedMarker = std::min(selectedMarker, int(e.chops.size()) - 1);
            markEdited();
            break;
        }
        case RFadeIn: case RFadeOut: {
            if (undoEdits.empty() || undoEdits.back() != e) pushUndo();
            int& fade = sampleRow == RFadeIn ? e.fadeIn : e.fadeOut;
            fade = std::clamp(fade + (dx ? dx * 48 : -dy * 480), 0, std::max(0, trimEnd() - e.start - 1));   // 1 ms, 10 ms
            markEdited();
            break;
        }
        case RReverse: pushUndo(); e.reverse = !e.reverse; markEdited(); break;
        case RNormalise: pushUndo(); e.normalize = !e.normalize; markEdited(); break;
        case RBpm: {
            if (!sp.bpm10) { const int guess = guessedBpm10(); sp.bpm10 = guess ? guess : engine->bpm.load() * 10; tempoSettingsChanged(false); break; }   // first press: take the guess
            sp.bpm10 = std::clamp(sp.bpm10 + (dx ? dx * 10 : -dy * 100), 300, 3000);   // 1 BPM, 10 BPM
            tempoSettingsChanged(false);
            break;
        }
        case RSync:
            if (!sp.bpm10) sp.bpm10 = guessedBpm10();
            if (!sp.bpm10) { say("Set the loop's BPM first"); break; }
            sp.sync = !sp.sync; tempoSettingsChanged(true);
            break;
        case RStretch: sp.stretch = !sp.stretch; tempoSettingsChanged(true); break;
        case RTune: sp.tune = std::clamp(sp.tune + (dx ? dx : -dy * 12), -MaxTune, MaxTune); tempoSettingsChanged(false); break;
        case RFine: sp.fine = std::clamp(sp.fine + (dx ? dx : -dy * 10), -MaxFine, MaxFine); tempoSettingsChanged(false); break;
        default: break;
        }
    }
    // A tapped (let go without a direction): the row's action.
    void sampleTapA() {
        switch (SampleRow(sampleRow)) {
        case RAuto: autoChop(); break;
        case RReverse: case RNormalise: case RSync: case RStretch: editSampleRow(1, 0); break;
        case RToPattern: slicesToPattern(); break;
        default: break;
        }
    }
    // The previous or next chop (-1 is the start), shown on the CHOPS row.
    void pickMarker(int dir) {
        selectedMarker = std::clamp(selectedMarker + dir, -1, int(spec().edit.chops.size()) - 1);
        keepMarkerInView();
        sampleRow = RChops;
    }
    void sampleButton(Btn b, Input& in) {
        if (b == L1 && in.held(B)) return;
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        if (dx || dy) {
            if (in.held(A)) editSampleRow(dx, dy);
            else if (in.held(B)) {   // B + D-pad: zoom and scroll the waveform
                if (dy) zoom(-dy);
                else { int span = viewEnd - viewStart, frames = sourceFrames(); viewStart = std::clamp(viewStart + dx * span / 4, 0, std::max(0, frames - span)); viewEnd = viewStart + span; }
            } else if (dy) sampleRow = std::clamp(sampleRow + dy, 0, SampleRows - 1);
            else pickMarker(dx);   // ◀▶ picks a chop, as L2/R2 do
            return;
        }
        switch (b) {
        case A: if (in.held(B)) undoEdit(); break;
        case X:
            if (sampleIsPlaying()) stopPlaying();
            else playFrom(markerFrame(selectedMarker), trimEnd());
            break;
        case Y: playFrom(markerFrame(selectedMarker), markerEnd(selectedMarker)); break;   // just this slice
        case R1: pressChop(); break;
        case L1: removeMarker(); break;
        case L2: case R2: pickMarker(b == R2 ? 1 : -1); break;
        default: break;
        }
    }

    // ---- song ----
    void sendSong() {
        engine->push({Command::SongLength, int(project.song.size())});
        for (size_t i = 0; i < project.song.size(); i++) engine->push({Command::SongEntry, int(i), project.song[i]});
    }
    // A new empty pattern (or a copy of `from`); its number, or -1 if there are already 32.
    int addPattern(int from = -1) {
        if (int(project.patterns.size()) >= MaxPatterns) { say("32 patterns is the most"); return -1; }
        const int n = int(project.patterns.size());
        project.patterns.push_back(from >= 0 ? project.patterns[size_t(from)] : PatternData{});
        project.patternLengths.push_back(from >= 0 ? project.patternLengths[size_t(from)] : project.newPatternLength);
        project.patternNames.resize(project.patterns.size());
        { const std::array<int, Tracks> row = from >= 0 ? patternMotionRow(from) : noMotionRow(); patternMotionRow(n) = row; }
        if (from >= 0) engine->push({Command::CopyPattern, from, n});
        else { engine->push({Command::PatternLength, n, project.newPatternLength}); noMotions(n); }
        return n;
    }
    // Which tracks of pattern p have any notes (for the song list's little map).
    std::array<bool, Tracks> tracksUsed(int p) const {
        std::array<bool, Tracks> used{};
        const PatternData& data = project.patterns[size_t(p)];
        for (int r = 0; r < project.patternLengths[size_t(p)]; r++)
            for (int t = 0; t < Tracks; t++)
                for (int c = 0; c < NoteColumns; c++) if (data[size_t(r)][size_t(t)][size_t(c)].note >= 0) used[size_t(t)] = true;
        return used;
    }
    void songButton(Btn b, Input& in) {
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        int& entry = project.song[size_t(songRow)];
        if (dx || dy) {
            if (in.held(A)) {
                if (dx) {   // which pattern this entry plays; past the last makes a new one
                    int next = entry + dx;
                    if (next < 0) return;
                    if (next >= int(project.patterns.size())) { next = addPattern(); if (next < 0) return; say("New pattern " + two(next + 1)); }
                    entry = next;
                    engine->push({Command::SongEntry, songRow, entry});
                } else say("A pattern's length is on PROJECT: A+\x03\x01 on the pattern");
            } else if (in.held(B)) { songRow = std::clamp(songRow + dy * 16, 0, int(project.song.size()) - 1); }
            else if (dy) songRow = std::clamp(songRow + dy, 0, int(project.song.size()) - 1);
            return;
        }
        switch (b) {
        case X:   // add an entry below, playing the same pattern
            if (int(project.song.size()) >= MaxSong) { say("128 entries is the most"); break; }
            project.song.insert(project.song.begin() + songRow + 1, entry);
            songRow++;
            sendSong();
            break;
        case A:
            if (in.held(B)) {   // remove this entry
                bUsed = true;
                if (project.song.size() <= 1) { say("A song needs at least one entry"); break; }
                project.song.erase(project.song.begin() + songRow);
                songRow = std::min(songRow, int(project.song.size()) - 1);
                sendSong();
            } else if (in.held(Y)) openCopy(entry);   // the Copy page, from this entry's pattern
            break;
        default: break;
        }
    }
    void drawSong(Draw& d) {
        const int top = CellH * 2 + 4, rows = 17, listY = top + CellH + 4;
        d.textAt(8, top, "SONG \x06 " + std::to_string(project.song.size()) + (project.song.size() == 1 ? " ENTRY" : " ENTRIES"), pal::amber);
        d.textAt(8 + 22 * CellW, top, "TRACKS 1-16", pal::faint);
        songRow = std::clamp(songRow, 0, int(project.song.size()) - 1);
        songTop = std::clamp(songTop, std::max(0, songRow - rows + 1), songRow);
        const int playing = engine->playing ? engine->songPosition.load() : -1;
        for (int i = 0; i < rows && songTop + i < int(project.song.size()); i++) {
            const int e = songTop + i, p = project.song[size_t(e)], y = listY + i * CellH;
            const bool cur = e == songRow;
            if (cur) d.fill(0, y, ScreenW, CellH, pal::select);
            if (e == playing) d.textAt(2, y, "\x01", pal::green);
            d.textAt(8 + CellW, y, three(e + 1), cur ? pal::text : pal::faint);
            d.textAt(8 + 5 * CellW, y, "P" + two(p + 1), cur ? pal::amber : pal::gold);
            d.textAt(8 + 9 * CellW, y, patternName(p).empty() ? two(project.patternLengths[size_t(p)]) + " STEPS" : fit(patternName(p), 12), cur ? pal::soft : patternName(p).empty() ? pal::dim : pal::gold);
            const auto used = tracksUsed(p);
            for (int t = 0; t < Tracks; t++) d.fill(8 + 22 * CellW + t * 13, y + 5, 10, 8, used[size_t(t)] ? (cur ? pal::amber : pal::blue) : pal::key);
        }
        const int p = project.song[size_t(songRow)];
        drawInfo(d, "ENTRY " + three(songRow + 1) + " PLAYS " + two(p + 1) + patternLabel(p) + " \x06 " + two(project.patternLengths[size_t(p)]) + " STEPS \x06 A opens \x06 A+\x03\x01 another");
        drawHints(d, {{"START", engine->playing ? "stop" : "play from here"}, {"X", "add"}, {"B+A", "remove"}, {"Y+A", "copy"}});
    }

    // ---- the Copy page (Y+A on the Song screen): a track or a whole pattern, to another ----
    enum CopyRow { CFromPattern, CFromTrack, CToPattern, CToTrack, CGo, CopyRows };
    TrackCopy copySpec;
    int copyRow = CGo;
    Screen copyReturn = ScrSong;   // where B goes back to
    bool copyArmed = false;   // the destination has notes: A again replaces them
    // The last copy, so B+A can take it back while the page is open.
    struct CopyUndo { bool valid = false, made = false; int pattern = 0, length = Rows; std::array<int, Tracks> columns{}; std::vector<PatternData> data; } copyUndo;
    int newPatternSlot() const { return int(project.patterns.size()) < MaxPatterns ? int(project.patterns.size()) : -1; }
    // The pattern the Copy page starts from: the song entry on SONG, otherwise the one being edited.
    int currentCopyPattern() const { return screen == ScrSong ? project.song[size_t(songRow)] : screen == ScrCopy ? copySpec.fromPattern : pat; }
    void openCopy(int from) {
        const int fresh = newPatternSlot();
        if (screen != ScrCopy) copyReturn = screen;
        copySpec = {from, AllTracks, fresh >= 0 ? fresh : from, AllTracks};
        copyRow = CGo; copyArmed = false; copyUndo = {};
        screen = ScrCopy;
    }
    std::string copyPlace(int pattern, int track) const {
        const bool fresh = pattern >= int(project.patterns.size());
        const std::string p = fresh ? "a new pattern " + two(pattern + 1) : "pattern " + two(pattern + 1);
        return track == AllTracks ? p : "track " + two(track + 1) + " of " + p;
    }
    void changeCopy(int delta) {
        const int n = int(project.patterns.size());
        TrackCopy& c = copySpec;
        switch (copyRow) {
        case CFromPattern: c.fromPattern = std::clamp(c.fromPattern + delta, 0, n - 1); break;
        case CFromTrack: {
            const bool wasAll = c.fromTrack == AllTracks;
            // Leaving ALL from the Pattern screen lands on the track you were on.
            if (wasAll && delta > 0 && copyReturn == ScrPattern) c.fromTrack = lanes[size_t(lane)].track;
            else c.fromTrack = std::clamp(c.fromTrack + delta, int(AllTracks), Tracks - 1);
            if (c.fromTrack == AllTracks) c.toTrack = AllTracks;
            else if (wasAll) c.toTrack = c.fromTrack;
            break;
        }
        case CToPattern: c.toPattern = std::clamp(c.toPattern + delta, 0, newPatternSlot() >= 0 ? n : n - 1); break;
        case CToTrack:
            if (c.fromTrack == AllTracks) { say("ALL copies every track to the same track"); return; }
            c.toTrack = std::clamp(c.toTrack + delta, 0, Tracks - 1);
            break;
        default: return;
        }
        copyArmed = false;
    }
    void doCopy() {
        TrackCopy c = copySpec;
        const int n = int(project.patterns.size());
        const bool fresh = c.toPattern >= n;
        if (!fresh && c.toPattern == c.fromPattern && c.toTrack == c.fromTrack) { say("That's the same place: choose where it goes"); return; }
        if (!fresh && !copyArmed && copyOverwrites(project.patterns, c)) {
            copyArmed = true;
            std::string to = copyPlace(c.toPattern, c.toTrack);
            to[0] = char(toupper(to[0]));
            say(to + " has notes: A again replaces");
            return;
        }
        copyArmed = false;
        copyUndo = {};
        copyUndo.valid = true; copyUndo.made = fresh;
        if (fresh) {
            c.toPattern = addPattern();
            if (c.toPattern < 0) { copyUndo = {}; return; }
            project.patternLengths[size_t(c.toPattern)] = project.patternLengths[size_t(c.fromPattern)];   // a track copy starts at its own length
        } else {
            copyUndo.data = {project.patterns[size_t(c.toPattern)]};
            copyUndo.length = project.patternLengths[size_t(c.toPattern)];
        }
        copyUndo.pattern = c.toPattern;
        copyUndo.columns = project.columns;
        const PatternData& to = project.patterns[size_t(c.toPattern)];
        copyTracks(project.patterns, project.patternLengths, project.columns, c, [&](int r, int t, int col) {
            engine->push(editCommand(c.toPattern, r, {t, col}, to[size_t(r)][size_t(t)][size_t(col)]));
        });
        engine->push({Command::PatternLength, c.toPattern, project.patternLengths[size_t(c.toPattern)]});
        if (project.columns != copyUndo.columns) lanes = projectLanes(project);
        copySpec.toPattern = c.toPattern;
        say("Copied to " + copyPlace(c.toPattern, c.toTrack) + (fresh ? "; add it to the song with A+\x03\x01" : "") + " \x06 B+A undoes it");
    }
    void undoCopy() {
        if (!copyUndo.valid) { say("Nothing to undo: no copy yet"); return; }
        const int p = copyUndo.pattern;
        if (copyUndo.made) {
            const bool inSong = std::find(project.song.begin(), project.song.end(), p) != project.song.end();
            if (p != int(project.patterns.size()) - 1 || inSong) { say("Pattern " + two(p + 1) + " is in use now, so it stays"); return; }
            project.patterns.pop_back(); project.patternLengths.pop_back(); project.patternNames.resize(project.patterns.size());
            pat = std::min(pat, int(project.patterns.size()) - 1);
            copySpec.toPattern = newPatternSlot() >= 0 ? newPatternSlot() : copySpec.fromPattern;
            copySpec.fromPattern = std::min(copySpec.fromPattern, int(project.patterns.size()) - 1);
        } else {
            PatternData& data = project.patterns[size_t(p)];
            const PatternData& old = copyUndo.data[0];
            for (int r = 0; r < Rows; r++)
                for (int t = 0; t < Tracks; t++)
                    for (int col = 0; col < NoteColumns; col++) {
                        const Cell& was = old[size_t(r)][size_t(t)][size_t(col)];
                        if (sameCell(was, data[size_t(r)][size_t(t)][size_t(col)])) continue;
                        data[size_t(r)][size_t(t)][size_t(col)] = was;
                        engine->push(editCommand(p, r, {t, col}, was));
                    }
            project.patternLengths[size_t(p)] = copyUndo.length;
            engine->push({Command::PatternLength, p, copyUndo.length});
        }
        project.columns = copyUndo.columns;
        lanes = projectLanes(project);
        row = std::min(row, length() - 1);
        copyUndo = {}; copyArmed = false;
        say("Copy undone");
    }
    void copyButton(Btn b, Input& in) {
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        if (dx || dy) {
            if (in.held(A)) changeCopy(dx ? dx : -dy * (copyRow == CFromTrack || copyRow == CToTrack ? 4 : 8));
            else if (dy) copyRow = std::clamp(copyRow + dy, 0, CopyRows - 1);
            return;
        }
        if (b != A) return;
        if (in.held(B)) { bUsed = true; undoCopy(); }
        else if (copyRow == CGo) doCopy();
    }
    void drawCopy(Draw& d) {
        const TrackCopy& c = copySpec;
        const int n = int(project.patterns.size()), top = CellH * 2 + 8, vx = 16 + 15 * CellW, mapX = vx + 6 * CellW;
        d.textAt(16, top, "COPY", pal::amber);
        d.textAt(16 + 6 * CellW, top, "a track, or a whole pattern, to another place", pal::faint);
        auto map = [&](int pattern, int track, int y) {   // which tracks have notes, the chosen one ringed
            if (pattern >= n) { d.textAt(mapX, y, "EMPTY", pal::faint); return; }
            const auto used = tracksUsed(pattern);
            for (int t = 0; t < Tracks; t++) {
                if (t == track) d.fill(mapX + t * 13 - 2, y + 3, 14, 12, pal::amber);
                d.fill(mapX + t * 13, y + 5, 10, 8, used[size_t(t)] ? pal::blue : pal::key);
            }
        };
        int y = top + 2 * CellH + 4;
        std::string help;
        for (int r = 0; r < CopyRows; r++) {
            std::string label, value;
            bool dim = false;
            switch (CopyRow(r)) {
            case CFromPattern: label = "FROM PATTERN"; value = two(c.fromPattern + 1) + "  " + two(project.patternLengths[size_t(c.fromPattern)]) + " STEPS";
                help = "The pattern to copy from \x06 A+\x03\x01 another"; break;
            case CFromTrack: label = "  TRACK"; value = c.fromTrack == AllTracks ? "ALL" : two(c.fromTrack + 1);
                help = "ALL: the whole pattern and its length \x06 a track: all its columns"; break;
            case CToPattern: label = "TO PATTERN"; value = c.toPattern >= n ? "NEW (" + two(c.toPattern + 1) + ")" : two(c.toPattern + 1) + "  " + two(project.patternLengths[size_t(c.toPattern)]) + " STEPS";
                help = "Where it goes: past the last pattern is a new one"; break;
            case CToTrack: label = "  TRACK"; value = c.toTrack == AllTracks ? "ALL" : two(c.toTrack + 1); dim = c.fromTrack == AllTracks;
                help = dim ? "With ALL, every track goes to the same track" : "The track it goes to \x06 A+\x04\x05 by 4"; break;
            case CGo: label = "COPY"; help = copyArmed ? "A again replaces what's there" : "A copies \x06 B+A undoes the last copy"; break;
            default: break;
            }
            if (r == CToPattern || r == CGo) y += 10;
            const bool cur = r == copyRow;
            if (r == CGo) {
                d.textOn(16, y, copyArmed ? " A AGAIN TO REPLACE " : " COPY ", pal::bg, cur ? (copyArmed ? pal::red : pal::amber) : pal::dim);
            } else {
                if (cur) d.textOn(12, y, " " + label + " ", pal::bg, pal::amber); else d.textAt(16, y, label, pal::dim);
                d.textAt(vx, y, value, dim ? pal::faint : cur ? pal::text : pal::soft);
                if (r == CFromTrack) map(c.fromPattern, c.fromTrack, y);   // under the pattern: its tracks
                if (r == CToTrack) map(c.toPattern, c.toTrack, y);
            }
            if (cur) helpText = help;
            y += CellH + 6;
        }
        // What will happen, in words.
        y += 8;
        const bool fresh = c.toPattern >= n;
        std::string what;
        if (c.fromTrack == AllTracks) what = "Every track of pattern " + two(c.fromPattern + 1) + ", and its length, go to " + copyPlace(c.toPattern, AllTracks) + ".";
        else what = "Track " + two(c.fromTrack + 1) + " of pattern " + two(c.fromPattern + 1) + ", all its note columns, goes to " + copyPlace(c.toPattern, c.toTrack) + ".";
        for (const auto& line : wrap(what, size_t(Cols - 3))) { d.textAt(16, y, line, pal::soft); y += CellH + 2; }
        if (!fresh && c.toPattern == c.fromPattern && c.toTrack == c.fromTrack) d.textAt(16, y, "That's the same place: choose where it goes.", pal::faint);
        else if (!fresh && copyOverwrites(project.patterns, c)) d.textAt(16, y, "What's there now is replaced (B+A undoes it).", pal::gold);
        else if (fresh) d.textAt(16, y, "Then add it to the song: A+\x03\x01 on an entry.", pal::faint);
        drawInfo(d, helpText);
        drawHints(d, {{"\x04\x05", "choose"}, {"A+\x03\x01", "change"}, {"A", "copy"}, {"B+A", "undo"}, {"B", "back"}});
    }

    // ---- project: the overview ----
    void changeStrip(int dx, int dy) {
        switch (stripItem) {
        case STempo: project.bpm = std::clamp(project.bpm + (dx ? dx : -dy * 10), 40, 240); engine->push({Command::Tempo, project.bpm}); break;   // synced samples follow
        case SSwing: project.swing = std::clamp(project.swing + (dx ? dx : -dy * 5), 50, 75); engine->push({Command::Swing, project.swing}); break;
        case SMaster: project.volume = std::clamp(project.volume + (dx ? dx : -dy * 5), 0, 100); engine->push({Command::Volume, project.volume}); break;
        case SNewLength: {   // A+◀▶ by a step; A+▲▼ jumps between the usual lengths
            int& n = project.newPatternLength;
            if (dx) n = std::clamp(n + dx, 1, Rows);
            else {
                static const int usual[] = {8, 16, 32, 48, 64};
                if (dy < 0) { for (int u : usual) if (u > n) { n = u; break; } }
                else { for (int i = 4; i >= 0; i--) if (usual[i] < n) { n = usual[i]; break; } }
            }
            break;
        }
        }
    }
    int listRows() const { return int(project.patterns.size()) + (int(project.patterns.size()) < MaxPatterns ? 1 : 0); }
    int songUses(int p) const { return int(std::count(project.song.begin(), project.song.end(), p)); }
    // A track in one pattern: how many notes it has, and the instrument it plays most (-1 if none).
    int notesIn(int p, int t) const { int n = 0; for (const auto& r : project.patterns[size_t(p)]) for (const auto& c : r[size_t(t)]) if (c.note >= 0) n++; return n; }
    int mainInstrument(int p, int t) const {
        std::array<int, Instruments> n{};
        for (const auto& r : project.patterns[size_t(p)]) for (const auto& c : r[size_t(t)]) if (c.note >= 0 && c.instrument >= 0) n[size_t(c.instrument)]++;
        const auto most = std::max_element(n.begin(), n.end());
        return *most ? int(most - n.begin()) : -1;
    }
    bool columnUsed(int t, int col) const {
        for (const auto& data : project.patterns) for (const auto& r : data) if (cellUsed(r[size_t(t)][size_t(col)])) return true;
        return false;
    }
    void openPatternAt(int p, int track = -1) {
        pat = p; row = std::min(row, length() - 1);
        if (track >= 0) for (size_t l = 0; l < lanes.size(); l++) if (lanes[l].track == track) { lane = int(l); break; }
        screen = ScrPattern;
    }
    void newPatternFromList() {
        const int n = addPattern();
        if (n < 0) return;
        listRow = n;
        say("Pattern " + two(n + 1) + ": " + std::to_string(project.newPatternLength) + " steps \x06 X names it");
    }
    // B+A twice on a pattern the song doesn't play: it goes, and the later ones move up a number.
    void deletePattern(int p) {
        const int n = int(project.patterns.size());
        if (n <= 1) { say("A project needs one pattern"); return; }
        if (songUses(p)) { say("The song plays it: take it out of the song first"); return; }
        if (deleteArmed != p) { deleteArmed = p; say("B+A again deletes pattern " + two(p + 1) + patternLabel(p)); return; }
        deleteArmed = -1;
        if (engine->playing) engine->push({Command::Stop});
        project.patterns.erase(project.patterns.begin() + p);
        project.patternLengths.erase(project.patternLengths.begin() + p);
        project.patternNames.resize(size_t(n));
        project.patternNames.erase(project.patternNames.begin() + p);
        patternMotionRow(n - 1);   // sized to the patterns before the one going
        project.patternMotions.erase(project.patternMotions.begin() + p);
        for (int i = p; i < n - 1; i++) engine->push({Command::CopyPattern, i + 1, i});
        for (int& e : project.song) if (e > p) e--;
        sendSong();
        if (pat > p || pat >= n - 1) pat = std::max(0, pat - 1);
        row = std::min(row, length() - 1);
        copyUndo = {};
        listRow = std::min(listRow, listRows() - 1);
        projLevel = 0;
        say("Pattern deleted; the ones after it moved up");
    }
    enum PatternRow { PRName, PRLength, PRTracks };            // in a pattern; tracks follow
    enum TrackRow { TRName, TRColumns, TRMotion, TRFx1, TRFx2, TRCopy, TRClear, TrackRows };
    int fxField = 0;   // on an FX row: 0 its type, 1-3 its settings
    void enterPattern(int p) { projLevel = 1; projPattern = p; patRow = PRTracks; patTop = 0; deleteArmed = -1; }
    void enterTrack(int t) { projLevel = 2; projTrack = t; trackRow = TRName; clearArmed = false; }
    // From the Pattern screen's track title: this pattern's track page (X there comes back).
    void openTrackPage(int t) {
        onTitle = false; screen = ScrProject; onStrip = false; listRow = pat;
        enterPattern(pat); patRow = PRTracks + t; enterTrack(t);
    }
    // Out of the overview into the editor: X, so A and B stay for going in and out.
    void editFromProject() {
        if (projLevel == 0) { if (listRow < int(project.patterns.size())) openPatternAt(listRow); }
        else if (projLevel == 1) openPatternAt(projPattern, patRow >= PRTracks ? patRow - PRTracks : -1);
        else openPatternAt(projPattern, projTrack);
    }
    void changeColumns(int t, int dir) {
        int& c = project.columns[size_t(t)];
        if (dir > 0) { if (c < NoteColumns) c++; else { say("Four note columns is the most"); return; } }
        else if (c > 1) { if (columnUsed(t, c - 1)) { say("Column " + std::to_string(c) + " has notes in a pattern: clear it first"); return; } c--; }
        lanes = projectLanes(project);
        lane = std::min(lane, int(lanes.size()) - 1);
    }
    void sendTrackFx(int t, int k) { const TrackFxSlot& f = project.trackFx[size_t(t)][size_t(k)]; engine->push({Command::TrackEffect, t, k, f.type, f.a, f.b, f.c}); }
    // A+◀▶ on an effect: its type (a new one starts at its usual settings), or the chosen setting
    // by one; A+▲▼ by ten (by one for a list such as a TIME or a TYPE).
    void changeTrackFx(int t, int k, int dx, int dy) {
        TrackFxSlot& f = project.trackFx[size_t(t)][size_t(k)];
        if (f.type == TFOff) fxField = 0;   // an empty slot: only its type to choose
        if (fxField == 0) {
            const int step = dx ? dx : -dy;
            f = trackFxDefaults((f.type + step + TrackFxTypes) % TrackFxTypes);
        } else {
            const int n = fxField - 1, max = trackFxMax(f.type, n);
            int& v = n == 0 ? f.a : n == 1 ? f.b : f.c;
            v = std::clamp(v + (dx ? dx : -dy * (max > 10 ? 10 : 1)), 0, max);
        }
        sendTrackFx(t, k);
    }
    void clearTrackIn(int p, int t) {
        PatternData& data = project.patterns[size_t(p)];
        for (int r = 0; r < Rows; r++) for (int c = 0; c < NoteColumns; c++) {
            Cell& x = data[size_t(r)][size_t(t)][size_t(c)];
            if (!cellUsed(x) && x.note == -1) continue;
            x = Cell{};
            engine->push(editCommand(p, r, {t, c}, x));
        }
        say("Track " + two(t + 1) + " cleared in pattern " + two(p + 1));
    }
    void projectButton(Btn b, Input& in) {
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        if (!(b == A && in.held(B)) && b != B) deleteArmed = -1;
        if (b == X) { editFromProject(); return; }
        if (onStrip) {
            if (dx || dy) {
                if (in.held(A)) changeStrip(dx, dy);
                else if (dx) stripItem = std::clamp(stripItem + dx, 0, StripItems - 1);
                else if (dy > 0) onStrip = false;
            }
            return;
        }
        if (projLevel == 0) {
            listRow = std::clamp(listRow, 0, listRows() - 1);
            const bool onNew = listRow >= int(project.patterns.size());
            if (dx || dy) {
                if (in.held(A)) {   // the pattern's length: by a step, or a bar (16) with ▲▼
                    aUsed = true;
                    if (onNew) return;
                    int& len = project.patternLengths[size_t(listRow)];
                    len = std::clamp(dx ? len + dx : (dy < 0 ? (len / 16 + 1) * 16 : ((len - 1) / 16) * 16), 1, Rows);
                    engine->push({Command::PatternLength, listRow, len});
                } else if (dy < 0 && listRow == 0) onStrip = true;
                else if (dy) listRow = std::clamp(listRow + dy, 0, listRows() - 1);
                return;
            }
            if (b != A) return;
            if (in.held(B)) { bUsed = true; if (!onNew) deletePattern(listRow); }
            else if (in.held(Y)) { if (!onNew) openCopy(listRow); }
            else if (onNew) { newPatternFromList(); aUsed = true; }
            return;   // a plain A goes in when it's let go (A+◀▶ is the length)
        }
        if (projLevel == 1) {
            const int rows = PRTracks + Tracks;
            if (dx || dy) {
                if (in.held(A)) {
                    aUsed = true;
                    if (patRow == PRLength) {
                        int& len = project.patternLengths[size_t(projPattern)];
                        len = std::clamp(dx ? len + dx : (dy < 0 ? (len / 16 + 1) * 16 : ((len - 1) / 16) * 16), 1, Rows);
                        engine->push({Command::PatternLength, projPattern, len});
                    }
                } else if (dy < 0 && patRow == 0) onStrip = true;
                else if (dy) patRow = std::clamp(patRow + dy, 0, rows - 1);
                return;
            }
            if (b != A || in.held(B) || in.held(Y)) return;
            if (patRow == PRName) openKeyboard(patternName(projPattern), KPattern, projPattern);
            else if (patRow >= PRTracks) { enterTrack(patRow - PRTracks); aUsed = true; }
            return;
        }
        // projLevel 2: one track of one pattern.
        const bool onFx = trackRow == TRFx1 || trackRow == TRFx2;
        if (dx || dy) {
            if (in.held(A)) {
                aUsed = true;
                if (trackRow == TRColumns) changeColumns(projTrack, dx ? dx : -dy);
                else if (trackRow == TRMotion) {   // none, then every motion there is
                    std::vector<int> options{-1};
                    for (int m = 0; m < Motions; m++) if (project.motions[size_t(m)].used) options.push_back(m);
                    int& setting = patternMotionRow(projPattern)[size_t(projTrack)];
                    int at = 0; for (size_t i = 0; i < options.size(); i++) if (options[i] == setting) at = int(i);
                    setting = options[size_t((at + (dx ? dx : -dy) + int(options.size())) % int(options.size()))];
                    engine->push({Command::PatternMotion, projPattern, projTrack, setting});
                }
                else if (onFx) changeTrackFx(projTrack, trackRow - TRFx1, dx, dy);
            }
            else if (dy < 0 && trackRow == 0) onStrip = true;
            else if (dy) {
                trackRow = std::clamp(trackRow + dy, 0, TrackRows - 1); clearArmed = false;
                if (trackRow == TRFx1 || trackRow == TRFx2) if (project.trackFx[size_t(projTrack)][size_t(trackRow - TRFx1)].type == TFOff) fxField = 0;
            }
            else if (onFx) {   // ◀▶ along the effect: its type, then its three settings
                const TrackFxSlot& f = project.trackFx[size_t(projTrack)][size_t(trackRow - TRFx1)];
                fxField = std::clamp(fxField + dx, 0, f.type == TFOff ? 0 : 3);
            }
            return;
        }
        if (b == A && in.held(B) && onFx) {   // B+A: the slot off
            bUsed = true;
            project.trackFx[size_t(projTrack)][size_t(trackRow - TRFx1)] = {};
            sendTrackFx(projTrack, trackRow - TRFx1); fxField = 0;
            return;
        }
        if (b != A || in.held(B) || in.held(Y)) return;
        switch (trackRow) {
        case TRName: openKeyboard(project.trackNames[size_t(projTrack)], KTrack, projTrack); break;
        case TRMotion: {
            const int m = patternMotionRow(projPattern)[size_t(projTrack)];
            if (m >= 0) openMotion(m, ScrProject); else say("No motion: A+\x03\x01 picks one");
            break;
        }
        case TRCopy:
            openCopy(projPattern);
            copySpec.fromTrack = copySpec.toTrack = projTrack;
            break;
        case TRClear:
            if (!clearArmed) { clearArmed = true; say("A again clears track " + two(projTrack + 1) + " in pattern " + two(projPattern + 1)); }
            else { clearArmed = false; clearTrackIn(projPattern, projTrack); }
            break;
        default: break;
        }
    }
    void drawProject(Draw& d) {
        const int top = CellH * 2 + 6;
        d.textAt(8, top, fit(name, 26), pal::amber);
        d.textAt(8 + 27 * CellW, top, "MENU: save, open...", pal::faint);
        // The strip: tempo, swing, master and where new patterns start.
        const std::string items[] = {std::to_string(project.bpm) + " BPM", "SWING " + (project.swing == 50 ? std::string("OFF") : std::to_string(project.swing) + "%"),
                                     "MASTER " + std::to_string(project.volume) + "%", "NEW " + std::to_string(project.newPatternLength) + " STEPS"};
        int x = 8;
        const int sy = top + CellH + 6;
        for (int i = 0; i < StripItems; i++) {
            const bool cur = onStrip && stripItem == i;
            if (cur) d.textOn(x, sy, " " + items[i] + " ", pal::bg, pal::amber); else d.textAt(x + CellW, sy, items[i], pal::text);
            x += int(items[i].size() + 3) * CellW;
        }
        d.fill(0, sy + CellH + 4, ScreenW, 1, pal::line);
        // Where you are: PATTERNS, then the pattern, then the track.
        const int ty = sy + CellH + 10;
        projPattern = std::clamp(projPattern, 0, int(project.patterns.size()) - 1);
        std::string crumb = "PATTERNS";
        if (projLevel >= 1) crumb += " \x01 " + two(projPattern + 1) + (patternName(projPattern).empty() ? "" : " " + patternName(projPattern));
        if (projLevel >= 2) crumb += " \x01 TRACK " + two(projTrack + 1) + (project.trackNames[size_t(projTrack)].empty() ? "" : " " + project.trackNames[size_t(projTrack)]);
        d.textOn(8, ty, " " + fit(crumb, 48) + " ", pal::bg, pal::amber);
        const int rows = 12, ly = ty + CellH + 6;
        std::string help;
        std::vector<Hint> hints;
        if (projLevel == 0) {
            listRow = std::clamp(listRow, 0, listRows() - 1);
            listTop = std::clamp(listTop, std::max(0, listRow - rows + 1), listRow);
            for (int i = 0; i < rows && listTop + i < listRows(); i++) {
                const int r = listTop + i, y = ly + i * CellH;
                const bool cur = !onStrip && r == listRow;
                if (cur) d.fill(0, y, ScreenW, CellH, pal::select);
                if (r >= int(project.patterns.size())) {
                    d.textAt(8 + 3 * CellW, y, "+ NEW PATTERN (" + std::to_string(project.newPatternLength) + " STEPS)", cur ? pal::amber : pal::faint);
                    if (cur) help = "A adds a pattern at the NEW length above";
                    continue;
                }
                const std::string& nm = patternName(r);
                const int len = project.patternLengths[size_t(r)], uses = songUses(r);
                d.textAt(8, y, two(r + 1), r == pat ? pal::amber : cur ? pal::text : pal::faint);
                d.textAt(8 + 3 * CellW, y, nm.empty() ? "-" : nm, nm.empty() ? pal::faint : cur ? pal::amber : pal::gold);
                d.textAt(8 + 20 * CellW, y, two(len) + (len % 16 == 0 ? " \x06 " + std::to_string(len / 16) + "B" : std::string("    ")), cur ? pal::soft : pal::dim);
                const auto used = tracksUsed(r);
                for (int t = 0; t < Tracks; t++) d.fill(8 + 29 * CellW + t * 11, y + 5, 9, 8, used[size_t(t)] ? (cur ? pal::amber : pal::blue) : pal::key);
                d.textAt(8 + 44 * CellW, y, uses ? "x" + std::to_string(uses) : "--", uses ? pal::soft : pal::faint);
                if (cur) help = deleteArmed == r ? "B+A again deletes it" : "A goes in \x06 A+\x03\x01 length \x06 Y+A copy \x06 B+A delete";
            }
            hints = {{"A", "go in"}, {"X", "edit"}, {"A+\x03\x01", "length"}, {"START", "play"}};
        } else if (projLevel == 1) {
            const int all = PRTracks + Tracks;
            patRow = std::clamp(patRow, 0, all - 1);
            patTop = std::clamp(patTop, std::max(0, patRow - rows + 1), patRow);
            for (int i = 0; i < rows && patTop + i < all; i++) {
                const int r = patTop + i, y = ly + i * CellH;
                const bool cur = !onStrip && r == patRow;
                if (cur) d.fill(0, y, ScreenW, CellH, pal::select);
                if (r == PRName) {
                    d.textAt(8, y, "NAME", cur ? pal::text : pal::dim);
                    d.textAt(8 + 9 * CellW, y, patternName(projPattern).empty() ? "-" : patternName(projPattern), cur ? pal::amber : pal::gold);
                    if (cur) help = "A names this pattern";
                } else if (r == PRLength) {
                    const int len = project.patternLengths[size_t(projPattern)];
                    d.textAt(8, y, "LENGTH", cur ? pal::text : pal::dim);
                    d.textAt(8 + 9 * CellW, y, std::to_string(len) + " STEPS" + (len % 16 == 0 ? " \x06 " + std::to_string(len / 16) + (len == 16 ? " BAR" : " BARS") : std::string()), cur ? pal::text : pal::soft);
                    if (cur) help = "A+\x03\x01 by a step \x06 A+\x04\x05 by a bar";
                } else {
                    const int t = r - PRTracks, notes = notesIn(projPattern, t), mi = mainInstrument(projPattern, t);
                    const std::string& tn = project.trackNames[size_t(t)];
                    d.textAt(8, y, two(t + 1), cur ? pal::text : pal::faint);
                    d.textAt(8 + 3 * CellW, y, tn.empty() ? "-" : tn, tn.empty() ? pal::faint : cur ? pal::amber : pal::gold);
                    d.textAt(8 + 20 * CellW, y, notes ? std::to_string(notes) + (notes == 1 ? " NOTE" : " NOTES") : "empty", notes ? (cur ? pal::soft : pal::dim) : pal::faint);
                    if (mi >= 0) d.textAt(8 + 30 * CellW, y, fit(two(mi + 1) + " " + instrumentName(mi), 21), cur ? pal::text : pal::soft);
                    if (cur) help = "A goes into track " + two(t + 1) + " \x06 X edits it";
                }
            }
            hints = {{"A", "go in"}, {"X", "edit"}, {"B", "back"}, {"START", "play"}};
        } else {
            const std::string& tn = project.trackNames[size_t(projTrack)];
            const int notes = notesIn(projPattern, projTrack), mi = mainInstrument(projPattern, projTrack), cols = project.columns[size_t(projTrack)];
            const std::string labels[] = {"NAME", "NOTE COLUMNS", "MOTION", "FX 1", "FX 2", "COPY", "CLEAR"};
            int y = ly;
            for (int r = 0; r < TrackRows; r++) {
                const bool cur = !onStrip && r == trackRow, fx = r == TRFx1 || r == TRFx2;
                const int h = fx ? 2 * CellH + 4 : CellH + 4;
                if (cur) d.fill(0, y - 2, ScreenW, h, pal::select);
                d.textAt(8, y, labels[r], cur ? pal::text : pal::dim);
                const int vx = 8 + 14 * CellW;
                if (fx) {   // the type, then its three settings underneath; the chosen part lit
                    const TrackFxSlot& f = project.trackFx[size_t(projTrack)][size_t(r - TRFx1)];
                    const std::string type = trackFxName(f.type);
                    if (cur && fxField == 0) d.textOn(vx - CellW, y, " " + type + " ", pal::bg, pal::amber);
                    else d.textAt(vx, y, type, f.type ? pal::gold : pal::faint);
                    if (f.type) {
                        int px = vx;
                        for (int k = 0; k < 3; k++) {
                            const int v = k == 0 ? f.a : k == 1 ? f.b : f.c;
                            const std::string part = std::string(trackFxParam(f.type, k)) + " " + trackFxValue(f.type, k, v);
                            if (cur && fxField == k + 1) d.textOn(px - 4, y + CellH, " " + part + " ", pal::bg, pal::amber);
                            else d.textAt(px, y + CellH, part, cur ? pal::text : pal::soft);
                            px += int(part.size() + 2) * CellW;
                        }
                    }
                } else {
                    const int tm = patternMotionRow(projPattern)[size_t(projTrack)];
                    const std::string value = r == TRName ? (tn.empty() ? "-" : tn) : r == TRColumns ? std::to_string(cols) : r == TRMotion ? (tm < 0 ? "NONE" : motionLabel(tm) + " \x06 " + motionEngineName(project.motions[size_t(tm)].engine)) : r == TRCopy ? "to another pattern or track" : clearArmed ? "A AGAIN TO CLEAR" : "its notes in this pattern";
                    d.textAt(vx, y, value, r == TRClear && clearArmed ? pal::red : r == TRName && !tn.empty() ? pal::gold : cur ? pal::text : pal::soft);
                }
                y += h;
            }
            const int iy = y + 6;
            d.textAt(8, iy, "IN PATTERN " + two(projPattern + 1) + ": " + (notes ? std::to_string(notes) + (notes == 1 ? " note" : " notes") : std::string("no notes")) + (mi >= 0 ? ", mostly " + two(mi + 1) + " " + instrumentName(mi) : std::string()), pal::soft);
            d.textAt(8, iy + CellH + 2, "Name, columns, effects: the same in every pattern.", pal::faint);
            static const char* trackHelp[] = {"A names this track (in every pattern)", "A+\x03\x01 adds or takes off a note column", "Runs from step 1, this pattern \x06 A+\x03\x01 picks \x06 A edits", "", "", "A opens Copy, from this track", "A twice clears it in this pattern"};
            help = trackHelp[std::clamp(trackRow, 0, TrackRows - 1)];
            const bool onFx = trackRow == TRFx1 || trackRow == TRFx2;
            if (onFx && project.trackFx[size_t(projTrack)][size_t(trackRow - TRFx1)].type == TFOff) fxField = 0;
            if (onFx) help = fxField == 0 ? "A+\x03\x01 picks the effect \x06 \x03\x01 its settings \x06 B+A off" : "A+\x03\x01 by 1, A+\x04\x05 by 10 \x06 \x03\x01 the next setting";
            hints = onFx ? std::vector<Hint>{{"\x03\x01", "part"}, {"A+\x03\x01", "change"}, {"B+A", "off"}, {"X", "edit"}, {"B", "back"}}
                         : std::vector<Hint>{{"A", trackRow == TRColumns || trackRow == TRMotion ? "+\x03\x01 change" : "do it"}, {"X", "edit"}, {"B", "back"}, {"START", "play"}};
        }
        if (onStrip) {
            static const char* stripHelp[] = {"Tempo \x06 A+\x03\x01 by 1, A+\x04\x05 by 10", "Delays every other step: off is straight, 66% a triplet feel",
                                              "The whole mix \x06 A+\x04\x05 by 5", "Where new patterns start \x06 A+\x04\x05 8, 16, 32, 48, 64"};
            help = stripHelp[stripItem];
            hints = {{"\x03\x01", "choose"}, {"A+\x03\x01", "change"}, {"\x05", "back down"}, {"START", "play"}};
        }
        drawInfo(d, help);
        drawHints(d, hints);
    }

    // ---- Motion: up to four of an instrument's controls, a value a step, in time with the pattern ----
    static std::array<int, Tracks> noMotionRow() { std::array<int, Tracks> a{}; a.fill(-1); return a; }
    std::array<int, Tracks>& patternMotionRow(int p) {
        if (project.patternMotions.size() < project.patterns.size()) project.patternMotions.resize(project.patterns.size(), noMotionRow());
        return project.patternMotions[size_t(p)];
    }
    void noMotions(int p) { patternMotionRow(p) = noMotionRow(); for (int t = 0; t < Tracks; t++) engine->push({Command::PatternMotion, p, t, -1}); }
    int instEngine() const { const InstrumentSpec& s = project.instruments[size_t(inst)]; return s.isSynth() ? s.synth.engine : MotionSamples; }
    std::vector<int> motionsFor(int engineKind) const {
        std::vector<int> list;
        for (int m = 0; m < Motions; m++) if (project.motions[size_t(m)].used && project.motions[size_t(m)].engine == engineKind) list.push_back(m);
        return list;
    }
    std::string motionLabel(int m) const {
        if (m < 0) return "NONE";
        const std::string& n = project.motionNames[size_t(m)];
        return "M" + two(m + 1) + (n.empty() ? "" : " " + n);
    }
    static const char* motionEngineName(int engineKind) { return engineKind == MotionSamples ? "SAMPLE" : synthEngineName(engineKind); }
    void sendMotionSettings(int m) { const Motion& mo = project.motions[size_t(m)]; engine->push({Command::MotionSettings, m, int(mo.used), mo.engine, mo.length}); }
    void sendMotionLane(int m, int l) {
        const MotionLane& lane = project.motions[size_t(m)].lanes[size_t(l)];
        engine->push({Command::MotionLaneSet, m, l, lane.target, int(lane.glide)});
        for (int st = 0; st < MotionSteps; st++) engine->push({Command::MotionStepEdit, m, l, st, lane.values[size_t(st)]});
    }
    void sendMotion(int m) { sendMotionSettings(m); for (int l = 0; l < MotionLanes; l++) sendMotionLane(m, l); }
    // A new motion for this instrument's engine, in the first free slot; -1 if all 32 are used.
    int addMotion() {
        for (int m = 0; m < Motions; m++) if (!project.motions[size_t(m)].used) {
            project.motions[size_t(m)] = newMotion(instEngine());
            project.motionNames[size_t(m)].clear();
            sendMotion(m);
            return m;
        }
        say("32 motions is the most");
        return -1;
    }
    // Gone: and every track that ran it runs none. M steps that named it do nothing.
    void deleteMotion(int m) {
        project.motions[size_t(m)] = Motion{};
        project.motionNames[size_t(m)].clear();
        sendMotion(m);
        for (size_t p = 0; p < project.patterns.size(); p++) for (int t = 0; t < Tracks; t++)
            if (patternMotionRow(int(p))[size_t(t)] == m) { patternMotionRow(int(p))[size_t(t)] = -1; engine->push({Command::PatternMotion, int(p), t, -1}); }
    }
    void openMotion(int m, Screen from) { motionSlot = m; motionReturn = from; motionRow = -1; motionCol = 0; motionTop = 0; motionListOpen = false; screen = ScrMotion; aUsed = true; }
    // What a control is on the instrument now: where a lane's first value starts.
    int instrumentValue(int engineKind, int target) const {
        const InstrumentSpec& s = project.instruments[size_t(inst)];
        const bool same = instEngine() == engineKind;
        if (target >= 0 && target < EngineControlCount) return same ? s.synth.controls[size_t(target)] : engineControls(engineKind)[target].def;
        switch (target) {
        case MotionTimbre: return same ? s.synth.timbre : 50;
        case MotionColour: return same ? s.synth.colour : 50;
        case MotionHarmonics: return same ? s.synth.harmonics : 50;
        case MotionPosition: return same ? s.synth.position : 50;
        case MotionLowPass: return same && s.fx.filter == 1 ? s.fx.cutoff : 100;
        case MotionHighPass: return same && s.fx.filter == 2 ? s.fx.cutoff : 0;
        case MotionDelay: return same ? s.fx.send : 0;
        case MotionReverb: return same ? s.fx.reverb : 0;
        case MotionVolume: return 100;
        default: return 50;   // pan: the middle
        }
    }
    int laneStart(const Motion& mo, int l, int step) const {
        for (int st = step - 1; st >= 0; st--) if (mo.lanes[size_t(l)].values[size_t(st)] != MotionBlank) return mo.lanes[size_t(l)].values[size_t(st)];
        return instrumentValue(mo.engine, mo.lanes[size_t(l)].target);
    }
    static std::string motionValueText(const Motion& mo, int l, int v) {
        if (v == MotionBlank) return "---";
        const int target = mo.lanes[size_t(l)].target;
        if (target >= 0 && target < EngineControlCount && mo.engine >= 0 && engineControls(mo.engine)[target].options[0]) {   // a switch: its position's name
            std::string names = engineControls(mo.engine)[target].options; int at = v - engineControls(mo.engine)[target].min;
            size_t from = 0; while (at-- > 0 && from != std::string::npos) { from = names.find('|', from); if (from != std::string::npos) from++; }
            if (from == std::string::npos) return "?";
            return upper(names.substr(from, std::min(names.find('|', from), names.size()) - from)).substr(0, 5);
        }
        if (target == MotionPan) return v == 50 ? "MID" : v < 50 ? "L" + std::to_string(50 - v) : "R" + std::to_string(v - 50);
        return v < 0 ? std::to_string(v) : three(v);
    }
    void toggleGlide() {
        MotionLane& lane = project.motions[size_t(motionSlot)].lanes[size_t(motionCol)];
        if (lane.target < 0) { say("Pick a control for this lane first: A+\x03\x01"); return; }
        lane.glide = !lane.glide; sendMotionLane(motionSlot, motionCol);
        say(lane.glide ? "Glide: it slides into each value" : "Glide off: it jumps at each step");
    }
    void motionListButton(Btn b, Input& in) {
        const auto list = motionsFor(instEngine());
        const int items = int(list.size()) + 1;   // then New
        motionListItem = std::clamp(motionListItem, 0, items - 1);
        if (b == Up || b == Down) { motionListItem = std::clamp(motionListItem + (b == Down ? 1 : -1), 0, items - 1); motionDeleteArmed = -1; return; }
        if (b == X) { hearInstrument(); return; }
        if (b != A) return;
        const bool isNew = motionListItem == int(list.size());
        if (in.held(B)) {   // B+A twice: delete it
            bUsed = true;
            if (isNew) return;
            const int m = list[size_t(motionListItem)];
            if (motionDeleteArmed != m) { motionDeleteArmed = m; say("B+A again deletes " + motionLabel(m)); return; }
            motionDeleteArmed = -1; deleteMotion(m); say("Motion deleted");
            return;
        }
        if (isNew) { const int m = addMotion(); if (m >= 0) { openMotion(m, ScrInstrument); say("New motion M" + two(m + 1) + ": pick its controls, then write steps"); } return; }
        openMotion(list[size_t(motionListItem)], ScrInstrument);
    }
    void drawMotionList(Draw& d) {
        const auto list = motionsFor(instEngine());
        const int items = int(list.size()) + 1, shown = std::min(items, 9);
        const int w = 460, rowH = 30, h = 70 + shown * rowH + 10, x = (ScreenW - w) / 2, y = 84;
        motionListItem = std::clamp(motionListItem, 0, items - 1);
        const int topItem = std::clamp(motionListItem - shown + 1, 0, std::max(0, items - shown));
        drawOverlayBox(d, x, y, w, h);
        d.textAt(x + 16, y + 12, fit(two(inst + 1) + " \x06 " + instrumentName(inst), 30), pal::amber);
        d.textAt(x + 16, y + 36, std::string(motionEngineName(instEngine())) + " MOTIONS: ANY " + motionEngineName(instEngine()) + " CAN USE THEM", pal::dim);
        for (int i = 0; i < shown; i++) {
            const int item = topItem + i, ry = y + 66 + i * rowH;
            const bool cur = item == motionListItem;
            if (cur) d.fill(x + 8, ry - 4, w - 16, CellH + 8, motionDeleteArmed >= 0 && item < int(list.size()) && list[size_t(item)] == motionDeleteArmed ? pal::red : pal::amber);
            if (item == int(list.size())) { d.textAt(x + 16, ry, "+ New motion", cur ? pal::bg : pal::green); continue; }
            const int m = list[size_t(item)];
            const Motion& mo = project.motions[size_t(m)];
            d.textAt(x + 16, ry, fit(motionLabel(m), 20), cur ? pal::bg : pal::text);
            std::string lanes;
            for (const auto& lane : mo.lanes) if (lane.target >= 0) lanes += (lanes.empty() ? "" : ", ") + std::string(motionTargetName(mo.engine, lane.target));
            d.textAt(x + 16 + 21 * CellW, ry, fit(std::to_string(mo.length) + " \x06 " + (lanes.empty() ? "no controls" : lanes), 14), cur ? pal::bg : pal::faint);
        }
        drawInfo(d, "A opens one \x06 B+A twice deletes it");
        drawHints(d, {{"\x04\x05", "choose"}, {"A", "open"}, {"B+A", "delete"}, {"X", "hear"}, {"B", "close"}});
    }
    void motionButton(Btn b, Input& in) {
        Motion& mo = project.motions[size_t(motionSlot)];
        if (!mo.used) { screen = motionReturn; return; }
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        if ((dx || dy) && in.held(A)) { aUsed = true; editMotion(mo, dx, dy); return; }
        if (dx || dy) {
            if (dy) { motionRow = std::clamp(motionRow + dy, -2, mo.length - 1); if (motionRow == -2) motionCol = std::min(motionCol, 1); }
            else { const int cols = motionRow == -2 ? 2 : MotionLanes; motionCol = (motionCol + dx + cols) % cols; }
            return;
        }
        switch (b) {
        case A:
            if (in.held(B)) { bUsed = true; clearMotionField(mo); break; }
            if (motionRow == -2 && motionCol == 0) { openKeyboard(project.motionNames[size_t(motionSlot)], KMotion, motionSlot); aUsed = true; }
            else if (motionRow >= 0) {   // A on a blank step writes where the lane already is
                MotionLane& lane = mo.lanes[size_t(motionCol)];
                if (lane.target < 0) { say("Pick a control for this lane first: \x04 then A+\x03\x01"); aUsed = true; break; }
                if (lane.values[size_t(motionRow)] == MotionBlank) {
                    lane.values[size_t(motionRow)] = laneStart(mo, motionCol, motionRow);
                    engine->push({Command::MotionStepEdit, motionSlot, motionCol, motionRow, lane.values[size_t(motionRow)]});
                }
            }
            break;
        case X: hearInstrument(); break;
        default: break;
        }
    }
    void editMotion(Motion& mo, int dx, int dy) {
        if (motionRow == -2) {
            if (motionCol == 1) { mo.length = std::clamp(mo.length + (dx ? dx : -dy * 4), 1, MotionSteps); sendMotionSettings(motionSlot); }
            return;
        }
        MotionLane& lane = mo.lanes[size_t(motionCol)];
        if (motionRow == -1) {   // the lane's control: none, then the engine's list
            const int n = motionTargetCount(mo.engine);
            int at = -1;
            for (int i = 0; i < n; i++) if (motionTargetAt(mo.engine, i) == lane.target) at = i;
            at = (at + 1 + (dx ? dx : -dy) + n + 1) % (n + 1) - 1;
            lane.target = at < 0 ? -1 : motionTargetAt(mo.engine, at);
            for (int& v : lane.values) if (v != MotionBlank) v = lane.target < 0 ? MotionBlank : std::clamp(v, motionTargetMin(mo.engine, lane.target), motionTargetMax(mo.engine, lane.target));
            sendMotionLane(motionSlot, motionCol);
            return;
        }
        if (lane.target < 0) { say("Pick a control for this lane first: \x04 then A+\x03\x01"); return; }
        int& v = lane.values[size_t(motionRow)];
        const int low = motionTargetMin(mo.engine, lane.target), high = motionTargetMax(mo.engine, lane.target);
        if (v == MotionBlank) v = laneStart(mo, motionCol, motionRow);
        v = std::clamp(v + (dx ? dx : -dy * (high - low > 20 ? 10 : 1)), low, high);
        engine->push({Command::MotionStepEdit, motionSlot, motionCol, motionRow, v});
    }
    void clearMotionField(Motion& mo) {
        if (motionRow == -2) return;
        MotionLane& lane = mo.lanes[size_t(motionCol)];
        if (motionRow == -1) { lane = MotionLane{}; sendMotionLane(motionSlot, motionCol); say("Lane cleared"); return; }
        lane.values[size_t(motionRow)] = MotionBlank;
        engine->push({Command::MotionStepEdit, motionSlot, motionCol, motionRow, MotionBlank});
    }
    void drawMotion(Draw& d) {
        const Motion& mo = project.motions[size_t(motionSlot)];
        motionRow = std::min(motionRow, mo.length - 1);
        const int top = CellH * 2 + 6;
        d.textAt(16, top, fit(motionLabel(motionSlot) + " \x06 " + motionEngineName(mo.engine) + " MOTION", 50), pal::amber);
        // The settings line.
        const std::string name = project.motionNames[size_t(motionSlot)];
        const std::string settings[] = {"NAME " + (name.empty() ? std::string("-") : name), "LENGTH " + two(mo.length)};
        int x = 16;
        const int y0 = top + CellH + 8;
        for (int c = 0; c < 2; c++) {
            if (motionRow == -2 && motionCol == c) d.textOn(x, y0, settings[c], pal::bg, pal::amber); else d.textAt(x, y0, settings[c], pal::text);
            x += int(settings[c].size() + 3) * CellW;
        }
        // The lanes: their controls, then a value (or ---) a step.
        const int laneX0 = 16 + 4 * CellW, laneW = 12 * CellW;
        const int gy = y0 + CellH + 10;
        d.textAt(16, gy, "STP", pal::faint);
        for (int l = 0; l < MotionLanes; l++) {
            const MotionLane& lane = mo.lanes[size_t(l)];
            const std::string head = lane.target < 0 ? "-" : fit(motionTargetName(mo.engine, lane.target), 10) + (lane.glide ? "~" : "");
            const bool cur = motionRow == -1 && motionCol == l;
            if (cur) d.textOn(laneX0 + l * laneW, gy, head, pal::bg, pal::amber); else d.textAt(laneX0 + l * laneW, gy, head, lane.target < 0 ? pal::faint : pal::gold);
        }
        const int rows = 14;
        if (motionRow >= 0) motionTop = std::clamp(motionTop, std::max(0, motionRow - rows + 1), motionRow); else motionTop = 0;
        motionTop = std::clamp(motionTop, 0, std::max(0, mo.length - rows));
        const int playing = engine->playing ? engine->row.load() % mo.length : -1;
        for (int i = 0; i < rows && motionTop + i < mo.length; i++) {
            const int st = motionTop + i, y = gy + CellH + 4 + i * (CellH - 1);
            d.textAt(16, y, (st == playing ? "\x01" : " ") + two(st + 1), st == playing ? pal::green : st % 4 == 0 ? pal::soft : pal::dim);
            for (int l = 0; l < MotionLanes; l++) {
                const MotionLane& lane = mo.lanes[size_t(l)];
                const int v = lane.values[size_t(st)];
                const std::string text = lane.target < 0 ? "" : motionValueText(mo, l, v);
                const bool cur = st == motionRow && l == motionCol;
                if (cur) d.textOn(laneX0 + l * laneW, y, text.empty() ? " " : text, pal::bg, pal::amber);
                else d.textAt(laneX0 + l * laneW, y, text, v == MotionBlank ? pal::faint : pal::text);
            }
        }
        if (motionTop > 0) d.textAt(ScreenW - 3 * CellW, gy + CellH + 4, "\x04", pal::faint);
        if (motionTop + rows < mo.length) d.textAt(ScreenW - 3 * CellW, gy + CellH + 4 + (rows - 1) * (CellH - 1), "\x05", pal::faint);
        std::string help;
        if (motionRow == -2) help = motionCol == 0 ? "A names it" : "How many steps before it loops \x06 A+\x04\x05 by 4";
        else if (motionRow == -1) {
            const MotionLane& lane = mo.lanes[size_t(motionCol)];
            help = lane.target < 0 ? "A+\x03\x01 picks what this lane moves" : std::string(motionTargetName(mo.engine, lane.target)) + (lane.glide ? " \x06 glides" : " \x06 jumps") + " \x06 A glide on/off \x06 A+\x03\x01 another";
        } else {
            const MotionLane& lane = mo.lanes[size_t(motionCol)];
            help = lane.target < 0 ? "Pick this lane's control first, at the top" : mo.lanes[size_t(motionCol)].values[size_t(motionRow)] == MotionBlank ? "Blank: no change \x06 A writes one" : "A+\x03\x01 by 1, A+\x04\x05 by 10 \x06 B+A blank";
        }
        drawInfo(d, help);
        drawHints(d, {{"A+\x03\x01", "change"}, {"A", motionRow == -1 ? "glide" : motionRow == -2 ? "name" : "write"}, {"B+A", "clear"}, {"X", "hear"}, {"B", "back"}});
    }

    // ---- the table editor: the instrument's rows, like a small pattern ----
    int tableRow = 0, tableCol = 0;   // tableRow -1 is the settings line: ON, SPEED, LENGTH, LOOP
    enum TableCol { TTsp, TVol, TFx1, TVal1, TFx2, TVal2, TableCols };
    void tableButton(Btn b, Input& in) {
        InstrumentTable& t = spec().table;
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        const int cols = tableRow < 0 ? 5 : TableCols;
        if ((dx || dy) && in.held(A)) {
            aUsed = true;
            if (tableRow >= 0 && !t.on) { t.on = true; say("Shape on: it runs on every note"); }   // writing a row means you want it
            editTable(t, dx, dy); sendEffects(inst); return;
        }
        if (dx || dy) {
            if (dy) { tableRow = std::clamp(tableRow + dy, -1, t.length - 1); if (tableRow < 0) tableCol = std::min(tableCol, 4); }   // only the rows it uses
            else tableCol = (tableCol + dx + cols) % cols;
            return;
        }
        switch (b) {
        case A:
            if (in.held(B)) { bUsed = true; clearTableField(t); sendEffects(inst); break; }
            if (tableRow < 0 && tableCol == 0) { t.on = !t.on; sendEffects(inst); aUsed = true; }
            break;
        case X: hearInstrument(); break;
        case L1: inst = std::max(0, inst - 1); break;
        case R1: inst = std::min(Instruments - 1, inst + 1); break;
        default: break;
        }
    }
    void editTable(InstrumentTable& t, int dx, int dy) {
        if (tableRow < 0) {
            switch (tableCol) {
            case 0: t.on = !t.on; break;
            case 1: t.speed = std::clamp(t.speed + (dx ? dx : -dy), 0, TableSpeeds - 1); break;
            case 2: t.length = std::clamp(t.length + (dx ? dx : -dy * 4), 1, TableRows); if (t.loop >= t.length) t.loop = t.length - 1; break;   // rows past it are hidden, kept
            case 3: t.loop = std::clamp(t.loop + (dx ? dx : -dy * 4), -1, t.length - 1); break;
            case 4: {   // a ready-made shape: fills the table, to tweak
                const int n = int(shapePresets().size()), at = shapePresetOf(t);
                const int next = at < 0 ? (dx > 0 || dy < 0 ? 0 : n - 1) : (at + (dx ? dx : -dy) + n) % n;
                t = shapePresets()[size_t(next)].table;
                say(std::string(shapePresets()[size_t(next)].name) + " \x06 X plays it");
                break;
            }
            }
            return;
        }
        TableRow& r = t.rows[size_t(tableRow)];
        auto effect = [&](int& fx, int& value) {
            const int step = dx ? dx : -dy, n = LastTableEffect + 1;   // no chords in a table: it changes a note already playing
            fx = (fx + step + n) % n;
            if (fx == Chance) fx = (fx + step + n) % n;   // chance means nothing to a note already playing
            value = defaultEffectValue(fx);
        };
        auto amount = [&](int& fx, int& value) { if (fx) value = std::clamp(value + (dx ? dx : -dy * 10), 0, effectMaxValue(fx)); };
        switch (tableCol) {
        case TTsp: r.transpose = std::clamp(r.transpose + (dx ? dx : -dy * 12), -MaxTableTranspose, MaxTableTranspose); break;
        case TVol: r.volume = std::clamp(r.volume + (dx ? dx : -dy * 10), 0, 100); break;
        case TFx1: effect(r.fx1, r.value1); break;
        case TVal1: amount(r.fx1, r.value1); break;
        case TFx2: effect(r.fx2, r.value2); break;
        case TVal2: amount(r.fx2, r.value2); break;
        }
    }
    void clearTableField(InstrumentTable& t) {
        if (tableRow < 0) return;
        TableRow& r = t.rows[size_t(tableRow)];
        switch (tableCol) {
        case TTsp: r.transpose = 0; break;
        case TVol: r.volume = 100; break;
        case TFx1: case TVal1: r.fx1 = 0; r.value1 = 0; break;
        default: r.fx2 = 0; r.value2 = 0; break;
        }
    }
    static std::string tableValue(int fx, int value) {
        if (!fx) return "---";
        if (fx == Pitch) return signedTwo(value - PitchCentre);
        return three(value);
    }
    void drawTable(Draw& d) {
        const InstrumentTable& t = spec().table;
        tableRow = std::min(tableRow, t.length - 1);   // another instrument's table may be shorter
        const int top = CellH * 2 + 6;
        d.textAt(16, top, fit("SHAPE \x06 " + two(inst + 1) + " " + instrumentName(inst), 24), pal::amber);
        // The settings line.
        const int preset = shapePresetOf(t);
        const std::string settings[] = {t.on ? "ON" : "SHAPE OFF", std::string("SPEED ") + tableSpeedName(t.speed), "LENGTH " + two(t.length), t.loop < 0 ? "LOOP OFF" : "LOOP FROM " + two(t.loop + 1),
                                        std::string("PRESET ") + (preset >= 0 ? upper(shapePresets()[size_t(preset)].name) : std::string("-"))};
        int x = 16;
        const int y0 = top + CellH + 8;
        for (int c = 0; c < 5; c++) {
            const bool cur = tableRow < 0 && tableCol == c;
            if (c == 4) {   // PRESET sits at the end of the title line, where there's room for its name
                const int px = ScreenW - 16 - int(settings[c].size()) * CellW;
                if (cur) d.textOn(px, top, settings[c], pal::bg, pal::amber); else d.textAt(px, top, settings[c], preset >= 0 ? pal::gold : pal::dim);
                continue;
            }
            if (cur) d.textOn(x, y0, settings[c], pal::bg, c == 0 && !t.on ? pal::red : pal::amber); else if (c == 0 && !t.on) d.textOn(x, y0, settings[c], pal::bg, pal::red); else d.textAt(x, y0, settings[c], pal::text);
            x += int(settings[c].size() + 2) * CellW;
        }
        // The rows.
        const int colX[] = {64, 124, 184, 220, 290, 326};
        const int gy = y0 + CellH + 10;
        d.textAt(16, gy, "ROW", pal::faint);
        const char* heads[] = {"TSP", "VOL", "FX", "VAL", "FX", "VAL"};
        for (int c = 0; c < TableCols; c++) d.textAt(colX[c], gy, heads[c], pal::faint);
        // Only the rows it uses: rows past LENGTH are hidden, and kept for when it's longer again.
        for (int r = 0; r < t.length; r++) {
            const TableRow& row = t.rows[size_t(r)];
            const int y = gy + CellH + 2 + r * (CellH - 1);
            const ui::Colour fg = !t.on ? pal::faint : pal::text;
            d.textAt(16, y, (r == t.loop ? ">" : " ") + two(r + 1), r == t.loop ? pal::amber : pal::dim);
            const std::string cells[] = {signedTwo(row.transpose), three(row.volume), std::string(1, row.fx1 ? effectLetter(row.fx1) : '-'), tableValue(row.fx1, row.value1),
                                         std::string(1, row.fx2 ? effectLetter(row.fx2) : '-'), tableValue(row.fx2, row.value2)};
            for (int c = 0; c < TableCols; c++) {
                const bool cur = r == tableRow && c == tableCol;
                if (cur) d.textOn(colX[c], y, cells[c], pal::bg, pal::amber); else d.textAt(colX[c], y, cells[c], fg);
            }
        }
        if (t.length < TableRows) d.textAt(16, gy + CellH + 6 + t.length * (CellH - 1), "+ LENGTH adds rows", pal::faint);
        std::string help;
        if (tableRow < 0) {
            const char* h[] = {"A turns the shape on or off", "How fast it moves through its rows, in time with the tempo", "How many rows it uses", "Where it goes back to after its last row; OFF stays on the last row", "A+\x03\x01 picks a ready-made shape: arps, gates, a drop"};
            help = h[tableCol];
        } else {
            const TableRow& row = t.rows[size_t(tableRow)];
            switch (tableCol) {
            case TTsp: help = "Semitones from the note \x06 A+\x04\x05 an octave"; break;
            case TVol: help = "Volume, 0 to 100"; break;
            case TFx1: case TFx2: help = "A+\x03\x01 chooses a step effect"; break;
            default: { const int fx = tableCol == TVal1 ? row.fx1 : row.fx2; help = fx ? std::string(effectName(fx)) + " \x06 A+\x04\x05 by 10" : "Choose an effect first"; }
            }
        }
        if (!t.on && !(tableRow < 0 && (tableCol == 0 || tableCol == 4))) help = "The shape is off: editing a row turns it on";
        if (!t.on && tableRow < 0 && tableCol == 0) help = "A turns the shape on \x06 or just edit a row";
        drawInfo(d, help);
        drawHints(d, {{"A+\x03\x01", "change"}, {"A on ON", "on/off"}, {"B+A", "clear"}, {"X", "hear"}, {"B", "back"}});
    }

    // ---- JAM: every track plays its own pattern (a clip), launched on the quantise. Hold L2 for
    // the live effects (L1 low-pass, R1 high-pass, R2 tape stop, Y reverb throw, X repeat). ----
    static constexpr int QuantiseSteps[] = {0, 4, 16, 32, 64, 128};
    static constexpr const char* QuantiseNames[] = {"NOW", "1 BEAT", "1 BAR", "2 BARS", "4 BARS", "8 BARS"};
    int jamTrack = 0, jamRow = 0, jamTop = 0, jamQuantise = 2;   // 1 bar
    int liveTracks = 0xFFFF, liveHeld = 0, liveSent = -1;
    bool liveLayer = false;   // L2 held on JAM
    int quantise() const { return QuantiseSteps[jamQuantise]; }
    void launch(int track, int pattern, int steps) { engine->push({Command::JamLaunch, track, pattern, steps}); }
    // Y: what's playing becomes a new pattern, each track from its clip; shorter clips repeat to
    // the longest one's length. Stopped tracks stay empty.
    void captureJam() {
        if (!engine->jamActive) { say("Nothing playing to capture"); return; }
        int len = 0;
        std::array<int, Tracks> from{};
        for (int t = 0; t < Tracks; t++) { from[size_t(t)] = engine->jamClip[size_t(t)].load(); if (from[size_t(t)] >= 0) len = std::max(len, project.patternLengths[size_t(from[size_t(t)])]); }
        if (len == 0) { say("Every track is stopped"); return; }
        const int n = addPattern();
        if (n < 0) return;
        project.patternLengths[size_t(n)] = len;
        engine->push({Command::PatternLength, n, len});
        PatternData& to = project.patterns[size_t(n)];
        for (int t = 0; t < Tracks; t++) {
            const int p = from[size_t(t)];
            if (p < 0) continue;
            const int pl = project.patternLengths[size_t(p)];
            for (int r = 0; r < len; r++)
                for (int c = 0; c < NoteColumns; c++) {
                    to[size_t(r)][size_t(t)][size_t(c)] = project.patterns[size_t(p)][size_t(r % pl)][size_t(t)][size_t(c)];
                    engine->push(editCommand(n, r, {t, c}, to[size_t(r)][size_t(t)][size_t(c)]));
                }
        }
        project.patternNames.resize(project.patterns.size());
        project.patternNames[size_t(n)] = "JAM " + two(n + 1);
        say("Captured as pattern " + two(n + 1) + " \x06 " + std::to_string(len) + " steps");
    }
    void jamButton(Btn b, Input& in) {
        if (in.held(L2)) {   // the live layer: the effects are read every frame; A picks the tracks
            if (b == A) { aUsed = true; liveTracks ^= 1 << jamTrack; say(liveTracks >> jamTrack & 1 ? "Live effects on track " + two(jamTrack + 1) : "Track " + two(jamTrack + 1) + " left out of live effects"); }
            return;
        }
        const int n = int(project.patterns.size());
        switch (b) {
        case Left: jamTrack = std::max(0, jamTrack - 1); break;
        case Right: jamTrack = std::min(Tracks - 1, jamTrack + 1); break;
        case Up: jamRow = std::max(0, jamRow - 1); break;
        case Down: jamRow = std::min(n - 1, jamRow + 1); break;
        case A:
            if (in.held(B)) { bUsed = true; launch(jamTrack, -1, quantise()); }
            else { aUsed = true; launch(jamTrack, jamRow, quantise()); }
            break;
        case X: launch(jamTrack, jamRow, 0); break;   // now, whatever the quantise
        case L1: jamQuantise = std::max(0, jamQuantise - 1); say("Launch on " + std::string(QuantiseNames[jamQuantise])); break;
        case R1: jamQuantise = std::min(5, jamQuantise + 1); say("Launch on " + std::string(QuantiseNames[jamQuantise])); break;
        case Y: captureJam(); break;
        default: break;
        }
    }
    // START on JAM: the whole row; B+START stops everything.
    void jamStart(Input& in) {
        if (in.held(B)) { bUsed = true; engine->push({Command::Stop}); return; }
        launch(-1, jamRow, quantise());
    }
    // Every frame: while L2 is held on JAM, the effects held go to the engine; otherwise none.
    void updateLive(Input& in) {
        int held = 0;
        if (screen == ScrJam && in.held(L2) && !in.held(Select) && !menuOpen && !helpOpen)
            held = (in.held(L1) ? LiveFilter : 0) | (in.held(R1) ? LiveHighPass : 0) | (in.held(X) ? LiveRepeat : 0) |
                   (in.held(R2) ? LiveTapeStop : 0) | (in.held(Y) ? LiveReverb : 0);
        liveHeld = held;
        liveLayer = screen == ScrJam && in.held(L2) && !menuOpen && !helpOpen;
        const int key = held << 16 | liveTracks;
        if (key != liveSent) { engine->push({Command::Live, held, liveTracks}); liveSent = key; }
    }
    void drawJam(Draw& d) {
        const int top = CellH * 2 + 4, n = int(project.patterns.size());
        const bool live = liveLayer, active = engine->jamActive.load(), blink = SDL_GetTicks() / 200 % 2;
        jamRow = std::clamp(jamRow, 0, n - 1);
        // The top line: the quantise and where the clock is (bar.beat), or the live layer.
        if (live) {
            d.fill(0, top - 2, ScreenW, CellH + 2, pal::amber);
            d.textAt(8, top, "LIVE: L1 LP \x06 R1 HP \x06 R2 STOP \x06 Y THROW \x06 X REPEAT", pal::bg);
        } else {
            d.textAt(8, top, "JAM", pal::amber);
            d.textAt(8 + 5 * CellW, top, std::string("LAUNCH ON ") + QuantiseNames[jamQuantise], pal::text);
            if (active) { const long st = engine->jamClock.load(); d.textAt(ScreenW - 12 * CellW, top, "BAR " + std::to_string(st / 16 + 1) + "." + std::to_string(st % 16 / 4 + 1), pal::green); }
            else d.textAt(ScreenW - 12 * CellW, top, engine->playing ? "SONG/PATTERN" : "STOPPED", pal::faint);
        }
        // The grid: tracks across, patterns down. A cell is that track's part in that pattern.
        const int x0 = 44, cw = 37, hy = top + CellH + 6, gy = hy + CellH + 2, rows = 15;
        jamTop = std::clamp(jamTop, std::max(0, jamRow - rows + 1), jamRow);
        for (int t = 0; t < Tracks; t++) {
            const int x = x0 + t * cw;
            const bool cur = t == jamTrack, inLive = liveTracks >> t & 1, stopping = active && engine->jamCued[size_t(t)].load() == -1;
            d.textAt(x + 6, hy, two(t + 1), stopping && blink ? pal::red : cur ? pal::amber : pal::dim);
            if (live && inLive) d.fill(x + 4, hy + CellH - 1, cw - 8, 2, pal::amber);
        }
        for (int i = 0; i < rows && jamTop + i < n; i++) {
            const int p = jamTop + i, y = gy + i * CellH;
            d.textAt(6, y, two(p + 1), p == jamRow ? pal::amber : pal::faint);
            const auto used = tracksUsed(p);
            for (int t = 0; t < Tracks; t++) {
                const int x = x0 + t * cw;
                const bool playingHere = active && engine->jamClip[size_t(t)].load() == p, cued = active && engine->jamCued[size_t(t)].load() == p;
                const ui::Colour c = playingHere ? pal::green : cued ? (blink ? pal::amber : pal::key) : used[size_t(t)] ? pal::blue : pal::panel;
                d.fill(x + 3, y + 3, cw - 6, CellH - 6, c);
                if (playingHere) {   // how far through its loop
                    const int pl = project.patternLengths[size_t(p)], pos = engine->jamPosition[size_t(t)].load();
                    d.fill(x + 3, y + CellH - 4, (cw - 6) * std::clamp(pos, 0, pl) / std::max(1, pl), 2, pal::text);
                }
                if (p == jamRow && t == jamTrack) {
                    d.fill(x + 1, y + 1, cw - 2, 1, pal::amber); d.fill(x + 1, y + CellH - 2, cw - 2, 1, pal::amber);
                    d.fill(x + 1, y + 1, 1, CellH - 2, pal::amber); d.fill(x + cw - 2, y + 1, 1, CellH - 2, pal::amber);
                }
            }
        }
        // The clip under the cursor, in words.
        const int clip = active ? engine->jamClip[size_t(jamTrack)].load() : -1;
        std::string info = "TRACK " + two(jamTrack + 1) + trackLabel(jamTrack) + " \x06 PATTERN " + two(jamRow + 1) + patternLabel(jamRow);
        info += clip == jamRow ? " \x06 PLAYING" : clip >= 0 ? " \x06 NOW " + two(clip + 1) : "";
        if (live) info = liveHeld ? "Live effects held" : "L2 held: A takes this track in or out of the live effects";
        drawInfo(d, info);
        if (live) drawHints(d, {{"L1", "LP"}, {"R1", "HP"}, {"R2", "stop"}, {"Y", "throw"}, {"X", "repeat"}, {"A", "track"}});
        else drawHints(d, {{"A", "launch"}, {"B+A", "stop"}, {"START", "row"}, {"L1/R1", "when"}, {"Y", "grab"}, {"L2", "fx"}});
    }

    // ---- mixer: 16 tracks, the two shared effects' returns, and the master ----
    static constexpr int DelayStrip = Tracks, ReverbStrip = Tracks + 1, MasterStrip = Tracks + 2;
    void sendMix(int t) { const TrackMix& m = project.mixer[size_t(t)]; engine->push({Command::TrackMixer, t, m.level, m.pan, m.mute ? 1 : 0, m.solo ? 1 : 0}); }
    void sendReturns() {
        const DelaySettings& dl = project.delay;
        engine->push({Command::DelayEffects, dl.division, dl.feedback, dl.mix});
        engine->push({Command::ReverbEffects, project.reverb.size, project.reverb.tone, project.reverb.mix});
    }
    static std::string levelDb(int percent) {
        if (percent <= 0) return "-INF dB";
        char b[16]; snprintf(b, sizeof b, "%+.1f dB", 20 * std::log10(percent / 100.0)); return b;
    }
    static std::string panText(int pan) {
        if (pan == 50) return "CENTRE";
        return pan < 50 ? "LEFT " + std::to_string((50 - pan) * 2) : "RIGHT " + std::to_string((pan - 50) * 2);
    }
    static constexpr const char* delayDivisions[] = {"1/16", "1/8", "DOTTED 1/8", "1/4", "1/2"};   // as the Mac names them
    // A return strip's setting: `delta` steps of 1, or 10 (5 for levels) with ▲▼.
    void changeReturn(int dx, int dy) {
        DelaySettings& dl = project.delay;
        ReverbSettings& rv = project.reverb;
        const int fine = dx, coarse = -dy;
        if (mixStrip == DelayStrip) {
            if (returnParam == 0) dl.mix = std::clamp(dl.mix + (fine ? fine : coarse * 5), 0, 100);
            else if (returnParam == 1) dl.division = std::clamp(dl.division + (fine ? fine : coarse), 0, 4);
            else dl.feedback = std::clamp(dl.feedback + (fine ? fine : coarse * 5), 0, 85);
        } else {
            int& v = returnParam == 0 ? rv.mix : returnParam == 1 ? rv.size : rv.tone;
            v = std::clamp(v + (fine ? fine : coarse * (returnParam == 0 ? 5 : 10)), 0, 100);
        }
        sendReturns();
    }
    void mixerButton(Btn b, Input& in) {
        const int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        const bool master = mixStrip == MasterStrip, isReturn = mixStrip == DelayStrip || mixStrip == ReverbStrip;
        if (dx || dy) {
            if (in.held(A)) {
                if (isReturn) { changeReturn(dx, dy); return; }
                if (master) { if (dy) { project.volume = std::clamp(project.volume - dy * 5, 0, 100); engine->push({Command::Volume, project.volume}); } return; }
                TrackMix& m = project.mixer[size_t(mixStrip)];
                if (dy) m.level = std::clamp(m.level - dy * 5, 0, MaxTrackLevel);   // ▲ louder, 5% steps
                else m.pan = std::clamp(m.pan + dx * 5, 0, 100);
                sendMix(mixStrip);
            } else if (dx) mixStrip = std::clamp(mixStrip + dx, 0, MasterStrip);
            else if (isReturn) returnParam = std::clamp(returnParam + dy, 0, 2);   // ▲▼ picks the return's setting
            return;
        }
        if (b == L1) { mixStrip = std::max(0, mixStrip - 4); return; }
        if (b == R1) { mixStrip = std::min(MasterStrip, mixStrip + 4); return; }
        if (isReturn) {
            if (b == A && in.held(B)) {
                bUsed = true;
                if (mixStrip == DelayStrip) project.delay = DelaySettings{}; else project.reverb = ReverbSettings{};
                sendReturns(); say(mixStrip == DelayStrip ? "Delay reset" : "Reverb reset");
            }
            return;
        }
        if (master) {
            if (b == A && in.held(B)) { bUsed = true; project.volume = 70; engine->push({Command::Volume, 70}); }
            return;
        }
        TrackMix& m = project.mixer[size_t(mixStrip)];
        switch (b) {
        case X: m.mute = !m.mute; sendMix(mixStrip); break;
        case Y: {   // one track at a time: Y solos this one alone, or brings everything back; B+Y adds or takes it out
            int others = 0;
            for (int t = 0; t < Tracks; t++) others += t != mixStrip && project.mixer[size_t(t)].solo;
            if (in.held(B)) { bUsed = true; m.solo = !m.solo; sendMix(mixStrip); }
            else if (m.solo && !others) { m.solo = false; sendMix(mixStrip); }
            else for (int t = 0; t < Tracks; t++) {
                TrackMix& n = project.mixer[size_t(t)];
                if (n.solo != (t == mixStrip)) { n.solo = t == mixStrip; sendMix(t); }
            }
            int soloed = 0;
            for (const auto& x : project.mixer) soloed += x.solo;
            say(soloed == 0 ? std::string("Solo off: every track plays") : soloed == 1 && m.solo ? "Track " + two(mixStrip + 1) + " alone \x06 Y: all back \x06 B+Y: add one"
                                                                       : std::to_string(soloed) + " tracks soloed");
            break;
        }
        case A: if (in.held(B)) { bUsed = true; m = TrackMix{}; sendMix(mixStrip); say("Track " + two(mixStrip + 1) + " reset"); } break;
        default: break;
        }
    }

    // ---- sample browser ----
    static bool isAudio(const std::string& ext) {
        std::string e = ext;
        for (auto& c : e) c = char(tolower(c));
        return e == ".wav" || e == ".aif" || e == ".aiff" || e == ".flac" || e == ".mp3" || e == ".ogg";
    }
    // Duration from a WAV header, without reading the audio.
    static std::string wavLength(const std::string& path) {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return "";
        unsigned char h[12];
        std::string out;
        if (fread(h, 1, 12, f) == 12 && !memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVE", 4)) {
            unsigned rate = 0, align = 0;
            unsigned char c[8];
            while (fread(c, 1, 8, f) == 8) {
                unsigned size = unsigned(c[4] | c[5] << 8 | c[6] << 16 | unsigned(c[7]) << 24);
                if (!memcmp(c, "fmt ", 4)) {
                    unsigned char fmt[16];
                    if (fread(fmt, 1, 16, f) != 16) break;
                    rate = unsigned(fmt[4] | fmt[5] << 8 | fmt[6] << 16 | unsigned(fmt[7]) << 24);
                    align = unsigned(fmt[12] | fmt[13] << 8);
                    fseek(f, long(size) - 16 + (size & 1), SEEK_CUR);
                } else if (!memcmp(c, "data", 4)) {
                    if (rate && align) { char b[16]; snprintf(b, sizeof b, "%.2fs", double(size) / align / rate); out = b; }
                    break;
                } else fseek(f, long(size + (size & 1)), SEEK_CUR);
            }
        }
        fclose(f);
        return out;
    }
    // The browser only goes as far up as the Samples folder, or the project's
    // folder when it's been opened from there; going up from the project's
    // folder returns to the Samples folder.
    static bool inside(const std::string& dir, const std::string& base) {
        if (base.empty()) return false;
        std::string rel = std::filesystem::path(dir).lexically_normal().lexically_relative(std::filesystem::path(base).lexically_normal()).string();
        return !rel.empty() && rel.rfind("..", 0) != 0;
    }
    static bool same(const std::string& a, const std::string& b) {
        return std::filesystem::path(a).lexically_normal() == std::filesystem::path(b).lexically_normal();
    }
    // Where B (or "..") goes from `dir`; empty means close the browser.
    std::string upFrom(const std::string& dir) const {
        if (same(dir, samplesRoot)) return "";
        if (inside(dir, samplesRoot)) return std::filesystem::path(dir).lexically_normal().parent_path().string();
        if (!projectDir.empty() && inside(dir, projectDir) && !same(dir, projectDir))
            return std::filesystem::path(dir).lexically_normal().parent_path().string();
        return samplesRoot;   // the project's folder, or anywhere unexpected
    }
    bool browsable(const std::string& dir) const {
        return same(dir, samplesRoot) || inside(dir, samplesRoot) || (!projectDir.empty() && (same(dir, projectDir) || inside(dir, projectDir)));
    }
    void listFolder(std::string dir) {   // by value: callers pass paths from `entries`, which this clears
        namespace fs = std::filesystem;
        browseDir = dir;
        entries.clear();
        std::error_code ec;
        std::string up = upFrom(dir);
        if (!up.empty()) entries.push_back({same(up, samplesRoot) && !inside(dir, samplesRoot) ? ".. Samples" : "..", up, true, false, ""});
        else if (!projectDir.empty() && fs::path(projectDir) != fs::path(samplesRoot) && fs::is_directory(projectDir, ec))
            entries.push_back({"[ This project's folder ]", projectDir, true, false, ""});
        std::vector<Entry> dirs, files;
        for (const auto& e : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
            std::string n = e.path().filename().string();
            if (n.empty() || n[0] == '.') continue;
            if (e.is_directory(ec)) dirs.push_back({n, e.path().string(), true, false, ""});
            else if (isAudio(e.path().extension().string())) {
                bool wav = e.path().extension() == ".wav" || e.path().extension() == ".WAV";
                files.push_back({n, e.path().string(), false, wav, wav ? wavLength(e.path().string()) : "convert"});
            }
        }
        auto byName = [](const Entry& a, const Entry& b) { return a.name < b.name; };
        std::sort(dirs.begin(), dirs.end(), byName);
        std::sort(files.begin(), files.end(), byName);
        entries.insert(entries.end(), dirs.begin(), dirs.end());
        entries.insert(entries.end(), files.begin(), files.end());
        browseRow = browseTop = 0;
    }
    void openBrowser() {
        namespace fs = std::filesystem;
        std::error_code ec;
        std::string start = browseDir;
        if (start.empty() && !spec().path.empty() && fs::is_directory(fs::path(spec().path).parent_path(), ec)) start = fs::path(spec().path).parent_path().string();
        if (start.empty() || !fs::is_directory(start, ec) || !browsable(start)) start = samplesRoot;
        if (!fs::is_directory(start, ec)) { say("No samples folder: " + samplesRoot); return; }
        browsing = true;
        listFolder(start);
        for (size_t i = 0; i < entries.size(); i++) if (entries[i].path == spec().path) browseRow = int(i);
    }
    void stopPreview() {
        if (!audio) return;
        withAudioPaused([&] { audio->preview.clear(); audio->previewPos = 0; });
        previewing.clear();
    }
    void preview(const Entry& e) {
        if (!audio || !e.wav) return;
        Sample s;
        std::string why;
        if (!loadWav(e.path, s, why)) { say(why); return; }
        const float level = std::pow(10.f, matchedLevel(perceivedLoudness(s.pcm)) / 20.f);   // as it will be once loaded
        withAudioPaused([&] { audio->preview = std::move(s.pcm); audio->previewPos = 0; audio->previewLevel = level; });
        previewing = e.name;
    }
    void loadIntoSlot(const Entry& e) {
        Sample s;
        std::string why;
        if (!loadWav(e.path, s, why)) { say(why); return; }
        InstrumentSpec& sp = spec();
        sp.type = "sample"; sp.path = e.path; sp.demo = -1; sp.edit = SampleEdit{}; sp.synth = SynthPatch{};
        sp.sliceKeys = false; sp.tune = 0; sp.fine = 0;   // a new sample has no chops yet
        sp.sync = false; sp.stretch = false;
        sp.bpm10 = guessBpm10(e.name, int(s.pcm.size() / 2), engine->bpm.load());   // its own tempo, guessed
        s.bpm10 = sp.bpm10;
        sampleVersion[size_t(inst)]++;
        s.root = sp.root;
        s.oneShot = sp.oneShot;
        withAudioPaused([&] { engine->resetVoices(); engine->samples[size_t(inst)] = std::move(s); });
        presetOf[size_t(inst)] = -1;
        stopPreview();
        browsing = false;
        browseFromChooser = false;
        detectRoot(inst);   // ROOT is the note it really is, so notes are real pitches
        matchLevel(inst);   // and LEVEL brings it in line with the others
        say(rootFrom[size_t(inst)] == RootDetected ? "Loaded " + e.name + ": it's " + noteName(sp.root) : "Loaded " + e.name + " (no clear pitch)");
    }
    void browserButton(Btn b, Input& in) {
        if (entries.empty() && b != B) return;
        int n = int(entries.size());
        if (b == Up || b == Down) {
            int dy = b == Up ? -1 : 1;
            if (in.held(B)) { bUsed = true; dy *= 16; }
            browseRow = std::clamp(browseRow + dy, 0, std::max(0, n - 1));
            return;
        }
        if (b == A && n) {
            const Entry& e = entries[size_t(browseRow)];
            if (e.dir) { std::string from = browseDir; listFolder(e.path); for (size_t i = 0; i < entries.size(); i++) if (entries[i].path == from) browseRow = int(i); }
            else if (e.wav) loadIntoSlot(e);
            else say("Only WAV for now: convert it on the Mac with tools/bundle-project.py");
        } else if (b == X && n) {
            const Entry& e = entries[size_t(browseRow)];
            if (previewing == e.name) stopPreview(); else preview(e);
        }
    }
    // B in the browser: up a folder; at the top, close it.
    void browseUp() {
        std::string up = upFrom(browseDir);
        std::error_code ec;
        if (up.empty() || !std::filesystem::is_directory(up, ec)) { closeBrowser(); return; }
        std::string from = browseDir;
        listFolder(up);
        for (size_t i = 0; i < entries.size(); i++) if (entries[i].path == from) browseRow = int(i);
    }
    void closeBrowser() {
        stopPreview();
        browsing = false;
        if (browseFromChooser) { browseFromChooser = false; chooserOpen = true; }
    }

    // ---- input ----
    void navigate(Btn b) {
        Screen before = screen;
        navigateTo(b);
        if (before != screen && browsing) { stopPreview(); browsing = false; }
        if (before == ScrInstrument && screen != ScrInstrument) { eqOpen = false; motionListOpen = false; }
        if (before == ScrSound && screen != ScrSound) { stopHeld(); stopPlaying(); if (editPending) applyEdit(); presetOpen = false; presetsFromChooser = false; }
        // Back on the Pattern screen, A writes the instrument you were just working on.
        if ((before == ScrInstrument || before == ScrSound) && screen == ScrPattern) lastInstrument = inst;
        if (before != screen) { chooserOpen = false; chooserFamily = -1; browseFromChooser = false; }
        // Arriving from Pattern opens the instrument under the cursor.
        if (before == ScrPattern && screen == ScrInstrument && cell().instrument >= 0) inst = cell().instrument;
    }
    void navigateTo(Btn b) {
        // SELECT+◀▶ steps through the tabs in the order they're shown. SELECT+▲▼ are shortcuts:
        // Project above Pattern, the Mixer below it, JAM below the Mixer and the Song below JAM.
        if (screen == ScrCopy) { copyUndo = {}; screen = copyReturn; }
        screen = tabOf(screen);   // from the sound editor or the table, as from the Instrument screen
        if (b == Left || b == Right) {
            int at = 0;
            for (int i = 0; i < Tabs; i++) if (TabOrder[i] == screen) at = i;
            screen = TabOrder[std::clamp(at + (b == Right ? 1 : -1), 0, Tabs - 1)];
            return;
        }
        if (screen == ScrProject) { if (b == Down) screen = ScrPattern; return; }
        if (screen == ScrMixer) { if (b == Up) screen = ScrPattern; else if (b == Down) screen = ScrJam; return; }
        if (screen == ScrJam) { if (b == Up) screen = ScrMixer; else if (b == Down) screen = ScrSong; return; }
        if (screen == ScrSong) { if (b == Up) screen = ScrJam; return; }
        if (b == Up && screen == ScrPattern) screen = ScrProject;
        else if (b == Down && screen == ScrPattern) screen = ScrMixer;
    }

    void handle(Input& in) {
        for (Btn b : in.pressed()) {
            if (keyboardOpen) { keyboardButton(b, in); continue; }
            if (openListOpen) { openListButton(b); continue; }
            // Any other button while A or B is held makes it a combination, not a tap.
            if (b != B && in.held(B)) bUsed = true;
            if (b == A) aOnSong = screen == ScrSong && !menuOpen && !helpOpen && !in.held(B) && !in.held(Y);
            if (b == A) aOnList = screen == ScrProject && !onStrip && projLevel == 0 && !menuOpen && !helpOpen && !in.held(B) && !in.held(Y);
            if (b == A) { aUsed = false; aOpensPresets = onPresetRow(); aInSampleEditor = screen == ScrSound && !presetOpen && !menuOpen && !helpOpen && !spec().isSynth() && !in.held(B) && !in.held(Y); }
            else if (in.held(A)) aUsed = true;
            // A then B clears too, as B then A does (on Pattern, resets in the Synth editor, stops a track on JAM).
            if (b == B && in.held(A) && !menuOpen && !helpOpen && (screen == ScrPattern || (screen == ScrSound && !presetOpen) || (screen == ScrJam && !in.held(L2)))) {
                bUsed = true;
                screenButton(A, in);
                continue;
            }
            if (menuOpen) { if (b == B) bUsed = true; menuButton(b); continue; }
            if (helpOpen) { if (b == B) bUsed = true; helpOpen = false; continue; }
            if (b == Menu) { menuOpen = true; menuItem = 0; continue; }
            bool dir = b == Up || b == Down || b == Left || b == Right;
            if (dir && in.held(Select)) { navigate(b); selectUsed = true; continue; }
            if (b == A && in.held(Select)) { follow = true; selectUsed = true; say("Following the playhead"); continue; }
            if (b == Y && in.held(Select)) { selectUsed = true; openCopy(currentCopyPattern()); continue; }   // the Copy page, from anywhere
            if (b == Start && screen == ScrJam && !in.held(Select)) { jamStart(in); continue; }
            if (b == Start && screen == ScrSong && !in.held(Select)) {   // the song, from this entry; again stops
                if (engine->playing) engine->push({Command::Stop});
                else { engine->push({Command::PlaySong, 0, songRow}); follow = true; }
                continue;
            }
            if (b == Start) {
                if (in.held(Select)) { startPressed(true, false); selectUsed = true; }
                else if (in.held(B)) { startPressed(false, true); bUsed = true; }
                else startPressed(false, false);
                continue;
            }
            screenButton(b, in);
        }
        for (Btn b : in.released()) {
            if (b == X) stopHeld();
            if (b == Select) { if (!selectUsed && !menuOpen && !keyboardOpen) helpOpen = !helpOpen; selectUsed = false; }
            if (b == B) { if (!bUsed && !in.held(Select) && !keyboardOpen && !openListOpen) back(); bUsed = false; }
            // A tapped on its own on PRESET opens the list (held, A + D-pad steps presets).
            if (b == A && !aUsed && aOpensPresets && onPresetRow()) openPresets();
            if (b == A && !aUsed && aInSampleEditor && screen == ScrSound && !spec().isSynth()) sampleTapA();
            if (b == A && !aUsed && aOnSong && screen == ScrSong) { pat = project.song[size_t(songRow)]; row = std::min(row, length() - 1); screen = ScrPattern; }
            if (b == A && !aUsed && aOnList && screen == ScrProject && !onStrip && !keyboardOpen && projLevel == 0 && listRow < int(project.patterns.size()))
                enterPattern(listRow);   // A tapped on a pattern: into it (held, A+◀▶ is its length)
            if (b == A && !aUsed && screen == ScrMotion && motionRow == -1) toggleGlide();   // A tapped on a lane's control
            if (b == A && !aUsed && aOpensShape && screen == ScrInstrument) { screen = ScrTable; if (!spec().table.on) { tableRow = -1; tableCol = 0; } }   // off: start on its switch
            if (b == A) { aInSampleEditor = false; aOnSong = false; aOnList = false; aOpensShape = false; }
            if (b == A) aOpensPresets = false;
        }
        updateLive(in);
        collectStretches();
        autosave();
        // A trim or fade is rendered once the buttons have rested a moment.
        if (editPending && SDL_TICKS_PASSED(SDL_GetTicks(), editChangedAt + 200)) applyEdit();
        // Holding B closes the sample picker or the preset list from anywhere in it.
        if ((browsing || presetOpen) && in.held(B) && !bUsed && in.heldFor(B) > 450) {
            bUsed = true;
            if (browsing) { closeBrowser(); say("Sample picker closed; instrument unchanged"); }
            else closePresets(true);
        }
    }

    void screenButton(Btn b, Input& in) {
        if (screen == ScrPattern) patternButton(b, in);
        else if (screen == ScrInstrument) instrumentButton(b, in);
        else if (screen == ScrSound) synthButton(b, in);
        else if (screen == ScrMixer) mixerButton(b, in);
        else if (screen == ScrJam) jamButton(b, in);
        else if (screen == ScrTable) tableButton(b, in);
        else if (screen == ScrMotion) motionButton(b, in);
        else if (screen == ScrProject) projectButton(b, in);
        else if (screen == ScrSong) songButton(b, in);
        else if (screen == ScrCopy) copyButton(b, in);
    }
    bool onPresetRow() {
        if (screen != ScrSound || presetOpen || menuOpen || helpOpen || !spec().isSynth()) return false;
        auto f = synthFields();
        return f[size_t(std::clamp(synthRow, 0, int(f.size()) - 1))] == SPreset;
    }

    // B on its own (a tap, not part of a combination): back one level.
    void back() {
        if (screen == ScrProject) { if (onStrip) onStrip = false; else if (projLevel > 0) { projLevel--; if (projLevel == 1) patRow = PRTracks + projTrack; else listRow = projPattern; } return; }
        if (screen == ScrPattern) { selecting = false; return; }
        if (screen == ScrMotion) { screen = motionReturn; if (motionReturn == ScrInstrument) motionListOpen = true; return; }
        if (screen == ScrInstrument) {
            if (eqOpen) eqOpen = false;
            else if (motionListOpen) motionListOpen = false;
            else if (chooserOpen) chooserBack();
            else if (browsing) browseUp();
            else if (!instList) instList = true;
            return;
        }
        if (screen == ScrTable) { screen = ScrInstrument; return; }
        if (screen == ScrCopy) { copyUndo = {}; screen = copyReturn; return; }
        if (screen == ScrSound) {
            if (presetOpen) { closePresets(true); return; }
            stopHeld(); stopPlaying(); if (editPending) applyEdit();
            screen = ScrInstrument;
        }
    }

    void patternButton(Btn b, Input& in) {
        if (b != L1 && b != R1 && b != X) follow = false;   // using the cursor keeps the view on it
        int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
        // Up past the first row: the track titles. ◀▶ picks a track, A opens its page in PROJECT.
        if (onTitle && (b == A || !in.held(A)) && !in.held(B) && !in.held(Y)) {
            if (dy > 0) onTitle = false;
            else if (dx) { jumpTrack(dx); field = 0; }
            else if (b == A) { aUsed = true; openTrackPage(lanes[size_t(lane)].track); }
            if (dx || dy || b == A) return;
        }
        if (dy < 0 && row == 0 && !in.held(A) && !in.held(B) && !in.held(Y)) { selecting = false; onTitle = true; return; }
        if (dx || dy) {
            if (in.held(A)) adjust(dx, dy);
            else if (in.held(B)) {
                bUsed = true;
                if (dy) row = std::clamp(row + dy * 16, 0, length() - 1);
                else jumpTrack(dx);
            } else if (in.held(Y)) {
                if (!selecting) { selecting = true; sel = {row, row, lane, lane}; }
                if (dy) row = std::clamp(row + dy, 0, length() - 1);
                if (dx) lane = std::clamp(lane + dx, 0, int(lanes.size()) - 1);
                sel.row1 = row; sel.lane1 = lane;
            } else {
                selecting = false;
                move(dx, dy);
            }
            return;
        }
        switch (b) {
        case A:
            if (in.held(Y)) copy(false);
            else if (in.held(B)) { clearAtCursor(); bUsed = true; }
            else pressA();
            break;
        case B:
            if (in.held(Y)) { bUsed = true; paste(); }   // Y+B pastes; B alone still goes back
            break;
        case X:
            if (in.held(Y)) copy(true);   // Y+X cuts
            else { const Cell& c = cell(); audition(c.note >= 0 ? c : Cell{nextNote(), 100, lastInstrument}, lanes[size_t(lane)].track); }
            break;
        case L1: changePattern(-1); break;   // the shoulders: L1/R1 pattern to pattern, L2/R2 track to track
        case R1: changePattern(1); break;
        case L2: jumpTrack(-1); break;
        case R2: jumpTrack(1); break;
        default: break;
        }
    }

    // Master volume sits here until the Project screen has it: ◀▶ changes it by 5%.
    static constexpr const char* menuItems[] = {"Save", "Open", "Rename", "Export with samples", "New project", "Copy track or pattern", "Master volume", "Colours", "Audio buffer", "MIDI clock", "MIDI delay", "Help: all buttons", "Quit to Knulli"};
    enum MenuEntry { MSave, MOpen, MRename, MExport, MNew, MCopy, MVolume, MColours, MBuffer, MMidiClock, MMidiDelay, MHelp, MQuit, MenuItems };
    bool menuChanges(int item) const { return item == MVolume || item == MColours || item == MBuffer || item == MMidiClock || item == MMidiDelay; }   // ◀▶ changes these; A leaves the menu open
    // App settings, for every project: settings.txt beside the app (the projects folder's
    // parent), so an update that copies the app over leaves it alone. One "key=value" a line.
    int scheme = 0;
    int bufferSetting = 512;   // frames, from the next start (latencyFrames is what's open now)
    std::string settingsPath() const { return settingsPathFor(projectsDir); }
    void loadSettings() {
        std::ifstream in(settingsPath());
        for (std::string line; std::getline(in, line);) {
            const auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string key = line.substr(0, eq), v = line.substr(eq + 1);
            if (key == "midiclock") midiClock = std::clamp(std::atoi(v.c_str()), 0, (1 << MidiOuts) - 1);
            if (key == "mididelay") midiDelay = std::clamp(std::atoi(v.c_str()), -50, 100);
            if (key != "colours") continue;
            for (int i = 0; i < SchemeCount; i++) if (v == Schemes[i].name) scheme = i;
        }
        bufferSetting = readBufferSetting(settingsPath());
        useScheme(scheme);
    }
    void saveSettings() {
        if (settingsPath().empty()) return;
        std::ofstream out(settingsPath(), std::ios::trunc);
        out << "colours=" << Schemes[scheme].name << "\n" << "buffer=" << bufferSetting << "\n" << "midiclock=" << midiClock << "\n" << "mididelay=" << midiDelay << "\n";
    }
    void menuButton(Btn b) {
        if (b == Up) menuItem = (menuItem + MenuItems - 1) % MenuItems;
        else if (b == Down) menuItem = (menuItem + 1) % MenuItems;
        else if (b == B || b == Menu) menuOpen = false;
        else if ((b == Left || b == Right) && menuItem == MColours) {
            scheme = (scheme + (b == Right ? 1 : -1) + SchemeCount) % SchemeCount;
            useScheme(scheme); saveSettings();
        }
        else if ((b == Left || b == Right) && menuItem == MBuffer) {
            bufferSetting = bufferSetting == 256 ? 512 : 256;
            saveSettings();
            say(bufferSetting == latencyFrames ? "Audio buffer " + std::to_string(bufferSetting) + " frames, as now"
                                               : "Audio buffer " + std::to_string(bufferSetting) + " frames from the next start");
        }
        else if ((b == Left || b == Right) && menuItem == MMidiClock) {
            // OFF, OUT 1, OUT 2, OUT 1+2, then the rest of the outs
            static const int order[] = {0, 1, 2, 3, 4, 8, 15};
            constexpr int n = int(sizeof order / sizeof order[0]);
            int at = 0;
            for (int k = 0; k < n; k++) if (order[k] == midiClock) at = k;
            midiClock = order[(at + (b == Right ? 1 : -1) + n) % n];
            engine->push({Command::MidiClock, midiClock});
            saveSettings();
        }
        else if ((b == Left || b == Right) && menuItem == MMidiDelay) {
            midiDelay = std::clamp(midiDelay + (b == Right ? 1 : -1), -50, 100);
            if (midi) midi->setLatency(latencyFrames, midiDelay);
            saveSettings();
        }
        else if ((b == Left || b == Right) && menuItem == MVolume) {
            project.volume = std::clamp(project.volume + (b == Right ? 5 : -5), 0, 100);
            engine->push({Command::Volume, project.volume});
        } else if (b == A) {
            if (menuChanges(menuItem)) return;
            menuOpen = false;
            if (menuItem == MCopy) openCopy(currentCopyPattern());
            else if (menuItem == MSave) saveProject();
            else if (menuItem == MOpen) showOpenList();
            else if (menuItem == MRename) openKeyboard(projectPath.empty() ? freeName() : name);
            else if (menuItem == MExport) exportNow();
            else if (menuItem == MNew) newProjectNow();
            else if (menuItem == MHelp) helpOpen = true;
            else quit = true;
        }
    }

    // ---- the Open list: saved projects, newest first ----
    struct SavedProject { std::string path, name; time_t when; };
    bool openListOpen = false;
    std::vector<SavedProject> openFiles;
    int openItem = 0, openTop = 0;
    static constexpr int OpenRows = 10;
    void showOpenList() {
        openFiles.clear();
        std::error_code ec;
        if (!projectsDir.empty())
            for (const auto& e : fs::directory_iterator(projectsDir, ec)) {
                const fs::path f = e.path();
                if (f.extension() != ".trkr" || f.filename().string()[0] == '.') continue;
                struct stat st{};
                openFiles.push_back({f.string(), f.stem().string(), stat(f.c_str(), &st) == 0 ? st.st_mtime : 0});
            }
        if (openFiles.empty()) { say("No saved projects yet: Menu \x06 Save"); return; }
        std::sort(openFiles.begin(), openFiles.end(), [](const SavedProject& a, const SavedProject& b) { return a.when != b.when ? a.when > b.when : a.name < b.name; });
        openItem = 0; openTop = 0;
        for (size_t i = 0; i < openFiles.size(); i++) if (openFiles[i].path == projectPath) openItem = int(i);
        openTop = std::max(0, openItem - OpenRows + 1);
        openListOpen = true;
    }
    void openListButton(Btn b) {
        const int n = int(openFiles.size());
        if (b == Up) openItem = (openItem + n - 1) % n;
        else if (b == Down) openItem = (openItem + 1) % n;
        else if (b == Left) openItem = std::max(0, openItem - OpenRows);
        else if (b == Right) openItem = std::min(n - 1, openItem + OpenRows);
        else if (b == B || b == Menu) { bUsed = b == B; openListOpen = false; return; }
        else if (b == A) { aUsed = true; openListOpen = false; openProject(openFiles[size_t(openItem)].path); return; }
        if (openItem < openTop) openTop = openItem;
        if (openItem >= openTop + OpenRows) openTop = openItem - OpenRows + 1;
    }
    void drawOpenList(Draw& d) {
        drawOverlayBox(d, 60, 60, 520, 370);
        d.textAt(80, 74, "OPEN A PROJECT", pal::amber);
        for (int i = 0; i < OpenRows && openTop + i < int(openFiles.size()); i++) {
            const SavedProject& f = openFiles[size_t(openTop + i)];
            const int y = 106 + i * 28;
            const bool cur = openTop + i == openItem;
            if (cur) d.fill(70, y - 4, 500, 26, pal::amber);
            d.textAt(84, y, fit(f.name + (f.path == projectPath ? " (open)" : ""), 26), cur ? pal::bg : pal::text);
            char when[32] = "";
            if (f.when) { struct tm t{}; localtime_r(&f.when, &t); strftime(when, sizeof when, "%d %b %H:%M", &t); }
            d.textAt(420, y, when, cur ? pal::bg : pal::dim);
        }
        if (openFiles.size() > size_t(OpenRows)) d.textAt(80, 390, std::to_string(openItem + 1) + " of " + std::to_string(openFiles.size()), pal::faint);
        d.textAt(250, 400, "A open \x06 B close", pal::faint);
    }
    // Opens a saved project, saving the one that's open first if it has changes.
    void openProject(const std::string& path) {
        if (unsaved && !saveProject()) return;
        Project p; std::string error;
        if (!readProjectFile(path, p, error)) { say("Couldn't open: " + error); return; }
        const std::string text = writeProject(p);
        if (!switchTo(std::move(p), path)) return;
        name = fs::path(path).stem().string();
        savedText = text; unsaved = false;
        autosavedText.clear(); autosave(true);
    }
    // Replaces the open project, finding its samples next to it or in the samples folder.
    bool switchTo(Project p, const std::string& path) {
        SampleFinder finder;
        if (!path.empty()) finder.addFolder(fs::path(path).parent_path().string());
        if (!samplesRoot.empty()) finder.addFolder(samplesRoot);
        std::array<Sample, Instruments> samples;
        std::vector<std::string> missing;
        std::string error;
        if (!loadProjectSamples(p, finder, samples, missing, error)) { say(error); return false; }
        engine->push({Command::Stop});
        if (device) SDL_LockAudioDevice(device);   // samples are replaced only while audio is paused
        applyProject(*engine, p, std::move(samples));
        if (device) SDL_UnlockAudioDevice(device);
        project = std::move(p);
        lanes = projectLanes(project);
        projectPath = path;
        presetOf.fill(-1); lastSlice.fill(-1); rootFrom.fill(RootByHand); levelMatched.fill(false); stretching.fill(false);
        for (auto& v : sampleVersion) v++;
        editorSlot = -1; inst = 0; lastInstrument = 0; lastNoteInstrument = -1; songRow = 0; mixStrip = 0;
        pat = row = lane = field = topRow = firstLane = 0;
        selecting = false;
        say(missing.empty() ? "Opened " + fs::path(path).stem().string() : std::to_string(missing.size()) + " sample(s) missing");
        for (const auto& m : missing) printf("Missing sample, left silent. %s\n", m.c_str());
        return true;
    }

    // Export with samples: projects/Exports/<name>/ holds the project and a copy of each
    // sample, ready to copy to the Mac as one folder.
    void exportNow() {
        if (projectPath.empty() && !saveProject()) return;
        SampleFinder finder;
        finder.addFolder(fs::path(projectPath).parent_path().string());
        if (!samplesRoot.empty()) finder.addFolder(samplesRoot);
        const fs::path folder = fs::path(projectsDir) / "Exports" / name;
        std::vector<std::string> missing; std::string error;
        if (!exportProject(project, finder, folder.string(), name, missing, error)) { say(error); return; }
        for (const auto& m : missing) printf("Not exported, not found: %s\n", m.c_str());
        say(missing.empty() ? "Exported to projects/Exports/" + name : "Exported; " + std::to_string(missing.size()) + " sample(s) not found");
    }

    // ---- naming ----
    void openKeyboard(const std::string& text, KeyboardFor what = KProject, int index = 0) {
        keyboardFor = what; keyboardIndex = index;
        keyboardOpen = true; keyboardText = text; keyboardCursor = int(text.size()); keyRow = 1; keyCol = 0;
        keyboardUpper = text.empty() || text.back() == ' ';
    }
    // ( until a bracket is open, then ).
    bool bracketOpen() const {
        return std::count(keyboardText.begin(), keyboardText.end(), '(') > std::count(keyboardText.begin(), keyboardText.end(), ')');
    }
    static bool nameIsValid(const std::string& n) {
        if (n.empty() || n.front() == ' ' || n.front() == '.') return false;
        for (char c : n) if (!(std::isalnum(static_cast<unsigned char>(c)) || std::strchr(" -_.()", c))) return false;
        return true;
    }
    void keyboardButton(Btn b, Input& in) {
        (void)in;
        const int rows = 5;
        switch (b) {
        case Up: keyRow = (keyRow + rows - 1) % rows; keyCol = std::min(keyCol, int(std::strlen(KeyRows[keyRow])) - 1); break;
        case Down: keyRow = (keyRow + 1) % rows; keyCol = std::min(keyCol, int(std::strlen(KeyRows[keyRow])) - 1); break;
        case Left: { const int n = int(std::strlen(KeyRows[keyRow])); keyCol = (keyCol + n - 1) % n; break; }
        case Right: { const int n = int(std::strlen(KeyRows[keyRow])); keyCol = (keyCol + 1) % n; break; }
        case A:
            if (int(keyboardText.size()) < keyboardLimit()) {
                char c = KeyRows[keyRow][keyCol];
                if (c == '(' && bracketOpen()) c = ')';
                if (std::isalpha(static_cast<unsigned char>(c)) && !keyboardUpper) c = char(std::tolower(static_cast<unsigned char>(c)));
                keyboardText.insert(size_t(keyboardCursor), 1, c); keyboardCursor++;
                if (keyboardUpper && std::isalpha(static_cast<unsigned char>(c))) keyboardUpper = false;   // capitals start words
                if (c == ' ') keyboardUpper = true;
            }
            break;
        case B: bUsed = true; if (keyboardCursor > 0) { keyboardText.erase(size_t(keyboardCursor - 1), 1); keyboardCursor--; } break;
        case Y: keyboardUpper = !keyboardUpper; break;
        case L1: keyboardCursor = std::max(0, keyboardCursor - 1); break;
        case R1: keyboardCursor = std::min(int(keyboardText.size()), keyboardCursor + 1); break;
        case X: {   // quick words, one after another
            static const char* projectWords[] = {"Song", "Beat", "Loop", "Jam", "Idea", "Break", "Dub", "House", "Techno", "Groove", "Sketch"};
            static const char* patternWords[] = {"Intro", "Verse", "Chorus", "Drop", "Break", "Build", "Outro", "Fill", "Main", "Alt", "Dub"};
            static const char* trackWords[] = {"Kick", "Snare", "Clap", "Hat", "Perc", "Bass", "Chord", "Pad", "Lead", "Stab", "FX"};
            static const char* motionWords[] = {"Build", "Sweep", "Wobble", "Acid", "Rise", "Fall", "Pulse", "Open", "Close", "Groove", "Fill"};
            const char** words = keyboardFor == KProject ? projectWords : keyboardFor == KPattern ? patternWords : keyboardFor == KMotion ? motionWords : trackWords;
            const std::string w = std::string(keyboardCursor > 0 && keyboardText[size_t(keyboardCursor - 1)] != ' ' ? " " : "") + words[quickWord++ % 11];
            if (int(keyboardText.size() + w.size()) <= keyboardLimit()) { keyboardText.insert(size_t(keyboardCursor), w); keyboardCursor += int(w.size()); }
            break;
        }
        case Start: finishName(); break;
        case Select: selectUsed = true; keyboardOpen = false; say("Name unchanged"); break;
        default: break;
        }
    }
    // START on the keyboard: a pattern or track name (blank clears it), or the project's.
    void finishName() {
        if (keyboardFor == KProject) { finishRename(); return; }
        std::string n = keyboardText;
        while (!n.empty() && n.back() == ' ') n.pop_back();
        if (!validName(n)) { say("Letters, numbers and symbols only, up to 16"); return; }
        keyboardOpen = false;
        if (keyboardFor == KPattern) {
            project.patternNames.resize(project.patterns.size());
            project.patternNames[size_t(keyboardIndex)] = n;
            say(n.empty() ? "Pattern " + two(keyboardIndex + 1) + " has no name" : "Pattern " + two(keyboardIndex + 1) + " is " + n);
        } else if (keyboardFor == KMotion) {
            project.motionNames[size_t(keyboardIndex)] = n;
            say(n.empty() ? motionLabel(keyboardIndex) + " has no name" : "M" + two(keyboardIndex + 1) + " is " + n);
        } else {
            project.trackNames[size_t(keyboardIndex)] = n;
            say(n.empty() ? "Track " + two(keyboardIndex + 1) + " has no name" : "Track " + two(keyboardIndex + 1) + " is " + n);
        }
    }
    void finishRename() {
        std::string n = keyboardText;
        while (!n.empty() && n.back() == ' ') n.pop_back();
        if (!nameIsValid(n)) { say("Use letters, numbers, spaces and - _ . ( )"); return; }
        keyboardOpen = false;
        if (n == name && !projectPath.empty()) return;
        std::error_code ec;
        const fs::path target = fs::path(projectsDir) / (n + ".trkr");
        if (fs::exists(target, ec) && target.string() != projectPath) { keyboardOpen = true; say("There's already a project called " + n); return; }
        if (!projectPath.empty() && fs::exists(projectPath, ec)) {
            fs::rename(projectPath, target, ec);
            if (ec) { say("Couldn't rename: " + ec.message()); return; }
            projectPath = target.string(); name = n;
            autosavedText.clear(); autosave(true);
            say("Renamed " + n);
        } else { name = n; projectPath = target.string(); saveProject(); }
    }
    void drawKeyboard(Draw& d) {
        drawOverlayBox(d, 30, 80, 580, 320);
        d.textAt(50, 92, keyboardFor == KProject ? "NAME THIS PROJECT" : keyboardFor == KPattern ? "NAME PATTERN " + two(keyboardIndex + 1) : keyboardFor == KMotion ? "NAME MOTION M" + two(keyboardIndex + 1) : "NAME TRACK " + two(keyboardIndex + 1), pal::amber);
        // The name, with its cursor.
        d.fill(50, 120, 540, 26, pal::bg);
        d.textAt(56, 124, keyboardText, pal::text);
        d.fill(56 + keyboardCursor * CellW, 122, 2, 22, pal::amber);
        for (int r = 0; r < 5; r++) {
            const int n = int(std::strlen(KeyRows[r]));
            for (int c = 0; c < n; c++) {
                const bool space = r == 4, cur = r == keyRow && c == keyCol;
                const int w = space ? 300 : 46, x = space ? 170 : 62 + c * 52, y = 162 + r * 38;
                d.fill(x, y, w, 32, cur ? pal::amber : pal::key);
                char ch = KeyRows[r][c];
                if (std::isalpha(static_cast<unsigned char>(ch)) && !keyboardUpper) ch = char(std::tolower(static_cast<unsigned char>(ch)));
                if (ch == '(' && bracketOpen()) ch = ')';
                const std::string label = space ? "SPACE" : std::string(1, ch);
                d.textAt(x + (w - int(label.size()) * CellW) / 2, y + 7, label, cur ? pal::bg : pal::text);
            }
        }
        d.textAt(50, 360, std::string("A type \x06 B delete \x06 Y ") + (keyboardUpper ? "lower" : "CAPS") + " \x06 X add a word", pal::faint);
        d.textAt(50, 380, "L1/R1 cursor \x06 START done \x06 SELECT cancel", pal::faint);
    }

    // ---- saving ----
    std::string recoveryPath() const { return projectsDir.empty() ? std::string() : (fs::path(projectsDir) / RecoveryName).string(); }
    // The next free automatic name: Song 001, Song 002...
    std::string freeName() const {
        std::error_code ec;
        for (int n = 1; n < 1000; n++) {
            char b[32]; snprintf(b, sizeof b, "Song %03d", n);
            if (!fs::exists(fs::path(projectsDir) / (std::string(b) + ".trkr"), ec)) return b;
        }
        return "Song";
    }
    // Keeps the recovery file and the session note up to date; quick when nothing changed.
    void autosave(bool now = false) {
        if (projectsDir.empty() || (!now && !SDL_TICKS_PASSED(SDL_GetTicks(), lastAutosave + 3000))) return;
        lastAutosave = SDL_GetTicks();
        const std::string text = writeProject(project);
        unsaved = text != savedText;
        if (!keepRecovery || text == autosavedText) return;
        std::error_code ec;
        fs::create_directories(projectsDir, ec);
        std::ofstream session((fs::path(projectsDir) / SessionName).string(), std::ios::trunc);
        session << projectPath << "\n" << name << "\n";
        std::string why;
        if (writeProjectFile(recoveryPath(), project, why)) autosavedText = text;
    }
    bool saveProject() {
        if (projectsDir.empty()) { say("There's no projects folder to save into"); return false; }
        std::error_code ec;
        fs::create_directories(projectsDir, ec);
        if (projectPath.empty()) { name = freeName(); projectPath = (fs::path(projectsDir) / (name + ".trkr")).string(); }
        std::string why;
        if (!writeProjectFile(projectPath, project, why)) { say(why); return false; }
        savedText = writeProject(project);
        unsaved = false;
        autosave(true);
        say("Saved " + name);
        return true;
    }

    void newProjectNow() {
        if (unsaved || (projectPath.empty() && writeProject(project) != writeProject(newProject()))) {
            if (!saveProject()) return;   // keep what's there before starting again
        }
        if (!switchTo(newProject(), "")) return;
        name = "New project";
        savedText = writeProject(project); unsaved = false;
        say("New project");
    }

    // ---- drawing ----
    void drawChrome(Draw& d, bool soundIsSynth) {
        d.clear(pal::bg);
        d.fill(0, 0, ScreenW, CellH, pal::panel);
        int x = d.textAt(6, 0, "OCKM TRKR", pal::amber);
        d.textAt(x, 0, fit(" \x06 " + name + (unsaved ? "*" : ""), 22), pal::text);
        std::string state = engine->playing ? "\x01 P" + two(engine->playingPattern + 1) + " R" + two(engine->row) : "\x02 STOP";
        if (engine->playing && engine->cuedPattern >= 0) state = "\x01 P" + two(engine->playingPattern + 1) + ">" + two(engine->cuedPattern + 1);
        int right = ScreenW - 6;
        float load = std::min(1.f, engine->voiceLoad.load());
        if (engine->budget.limited()) {
            d.fill(right - 60, 6, 60, 6, pal::key);
            d.fill(right - 60, 6, int(60 * load), 6, load < .7f ? pal::green : load < .9f ? pal::amber : pal::red);
            right -= 72;
        }
        std::string bpm = std::to_string(project.bpm) + " BPM";
        d.textAt(right - int(bpm.size()) * CellW, 0, bpm, pal::text);
        right -= int(bpm.size() + 1) * CellW;
        d.textAt(right - int(state.size()) * CellW, 0, state, engine->playing ? pal::green : pal::dim);

        (void)soundIsSynth;
        const char* tabs[] = {"PROJECT", "PATTERN", "INSTR", "MIXER", "JAM", "SONG"};
        int w = ScreenW / Tabs;
        for (int i = 0; i < Tabs; i++) {
            bool on = TabOrder[i] == tabOf(screen == ScrCopy ? copyReturn : screen);
            d.fill(i * w, CellH, w, CellH, on ? pal::amber : pal::bg);
            if (!on) d.fill(i * w, CellH * 2 - 2, w, 2, pal::line);
            std::string t = tabs[i];
            d.textAt(i * w + (w - int(t.size()) * CellW) / 2, CellH, t, on ? pal::bg : pal::dim);
        }
    }

    void drawInfo(Draw& d, const std::string& info) {
        d.fill(0, 414, ScreenW, 22, pal::panel);
        bool showMessage = !message.empty() && !SDL_TICKS_PASSED(SDL_GetTicks(), messageUntil);
        d.textAt(6, 416, fit(showMessage ? message : info, Cols - 1), showMessage ? pal::amber : pal::soft);
    }

    void drawHints(Draw& d, const std::vector<Hint>& hints) {
        d.fill(0, ScreenH - 24, ScreenW, 24, pal::bar);
        int total = 0;
        for (const auto& h : hints) total += int(std::string(h.key).size() + std::string(h.text).size() + 2);
        int gap = std::max(1, (Cols - total) / std::max<int>(1, int(hints.size())));
        int x = 4;
        for (const auto& h : hints) {
            std::string k = h.key;
            x = d.textOn(x, ScreenH - 21, k, pal::text, pal::key) + CellW / 2;
            x = d.textAt(x, ScreenH - 21, h.text, pal::dim) + gap * CellW;
        }
    }

    void drawPattern(Draw& d) {
        int len = length();
        bool playingHere = engine->playing && engine->playingPattern == pat;
        bool following = playingHere && follow;
        if (following) topRow = engine->row / VisibleRows * VisibleRows;   // page along with the playhead
        else topRow = std::clamp(topRow, std::max(0, row - VisibleRows + 1), row);
        topRow = std::clamp(topRow, 0, std::max(0, len - VisibleRows));
        firstLane = std::clamp(firstLane, std::max(0, lane - VisibleLanes + 1), lane);
        firstLane = std::clamp(firstLane, 0, std::max(0, int(lanes.size()) - VisibleLanes));

        for (int v = 0; v < VisibleLanes && firstLane + v < int(lanes.size()); v++) {
            const Lane& ln = lanes[size_t(firstLane + v)];
            int x = GridX + v * LaneW * CellW;
            const std::string& tn = project.trackNames[size_t(ln.track)];
            std::string head = tn.empty() ? "TRACK " + two(ln.track + 1) : two(ln.track + 1) + " " + fit(tn, 8);
            if (project.columns[size_t(ln.track)] > 1) head += " \x06 " + std::to_string(ln.column + 1);
            if (onTitle && ln.column == 0 && ln.track == lanes[size_t(lane)].track) d.textOn(x, CellH * 2, head, pal::bg, pal::amber);
            else d.textAt(x, CellH * 2, head, ln.column == 0 ? pal::text : pal::dim);
            float peak = std::min(1.f, engine->trackPeaks[size_t(ln.track)].load());
            d.fill(x, CellH * 3 + 1, 15 * CellW, 3, pal::key);
            d.fill(x, CellH * 3 + 1, int(15 * CellW * std::sqrt(peak)), 3, pal::green);
            d.textAt(x, CellH * 3 + 2, "NOT IN VEL FX", pal::faint);
        }

        Region s = normalised(sel);
        for (int i = 0; i < VisibleRows && topRow + i < len; i++) {
            int r = topRow + i, y = GridY + i * CellH;
            if (r % 4 == 0) d.fill(0, y, ScreenW, CellH, pal::beat);
            if (playingHere && engine->row == r) d.fill(0, y, 3, CellH, pal::green);
            d.textAt(8, y, two(r), r % 4 == 0 ? pal::soft : pal::faint);
            for (int v = 0; v < VisibleLanes && firstLane + v < int(lanes.size()); v++) {
                int l = firstLane + v, x = GridX + v * LaneW * CellW;
                const Cell& c = cellAt(pattern(), r, lanes[size_t(l)]);
                bool inSel = selecting && r >= s.row0 && r <= s.row1 && l >= s.lane0 && l <= s.lane1;
                if (inSel) d.fill(x - 2, y, 15 * CellW + 4, CellH, pal::select);
                std::string fields[5] = {
                    noteText(c),
                    c.instrument >= 0 ? two(c.instrument + 1) : "--",
                    c.note >= 0 ? three(c.velocity) : "---",
                    std::string(1, c.effect ? effectLetter(c.effect) : '-'),
                    c.effect == Pitch ? signedTwo(c.value - PitchCentre) : c.effect == Chord ? chordTag(c.value) : c.effect == Acid ? acidTag(c.value) : c.effect == MotionFx || c.effect == ShapeFx ? (c.value ? " " + two(c.value) : "OFF") : c.effect ? three(c.value) : "---"};
                const int offsets[5] = {0, 4, 7, 11, 12};
                // A slice shows in gold, or red when the sample hasn't got that slice.
                const ui::Colour noteColour = sliceMissing(c) ? pal::red : c.note >= 0 && sliced(c.instrument) ? pal::gold : pal::text;
                const ui::Colour colours[5] = {noteColour, pal::gold, pal::dim, pal::blue, pal::blue};
                for (int f = 0; f < 5; f++) {
                    bool empty = fields[f][0] == '-';
                    int fx = x + offsets[f] * CellW;
                    if (!selecting && !onTitle && r == row && l == lane && f == field) d.textOn(fx, y, fields[f], pal::bg, pal::amber);
                    else d.textAt(fx, y, fields[f], empty ? pal::faint : colours[f]);
                }
            }
        }
        if (len > VisibleRows) {
            int barH = VisibleRows * CellH, thumb = barH * VisibleRows / len, top = barH * topRow / len;
            d.fill(ScreenW - 4, GridY, 2, barH, pal::line);
            d.fill(ScreenW - 4, GridY + top, 2, thumb, pal::dim);
        }
        int footY = GridY + VisibleRows * CellH + 6;
        if (engine->playing && !playingHere) {
            std::string what = "EDITING " + two(pat + 1) + " \x06 PLAYING " + two(engine->playingPattern + 1);
            if (engine->cuedPattern == pat) what += " \x06 CUED";
            d.textOn(6, footY, what, pal::bg, pal::amber);
        } else {
            d.textAt(6, footY, "PATTERN " + two(pat + 1) + (patternName(pat).empty() ? " OF " + std::to_string(project.patterns.size()) : " \x06 " + patternName(pat)), patternName(pat).empty() ? pal::faint : pal::gold);
        }
        std::string rows = "ROWS " + two(topRow) + "-" + two(std::min(len, topRow + VisibleRows) - 1) + " OF " + std::to_string(len);
        int rowsX = ScreenW - 6 - int(rows.size()) * CellW;
        d.textAt(rowsX, footY, rows, len > VisibleRows ? pal::soft : pal::faint);
        if (following) d.textOn(rowsX - 8 * CellW, footY, "FOLLOW", pal::bg, pal::green);

        std::string info;
        if (onTitle) {
            info = "TRACK " + two(lanes[size_t(lane)].track + 1) + " \x06 A: ITS PAGE IN PROJECT";
        } else if (selecting) {
            info = "BLOCK  ROWS " + two(s.row0) + "-" + two(s.row1) + " \x06 " + std::to_string(s.lane1 - s.lane0 + 1) + " LANES";
        } else {
            const Cell& c = cell();
            switch (currentField()) {
            case Field::Note:
                if (c.note >= 0 && sliced(c.instrument))
                    info = sliceMissing(c) ? "SLICE " + two(c.note - SliceBaseNote + 1) + " \x06 NOT IN THIS SAMPLE (" + std::to_string(sliceCount(c.instrument)) + ")"
                                           : "SLICE " + two(c.note - SliceBaseNote + 1) + " OF " + two(sliceCount(c.instrument)) + " \x06 " + instrumentName(c.instrument);
                else if (c.note == -1 && sliced(lastInstrument))
                    info = "EMPTY \x06 A inserts #" + two((previousSlice(lastInstrument) + 1) % sliceCount(lastInstrument) + 1) + " " + two(lastInstrument + 1);
                else info = c.note == -1 ? "EMPTY \x06 A inserts " + noteName(nextNote()) + " " + two(lastInstrument + 1) : "NOTE " + noteName(c.note) + " \x06 " + instrumentName(c.instrument);
                break;
            case Field::Instrument: info = c.instrument < 0 ? "NO INSTRUMENT" : "INSTRUMENT " + two(c.instrument + 1) + " \x06 " + instrumentName(c.instrument); break;
            case Field::Velocity: info = "VELOCITY " + std::to_string(c.velocity) + " OF 127"; break;
            case Field::Effect:
            case Field::Value:
                if (c.effect == Pitch) info = "PITCH " + signedTwo(c.value - PitchCentre) + " SEMITONES \x06 this step only";
                else if (c.effect == Chord) info = "CHORD " + chordNotes(c) + " \x06 " + ChordShapes[std::clamp(c.value, 0, ChordCount - 1)].name;
                else if (c.effect == ShapeFx) info = c.value ? "SHAPE " + upper(shapePresets()[size_t(std::min(c.value, int(shapePresets().size())) - 1)].name) + ", THIS NOTE" : "NO SHAPE ON THIS NOTE";
                else if (c.effect == MotionFx) info = c.value ? "MOTION " + motionLabel(c.value - 1) + " FROM HERE" + (c.value - 1 < Motions && !project.motions[size_t(c.value - 1)].used ? " (NOT MADE YET)" : "") : "STOPS THE TRACK'S MOTION";
                else if (c.effect == Acid) info = std::string(c.value == AcidAccent ? "ACCENT" : c.value == AcidSlide ? "SLIDE FROM THE NOTE BEFORE" : "ACCENT AND SLIDE") + " \x06 BSS AND 03";
                else info = std::string(effectName(c.effect)) + (c.effect ? " " + std::to_string(c.value) : " \x06 A+\x03\x01 chooses one");
                break;
            }
        }
        drawInfo(d, info);
        if (selecting) drawHints(d, {{"Y+A", "copy"}, {"Y+X", "cut"}, {"B+A", "clear"}, {"A+\x03\x01", "transpose"}, {"B", "done"}});
        else if (engine->playing && !playingHere)
            drawHints(d, {{"START", engine->cuedPattern == pat ? "uncue" : "cue next"}, {"B+START", "now"}, {"L1/R1", "pattern"}, {"SEL", "help"}});
        else if (playingHere && !follow)
            drawHints(d, {{"A+\x03\x01", "\x0b""1"}, {"A+\x04\x05", "\x0b""10"}, {"B+A", "clear"}, {"X", "hear"}, {"SEL+A", "follow"}});
        else drawHints(d, {{"A+\x03\x01", "\x0b""1"}, {"A+\x04\x05", "\x0b""10"}, {"B+A", "clear"}, {"X", "hear"}, {"Y", "block"}, {"SEL", "help"}});
    }

    // S sample, # sliced sample (notes choose slices), B Braids, P Plaits, R Rings.
    static std::string badge(const InstrumentSpec& s) { return s.type == "plaits" ? "P" : s.type == "braids" ? "B" : s.type == "rings" ? "R" : s.type == "bss" ? "b" : s.type == "acid" ? "3" : s.type == "fmkit" ? "F" : s.type == "rhodes" || s.type == "organ" || s.type == "piano" || s.type == "stab" || s.type == "hard" ? "K" : s.type == "mono" ? "M" : s.type == "midi" ? "~" : (s.path.empty() && s.demo < 0) ? " " : s.sliceKeys ? "#" : "S"; }

    void drawInstrument(Draw& d) {
        if (browsing) { drawBrowser(d); return; }
        const int top = CellH * 2 + 6, rows = 18, listW = 20 * CellW;
        instTop = std::clamp(instTop, std::max(0, inst - rows + 1), inst);
        for (int i = 0; i < rows && instTop + i < Instruments; i++) {
            int n = instTop + i, y = top + i * CellH;
            const InstrumentSpec& s = project.instruments[size_t(n)];
            if (n == inst) d.fill(0, y, listW, CellH, instList ? pal::amber : pal::select);
            ui::Colour fg = n == inst && instList ? pal::bg : pal::text;
            d.textAt(4, y, two(n + 1), n == inst && instList ? pal::bg : pal::faint);
            std::string b = badge(s);
            ui::Colour bc = b == "P" ? ui::Colour{201, 178, 255} : b == "B" || b == "#" ? pal::gold : pal::green;
            d.textAt(4 + 3 * CellW, y, b, n == inst && instList ? pal::bg : bc);
            std::string nm = (s.path.empty() && s.demo < 0 && !s.isSynth()) ? "Empty" : instrumentName(n);
            d.textAt(4 + 5 * CellW, y, fit(nm, 14), s.path.empty() && s.demo < 0 && !s.isSynth() ? (n == inst && instList ? pal::bg : pal::faint) : fg);
        }
        d.fill(listW + 4, top, 1, rows * CellH, pal::line);

        const int x = listW + 16, valX = x + 11 * CellW, valW = (ScreenW - valX) / CellW - 1;
        const InstrumentSpec& s = spec();
        d.textAt(x, top, fit(two(inst + 1) + " \x06 " + instrumentName(inst), 31), pal::amber);
        auto fields = instFields();
        instRow = std::clamp(instRow, 0, int(fields.size()) - 1);
        instFieldTop = std::clamp(instFieldTop, std::max(0, instRow - VisibleFields + 1), instRow);
        instFieldTop = std::min(instFieldTop, std::max(0, int(fields.size()) - VisibleFields));
        int y = top + CellH * 2;
        std::string help;
        if (instFieldTop > 0) d.textAt(ScreenW - 3 * CellW, y, "\x04", pal::faint);
        for (size_t i = size_t(instFieldTop); i < fields.size() && int(i) < instFieldTop + VisibleFields; i++) {
            std::string label, value;
            switch (fields[i]) {
            case IType: label = "TYPE"; value = s.isSynth() ? upper(engineTitle(s.synth.engine)) : "SAMPLE"; help = "Sample or a synth \x06 A+\x03\x01 changes"; break;
            case ISound:
                if (s.isSynth() && isMidiEngine(s.synth.engine)) {
                    const int out = std::clamp(s.synth.controls[0], 0, MidiOuts - 1);
                    const std::string there = midi ? midi->name(out) : std::string();
                    label = "SENDS TO"; value = midiTarget(s.synth, false) + (there.empty() ? "" : " \x06 " + there);
                    help = there.empty() ? "Nothing on out " + std::to_string(out + 1) + ": plug in a USB MIDI device" : "A sets the out and channel";
                }
                else if (s.isSynth()) { label = "MODEL"; value = std::to_string(s.synth.model + 1) + " " + plain(modelName(s.synth.engine, s.synth.model)); help = "A+\x03\x01 one model, A+\x04\x05 ten"; }
                else { label = "SAMPLE"; value = s.path.empty() ? (s.demo >= 0 ? instrumentName(inst) : "none") : s.path.substr(s.path.find_last_of('/') + 1); help = s.path.empty() && s.demo < 0 ? "A browses " + samplesRoot : "A edits it: chops, trim, tempo \x06 another sample: A on the list"; }
                break;
            case ILevel: label = "LEVEL"; value = (s.fx.level > 0 ? "+" : "") + std::to_string(s.fx.level) + " dB" + (levelMatched[size_t(inst)] ? " \x06 MATCHED" : ""); help = "Its loudness \x06 A matches it to the others \x06 A+\x04\x05 6 dB"; break;
            case ITable: {
                const InstrumentTable& t = s.table;
                const int at = t.on ? shapePresetOf(t) : -1;
                label = "SHAPE"; value = !t.on ? "OFF" : at >= 0 ? upper(shapePresets()[size_t(at)].name) : "CUSTOM \x06 " + std::to_string(t.length) + (t.length == 1 ? " ROW" : " ROWS") + " \x06 " + tableSpeedName(t.speed);
                help = "Arps, gates, drops on every note \x06 A+\x03\x01 picks \x06 A edits the rows"; break;
            }
            case IKeys: label = "KEYS"; value = s.sliceKeys ? "SLICES" : "PITCH"; help = s.sliceKeys ? "Notes choose slices: C-4 is slice 1 (#01)" : "Notes play the sample higher or lower"; break;
            case IRoot: label = "ROOT"; value = rootText(inst); help = s.sliceKeys ? "Not used while notes choose slices" : "The note it really is \x06 A detects \x06 A+\x04\x05 an octave"; break;
            case ITune: label = "PITCH"; value = s.tune ? signedTwo(s.tune) + " semitones" : "0"; help = s.stretch ? "The whole sample, tempo unchanged (STRETCH on)" : "The whole sample, turntable style \x06 A+\x04\x05 an octave"; break;
            case IFine: label = "FINE"; value = s.fine ? signedTwo(s.fine) + " cents" : "0"; help = "Fine tuning, in hundredths of a semitone"; break;
            case IOneShot: label = "ONE-SHOT"; value = s.oneShot ? "ON" : "OFF"; help = s.oneShot ? "Plays to the end, ignoring note release" : "Fades out when the note is released"; break;
            case IFilter: label = "FILTER"; value = s.fx.filter == 1 ? "LOW-PASS" : s.fx.filter == 2 ? "HIGH-PASS" : "OFF"; help = "Off, low-pass or high-pass"; break;
            case ICutoff: {
                label = "CUTOFF";
                double hz = cutoffHz(s.fx.cutoff);
                char b[32];
                if (hz >= 1000) snprintf(b, sizeof b, "%d  %.1f kHz", s.fx.cutoff, hz / 1000); else snprintf(b, sizeof b, "%d  %d Hz", s.fx.cutoff, int(hz));
                value = b; help = "A+\x03\x01 by 1, A+\x04\x05 by 10";
                break;
            }
            case ISend: label = "DELAY SEND"; value = std::to_string(s.fx.send); help = "How much goes to the shared delay"; break;
            case IReverb: label = "REVERB SEND"; value = std::to_string(s.fx.reverb); help = "How much goes to the shared reverb (Project screen)"; break;
            case IDrive: label = "DRIVE"; value = s.fx.drive ? std::to_string(s.fx.drive) : "OFF"; help = "Dirt after the filter \x06 A+\x04\x05 by 10"; break;
            case IDriveType: {
                label = "DRIVE TYPE"; value = driveTypeName(s.fx.driveType);
                static const char* why[] = {"Soft: warm, like tape", "Hard: clipped and gritty", "Fold: folds loud peaks back, metallic", "Crush: fewer bits and a lower sample rate"};
                help = why[std::clamp(s.fx.driveType, 0, DriveTypes - 1)];
                break;
            }
            case IEqLow: label = "EQ LOW"; value = gainText(s.fx.eqLow); help = "Below 120 Hz \x06 A+\x04\x05 6 dB"; break;
            case IEqMid: label = "EQ MID"; value = gainText(s.fx.eqMid); help = "Around EQ MID AT \x06 A+\x04\x05 6 dB"; break;
            case IEqFreq: {
                label = "EQ MID AT"; const double hz = eqMidHz(s.fx.eqFreq); char b[32];
                if (hz >= 1000) snprintf(b, sizeof b, "%.1f kHz", hz / 1000); else snprintf(b, sizeof b, "%d Hz", int(hz));
                value = b; help = "Where the middle band works, 200 Hz to 8 kHz"; break;
            }
            case IEqHigh: label = "EQ HIGH"; value = gainText(s.fx.eqHigh); help = "Above 8 kHz \x06 A+\x04\x05 6 dB"; break;
            case IEq: label = "EQ"; value = eqSummary(s.fx); help = "Low, mid and high bands \x06 A opens them"; break;
            case IMotion: {
                const int n = int(motionsFor(instEngine()).size());
                label = "MOTION"; value = n ? std::to_string(n) + (n == 1 ? " MOTION" : " MOTIONS") : "NONE";
                help = "Controls that move in time with the pattern \x06 A opens"; break;
            }
            }
            if (fields[i] == IFilter) y += 8;
            d.textAt(x, y, label, pal::dim);
            value = fit(value, size_t(valW));
            while (!value.empty() && value.back() == ' ') value.pop_back();
            bool cur = !instList && int(i) == instRow;
            if (cur) d.textOn(valX, y, value, pal::bg, pal::amber); else d.textAt(valX, y, value, pal::text);
            if (int(i) == instRow) helpText = help;
            y += CellH + 2;
        }
        if (instFieldTop + VisibleFields < int(fields.size())) d.textAt(ScreenW - 3 * CellW, y - CellH - 2, "\x05", pal::faint);
        int used = usedSteps(inst);
        if (s.isSynth() || !s.path.empty() || s.demo >= 0) d.textAt(x, top + 15 * CellH, "X PLAYS " + (sliced(inst) ? std::string("#01") : noteName(hearNote())), pal::soft);
        d.textAt(x, top + 16 * CellH, used ? "Used on " + std::to_string(used) + (used == 1 ? " step" : " steps") : "Not used in any pattern", pal::faint);

        drawInfo(d, instList ? "INSTRUMENT " + two(inst + 1) + " \x06 " + instrumentName(inst) : helpText);
        if (instList) drawHints(d, {{"\x04\x05", "choose"}, {"A", "sound"}, {"\x01", "settings"}, {"X", "hear"}, {"B+A", "empty"}});
        else drawHints(d, {{"A+\x03\x01", "change"}, {"A", fields[size_t(instRow)] == ISound ? (s.isSynth() || !s.path.empty() || s.demo >= 0 ? "edit" : "browse") : fields[size_t(instRow)] == ITable || fields[size_t(instRow)] == IEq || fields[size_t(instRow)] == IMotion ? "edit" : fields[size_t(instRow)] == IRoot ? "detect" : fields[size_t(instRow)] == ILevel ? "match" : "toggle"}, {"X", "hear"}, {"L1/R1", "instrument"}, {"\x03", "list"}});
    }
    std::string helpText;

    void drawBrowser(Draw& d) {
        namespace fs = std::filesystem;
        const int top = CellH * 2;
        d.fill(0, top, ScreenW, 22, pal::panel);
        std::string where = browseDir;
        if (where.rfind(samplesRoot, 0) == 0) where = "samples" + where.substr(samplesRoot.size());
        else if (!projectDir.empty() && where.rfind(projectDir, 0) == 0) where = "this project" + where.substr(projectDir.size());
        if (where.size() > 38) where = "..." + where.substr(where.size() - 35);   // keep the end, where you are
        d.textAt(6, top + 2, fit(where, 38), pal::text);
        std::string count = std::to_string(entries.size()) + " ITEMS";
        d.textAt(ScreenW - 6 - int(count.size()) * CellW, top + 2, count, pal::dim);
        const int listY = top + 28, rows = 18;
        browseTop = std::clamp(browseTop, std::max(0, browseRow - rows + 1), browseRow);
        for (int i = 0; i < rows && browseTop + i < int(entries.size()); i++) {
            const Entry& e = entries[size_t(browseTop + i)];
            int y = listY + i * CellH;
            bool cur = browseTop + i == browseRow;
            if (cur) d.fill(0, y, ScreenW, CellH, pal::amber);
            ui::Colour fg = cur ? pal::bg : e.dir ? pal::blue : e.wav ? pal::text : pal::faint;
            d.textAt(6, y, e.dir ? "\x01" : (previewing == e.name ? "\x07" : " "), cur ? pal::bg : pal::green);
            d.textAt(6 + 2 * CellW, y, fit(e.name, 40), fg);
            d.textAt(ScreenW - 6 - int(e.meta.size()) * CellW, y, e.meta, cur ? pal::bg : pal::dim);
        }
        if (entries.empty()) d.textAt(6, listY, "No folders or WAV files here.", pal::dim);
        drawInfo(d, previewing.empty() ? "Choosing a sample for instrument " + two(inst + 1) : "\x07 Previewing " + previewing);
        drawHints(d, {{"X", "preview"}, {"A", "open / use"}, {"B", "up"}, {"hold B", "close"}, {"B+\x04\x05", "page"}});
    }

    static std::vector<std::string> wrap(const std::string& text, size_t width) {
        std::vector<std::string> lines;
        std::string line, word;
        auto flush = [&] { if (!word.empty()) { if (!line.empty() && line.size() + 1 + word.size() > width) { lines.push_back(line); line.clear(); } line += (line.empty() ? "" : " ") + word; word.clear(); } };
        for (char c : text) { if (c == ' ') flush(); else word += c; }
        flush();
        if (!line.empty()) lines.push_back(line);
        return lines;
    }
    static std::string envelopeTime(int value) {
        double sec = envelopeSeconds(value);
        char b[16];
        if (sec < 1) snprintf(b, sizeof b, "%d ms", int(sec * 1000 + .5)); else snprintf(b, sizeof b, "%.1f s", sec);
        return b;
    }

    void drawSynth(Draw& d) {
        const int top = CellH * 2 + 6;
        InstrumentSpec& s = spec();
        if (!s.isSynth()) {
            d.textAt(40, 150, two(inst + 1) + " \x06 " + fit(instrumentName(inst), 30), pal::amber);
            d.textAt(40, 186, "This instrument plays a sample.", pal::soft);
            d.textAt(40, 222, "The sample editor comes later. To make a", pal::dim);
            d.textAt(40, 246, "synth, press A on it in the Instrument list.", pal::dim);
            d.textAt(40, 270, "Instrument screen.", pal::dim);
            drawInfo(d, "");
            drawHints(d, {{"L1/R1", "instrument"}, {"SEL+\x03", "instrument screen"}, {"Y+B", "paste"}});
            return;
        }
        SynthPatch& p = s.synth;
        d.textAt(16, top, two(inst + 1) + " \x06 " + upper(engineTitle(p.engine)), pal::amber);
        {   // the note you hear: the preset's own note, or C-4
            const std::string playing = synthHeld ? "\x07 PLAYING " + noteName(heldNote) : "X PLAYS " + noteName(hearNote());
            if (synthHeld) d.textOn(ScreenW - 16 - int(playing.size()) * CellW, top, playing, pal::bg, pal::green);
            else d.textAt(ScreenW - 16 - int(playing.size()) * CellW, top, playing, pal::dim);
        }
        auto fields = synthFields();
        synthRow = std::clamp(synthRow, 0, int(fields.size()) - 1);
        const int labelX = 16, barX = labelX + 11 * CellW, barW = 22 * CellW, valX = barX + barW + 14;
        int y = top + CellH + 16;
        const bool bass = usesControls(p.engine);
        for (size_t i = 0; i < fields.size(); i++) {
            SynthField f = fields[i];
            bool cur = int(i) == synthRow;
            if (f == SAttack) y += 12;
            if (bass && i == 1) {   // the pages, under the preset: ◀▶ turns them
                y += 6;
                int x = labelX;
                for (int k = 0; k < enginePageCount(p.engine); k++) {
                    const std::string name = std::string(" ") + enginePages(p.engine)[k].name + " ";
                    if (k == controlPage) x = d.textOn(x, y, name, pal::bg, pal::gold);
                    else x = d.textAt(x, y, name, pal::dim);
                    x += CellW;
                }
                d.textAt(x + CellW, y, "\x03\x01 page", pal::faint);
                y += CellH + 12;
            }
            if (cur) d.textOn(labelX - 4, y, " " + std::string(synthLabel(f, p)) + " ", pal::bg, pal::amber);
            else d.textAt(labelX, y, synthLabel(f, p), pal::dim);
            if (f == SPreset) {
                int at = presetOf[size_t(inst)];
                if (at < 0) d.textAt(barX, y, "none", pal::faint);
                else {
                    const BuiltInPreset& b = builtInPresets(p.engine)[at];
                    int ex = d.textAt(barX, y, b.name, cur ? pal::text : pal::soft);
                    if (!samePatch(p, b.patch)) d.textAt(ex + CellW, y, "edited", pal::amber);
                    else if (!isMidiEngine(p.engine)) d.textAt(ex + CellW, y, presetGroupNames[b.group], pal::faint);
                }
            } else if (f == SModel) {
                std::string m = std::to_string(p.model + 1) + " " + plain(modelName(p.engine, p.model));
                d.textAt(barX, y, fit(m, 34), cur ? pal::text : pal::soft);
            } else if (f >= SControl && engineControls(p.engine)[int(f) - SControl].options[0] && engineControls(p.engine)[int(f) - SControl].max > 2) {
                // a switch with many positions (FM Kit's Drum): the one it's on
                const EngineControl& c = engineControls(p.engine)[int(f) - SControl];
                std::string opts = c.options, name;
                for (int k = 0, at = 0; k <= synthValue(p, f); k++) { size_t end = opts.find('|', size_t(at)); if (end == std::string::npos) end = opts.size(); name = opts.substr(size_t(at), end - size_t(at)); at = int(end) + 1; }
                const int ex = d.textOn(barX, y, " " + upper(name) + " ", pal::bg, cur ? pal::amber : pal::blue);
                d.textAt(ex + CellW, y, std::to_string(synthValue(p, f) + 1) + "/" + std::to_string(c.max + 1), pal::faint);
            } else if (f >= SControl && engineControls(p.engine)[int(f) - SControl].options[0]) {   // a switch: its positions
                const EngineControl& c = engineControls(p.engine)[int(f) - SControl];
                std::string opts = c.options;
                int x = barX, k = 0;
                for (size_t at = 0; at <= opts.size(); k++) {
                    size_t end = opts.find('|', at); if (end == std::string::npos) end = opts.size();
                    const std::string o = " " + upper(opts.substr(at, end - at)) + " ";
                    if (k == synthValue(p, f)) x = d.textOn(x, y, o, pal::bg, cur ? pal::amber : pal::blue);
                    else x = d.textAt(x, y, o, pal::faint);
                    x += CellW; at = end + 1;
                }
            } else {
                int v = synthValue(p, f);
                const int low = f >= SControl ? engineControls(p.engine)[int(f) - SControl].min : 0, high = f >= SControl ? engineControls(p.engine)[int(f) - SControl].max : 100;
                d.fill(barX, y + 6, barW, 6, pal::key);
                d.fill(barX, y + 6, barW * (v - low) / std::max(1, high - low), 6, cur ? pal::amber : pal::blue);
                std::string value = low < 0 && v > 0 ? "+" + std::to_string(v) : std::to_string(v);
                if (f == SAttack || f == SDecay || f == SRelease) value += std::string(5 - value.size(), ' ') + envelopeTime(v);
                d.textAt(valX, y, value, cur ? pal::text : pal::soft);
            }
            y += CellH + 6;
        }
        if (isMidiEngine(p.engine)) {   // where it goes, as plugged in now
            y += 6;
            d.textAt(labelX, y, fit("Sends to " + midiTarget(p), 48), midi && !midi->name(p.controls[0]).empty() ? pal::soft : pal::amber);
            y += CellH + 6;
        }
        // What the current control does on this model.
        SynthField f = fields[size_t(synthRow)];
        int ty = std::max(312, y + 4);   // below the last row: Rings has two more than Braids
        const int modelEnd = ty + (ty > 320 ? 0 : 22);   // with less room, one line of the model's description
        bool modelLine = f != SModel && f != SPreset;
        if (modelLine) for (const auto& l : wrap(plain(synthHelp(SModel)), 51)) { if (ty > modelEnd) break; d.textAt(16, ty, l, pal::faint); ty += 22; }
        if (modelLine) ty += 6;
        for (const auto& l : wrap(plain(synthHelp(f)), 51)) { if (ty > 392) break; d.textAt(16, ty, l, pal::soft); ty += 22; }
        drawInfo(d, "Y+A copies this instrument \x06 Y+B pastes one here");
        if (f == SPreset) drawHints(d, {{"A", "list"}, {"A+\x03\x01", "next"}, {"X", "play"}, {"B", "back"}, {"L1/R1", "instr"}});
        else drawHints(d, {{"A+\x03\x01/\x04\x05", "1/10"}, {"X", "play"}, {"B+A", "reset"}, {"B", "back"}});
    }

    static std::string seconds(int frames) { char b[16]; snprintf(b, sizeof b, "%.3f s", frames / Rate); return b; }
    static std::string millis(int frames) { return std::to_string(int(std::lround(frames * 1000.0 / Rate))) + " ms"; }

    void drawSampleEditor(Draw& d) {
        const InstrumentSpec& sp = spec();
        if (sp.path.empty() && sp.demo < 0) {
            d.textAt(40, 150, two(inst + 1) + " \x06 Empty", pal::amber);
            d.textAt(40, 186, "No sample here yet.", pal::soft);
            d.textAt(40, 222, "Press A on it in the Instrument list.", pal::dim);
            drawInfo(d, "");
            drawHints(d, {{"SEL+\x03", "instrument screen"}, {"B", "back"}});
            return;
        }
        openSampleEditor();
        auto src = sampleSourceOf(inst);
        const int frames = src ? int(src->size() / 2) : 0;
        if (viewEnd <= viewStart || viewEnd > frames) { viewStart = 0; viewEnd = std::max(1, frames); }
        const SampleEdit& e = sp.edit;
        const int slices = e.chops.empty() ? 1 : int(e.chops.size()) + 1, end = e.end < 0 ? frames : e.end;
        const int top = CellH * 2 + 4;
        d.textAt(8, top, fit(two(inst + 1) + " \x06 " + instrumentName(inst), 32), pal::amber);
        std::string right = stretching[size_t(inst)] ? "STRETCHING..." : std::to_string(slices) + (slices == 1 ? " SLICE" : " SLICES") + (sp.sliceKeys ? " \x06 ON KEYS" : "");
        d.textAt(ScreenW - 8 - int(right.size()) * CellW, top, right, stretching[size_t(inst)] ? pal::green : sp.sliceKeys ? pal::gold : pal::dim);

        // The waveform: min and max per column, brighter inside the trim.
        const int wx = 8, wy = top + CellH + 6, ww = ScreenW - 16, wh = 110, mid = wy + wh / 2, span = viewEnd - viewStart;
        d.fill(wx, wy, ww, wh, pal::panel);
        auto xOf = [&](int f) { return wx + int((long long)(f - viewStart) * ww / std::max(1, span)); };
        if (src) {
            const std::vector<float>& pcm = *src;
            for (int px = 0; px < ww; px++) {
                int f0 = viewStart + int((long long)px * span / ww), f1 = std::max(f0 + 1, viewStart + int((long long)(px + 1) * span / ww));
                f1 = std::min(f1, frames);
                float lo = 0, hi = 0;
                const int stride = std::max(1, (f1 - f0) / 48);
                for (int f = f0; f < f1; f += stride) { float m = .5f * (pcm[size_t(f) * 2] + pcm[size_t(f) * 2 + 1]); lo = std::min(lo, m); hi = std::max(hi, m); }
                const bool kept = f0 >= e.start && f0 < end;
                int y0 = mid - int(hi * (wh / 2 - 2)), y1 = mid - int(lo * (wh / 2 - 2));
                d.fill(wx + px, y0, 1, std::max(1, y1 - y0), kept ? pal::blue : pal::key);
            }
        }
        // Trim edges, chops (numbered by the slice they start), and the playhead.
        // Lines first, then the numbers over them, only where they fit (zoom in on a busy break to read them all).
        struct Label { int x; ui::Colour c; std::string text; bool always; };
        std::vector<Label> labels;
        auto marker = [&](int f, ui::Colour c, const std::string& label, bool always = false) {
            if (f < viewStart || f > viewEnd) return;
            int x = std::min(xOf(f), wx + ww - 2);
            d.fill(x, wy, 2, wh, c);
            if (!label.empty()) labels.push_back({x + 2, c, label, always});
        };
        marker(e.start, selectedMarker == -1 ? pal::amber : pal::dim, "01");
        for (size_t i = 0; i < e.chops.size(); i++) marker(e.chops[i], int(i) == selectedMarker ? pal::amber : pal::gold, two(int(i) + 2));
        if (selectedMarker >= 0) marker(e.chops[size_t(selectedMarker)], pal::amber, two(selectedMarker + 2), true);   // the picked one always labelled
        int labelsEnd = 0;
        for (const Label& l : labels) {
            const int w = int(l.text.size()) * CellW;
            if (l.x + w >= wx + ww || (!l.always && l.x < labelsEnd)) continue;
            d.textOn(l.x, wy + 1, l.text, pal::bg, l.c);
            if (!l.always) labelsEnd = l.x + w + 2;
        }
        if (end < frames) marker(end, pal::dim, "");
        const int head = audio ? audio->playFrame.load() : -1;
        if (head >= 0) marker(head, pal::green, "");
        std::string zoomText = span >= frames ? "WHOLE SAMPLE" : "ZOOM x" + std::to_string(std::max(1, frames / std::max(1, span)));
        d.textAt(wx, wy + wh + 2, seconds(viewStart), pal::faint);
        d.textAt(wx + (ww - int(zoomText.size()) * CellW) / 2, wy + wh + 2, zoomText, pal::faint);
        d.textAt(wx + ww - 9 * CellW, wy + wh + 2, seconds(viewEnd), pal::faint);

        // The rows.
        int y = wy + wh + CellH + 6;
        std::string help;
        const int visible = 11;   // the rows scroll to keep the cursor on screen
        sampleTop = std::clamp(sampleTop, std::max(0, sampleRow - visible + 1), sampleRow);
        if (sampleTop > 0) d.textAt(ScreenW - 2 * CellW, y, "\x04", pal::faint);
        if (sampleTop + visible < int(SampleRows)) d.textAt(ScreenW - 2 * CellW, y + (visible - 1) * CellH, "\x05", pal::faint);
        for (int r = sampleTop; r < std::min(int(SampleRows), sampleTop + visible); r++) {
            std::string label, value;
            switch (SampleRow(r)) {
            case RChops:
                label = "CHOPS";
                value = selectedMarker < 0 ? "#01 FROM THE START" : "#" + two(selectedMarker + 2) + " AT " + seconds(e.chops[size_t(selectedMarker)]);
                help = "R1 chops as X plays \x06 \x03\x01 or L2/R2 pick \x06 A+\x03\x01 moves";
                break;
            case RAuto:
                label = "AUTO";
                value = autoTransients ? "TRANSIENTS \x06 SENSITIVITY " + std::to_string(autoSensitivity) : "EQUAL \x06 " + std::to_string(autoCount) + " PARTS";
                help = "A chops it \x06 A+\x03\x01 " + std::string(autoTransients ? "sensitivity" : "how many") + " \x06 A+\x04\x05 equal or transients";
                break;
            case RStart: label = "START"; value = seconds(e.start); help = "Trim the start \x06 A+\x03\x01 fine, A+\x04\x05 coarse (zoom for finer)"; break;
            case REnd: label = "END"; value = seconds(end); help = "Trim the end \x06 A+\x03\x01 fine, A+\x04\x05 coarse (zoom for finer)"; break;
            case RFadeIn: label = "FADE IN"; value = millis(e.fadeIn); help = "Each slice fades in \x06 A+\x03\x01 1 ms, A+\x04\x05 10 ms"; break;
            case RFadeOut: label = "FADE OUT"; value = millis(e.fadeOut); help = "Each slice fades out \x06 A+\x03\x01 1 ms, A+\x04\x05 10 ms"; break;
            case RReverse: label = "REVERSE"; value = e.reverse ? "ON" : "OFF"; help = "Plays the sample, and each slice, backwards"; break;
            case RNormalise: label = "NORMALISE"; value = e.normalize ? "ON" : "OFF"; help = "Brings each slice up to -1 dB"; break;
            case RBpm: {
                char b[24];
                const int guess = sp.bpm10 ? 0 : guessedBpm10();
                if (sp.bpm10) snprintf(b, sizeof b, "%.1f", sp.bpm10 / 10.0); else if (guess) snprintf(b, sizeof b, "%.1f GUESSED", guess / 10.0); else snprintf(b, sizeof b, "?");
                label = "BPM"; value = std::string(b) + " \x06 PROJECT " + std::to_string(engine->bpm.load());
                help = "The loop's own tempo \x06 A+\x03\x01 by 1, A+\x04\x05 by 10";
                break;
            }
            case RSync: label = "SYNC"; value = sp.sync ? "ON \x06 FOLLOWS THE PROJECT" : "OFF"; help = "Plays at the project's tempo instead of its own"; break;
            case RStretch:
                label = "STRETCH"; value = sp.stretch ? "ON \x06 TEMPO AND PITCH APART" : "OFF \x06 TURNTABLE";
                help = sp.stretch ? "Tempo and pitch change independently" : "Faster is higher, like a record";
                break;
            case RTune: label = "PITCH"; value = sp.tune ? signedTwo(sp.tune) + " semitones" : "0"; help = sp.stretch ? "Pitch alone, tempo unchanged \x06 A+\x04\x05 an octave" : "Turntable: also changes speed \x06 A+\x04\x05 an octave"; break;
            case RFine: label = "FINE"; value = sp.fine ? signedTwo(sp.fine) + " cents" : "0"; help = "Fine tuning, in hundredths of a semitone"; break;
            case RToPattern:
                label = "TO PATTERN";
                value = "#01-#" + two(std::min(slices, length())) + " ON TRACK " + two(lanes[size_t(lane)].track + 1);
                help = "A writes them to pattern " + two(pat + 1) + ", clearing that column";
                break;
            default: break;
            }
            const bool cur = r == sampleRow;
            if (cur) d.textOn(12, y, " " + label + " ", pal::bg, pal::amber); else d.textAt(16, y, label, pal::dim);
            d.textAt(16 + 12 * CellW, y, fit(value, 38), cur ? pal::text : pal::soft);
            if (cur) helpText = help;
            y += CellH;
        }
        drawInfo(d, editPending ? "Updating..." : helpText);
        if (sampleRow == RChops) drawHints(d, {{"X", sampleIsPlaying() ? "stop" : "play"}, {"R1", "chop"}, {"L1", "remove"}, {"\x03\x01", "pick"}, {"B+\x04\x05", "zoom"}, {"Y", "slice"}});
        else drawHints(d, {{"A+\x03\x01", "change"}, {"A", "do it"}, {"B+A", "undo"}, {"B+\x04\x05", "zoom"}, {"B", "back"}});
    }

    void drawPresets(Draw& d) {
        const int top = CellH * 2;
        const SynthPatch& p = spec().synth;
        const BuiltInPreset* list = builtInPresets(p.engine);
        int count = builtInPresetCount(p.engine);
        presetRow = std::clamp(presetRow, -1, count - 1);
        d.fill(0, top, ScreenW, 22, pal::panel);
        d.textAt(6, top + 2, two(inst + 1) + " \x06 " + upper(engineTitle(p.engine)) + " PRESETS", pal::text);
        std::string pos = presetRow < 0 ? "INIT" : std::to_string(presetRow + 1) + " / " + std::to_string(count);
        d.textAt(ScreenW - 6 - int(pos.size()) * CellW, top + 2, pos, pal::dim);
        // Row 0 on screen is Init; preset n is row n + 1.
        const int listY = top + 28, rows = 18, shown = presetRow + 1;
        presetTop = std::clamp(presetTop, std::max(0, shown - rows + 1), shown);
        for (int i = 0; i < rows && presetTop + i <= count; i++) {
            int r = presetTop + i, n = r - 1, y = listY + i * CellH;
            bool cur = n == presetRow;
            if (cur) d.fill(0, y, ScreenW, CellH, pal::amber);
            if (n < 0) {
                d.textAt(6 + 7 * CellW, y, "Init", cur ? pal::bg : pal::text);
                d.textAt(6 + 25 * CellW, y, isMidiEngine(p.engine) ? "out 1, channel 1" : "a blank sound to start from", cur ? pal::bg : pal::faint);
                continue;
            }
            const BuiltInPreset& b = list[n];
            bool firstOfGroup = n == 0 || list[n - 1].group != b.group;
            if (isMidiEngine(p.engine)) {   // where each goes: the device on that out now
                firstOfGroup = n == 0 || list[n - 1].patch.controls[0] != b.patch.controls[0];
                const std::string there = midi ? midi->name(b.patch.controls[0]) : std::string();
                d.textAt(6 + 7 * CellW, y, b.name, cur ? pal::bg : pal::text);
                d.textAt(6 + 25 * CellW, y, there.empty() ? "nothing plugged in" : there, cur ? pal::bg : there.empty() ? pal::faint : pal::soft);
                if (firstOfGroup && !cur) d.fill(6, y, ScreenW - 12, 1, pal::line);
                continue;
            }
            if (firstOfGroup || cur) d.textAt(6, y, presetGroupNames[b.group], cur ? pal::bg : pal::dim);
            d.textAt(6 + 7 * CellW, y, b.name, cur ? pal::bg : pal::text);
            const char* model = modelName(p.engine, b.patch.model);
            d.textAt(6 + 25 * CellW, y, fit(plain(model), 27), cur ? pal::bg : pal::faint);
            if (firstOfGroup && !cur) d.fill(6, y, ScreenW - 12, 1, pal::line);
        }
        const std::string on = presetRow >= 0 ? "Plays on " + noteName(list[presetRow].note) : "Plays on C-4";
        drawInfo(d, on + (presetsFromChooser ? " \x06 A keeps it \x06 B goes back" : " \x06 A keeps it \x06 B puts yours back"));
        drawHints(d, {{"\x04\x05", "hear"}, {"B+\x04\x05", "group"}, {"A", "keep"}, {"B", "cancel"}, {"X", "play"}});
    }

    void drawEq(Draw& d) {
        const InstrumentFX& fx = spec().fx;
        const int w = 460, rowH = 34, h = 66 + 4 * rowH + 20, x = (ScreenW - w) / 2, y = 110;
        drawOverlayBox(d, x, y, w, h);
        d.textAt(x + 16, y + 12, fit(two(inst + 1) + " \x06 " + instrumentName(inst), 26), pal::amber);
        d.textAt(x + 16, y + 36, "EQ", pal::dim);
        const double hz = eqMidHz(fx.eqFreq); char at[32];
        if (hz >= 1000) snprintf(at, sizeof at, "%.1f kHz", hz / 1000); else snprintf(at, sizeof at, "%d Hz", int(hz));
        const std::string labels[] = {"LOW", "MID", "MID AT", "HIGH"}, values[] = {gainText(fx.eqLow), gainText(fx.eqMid), at, gainText(fx.eqHigh)};
        const char* where[] = {"below 120 Hz", "around MID AT", "200 Hz to 8 kHz", "above 8 kHz"};
        for (int i = 0; i < 4; i++) {
            const int ry = y + 66 + i * rowH;
            const bool cur = i == eqRow;
            if (cur) d.fill(x + 8, ry - 4, w - 16, CellH + 8, pal::amber);
            d.textAt(x + 16, ry, labels[i], cur ? pal::bg : pal::dim);
            d.textAt(x + 16 + 9 * CellW, ry, values[i], cur ? pal::bg : pal::text);
            d.textAt(x + 16 + 18 * CellW, ry, where[i], cur ? pal::bg : pal::faint);
        }
        drawInfo(d, "EQ \x06 A+\x04\x05 by " + std::string(eqRow == 2 ? "10" : "6 dB") + " \x06 B+A flat");
        drawHints(d, {{"\x04\x05", "band"}, {"A+\x03\x01", "change"}, {"B+A", "flat"}, {"X", "hear"}, {"B", "close"}});
    }

    void drawChooser(Draw& d) {
        auto items = choices();
        const int w = 440, rowH = 34, h = 70 + int(items.size()) * rowH + 30, x = (ScreenW - w) / 2, y = 88;
        drawOverlayBox(d, x, y, w, h);
        d.textAt(x + 16, y + 12, fit(two(inst + 1) + " \x06 " + instrumentName(inst), 30), pal::amber);
        const char* families[] = {"", "", "Synths", "Basses", "Drums", "Keys"};
        d.textAt(x + 16, y + 36, chooserFamily >= 0 ? std::string(families[chooserFamily]) + ": pick one" : slotUsed() ? "Change or edit this instrument" : "What goes here?", pal::dim);
        chooserItem = std::clamp(chooserItem, 0, int(items.size()) - 1);
        bool synth = spec().isSynth();
        for (size_t i = 0; i < items.size(); i++) {
            int ry = y + 66 + int(i) * rowH;
            bool cur = int(i) == chooserItem;
            if (cur) d.fill(x + 8, ry - 4, w - 16, CellH + 8, pal::amber);
            const char* label = ""; const char* what = "";
            switch (items[i]) {
            case CEdit: label = "Edit"; what = synth ? "open the Synth editor" : "trim and chop it"; break;
            case CSample: label = "Sample..."; what = slotUsed() ? "replace with a sample" : "browse your samples"; break;
            case CSynth: label = "Synth..."; what = "plaits, braids, rings"; break;
            case CBass: label = "Bass..."; what = "bss, 03, mono"; break;
            case CDrums: label = "Drums..."; what = "fm kit"; break;
            case CPlaits: label = "Plaits..."; what = "macro oscillator"; break;
            case CBraids: label = "Braids..."; what = "macro oscillator"; break;
            case CRings: label = "Rings..."; what = "resonator"; break;
            case CBss: label = "BSS..."; what = "soft bass, mono"; break;
            case CAcid: label = "03..."; what = "acid bass, mono"; break;
            case CMono: label = "Mono..."; what = "10 basses and leads"; break;
            case CKeys: label = "Keys..."; what = "rhodes, organ, piano, stab"; break;
            case CFmKit: label = "FM Kit..."; what = "eight FM drums"; break;
            case CRhodes: label = "Rhodes..."; what = "electric piano"; break;
            case COrgan: label = "Organ..."; what = "house organ"; break;
            case CPiano: label = "Piano..."; what = "house piano"; break;
            case CStab: label = "Stab..."; what = "chord stab, pad"; break;
            case CHard: label = "Hard..."; what = "hard stab, driven"; break;
            case CMidi: label = "MIDI..."; what = "play a synth over USB"; break;
            case CEmpty: label = "Empty"; what = "clear this slot"; break;
            }
            d.textAt(x + 20, ry, label, cur ? pal::bg : pal::text);
            d.textAt(x + 20 + 11 * CellW, ry, what, cur ? pal::bg : pal::dim);
        }
        d.textAt(x + 16, y + h - 26, std::string(chooserFamily >= 0 ? "A choose \x06 B back" : "A choose \x06 B close") + (slotUsed() ? " \x06 X hears " + (sliced(inst) ? std::string("#01") : noteName(hearNote())) : ""), pal::faint);
    }

    // Faders are drawn in dB: -40 at the bottom, +12 (400%) at the top, 0 dB (100%) marked.
    static int faderY(int percent, int top, int height) {
        const double db = percent <= 0 ? -40 : std::clamp(20 * std::log10(percent / 100.0), -40.0, 12.0);
        return top + height - int((db + 40) / 52 * height);
    }
    void drawMixer(Draw& d) {
        const int top = CellH * 2 + 6, stripW = 32, x0 = (ScreenW - (MasterStrip + 1) * stripW - 12) / 2;
        const int faderTop = top + CellH + 10, faderH = 220;
        bool anySolo = false;
        for (const auto& m : project.mixer) anySolo = anySolo || m.solo;
        for (int i = 0; i <= MasterStrip; i++) {
            const bool master = i == MasterStrip, isReturn = i == DelayStrip || i == ReverbStrip, cur = i == mixStrip;
            const int sx = x0 + i * stripW + (i >= DelayStrip ? 6 : 0) + (master ? 6 : 0);
            if (cur) d.fill(sx, top - 2, stripW - 2, faderH + 6 * CellH, pal::select);
            if (i == DelayStrip || master) d.fill(sx - 4, top, 1, faderH + 5 * CellH, pal::line);
            const std::string label = master ? "MS" : i == DelayStrip ? "DL" : i == ReverbStrip ? "RV" : two(i + 1);
            d.textAt(sx + 4, top, label, cur ? pal::amber : isReturn ? pal::gold : pal::dim);
            // Fader: a bar up to its level, the 0 dB line marked.
            const int level = master ? project.volume : i == DelayStrip ? project.delay.mix : i == ReverbStrip ? project.reverb.mix : project.mixer[size_t(i)].level;
            const bool silent = !master && !isReturn && (project.mixer[size_t(i)].mute || (anySolo && !project.mixer[size_t(i)].solo));
            const int fx = sx + 5, y = faderY(level, faderTop, faderH);
            d.fill(fx, faderTop, 8, faderH, pal::key);
            if (!master && !isReturn) d.fill(fx - 2, faderY(100, faderTop, faderH), 12, 1, pal::dim);
            const bool levelPicked = !isReturn || returnParam == 0;
            d.fill(fx, y, 8, faderTop + faderH - y, silent ? pal::faint : cur && levelPicked ? pal::amber : isReturn ? pal::gold : pal::blue);
            // Meter: the loudest sample lately, falling back slowly. The returns have none of their own.
            if (!isReturn) {
                const float now = master ? engine->peak.load() : engine->trackPeaks[size_t(i)].load();
                meterShown[size_t(i)] = std::max(now, meterShown[size_t(i)] * .92f);
                const float level01 = meterShown[size_t(i)];
                const double mdb = level01 > 1e-5f ? std::clamp(20 * std::log10(double(level01)), -48.0, 0.0) : -48;
                const int mh = int((mdb + 48) / 48 * faderH);
                d.fill(sx + 16, faderTop, 6, faderH, pal::panel);
                if (mh > 0) d.fill(sx + 16, faderTop + faderH - mh, 6, mh, level01 > .98f ? pal::red : level01 > .5f ? pal::amber : pal::green);
            }
            const int py = faderTop + faderH + 8;
            if (isReturn) {
                // The return's other two settings, lit when ▲▼ has picked one.
                const char* letters = i == DelayStrip ? "TF" : "ST";
                for (int k = 0; k < 2; k++) d.textAt(sx + 8, py + 14 + k * CellH, std::string(1, letters[k]), cur && returnParam == k + 1 ? pal::amber : pal::soft);
            } else if (!master) {
                const TrackMix& m = project.mixer[size_t(i)];
                // Pan: a bar from the centre out to its side.
                const int cx = sx + 14, px = sx + 2 + m.pan * 24 / 100;
                d.fill(sx + 2, py + 4, 24, 1, pal::line);
                d.fill(cx, py, 1, 9, pal::dim);
                if (px != cx) d.fill(std::min(cx, px), py + 2, std::abs(px - cx) + 1, 5, cur ? pal::amber : pal::soft);
                d.textAt(sx + 8, py + 14, "M", m.mute ? pal::red : pal::faint);
                d.textAt(sx + 8, py + 14 + CellH, "S", m.solo ? pal::amber : pal::faint);
            }
        }
        std::string info;
        std::vector<Hint> hints = {{"\x03\x01", "strip"}, {"A+\x04\x05", "level"}, {"A+\x03\x01", "pan"}, {"X", "mute"}, {"Y", "solo"}};
        if (mixStrip == MasterStrip) info = "MASTER " + std::to_string(project.volume) + "% \x06 A+\x04\x05 changes";
        else if (mixStrip == DelayStrip) {
            const DelaySettings& dl = project.delay;
            const std::string parts[] = {"LEVEL " + std::to_string(dl.mix) + "%", std::string("TIME ") + delayDivisions[std::clamp(dl.division, 0, 4)], "FEEDBACK " + std::to_string(dl.feedback) + "%"};
            info = "DELAY";
            for (int k = 0; k < 3; k++) info += std::string(" \x06 ") + (k == returnParam ? ">" : "") + parts[k];
            hints = {{"\x04\x05", "setting"}, {"A+\x03\x01", "change"}, {"B+A", "reset"}, {"\x03\x01", "strip"}};
        } else if (mixStrip == ReverbStrip) {
            const ReverbSettings& rv = project.reverb;
            const std::string parts[] = {"LEVEL " + std::to_string(rv.mix) + "%", "SIZE " + std::to_string(rv.size), "TONE " + std::to_string(rv.tone)};
            info = "REVERB";
            for (int k = 0; k < 3; k++) info += std::string(" \x06 ") + (k == returnParam ? ">" : "") + parts[k];
            hints = {{"\x04\x05", "setting"}, {"A+\x03\x01", "change"}, {"B+A", "reset"}, {"\x03\x01", "strip"}};
        } else {
            const TrackMix& m = project.mixer[size_t(mixStrip)];
            info = "TRACK " + two(mixStrip + 1) + trackLabel(mixStrip) + " \x06 " + std::to_string(m.level) + "% (" + levelDb(m.level) + ") \x06 " + panText(m.pan) + (m.mute ? " \x06 MUTED" : "") + (m.solo ? " \x06 SOLO" : "");
        }
        drawInfo(d, info);
        drawHints(d, hints);
    }

    void drawPlaceholder(Draw& d, const char* title, const char* what) {
        d.textAt(40, 150, title, pal::amber);
        d.textAt(40, 186, what, pal::soft);
        d.textAt(40, 222, "Coming next.", pal::dim);
        d.textAt(40, 258, "SELECT + \x03 \x01 \x04 \x05 changes screen.", pal::dim);
        drawInfo(d, "");
        drawHints(d, {{"SEL+\x03\x01", "screens"}, {"START", "play"}, {"MENU", "menu"}, {"SEL", "help"}});
    }

    void drawOverlayBox(Draw& d, int x, int y, int w, int h) {
        d.shade(200);
        d.fill(x - 1, y - 1, w + 2, h + 2, pal::key);
        d.fill(x, y, w, h, pal::panel);
    }

    void drawHelp(Draw& d) {
        drawOverlayBox(d, 24, 24, 592, 432);
        const char* lines[][2] = {
            {"D-PAD", "move"}, {"SEL + D-PAD", "screens: \x03\x01 in tab order"}, {"START", "play / stop; cue another"},
            {"SEL + START", "play the song"}, {"B + START", "play now from this row"}, {"A", "insert last note"},
            {"A + \x03\x01 / \x04\x05", "change by 1 / 10 (octave)"}, {"A + B", "clear (empty step: OFF)"},
            {"B + D-PAD", "jump 16 rows / a track"}, {"X", "hear the note"}, {"Y + D-PAD", "mark a block"},
            {"Y+A Y+B Y+X", "copy, paste, cut"}, {"L1 / R1", "previous / next pattern"}, {"L2 / R2", "previous / next track"},
            {"SEL + A", "follow the playhead"}, {"SEL + Y", "copy a track or pattern"}, {"MENU", "menu, quit"}};
        d.textAt(44, 36, "BUTTONS", pal::amber);
        int y = 62;
        for (auto& l : lines) { d.textAt(44, y, l[0], pal::text); d.textAt(260, y, l[1], pal::dim); y += 21; }
        d.textAt(44, 430, "Any button closes this.", pal::faint);
    }

    void drawMenu(Draw& d) {
        drawOverlayBox(d, 150, 30, 340, 436);
        d.textAt(170, 40, fit(name, 24), pal::dim);
        for (int i = 0; i < MenuItems; i++) {
            int y = 68 + i * 27;
            if (i == menuItem) d.fill(160, y - 4, 320, 25, pal::amber);
            std::string label = menuItems[i];
            if (i == MVolume) label = "Master volume  \x03 " + std::to_string(project.volume) + "% \x01";
            if (i == MColours) label = "Colours        \x03 " + std::string(Schemes[scheme].name) + " \x01";
            if (i == MBuffer) label = "Audio buffer   \x03 " + std::to_string(bufferSetting) + " \x01" + (bufferSetting != latencyFrames ? " *" : "");
            if (i == MMidiClock) label = "MIDI clock     \x03 " + midiClockName() + " \x01";
            if (i == MMidiDelay) label = "MIDI delay     \x03 " + std::string(midiDelay > 0 ? "+" : "") + std::to_string(midiDelay) + " ms \x01";
            d.textAt(176, y, label, i == menuItem ? pal::bg : pal::text);
        }
        d.textAt(170, 432, menuItem == MBuffer ? std::string(bufferSetting != latencyFrames ? "* from the next start" : bufferSetting == 256 ? "5 ms delay, may click" : "11 ms delay, steadier")
                           : menuItem == MMidiClock ? std::string(midiClock && midi && midi->count() == 0 ? "No MIDI device plugged in" : "24 a beat, with Start and Stop")
                           : menuItem == MMidiDelay ? std::string("+ later, - earlier, to line up the synth")
                           : menuChanges(menuItem) ? "\x03\x01 change \x06 B close" : "A choose \x06 B close", pal::faint);
    }

    void draw(Draw& d) {
        int shown = screen == ScrInstrument || screen == ScrSound || screen == ScrTable || screen == ScrMotion ? inst : std::max(0, cell().instrument);
        drawChrome(d, project.instruments[size_t(shown)].isSynth());
        switch (screen) {
        case ScrPattern: drawPattern(d); break;
        case ScrSong: drawSong(d); break;
        case ScrInstrument: drawInstrument(d); if (chooserOpen) drawChooser(d); if (eqOpen) drawEq(d); if (motionListOpen) drawMotionList(d); break;
        case ScrMotion: drawMotion(d); break;
        case ScrSound: if (presetOpen) drawPresets(d); else if (spec().isSynth()) drawSynth(d); else drawSampleEditor(d); break;
        case ScrMixer: drawMixer(d); break;
        case ScrJam: drawJam(d); break;
        case ScrTable: drawTable(d); break;
        case ScrProject: drawProject(d); break;
        case ScrCopy: drawCopy(d); break;
        }
        if (helpOpen) drawHelp(d);
        if (menuOpen) drawMenu(d);
        if (openListOpen) drawOpenList(d);
        if (keyboardOpen) drawKeyboard(d);
    }
};

std::string findProject(const std::string& arg) {
    std::error_code ec;
    if (arg.empty() || !fs::is_directory(arg, ec)) return arg;
    std::vector<fs::path> found;
    for (const auto& entry : fs::directory_iterator(arg, ec))
        if (entry.path().extension() == ".trkr" || entry.path().extension() == ".trackermac") found.push_back(entry.path());
    std::sort(found.begin(), found.end());
    return found.empty() ? std::string() : found.front().string();
}

} // namespace

// The loading screen: the name in big dot-matrix letters that light up one by one, a
// sixteen-step row whose lit steps are the real progress and whose playhead runs over them,
// and a line of workshop nonsense that changes every so often.
struct Splash {
    static constexpr const char* Lines[] = {
        "Cranking up the gaskets", "Dusting off the samples", "Warming the valves", "Untangling the patch cables",
        "Tightening the hi-hats", "Oiling the swing", "Counting to sixteen", "Topping up the reverb tank",
        "Herding the semitones", "Polishing the kick drum", "Tuning the oscillators by ear", "Waking the sequencer",
        "Defrosting the filters", "Calibrating the wobble", "Bribing the metronome", "Sweeping up stray zeros",
        "Re-tensioning the snare", "Charging the capacitors", "Greasing the faders", "Finding the one",
        "Rewinding the tape", "Asking the 303 nicely", "Folding the wavetables", "Feeding the delay line",
    };
    static constexpr int LineCount = int(sizeof(Lines) / sizeof(Lines[0]));
    static constexpr const char* Stages[] = {"Opening the project", "Finding the samples", "Building the engine", "Tidying up", "Ready"};
    int first = int(std::time(nullptr) % LineCount);
    void draw(Draw& d, int ms, int stage, const std::string& name) {
        using namespace ockm_font;
        // OCKM TRKR, six screen pixels to a dot; each dot fades in as a sweep passes.
        const std::string logo = "OCKM TRKR";
        const int dot = 6, pitch = (GlyphW + 1) * dot, w = int(logo.size()) * pitch - dot, x0 = (ScreenW - w) / 2, y0 = 120;
        unsigned char bits[GlyphW * GlyphH];
        for (size_t i = 0; i < logo.size(); i++) {
            glyphBits(static_cast<unsigned char>(logo[i]), bits);
            for (int y = 0; y < GlyphH; y++)
                for (int x = 0; x < GlyphW; x++) {
                    const int gx = int(i) * pitch + x * dot;
                    const bool lit = bits[y * GlyphW + x] && ms > gx * 600 / w;   // across in 0.6 s
                    if (bits[y * GlyphW + x]) d.fill(x0 + gx, y0 + y * dot, dot - 1, dot - 1, lit ? (logo[i] == ' ' ? pal::bg : pal::amber) : pal::line);
                }
        }
        // Sixteen steps: lit as far as loading has got; the playhead runs at 120 BPM.
        const int steps = 16, box = 26, gap = 6, sx = (ScreenW - (steps * box + (steps - 1) * gap)) / 2, sy = 250;
        const int done = stage * steps / 4, head = (ms / 125) % steps;
        for (int i = 0; i < steps; i++) {
            ui::Colour c = i < done ? (i % 4 == 0 ? pal::gold : pal::amber) : (i % 4 == 0 ? pal::key : pal::line);
            if (i == head) c = pal::green;
            d.fill(sx + i * (box + gap), sy, box, box, c);
        }
        // The nonsense, a new line every 0.9 s, its dots ticking.
        const std::string line = std::string(Lines[(first + ms / 900) % LineCount]) + std::string(size_t(ms / 300 % 4), '.');
        d.textAt((ScreenW - int(line.size()) * CellW) / 2 - (ms / 300 % 4) * CellW / 2, 310, line, pal::text);
        const std::string what = stage >= 4 && !name.empty() ? "Opening " + name : Stages[std::clamp(stage, 0, 4)];
        d.textAt((ScreenW - int(what.size()) * CellW) / 2, 340, what, pal::dim);
    }
};

int main(int argc, char** argv) {
    std::string arg, budgetName;
    std::vector<std::string> sampleFolders;
    bool nintendo = true;
    int zoom = 1;
    std::string shot, script, colours;
    int waitMs = 0, splashMs = -1;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
        if (a == "--budget") budgetName = next();
        else if (a == "--layout") nintendo = next() != "xbox";
        else if (a == "--zoom") zoom = std::clamp(std::atoi(next().c_str()), 1, 4);
        else if (a == "--samples") sampleFolders.push_back(next());
        else if (a == "--shot") shot = next();          // save the screen to a BMP after --press, then quit
        else if (a == "--press") script = next();       // comma list of presses, e.g. "Right,A,A+Right,SELECT+Right"
        else if (a == "--colours") colours = next();     // a colour scheme by name (AMBER, ICE...), without saving it
        else if (a == "--splash") splashMs = std::atoi(next().c_str());   // with --shot: the loading screen as it looks that many ms in
        else if (a == "--wait") waitMs = std::atoi(next().c_str());   // with --shot: milliseconds to wait after the presses
        else if (!a.empty() && a[0] != '-') arg = a;
        else { fprintf(stderr, "usage: %s [--budget rg40xxv] [--layout nintendo|xbox] [--zoom N] [--samples DIR] [project.trkr | folder]\n", argv[0]); return 2; }
    }
    setvbuf(stdout, nullptr, _IOLBF, 0);

    // Start-up times go to the log, to keep an eye on how long it takes.
    const auto started = std::chrono::steady_clock::now();
    auto sinceStart = [started] { return int(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count()); };
    std::mutex logLock;
    auto mark = [&](const char* stage) { std::lock_guard<std::mutex> hold(logLock); printf("Start-up: %-16s at %5d ms\n", stage, sinceStart()); };

    const std::string firstPath = findProject(arg);
    // Given a folder (the launcher's projects folder), TRKR saves there and keeps a recovery
    // file, reopened at launch so you carry on where you left off. Screenshot runs never write.
    std::error_code dirError;
    const bool folderGiven = !arg.empty() && fs::is_directory(arg, dirError);
    const std::string projectsDir = folderGiven ? fs::absolute(arg, dirError).lexically_normal().string() : (firstPath.empty() ? std::string() : fs::absolute(fs::path(firstPath).parent_path(), dirError).lexically_normal().string());
    const bool keepRecovery = folderGiven;
    // The colours, now, so the loading screen wears them too.
    const std::string settingsFile = folderGiven || shot.empty() ? settingsPathFor(projectsDir) : std::string();
    useScheme(readSchemeSetting(settingsFile));
    for (int i = 0; i < SchemeCount; i++) if (colours == Schemes[i].name) useScheme(i);

    // The screen comes first, so there's something to look at while the project loads.
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    SDL_SetHint("SDL_THREAD_FORCE_REALTIME_TIME_CRITICAL", "1");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    if (SDL_Init(SDL_INIT_AUDIO | SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) { printf("SDL could not start: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = SDL_CreateWindow("OCKM TRKR", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ScreenW * zoom, ScreenH * zoom, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : nullptr;
    if (!renderer) { printf("No screen: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, ScreenW, ScreenH);
    Draw draw(renderer);
    std::vector<SDL_GameController*> pads;
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i)) if (auto* c = SDL_GameControllerOpen(i)) { pads.push_back(c); printf("Controller: %s\n", SDL_GameControllerName(c)); }
    Splash splash;
    if (splashMs >= 0 && !shot.empty()) {
        splash.first = 0;
        draw.clear(pal::bg);
        splash.draw(draw, splashMs, 2, "");
        SDL_Surface* sf = SDL_CreateRGBSurfaceWithFormat(0, ScreenW * zoom, ScreenH * zoom, 24, SDL_PIXELFORMAT_RGB24);
        SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGB24, sf->pixels, sf->pitch);
        SDL_SaveBMP(sf, shot.c_str());
        SDL_FreeSurface(sf);
        SDL_Quit();
        return 0;
    }
    draw.clear(pal::bg);
    splash.draw(draw, 0, 0, "");
    draw.present();
    mark("screen open");

    // The project, its samples and the engine load on another thread while the screen animates.
    struct Loaded {
        Project project = newProject();
        std::string name = "New project", path, error, savedText, autosavedText;
        bool recovered = false;
        std::vector<std::string> missing;
        std::unique_ptr<Engine> engine;
    } L;
    L.path = firstPath;
    std::atomic<int> loadStage{0};
    std::atomic<bool> loaded{false};
    std::thread loader([&] {
        if (keepRecovery) {
            const fs::path recovery = fs::path(projectsDir) / ".recovery.trkr";
            Project kept;
            std::error_code ec;
            if (fs::exists(recovery, ec) && readProjectFile(recovery.string(), kept, L.error)) {
                L.project = std::move(kept); L.recovered = true;
                std::ifstream session((fs::path(projectsDir) / ".session").string());
                std::string savedPath, savedName;
                std::getline(session, savedPath); std::getline(session, savedName);
                L.path = savedPath; L.name = savedName.empty() ? "New project" : savedName;
                printf("Carrying on from the last session (%s)\n", L.name.c_str());
            }
        }
        if (!L.recovered && !L.path.empty()) {
            Project read;
            if (readProjectFile(L.path, read, L.error)) { L.project = std::move(read); L.name = fs::path(L.path).stem().string(); printf("Project: %s\n", L.path.c_str()); }
            else { printf("Could not open %s: %s. Starting a new project.\n", L.path.c_str(), L.error.c_str()); L.path.clear(); }
        }
        mark("project read");
        loadStage = 1;
        SampleFinder finder;
        if (!L.path.empty()) finder.addFolder(fs::path(L.path).parent_path().string());
        for (const auto& f : sampleFolders) finder.addFolder(f);
        std::array<Sample, Instruments> samples;
        if (!loadProjectSamples(L.project, finder, samples, L.missing, L.error)) {
            printf("%s Starting a new project.\n", L.error.c_str());
            L.project = newProject(); L.name = "New project"; L.missing.clear();
            loadProjectSamples(L.project, finder, samples, L.missing, L.error);
        }
        for (const auto& m : L.missing) printf("Missing sample, left silent. %s\n", m.c_str());
        mark("samples loaded");
        loadStage = 2;
        L.engine = std::make_unique<Engine>();
        if (budgetName == "rg40xxv") { L.engine->budget = rg40xxvBudget(); setRingsModalModes(rg40xxvRingsModes); }
        applyProject(*L.engine, L.project, std::move(samples));
        mark("engine ready");
        loadStage = 3;
        // What's saved: the project's file as it is on disk (so a recovered session shows *).
        Project onDisk; std::string why;
        L.savedText = !L.path.empty() && readProjectFile(L.path, onDisk, why) ? writeProject(onDisk) : writeProject(newProject());
        L.autosavedText = L.recovered || !keepRecovery ? writeProject(L.project) : std::string();   // nothing to recover to without a folder
        loadStage = 4;
        loaded = true;
    });

    Audio audio;
    SDL_AudioSpec want{}, have{};
    want.freq = int(Rate); want.format = AUDIO_F32SYS; want.channels = 2; want.samples = Uint16(readBufferSetting(settingsFile));
    want.callback = audioCallback; want.userdata = &audio;
    SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);   // starts paused: nothing plays until the engine is in
    if (!device && getenv("AUDIODEV")) { printf("Output %s could not be opened; trying the default.\n", getenv("AUDIODEV")); unsetenv("AUDIODEV"); device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0); }
    mark("audio open");

    // The loading screen: at least a moment, so its first line can be read; any button skips that.
    const int shortest = shot.empty() ? 1400 : 0;
    for (bool skip = false; !loaded || (!skip && sinceStart() < shortest);) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            if (e.type == SDL_CONTROLLERBUTTONDOWN || e.type == SDL_KEYDOWN || e.type == SDL_QUIT) skip = true;
        if (stopRequested) skip = true;
        draw.clear(pal::bg);
        splash.draw(draw, sinceStart(), loadStage.load(), loaded ? L.name : std::string());
        draw.present();
        if (!shot.empty() && !loaded) SDL_Delay(5);
    }
    loader.join();
    mark("loaded");
    if (!device) { printf("No audio device: %s\n", SDL_GetError()); SDL_Quit(); return 1; }

    App app(std::move(L.project), L.name, std::move(L.engine));
    app.projectsDir = folderGiven || shot.empty() ? projectsDir : std::string();   // a screenshot run of a single file never saves
    app.loadSettings();
    for (int i = 0; i < SchemeCount; i++) if (colours == Schemes[i].name) { app.scheme = i; useScheme(i); }   // --colours, for screenshots
    app.keepRecovery = keepRecovery;
    app.projectPath = L.path;
    app.savedText = std::move(L.savedText);
    app.autosavedText = std::move(L.autosavedText);
    app.unsaved = writeProject(app.project) != app.savedText;
    {
        // The browser's top folder: --samples, else /userdata/samples on the handheld,
        // else ~/Music/SAMPLES_TO_GO on a Mac, else the project's folder.
        std::error_code ec;
        std::string home = getenv("HOME") ? getenv("HOME") : "";
        for (const std::string& c : {sampleFolders.empty() ? std::string() : sampleFolders[0], std::string("/userdata/samples"), home + "/Music/SAMPLES_TO_GO"})
            if (!c.empty() && fs::is_directory(c, ec)) { app.samplesRoot = fs::canonical(c, ec).string(); break; }
        if (!L.path.empty()) app.projectDir = fs::absolute(fs::path(L.path).parent_path(), ec).lexically_normal().string();
        if (app.samplesRoot.empty()) app.samplesRoot = app.projectDir.empty() ? fs::current_path(ec).string() : app.projectDir;
        printf("Samples folder: %s\n", app.samplesRoot.c_str());
    }
    if (!L.missing.empty()) app.say(std::to_string(L.missing.size()) + " sample(s) missing; see the log");
    else if (L.recovered) app.say("Carrying on where you left off");

    audio.engine = app.engine.get();
    app.audio = &audio;
    app.device = device;
    app.latencyFrames = have.samples;
    // MIDI out: USB MIDI devices plugged in, timed to the audio buffer.
    MidiOut midiOut(*app.engine);
    midiOut.setLatency(have.samples, app.midiDelay);
    audio.midi = &midiOut;
    app.midi = &midiOut;
    app.engine->push({Command::MidiClock, app.midiClock});
    Uint32 lastMidiScan = SDL_GetTicks();
    printf("Audio: %d Hz, %d-frame buffer, output %s\n", have.freq, have.samples, getenv("AUDIODEV") ? getenv("AUDIODEV") : "default");


    Input input;
    input.nintendo = nintendo;
    SDL_PauseAudioDevice(device, 0);
    Uint32 lastLog = SDL_GetTicks();
    // Scripted presses for --shot: each item is BUTTON, HELD+BUTTON or - (a pause).
    std::vector<std::pair<int, int>> steps;
    auto btnOf = [](std::string s) { for (auto& ch : s) ch = char(toupper(ch)); for (int b = 0; b < BtnCount; b++) if (s == btnName(Btn(b))) return b; return -1; };
    for (size_t at = 0; !script.empty() && at <= script.size();) {
        size_t end = script.find(',', at); if (end == std::string::npos) end = script.size();
        std::string item = script.substr(at, end - at); size_t plus = item.find('+');
        int held = plus == std::string::npos ? -1 : btnOf(item.substr(0, plus)), press = btnOf(plus == std::string::npos ? item : item.substr(plus + 1));
        if (press >= 0) steps.push_back({held, press});
        else if (item == "-") steps.push_back({-1, -1});   // a pause: one frame with nothing pressed
        at = end + 1;
    }
    size_t step = 0;
    int frames = 0;
    Uint32 pressesDone = 0;
    Power power;
    while (!app.quit && !stopRequested) {
        // Resting (nothing sounding, no buttons for three seconds): about ten frames a second,
        // and a button wakes it at once.
        if (shot.empty() && power.resting()) SDL_WaitEventTimeout(nullptr, int(Power::RestFrameMs));
        input.beginFrame();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) app.quit = true;
            if (e.type == SDL_CONTROLLERDEVICEADDED) if (auto* c = SDL_GameControllerOpen(e.cdevice.which)) pads.push_back(c);
            if (e.type == SDL_CONTROLLERBUTTONDOWN) printf("Button %s\n", SDL_GameControllerGetStringForButton(SDL_GameControllerButton(e.cbutton.button)));
            input.handle(e);
        }
        bool capture = false;
        if (!shot.empty() && frames > 2) {
            if (step < steps.size()) {
                auto [held, press] = steps[step++];
                if (press >= 0) input.simulate(held, press);
                pressesDone = SDL_GetTicks();
            } else if (frames > int(steps.size()) + 8 && SDL_TICKS_PASSED(SDL_GetTicks(), pressesDone + Uint32(waitMs))) capture = true;
        }
        frames++;
        if (SDL_TICKS_PASSED(SDL_GetTicks(), lastMidiScan + 1500)) {   // a MIDI device plugged in or taken out
            lastMidiScan = SDL_GetTicks();
            const int before = midiOut.count();
            if (midiOut.scan()) app.say(midiOut.count() > before ? "MIDI out " + std::to_string(midiOut.count()) + ": " + midiOut.name(midiOut.count() - 1) : "A MIDI device was taken out");
        }
        power.update(!shot.empty() || input.active() || !app.engine->idle.load(std::memory_order_relaxed) || audio.extraSounding.load(std::memory_order_relaxed));
        app.handle(input);
        // Always a way out: hold Start + Select for two seconds.
        if (input.heldFor(Start) > 2000 && input.heldFor(Select) > 2000) { printf("Start + Select held: quitting.\n"); app.quit = true; }
        app.draw(draw);
        if (capture) {   // read the finished frame before it is shown
            int w = 0, h = 0;
            SDL_GetRendererOutputSize(renderer, &w, &h);
            SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 24, SDL_PIXELFORMAT_RGB24);
            SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGB24, s->pixels, s->pitch);
            SDL_SaveBMP(s, shot.c_str());
            SDL_FreeSurface(s);
            app.quit = true;
        }
        draw.present();
        if (frames == 0) mark("first frame");
        if (SDL_TICKS_PASSED(SDL_GetTicks(), lastLog + 5000)) {
            lastLog = SDL_GetTicks();
            printf("Voices %d, budget %.0f%% (of %.0f%% after late buffers), worst audio buffer %.0f%%\n", app.engine->voicesSounding.load(), 100 * app.engine->voiceLoad.load(), 100 * app.engine->budgetShare.load(), 100 * audio.worst.exchange(0));
        }
    }
    printf("Quitting.\n");
    app.autosave(true);   // the last changes, kept for next time
    if (midiOut.count()) { app.engine->push({Command::Stop}); SDL_Delay(60); }   // a synth's held notes let go, and a Stop
    SDL_CloseAudioDevice(device);
    for (auto* c : pads) SDL_GameControllerClose(c);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
