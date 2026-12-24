// Quagmire 3 - drawing helpers on top of SDL2's renderer: thick lines, circles, sharp text.
// Everything is drawn in window points; on a Retina screen the renderer is scaled so it stays sharp.
#pragma once
#include <SDL.h>
#include <string>
#include <vector>

struct Col { Uint8 r, g, b, a = 255; };
inline Col rgb(unsigned hex, Uint8 a = 255) { return {Uint8(hex >> 16), Uint8(hex >> 8), Uint8(hex), a}; }

struct Gfx {
    SDL_Renderer* r = nullptr;
    SDL_Texture* font = nullptr;
    float dpi = 1;                       // physical pixels per window point
    bool init(SDL_Renderer* ren, SDL_Window* win);
    void updateScale(SDL_Window* win);
    void clear(Col c);
    void rect(float x, float y, float w, float h, Col c);
    void frame(float x, float y, float w, float h, Col c, float t = 1);
    void line(float x1, float y1, float x2, float y2, float t, Col c, bool roundCaps = true);
    void dashed(float x1, float y1, float x2, float y2, float t, Col c, float dash = 6, float gap = 5);
    void circle(float x, float y, float rad, Col c, int n = 0);
    void ring(float x, float y, float rad, float t, Col c);
    void poly(const std::vector<SDL_FPoint>& pts, Col c);          // convex shape
    void roundRect(float x, float y, float w, float h, float rad, Col c);
    float text(const std::string& s, float x, float y, float size, Col c, bool bold = false);   // returns the width
    float textWidth(const std::string& s, float size, bool bold = false);
    int textWrap(const std::string& s, float x, float y, float w, float size, Col c, bool bold = false);   // returns the lines used
    void clip(const SDL_FRect* rc);
};
