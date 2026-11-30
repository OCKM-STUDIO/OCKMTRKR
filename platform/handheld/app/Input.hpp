#pragma once
// Buttons by the labels printed on the handheld. SDL names controller buttons
// by position (an Xbox layout); Anbernic prints a Nintendo layout, where A is
// on the right and B at the bottom. `nintendo` swaps them so A means the
// button marked A. On a Mac the keyboard stands in:
//   arrows = D-pad   X = A   Z = B   S = X   A = Y   Q / W = L1 / R1
//   1 / 2 = L2 / R2   Return = Start   right Shift or Tab = Select   Esc = Menu
#include <SDL.h>
#include <array>
#include <vector>

namespace ui {

enum Btn { Up, Down, Left, Right, A, B, X, Y, L1, R1, L2, R2, Start, Select, Menu, BtnCount };

inline const char* btnName(Btn b) {
    static const char* names[] = {"UP", "DOWN", "LEFT", "RIGHT", "A", "B", "X", "Y", "L1", "R1", "L2", "R2", "START", "SELECT", "MENU"};
    return b < BtnCount ? names[b] : "?";
}

class Input {
    std::array<bool, BtnCount> down{};
    std::array<Uint32, BtnCount> since{}, nextRepeat{};
    std::vector<Btn> pressed_, released_;
    bool triggerL = false, triggerR = false;
    std::vector<Btn> pendingRelease;   // scripted presses let go on the next frame
    static constexpr Uint32 RepeatDelay = 320, RepeatRate = 70;

    void set(Btn b, bool on) {
        if (on == down[b]) return;
        down[b] = on;
        if (on) { since[b] = SDL_GetTicks(); nextRepeat[b] = since[b] + RepeatDelay; pressed_.push_back(b); }
        else released_.push_back(b);
    }

public:
    bool nintendo = true;

    // Call once per frame before handling events: clears last frame's presses
    // and adds auto-repeat presses for a held D-pad.
    void beginFrame() {
        pressed_.clear();
        released_.clear();
        for (Btn b : pendingRelease) set(b, false);
        pendingRelease.clear();
        Uint32 now = SDL_GetTicks();
        for (Btn b : {Up, Down, Left, Right})
            if (down[b] && SDL_TICKS_PASSED(now, nextRepeat[b])) { nextRepeat[b] = now + RepeatRate; pressed_.push_back(b); }
    }

    void handle(const SDL_Event& e) {
        switch (e.type) {
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            bool on = e.type == SDL_CONTROLLERBUTTONDOWN;
            switch (e.cbutton.button) {
            case SDL_CONTROLLER_BUTTON_DPAD_UP: set(Up, on); break;
            case SDL_CONTROLLER_BUTTON_DPAD_DOWN: set(Down, on); break;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT: set(Left, on); break;
            case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: set(Right, on); break;
            case SDL_CONTROLLER_BUTTON_A: set(nintendo ? B : A, on); break;   // bottom
            case SDL_CONTROLLER_BUTTON_B: set(nintendo ? A : B, on); break;   // right
            case SDL_CONTROLLER_BUTTON_X: set(nintendo ? Y : X, on); break;   // left
            case SDL_CONTROLLER_BUTTON_Y: set(nintendo ? X : Y, on); break;   // top
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: set(L1, on); break;
            case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: set(R1, on); break;
            case SDL_CONTROLLER_BUTTON_START: set(Start, on); break;
            case SDL_CONTROLLER_BUTTON_BACK: set(Select, on); break;
            case SDL_CONTROLLER_BUTTON_GUIDE: set(Menu, on); break;
            default: break;
            }
            break;
        }
        case SDL_CONTROLLERAXISMOTION:
            if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) { bool on = e.caxis.value > 16000; if (on != triggerL) { triggerL = on; set(L2, on); } }
            if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) { bool on = e.caxis.value > 16000; if (on != triggerR) { triggerR = on; set(R2, on); } }
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            if (e.key.repeat) break;
            bool on = e.type == SDL_KEYDOWN;
            switch (e.key.keysym.sym) {
            case SDLK_UP: set(Up, on); break;
            case SDLK_DOWN: set(Down, on); break;
            case SDLK_LEFT: set(Left, on); break;
            case SDLK_RIGHT: set(Right, on); break;
            case SDLK_x: set(A, on); break;
            case SDLK_z: set(B, on); break;
            case SDLK_s: set(X, on); break;
            case SDLK_a: set(Y, on); break;
            case SDLK_q: set(L1, on); break;
            case SDLK_w: set(R1, on); break;
            case SDLK_1: set(L2, on); break;
            case SDLK_2: set(R2, on); break;
            case SDLK_RETURN: set(Start, on); break;
            case SDLK_RSHIFT: case SDLK_TAB: set(Select, on); break;
            case SDLK_ESCAPE: set(Menu, on); break;
            default: break;
            }
            break;
        }
        default: break;
        }
    }

    // For scripted screenshots: hold `heldBtn` (if any), press and release `b`.
    void simulate(int heldBtn, int b) {
        if (heldBtn >= 0 && !down[heldBtn]) set(Btn(heldBtn), true);
        set(Btn(b), true);
        pendingRelease.push_back(Btn(b));
        if (heldBtn >= 0) pendingRelease.push_back(Btn(heldBtn));
    }
    bool held(Btn b) const { return down[b]; }
    // In use this frame: a press, a release, or anything held.
    bool active() const { if (!pressed_.empty() || !released_.empty()) return true; for (bool d : down) if (d) return true; return false; }
    const std::vector<Btn>& pressed() const { return pressed_; }
    const std::vector<Btn>& released() const { return released_; }
    // How long a button has been held, in milliseconds (0 if it isn't).
    Uint32 heldFor(Btn b) const { return down[b] ? SDL_GetTicks() - since[b] : 0; }
};

} // namespace ui
