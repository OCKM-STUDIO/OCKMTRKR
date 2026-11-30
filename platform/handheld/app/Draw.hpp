#pragma once
// Drawing for the 640x480 handheld screen: the dot-matrix font at double size
// on a fixed character grid, filled boxes, and the palette from the mock-ups.
#include <SDL.h>
#include <string>
#include "Font.hpp"
#include "ui/Schemes.hpp"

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
// The colour schemes are in core/ui/Schemes.hpp, shared with the Mac.
inline Colour toColour(SchemeColour c) { return {c.r, c.g, c.b}; }
inline void useScheme(int i) {
    const Scheme& s = Schemes[i < 0 || i >= SchemeCount ? 0 : i];
    pal::bg = toColour(s.bg); pal::panel = toColour(s.panel); pal::bar = toColour(s.bar); pal::line = toColour(s.line); pal::key = toColour(s.key);
    pal::text = toColour(s.text); pal::soft = toColour(s.soft); pal::dim = toColour(s.dim); pal::faint = toColour(s.faint);
    pal::amber = toColour(s.amber); pal::gold = toColour(s.gold); pal::green = toColour(s.green); pal::blue = toColour(s.blue);
    pal::select = toColour(s.select); pal::beat = toColour(s.beat); pal::red = toColour(s.red);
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
