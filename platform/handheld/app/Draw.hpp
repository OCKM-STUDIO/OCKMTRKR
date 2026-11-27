#pragma once
// Drawing for the 640x480 handheld screen: the dot-matrix font at double size
// on a fixed character grid, filled boxes, and the palette from the mock-ups.
#include <SDL.h>
#include <string>
#include "Font.hpp"

namespace ui {

struct Colour { Uint8 r, g, b; };

// The palette, set from a colour scheme (MENU > Colours). "amber" is the highlight colour,
// "gold" its softer partner; "blue" marks effects, "green" what's playing; "select" is the
// cursor's row and "bg" both the background and the text on a highlight.
namespace pal {
inline Colour bg{16, 18, 22}, panel{24, 27, 33}, bar{11, 12, 15}, line{35, 38, 46}, key{42, 46, 55};
inline Colour text{230, 228, 222}, soft{201, 203, 209}, dim{146, 152, 164}, faint{88, 94, 106};
inline Colour amber{242, 163, 58}, gold{242, 194, 122}, green{79, 209, 139}, blue{143, 184, 255};
inline Colour select{36, 64, 107}, beat{23, 26, 32}, red{201, 86, 75};
}
struct Scheme { const char* name; Colour bg, panel, bar, line, key, text, soft, dim, faint, amber, gold, green, blue, select, beat, red; };
inline constexpr Scheme Schemes[] = {
    {"AMBER", {16, 18, 22}, {24, 27, 33}, {11, 12, 15}, {35, 38, 46}, {42, 46, 55}, {230, 228, 222}, {201, 203, 209}, {146, 152, 164}, {88, 94, 106},
              {242, 163, 58}, {242, 194, 122}, {79, 209, 139}, {143, 184, 255}, {36, 64, 107}, {23, 26, 32}, {201, 86, 75}},
    {"ICE", {12, 17, 24}, {19, 27, 37}, {8, 11, 16}, {31, 43, 58}, {38, 52, 70}, {226, 236, 244}, {196, 212, 226}, {136, 156, 178}, {80, 98, 120},
            {96, 186, 255}, {160, 214, 255}, {94, 226, 170}, {130, 232, 214}, {28, 66, 96}, {17, 24, 33}, {236, 98, 98}},
    {"MOSS", {10, 16, 12}, {16, 25, 19}, {6, 10, 8}, {28, 42, 32}, {34, 50, 39}, {212, 238, 214}, {180, 214, 186}, {126, 164, 134}, {72, 104, 80},
             {132, 226, 104}, {196, 238, 156}, {96, 220, 206}, {156, 214, 255}, {30, 72, 44}, {14, 22, 17}, {226, 98, 76}},
    {"ROSE", {20, 14, 24}, {30, 21, 36}, {12, 8, 15}, {48, 33, 56}, {58, 41, 67}, {242, 230, 242}, {216, 200, 222}, {162, 142, 172}, {102, 86, 112},
             {255, 102, 176}, {255, 174, 212}, {96, 230, 200}, {128, 200, 255}, {72, 36, 92}, {27, 19, 32}, {255, 96, 96}},
    {"PAPER", {236, 232, 222}, {222, 217, 205}, {208, 202, 189}, {190, 184, 170}, {202, 196, 182}, {24, 24, 28}, {52, 54, 60}, {96, 99, 106}, {142, 142, 140},
              {204, 92, 0}, {150, 92, 20}, {0, 132, 72}, {24, 84, 196}, {182, 206, 236}, {226, 221, 210}, {192, 40, 30}},
    {"CONTRAST", {0, 0, 0}, {14, 14, 14}, {0, 0, 0}, {64, 64, 64}, {74, 74, 74}, {255, 255, 255}, {238, 238, 238}, {196, 196, 196}, {136, 136, 136},
                 {255, 222, 0}, {255, 240, 130}, {0, 255, 128}, {0, 204, 255}, {0, 72, 168}, {22, 22, 22}, {255, 64, 64}},
    {"SUNSET", {24, 14, 22}, {34, 21, 32}, {15, 9, 14}, {54, 34, 50}, {64, 41, 60}, {246, 230, 224}, {222, 204, 204}, {170, 146, 156}, {108, 88, 102},
               {255, 128, 64}, {255, 196, 128}, {120, 230, 160}, {186, 150, 255}, {84, 36, 58}, {30, 18, 28}, {255, 72, 96}},
    {"OCEAN", {8, 20, 26}, {13, 30, 38}, {5, 13, 17}, {22, 48, 58}, {28, 58, 70}, {222, 240, 242}, {190, 216, 222}, {128, 162, 172}, {74, 104, 114},
              {0, 212, 200}, {140, 240, 230}, {150, 236, 120}, {124, 170, 255}, {12, 66, 76}, {11, 25, 32}, {255, 104, 92}},
    {"ACID", {14, 14, 10}, {22, 22, 16}, {8, 8, 6}, {38, 40, 28}, {46, 48, 34}, {236, 238, 222}, {208, 212, 190}, {150, 156, 128}, {94, 98, 76},
             {200, 255, 40}, {232, 255, 150}, {255, 176, 60}, {80, 222, 255}, {54, 66, 16}, {19, 19, 14}, {255, 70, 70}},
    {"POCKET", {15, 56, 15}, {26, 70, 26}, {10, 40, 10}, {46, 94, 46}, {56, 106, 56}, {196, 222, 120}, {170, 200, 96}, {132, 166, 70}, {88, 124, 52},
               {226, 246, 150}, {196, 224, 110}, {150, 210, 90}, {186, 226, 170}, {48, 98, 48}, {20, 62, 20}, {236, 130, 70}},
    {"COBALT", {30, 34, 112}, {38, 44, 134}, {20, 24, 86}, {58, 66, 164}, {68, 76, 176}, {214, 220, 255}, {182, 190, 245}, {140, 150, 214}, {100, 110, 184},
               {255, 255, 255}, {255, 226, 140}, {140, 255, 170}, {120, 220, 255}, {78, 88, 196}, {34, 38, 122}, {255, 120, 130}},
    {"MONO", {18, 18, 18}, {28, 28, 28}, {10, 10, 10}, {44, 44, 44}, {54, 54, 54}, {236, 236, 236}, {206, 206, 206}, {150, 150, 150}, {92, 92, 92},
             {255, 255, 255}, {200, 200, 200}, {190, 190, 190}, {176, 176, 176}, {72, 72, 72}, {24, 24, 24}, {232, 92, 92}},
    {"LAVA", {20, 10, 10}, {31, 16, 15}, {12, 6, 6}, {52, 28, 25}, {62, 34, 30}, {246, 228, 220}, {222, 198, 190}, {168, 138, 130}, {108, 82, 76},
             {255, 86, 40}, {255, 172, 120}, {150, 230, 120}, {255, 212, 90}, {84, 26, 22}, {26, 13, 13}, {255, 50, 110}},
    {"SAKURA", {250, 238, 240}, {240, 224, 228}, {228, 210, 216}, {214, 192, 200}, {222, 202, 210}, {42, 28, 36}, {72, 54, 64}, {120, 100, 110}, {166, 146, 156},
               {212, 52, 118}, {164, 64, 106}, {20, 138, 98}, {58, 88, 200}, {246, 198, 216}, {244, 230, 234}, {196, 34, 34}},
    {"TEAL NIGHT", {2, 40, 50}, {8, 51, 62}, {0, 31, 40}, {20, 68, 80}, {30, 78, 90}, {236, 230, 212}, {204, 202, 190}, {146, 160, 160}, {88, 110, 116},
                   {226, 178, 40}, {236, 206, 130}, {150, 196, 40}, {70, 156, 226}, {20, 80, 100}, {4, 46, 57}, {226, 72, 60}},
    {"NEON", {6, 6, 14}, {12, 12, 26}, {2, 2, 8}, {28, 28, 52}, {36, 36, 64}, {232, 236, 255}, {200, 206, 240}, {136, 142, 190}, {80, 86, 130},
             {0, 255, 220}, {255, 92, 222}, {176, 255, 0}, {128, 146, 255}, {22, 42, 96}, {10, 10, 22}, {255, 40, 86}},
};
constexpr int SchemeCount = int(sizeof(Schemes) / sizeof(Schemes[0]));
inline void useScheme(int i) {
    const Scheme& s = Schemes[i < 0 || i >= SchemeCount ? 0 : i];
    pal::bg = s.bg; pal::panel = s.panel; pal::bar = s.bar; pal::line = s.line; pal::key = s.key;
    pal::text = s.text; pal::soft = s.soft; pal::dim = s.dim; pal::faint = s.faint;
    pal::amber = s.amber; pal::gold = s.gold; pal::green = s.green; pal::blue = s.blue;
    pal::select = s.select; pal::beat = s.beat; pal::red = s.red;
}

// Text sits on a grid of 12 x 18 pixel cells: 53 columns by 26 rows.
constexpr int Scale = 2, CellW = 12, CellH = 18, Cols = 640 / CellW, ScreenW = 640, ScreenH = 480;

class Draw {
    SDL_Renderer* r = nullptr;
    SDL_Texture* atlas = nullptr;   // 256 glyphs in a 16 x 16 grid, white on clear
public:
    explicit Draw(SDL_Renderer* renderer) : r(renderer) {
        using namespace ockm_font;
        const int w = 16 * GlyphW, h = 16 * GlyphH;
        SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
        SDL_FillRect(s, nullptr, 0);
        unsigned char bits[GlyphW * GlyphH];
        for (int code = 1; code < 128; code++) {
            glyphBits(static_cast<unsigned char>(code), bits);
            for (int y = 0; y < GlyphH; y++)
                for (int x = 0; x < GlyphW; x++)
                    if (bits[y * GlyphW + x]) {
                        Uint32* px = static_cast<Uint32*>(s->pixels) + (code / 16 * GlyphH + y) * (s->pitch / 4) + code % 16 * GlyphW + x;
                        *px = SDL_MapRGBA(s->format, 255, 255, 255, 255);
                    }
        }
        atlas = SDL_CreateTextureFromSurface(r, s);
        SDL_SetTextureBlendMode(atlas, SDL_BLENDMODE_BLEND);
        SDL_FreeSurface(s);
    }
    ~Draw() { if (atlas) SDL_DestroyTexture(atlas); }
    Draw(const Draw&) = delete;
    Draw& operator=(const Draw&) = delete;

    void fill(int x, int y, int w, int h, Colour c) {
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
        SDL_Rect rect{x, y, w, h};
        SDL_RenderFillRect(r, &rect);
    }
    // Darkens everything drawn so far, for overlays.
    void shade(Uint8 alpha) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 6, 7, 9, alpha);
        SDL_RenderFillRect(r, nullptr);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }
    void clear(Colour c) { SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255); SDL_RenderClear(r); }

    // Text at pixel position (x, y), one cell per character. Returns the end x.
    int textAt(int x, int y, const std::string& s, Colour fg) {
        using namespace ockm_font;
        SDL_SetTextureColorMod(atlas, fg.r, fg.g, fg.b);
        for (unsigned char ch : s) {
            if (ch != ' ') {
                SDL_Rect src{ch % 16 * GlyphW, ch / 16 * GlyphH, GlyphW, GlyphH};
                SDL_Rect dst{x + 1, y + (CellH - GlyphH * Scale) / 2, GlyphW * Scale, GlyphH * Scale};
                SDL_RenderCopy(r, atlas, &src, &dst);
            }
            x += CellW;
        }
        return x;
    }
    // Text with a background box behind exactly its cells.
    int textOn(int x, int y, const std::string& s, Colour fg, Colour back) {
        fill(x, y, int(s.size()) * CellW, CellH, back);
        return textAt(x, y, s, fg);
    }
    // Text on the character grid: column, row.
    int text(int col, int row, const std::string& s, Colour fg) { return textAt(col * CellW, row * CellH, s, fg); }
    void present() { SDL_RenderPresent(r); }
};

} // namespace ui
