// ockm-trkr: OCKM TRKR on the handheld. 640x480, buttons only.
//
//   ockm-trkr [--budget rg40xxv] [--layout nintendo|xbox] [--zoom N] [--samples DIR] [project.trkr | folder]
//
// This first version has the screen framework and the Pattern screen; the
// other screens are placeholders. Button map: docs/HANDHELD_PLAN.md and the
// approved design canvas. Saving comes later.

#include <SDL.h>
#include <algorithm>
#include <atomic>
#include <csignal>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include "Draw.hpp"
#include "Input.hpp"
#include "edit/PatternEdit.hpp"
#include "synth/PlaitsModelInfo.hpp"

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

std::string noteName(int n) {
    if (n == -1) return "---";
    if (n == -2) return "OFF";
    static const char* names[] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
    return std::string(names[n % 12]) + std::to_string(n / 12 - 1).substr(0, 1);
}

const char* effectName(int e) {
    static const char* names[] = {"NO EFFECT", "PAN", "SAMPLE OFFSET", "CHANCE", "LOW-PASS CUTOFF", "HIGH-PASS CUTOFF", "DELAY SEND", "TIMBRE", "COLOUR / MORPH", "SLICE"};
    return e >= 0 && e <= int(Slice) ? names[e] : "?";
}

enum Screen { ScrSong, ScrPattern, ScrInstrument, ScrSound, ScrMixer, ScrProject };

struct Audio {
    Engine* engine = nullptr;
    std::atomic<float> worst{0};
};

void audioCallback(void* user, Uint8* stream, int bytes) {
    auto* a = static_cast<Audio*>(user);
    Uint64 start = SDL_GetPerformanceCounter();
    unsigned frames = unsigned(bytes / int(sizeof(float) * 2));
    a->engine->render(reinterpret_cast<float*>(stream), frames);
    double spent = double(SDL_GetPerformanceCounter() - start) / double(SDL_GetPerformanceFrequency());
    float load = float(spent / (frames / Rate)), seen = a->worst.load();
    while (load > seen && !a->worst.compare_exchange_weak(seen, load)) {}
}

struct Hint { const char* key; const char* text; };

class App {
public:
    Project project;
    std::string name = "New project";
    std::unique_ptr<Engine> engine;
    std::vector<Lane> lanes;

    Screen screen = ScrPattern;
    int pat = 0, row = 0, lane = 0, field = 0, topRow = 0, firstLane = 0;
    int lastNote = 60, lastInstrument = 0;
    bool selecting = false;
    Region sel;
    Block clip;
    bool helpOpen = false, menuOpen = false, quit = false;
    int menuItem = 0;
    std::string message;
    Uint32 messageUntil = 0;
    // Whether a held modifier has been used in a combination, so its release isn't a tap.
    bool selectUsed = false, bUsed = false;
    SDL_AudioDeviceID device = 0;
    // While playing, the view pages with the playhead until the cursor is used;
    // then it stays with the cursor until Select + A turns following back on.
    bool follow = false;

    static constexpr int VisibleRows = 16, VisibleLanes = 3, LaneW = 16, GridX = 40, GridY = 72;

    explicit App(Project p, std::string projectName, std::unique_ptr<Engine> e)
        : project(std::move(p)), name(std::move(projectName)), engine(std::move(e)) { lanes = projectLanes(project); }

    int length() const { return project.patternLengths[size_t(pat)]; }
    PatternData& pattern() { return project.patterns[size_t(pat)]; }
    Cell& cell() { return cellAt(pattern(), row, lanes[size_t(lane)]); }

    void say(const std::string& s) { message = s; messageUntil = SDL_GetTicks() + 2200; }

    std::string instrumentName(int i) const {
        if (i < 0 || i >= Instruments) return "";
        const InstrumentSpec& s = project.instruments[size_t(i)];
        if (s.type == "plaits") return std::string("Plaits \x06 ") + plaitsModelNames[s.synth.model];
        if (s.type == "braids") return std::string("Braids \x06 ") + synthModelNames[s.synth.model];
        if (!s.path.empty()) { std::string f = s.path.substr(s.path.find_last_of('/') + 1); return f.substr(0, f.find_last_of('.')); }
        static const char* demos[] = {"Glass (demo)", "Kick (demo)", "Hat (demo)", "Bass (demo)"};
        if (s.demo >= 0 && s.demo < 4) return demos[s.demo];
        return "Empty";
    }

    // ---- editing ----
    void sendCell(int r, int l) { engine->push(editCommand(pat, r, lanes[size_t(l)], cellAt(pattern(), r, lanes[size_t(l)]))); }
    void audition(const Cell& c, int track) {
        if (c.note >= 0 && c.instrument >= 0) engine->push({Command::Audition, track, c.note, 100, c.instrument});
    }
    void remember(const Cell& c) {
        if (c.note >= 0) lastNote = c.note;
        if (c.instrument >= 0) lastInstrument = c.instrument;
    }
    Field currentField() const { return static_cast<Field>(field); }

    void adjust(int dx, int dy) {
        if (selecting) {
            int semis = dx ? dx : -dy * 12;
            transposeBlock(pattern(), lanes, sel, semis, [&](int r, int l) { sendCell(r, l); });
            return;
        }
        Field f = currentField();
        int big = f == Field::Note ? 12 : 10;
        int delta = dx ? dx : -dy * big;
        Cell& c = cell();
        if (adjustField(c, f, delta)) {
            sendCell(row, lane);
            remember(c);
            if (!engine->playing && (f == Field::Note || f == Field::Instrument)) audition(c, lanes[size_t(lane)].track);
        }
    }

    void pressA() {
        Cell& c = cell();
        Field f = currentField();
        if ((f == Field::Note || f == Field::Instrument) && insertNote(c, lastNote, lastInstrument)) {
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
            project.patternLengths.push_back(Rows);
            engine->push({Command::PatternLength, next, Rows});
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

    // ---- input ----
    void navigate(Btn b) {
        // Song - Pattern - Instrument - Sound along the main row; Project above Pattern, Mixer below.
        if (screen == ScrProject) { if (b == Down) screen = ScrPattern; return; }
        if (screen == ScrMixer) { if (b == Up) screen = ScrPattern; return; }
        if (b == Up && screen == ScrPattern) screen = ScrProject;
        else if (b == Down && screen == ScrPattern) screen = ScrMixer;
        else if (b == Left && screen > ScrSong) screen = static_cast<Screen>(screen - 1);
        else if (b == Right && screen < ScrSound) screen = static_cast<Screen>(screen + 1);
    }

    void handle(Input& in) {
        for (Btn b : in.pressed()) {
            if (menuOpen) { menuButton(b); continue; }
            if (helpOpen) { helpOpen = false; continue; }
            if (b == Menu) { menuOpen = true; menuItem = 0; continue; }
            bool dir = b == Up || b == Down || b == Left || b == Right;
            if (dir && in.held(Select)) { navigate(b); selectUsed = true; continue; }
            if (b == A && in.held(Select)) { follow = true; selectUsed = true; say("Following the playhead"); continue; }
            if (b == Start) {
                if (in.held(Select)) { startPressed(true, false); selectUsed = true; }
                else if (in.held(B)) { startPressed(false, true); bUsed = true; }
                else startPressed(false, false);
                continue;
            }
            if (screen == ScrPattern) patternButton(b, in);
        }
        for (Btn b : in.released()) {
            if (b == Select) { if (!selectUsed && !menuOpen) helpOpen = !helpOpen; selectUsed = false; }
            if (b == B) { if (!bUsed && selecting) selecting = false; bUsed = false; }
        }
    }

    void patternButton(Btn b, Input& in) {
        if (b != L2 && b != R2 && b != X) follow = false;   // using the cursor keeps the view on it
        int dx = b == Left ? -1 : b == Right ? 1 : 0, dy = b == Up ? -1 : b == Down ? 1 : 0;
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
            if (in.held(Y)) copy(true);
            break;
        case X:
            if (in.held(Y)) paste();
            else { const Cell& c = cell(); audition(c.note >= 0 ? c : Cell{lastNote, 100, lastInstrument}, lanes[size_t(lane)].track); }
            break;
        case L1: jumpTrack(-1); break;
        case R1: jumpTrack(1); break;
        case L2: changePattern(-1); break;
        case R2: changePattern(1); break;
        default: break;
        }
    }

    static constexpr const char* menuItems[] = {"Save (coming next)", "New project", "Help: all buttons", "Quit to Knulli"};
    void menuButton(Btn b) {
        if (b == Up) menuItem = (menuItem + 3) % 4;
        else if (b == Down) menuItem = (menuItem + 1) % 4;
        else if (b == B || b == Menu) menuOpen = false;
        else if (b == A) {
            menuOpen = false;
            if (menuItem == 0) say("Saving comes in the next version");
            else if (menuItem == 1) newProjectNow();
            else if (menuItem == 2) helpOpen = true;
            else quit = true;
        }
    }

    void newProjectNow() {
        Project p = newProject();
        std::array<Sample, Instruments> samples;
        SampleFinder finder;
        std::vector<std::string> missing;
        std::string error;
        loadProjectSamples(p, finder, samples, missing, error);
        engine->push({Command::Stop});
        if (device) SDL_LockAudioDevice(device);   // samples are replaced only while audio is paused
        applyProject(*engine, p, std::move(samples));
        if (device) SDL_UnlockAudioDevice(device);
        project = std::move(p);
        lanes = projectLanes(project);
        name = "New project";
        pat = row = lane = field = topRow = firstLane = 0;
        selecting = false;
        say("New project");
    }

    // ---- drawing ----
    void drawChrome(Draw& d, bool soundIsSynth) {
        d.clear(pal::bg);
        d.fill(0, 0, ScreenW, CellH, pal::panel);
        int x = d.textAt(6, 0, "OCKM TRKR", pal::amber);
        d.textAt(x, 0, fit(" \x06 " + name, 22), pal::text);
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

        const char* tabs[] = {"SONG", "PATTERN", "INSTR", soundIsSynth ? "SYNTH" : "SAMPLE", "MIXER", "PROJECT"};
        int w = ScreenW / 6;
        for (int i = 0; i < 6; i++) {
            bool on = i == int(screen);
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
            std::string head = "TRACK " + two(ln.track + 1);
            if (project.columns[size_t(ln.track)] > 1) head += " \x06 " + std::to_string(ln.column + 1);
            d.textAt(x, CellH * 2, head, ln.column == 0 ? pal::text : pal::dim);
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
                    noteName(c.note),
                    c.instrument >= 0 ? two(c.instrument + 1) : "--",
                    c.note >= 0 ? three(c.velocity) : "---",
                    std::string(1, c.effect ? effectLetter(c.effect) : '-'),
                    c.effect ? three(c.value) : "---"};
                const int offsets[5] = {0, 4, 7, 11, 12};
                const ui::Colour colours[5] = {pal::text, pal::gold, pal::dim, pal::blue, pal::blue};
                for (int f = 0; f < 5; f++) {
                    bool empty = fields[f][0] == '-';
                    int fx = x + offsets[f] * CellW;
                    if (!selecting && r == row && l == lane && f == field) d.textOn(fx, y, fields[f], pal::bg, pal::amber);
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
            d.textAt(6, footY, "PATTERN " + two(pat + 1) + " OF " + std::to_string(project.patterns.size()), pal::faint);
        }
        std::string rows = "ROWS " + two(topRow) + "-" + two(std::min(len, topRow + VisibleRows) - 1) + " OF " + std::to_string(len);
        int rowsX = ScreenW - 6 - int(rows.size()) * CellW;
        d.textAt(rowsX, footY, rows, len > VisibleRows ? pal::soft : pal::faint);
        if (following) d.textOn(rowsX - 8 * CellW, footY, "FOLLOW", pal::bg, pal::green);

        std::string info;
        if (selecting) {
            info = "BLOCK  ROWS " + two(s.row0) + "-" + two(s.row1) + " \x06 " + std::to_string(s.lane1 - s.lane0 + 1) + " LANES";
        } else {
            const Cell& c = cell();
            switch (currentField()) {
            case Field::Note: info = c.note == -1 ? "EMPTY \x06 A inserts " + noteName(lastNote) + " " + two(lastInstrument + 1) : "NOTE " + noteName(c.note) + " \x06 " + instrumentName(c.instrument); break;
            case Field::Instrument: info = c.instrument < 0 ? "NO INSTRUMENT" : "INSTRUMENT " + two(c.instrument + 1) + " \x06 " + instrumentName(c.instrument); break;
            case Field::Velocity: info = "VELOCITY " + std::to_string(c.velocity) + " OF 127"; break;
            case Field::Effect:
            case Field::Value: info = std::string(effectName(c.effect)) + (c.effect ? " " + std::to_string(c.value) : " \x06 A+\x03\x01 chooses one"); break;
            }
        }
        drawInfo(d, info);
        if (selecting) drawHints(d, {{"Y+A", "copy"}, {"Y+B", "cut"}, {"B+A", "clear"}, {"A+\x03\x01", "transpose"}, {"B", "done"}});
        else if (engine->playing && !playingHere)
            drawHints(d, {{"START", engine->cuedPattern == pat ? "uncue" : "cue next"}, {"B+START", "now"}, {"L2/R2", "pattern"}, {"SEL", "help"}});
        else if (playingHere && !follow)
            drawHints(d, {{"A+\x03\x01", "\x0b""1"}, {"A+\x04\x05", "\x0b""10"}, {"B+A", "clear"}, {"X", "hear"}, {"SEL+A", "follow"}});
        else drawHints(d, {{"A+\x03\x01", "\x0b""1"}, {"A+\x04\x05", "\x0b""10"}, {"B+A", "clear"}, {"X", "hear"}, {"Y", "block"}, {"SEL", "help"}});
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
            {"D-PAD", "move"}, {"SEL + D-PAD", "change screen"}, {"START", "play / stop; cue another"},
            {"SEL + START", "play the song"}, {"B + START", "play now from this row"}, {"A", "insert last note"},
            {"A + \x03\x01 / \x04\x05", "change by 1 / 10 (octave)"}, {"B + A", "clear (empty note: OFF)"},
            {"B + D-PAD", "jump 16 rows / a track"}, {"X", "hear the note"}, {"Y + D-PAD", "mark a block"},
            {"Y+A Y+B Y+X", "copy, cut, paste"}, {"L1 / R1", "previous / next track"}, {"L2 / R2", "previous / next pattern"},
            {"SEL + A", "follow the playhead"}, {"MENU", "menu, quit"}};
        d.textAt(44, 36, "BUTTONS", pal::amber);
        int y = 62;
        for (auto& l : lines) { d.textAt(44, y, l[0], pal::text); d.textAt(260, y, l[1], pal::dim); y += 22; }
        d.textAt(44, 430, "Any button closes this.", pal::faint);
    }

    void drawMenu(Draw& d) {
        drawOverlayBox(d, 150, 120, 340, 200);
        d.textAt(170, 134, fit(name, 24), pal::dim);
        for (int i = 0; i < 4; i++) {
            int y = 170 + i * 30;
            if (i == menuItem) d.fill(160, y - 4, 320, 26, pal::amber);
            d.textAt(176, y, menuItems[i], i == menuItem ? pal::bg : (i == 0 ? pal::faint : pal::text));
        }
        d.textAt(170, 294, "A choose \x06 B close", pal::faint);
    }

    void draw(Draw& d) {
        int inst = std::max(0, cell().instrument);
        drawChrome(d, project.instruments[size_t(inst)].isSynth());
        switch (screen) {
        case ScrPattern: drawPattern(d); break;
        case ScrSong: drawPlaceholder(d, "SONG", "The order of patterns, up to 128 entries."); break;
        case ScrInstrument: drawPlaceholder(d, "INSTRUMENT", "48 slots: sample, synth, root, filter, send."); break;
        case ScrSound: drawPlaceholder(d, "SYNTH / SAMPLE", "Synth sound, or trim and chop a sample."); break;
        case ScrMixer: drawPlaceholder(d, "MIXER", "16 tracks: level, pan, mute, solo."); break;
        case ScrProject: drawPlaceholder(d, "PROJECT", "Tempo, swing, delay, files."); break;
        }
        if (helpOpen) drawHelp(d);
        if (menuOpen) drawMenu(d);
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

int main(int argc, char** argv) {
    std::string arg, budgetName;
    std::vector<std::string> sampleFolders;
    bool nintendo = true;
    int zoom = 1;
    std::string shot, script;
    int waitMs = 0;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
        if (a == "--budget") budgetName = next();
        else if (a == "--layout") nintendo = next() != "xbox";
        else if (a == "--zoom") zoom = std::clamp(std::atoi(next().c_str()), 1, 4);
        else if (a == "--samples") sampleFolders.push_back(next());
        else if (a == "--shot") shot = next();          // save the screen to a BMP after --press, then quit
        else if (a == "--press") script = next();       // comma list of presses, e.g. "Right,A,A+Right,SELECT+Right"
        else if (a == "--wait") waitMs = std::atoi(next().c_str());   // with --shot: milliseconds to wait after the presses
        else if (!a.empty() && a[0] != '-') arg = a;
        else { fprintf(stderr, "usage: %s [--budget rg40xxv] [--layout nintendo|xbox] [--zoom N] [--samples DIR] [project.trkr | folder]\n", argv[0]); return 2; }
    }
    setvbuf(stdout, nullptr, _IOLBF, 0);

    Project project = newProject();
    std::string name = "New project", path = findProject(arg), error;
    if (!path.empty()) {
        Project loaded;
        if (readProjectFile(path, loaded, error)) { project = std::move(loaded); name = fs::path(path).stem().string(); printf("Project: %s\n", path.c_str()); }
        else printf("Could not open %s: %s. Starting a new project.\n", path.c_str(), error.c_str());
    }
    SampleFinder finder;
    if (!path.empty()) finder.addFolder(fs::path(path).parent_path().string());
    for (const auto& f : sampleFolders) finder.addFolder(f);
    std::array<Sample, Instruments> samples;
    std::vector<std::string> missing;
    if (!loadProjectSamples(project, finder, samples, missing, error)) { printf("%s Starting a new project.\n", error.c_str()); project = newProject(); name = "New project"; missing.clear(); loadProjectSamples(project, finder, samples, missing, error); }
    for (const auto& m : missing) printf("Missing sample, left silent. %s\n", m.c_str());

    auto engine = std::make_unique<Engine>();
    if (budgetName == "rg40xxv") engine->budget = rg40xxvBudget();
    applyProject(*engine, project, std::move(samples));
    App app(std::move(project), name, std::move(engine));
    if (!missing.empty()) app.say(std::to_string(missing.size()) + " sample(s) missing; see the log");

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    SDL_SetHint("SDL_THREAD_FORCE_REALTIME_TIME_CRITICAL", "1");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    if (SDL_Init(SDL_INIT_AUDIO | SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) { printf("SDL could not start: %s\n", SDL_GetError()); return 1; }

    Audio audio;
    audio.engine = app.engine.get();
    SDL_AudioSpec want{}, have{};
    want.freq = int(Rate); want.format = AUDIO_F32SYS; want.channels = 2; want.samples = 256;
    want.callback = audioCallback; want.userdata = &audio;
    SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!device && getenv("AUDIODEV")) { printf("Output %s could not be opened; trying the default.\n", getenv("AUDIODEV")); unsetenv("AUDIODEV"); device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0); }
    if (!device) { printf("No audio device: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    app.device = device;
    printf("Audio: %d Hz, %d-frame buffer, output %s\n", have.freq, have.samples, getenv("AUDIODEV") ? getenv("AUDIODEV") : "default");

    SDL_Window* win = SDL_CreateWindow("OCKM TRKR", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, ScreenW * zoom, ScreenH * zoom, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC) : nullptr;
    if (!renderer) { printf("No screen: %s\n", SDL_GetError()); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, ScreenW, ScreenH);
    Draw draw(renderer);

    std::vector<SDL_GameController*> pads;
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i)) if (auto* c = SDL_GameControllerOpen(i)) { pads.push_back(c); printf("Controller: %s\n", SDL_GameControllerName(c)); }

    Input input;
    input.nintendo = nintendo;
    SDL_PauseAudioDevice(device, 0);
    Uint32 lastLog = SDL_GetTicks();
    // Scripted presses for --shot: each item is BUTTON or HELD+BUTTON.
    std::vector<std::pair<int, int>> steps;
    auto btnOf = [](std::string s) { for (auto& ch : s) ch = char(toupper(ch)); for (int b = 0; b < BtnCount; b++) if (s == btnName(Btn(b))) return b; return -1; };
    for (size_t at = 0; !script.empty() && at <= script.size();) {
        size_t end = script.find(',', at); if (end == std::string::npos) end = script.size();
        std::string item = script.substr(at, end - at); size_t plus = item.find('+');
        int held = plus == std::string::npos ? -1 : btnOf(item.substr(0, plus)), press = btnOf(plus == std::string::npos ? item : item.substr(plus + 1));
        if (press >= 0) steps.push_back({held, press});
        at = end + 1;
    }
    size_t step = 0;
    int frames = 0;
    Uint32 pressesDone = 0;
    while (!app.quit && !stopRequested) {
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
                input.simulate(held, press);
                pressesDone = SDL_GetTicks();
            } else if (frames > int(steps.size()) + 8 && SDL_TICKS_PASSED(SDL_GetTicks(), pressesDone + Uint32(waitMs))) capture = true;
        }
        frames++;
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
        if (SDL_TICKS_PASSED(SDL_GetTicks(), lastLog + 5000)) {
            lastLog = SDL_GetTicks();
            printf("Voices %d, budget %.0f%%, worst audio buffer %.0f%%\n", app.engine->voicesSounding.load(), 100 * app.engine->voiceLoad.load(), 100 * audio.worst.exchange(0));
        }
    }
    printf("Quitting.\n");
    SDL_CloseAudioDevice(device);
    for (auto* c : pads) SDL_GameControllerClose(c);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
