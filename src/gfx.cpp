#include "gfx.h"
#include <cmath>
#include <vector>
#include "font_atlas.inc"

bool Gfx::init(SDL_Renderer* ren, SDL_Window* win) {
    r = ren;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    updateScale(win);
    // unpack the font texture (white, with the glyph shapes in the alpha channel)
    std::vector<Uint32> px((size_t)kAtlasW * kAtlasH, 0);
    size_t o = 0;
    for (size_t i = 0; i + 1 < sizeof kAtlasRLE && o < px.size(); i += 2)
        for (int k = 0; k < kAtlasRLE[i] && o < px.size(); k++) px[o++] = 0xFFFFFF00u | kAtlasRLE[i + 1];
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    font = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STATIC, kAtlasW, kAtlasH);
    if (!font) return false;
    SDL_UpdateTexture(font, nullptr, px.data(), kAtlasW * 4);
    SDL_SetTextureBlendMode(font, SDL_BLENDMODE_BLEND);
    return true;
}

void Gfx::updateScale(SDL_Window* win) {
    int ww = 1, wh = 1, pw = 1, ph = 1;
    SDL_GetWindowSize(win, &ww, &wh);
    SDL_GetRendererOutputSize(r, &pw, &ph);
    dpi = ww > 0 ? (float)pw / ww : 1;
    SDL_RenderSetScale(r, dpi, dpi);
}

void Gfx::clear(Col c) { SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a); SDL_RenderClear(r); }

void Gfx::rect(float x, float y, float w, float h, Col c) {
    SDL_FRect rc{x, y, w, h}; SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a); SDL_RenderFillRectF(r, &rc);
}
void Gfx::frame(float x, float y, float w, float h, Col c, float t) {
    rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y, t, h, c); rect(x + w - t, y, t, h, c);
}

static SDL_Vertex V(float x, float y, Col c) { SDL_Vertex v; v.position = {x, y}; v.color = {c.r, c.g, c.b, c.a}; v.tex_coord = {0, 0}; return v; }

void Gfx::line(float x1, float y1, float x2, float y2, float t, Col c, bool caps) {
    float dx = x2 - x1, dy = y2 - y1, l = std::sqrt(dx * dx + dy * dy);
    if (l < 0.001f) { if (caps) circle(x1, y1, t / 2, c); return; }
    float nx = -dy / l * t / 2, ny = dx / l * t / 2;
    SDL_Vertex v[4] = {V(x1 + nx, y1 + ny, c), V(x2 + nx, y2 + ny, c), V(x2 - nx, y2 - ny, c), V(x1 - nx, y1 - ny, c)};
    int idx[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(r, nullptr, v, 4, idx, 6);
    if (caps && t > 2) { circle(x1, y1, t / 2, c, 10); circle(x2, y2, t / 2, c, 10); }
}

void Gfx::dashed(float x1, float y1, float x2, float y2, float t, Col c, float dash, float gap) {
    float dx = x2 - x1, dy = y2 - y1, l = std::sqrt(dx * dx + dy * dy);
    if (l < 1) return;
    for (float a = 0; a < l; a += dash + gap) {
        float b = std::fmin(l, a + dash);
        line(x1 + dx * a / l, y1 + dy * a / l, x1 + dx * b / l, y1 + dy * b / l, t, c, false);
    }
}

void Gfx::circle(float x, float y, float rad, Col c, int n) {
    if (n <= 0) n = rad < 4 ? 10 : rad < 12 ? 18 : 32;
    std::vector<SDL_Vertex> v; std::vector<int> idx;
    v.push_back(V(x, y, c));
    for (int i = 0; i <= n; i++) { float a = 6.2831853f * i / n; v.push_back(V(x + rad * std::cos(a), y + rad * std::sin(a), c)); }
    for (int i = 1; i <= n; i++) { idx.push_back(0); idx.push_back(i); idx.push_back(i + 1); }
    SDL_RenderGeometry(r, nullptr, v.data(), (int)v.size(), idx.data(), (int)idx.size());
}

void Gfx::ring(float x, float y, float rad, float t, Col c) {
    int n = 32; std::vector<SDL_Vertex> v; std::vector<int> idx;
    for (int i = 0; i <= n; i++) {
        float a = 6.2831853f * i / n, cs = std::cos(a), sn = std::sin(a);
        v.push_back(V(x + (rad + t / 2) * cs, y + (rad + t / 2) * sn, c));
        v.push_back(V(x + (rad - t / 2) * cs, y + (rad - t / 2) * sn, c));
    }
    for (int i = 0; i < n; i++) { int a = i * 2; idx.insert(idx.end(), {a, a + 1, a + 2, a + 1, a + 3, a + 2}); }
    SDL_RenderGeometry(r, nullptr, v.data(), (int)v.size(), idx.data(), (int)idx.size());
}

void Gfx::poly(const std::vector<SDL_FPoint>& pts, Col c) {
    if (pts.size() < 3) return;
    std::vector<SDL_Vertex> v; std::vector<int> idx;
    for (auto& p : pts) v.push_back(V(p.x, p.y, c));
    for (int i = 1; i + 1 < (int)pts.size(); i++) { idx.push_back(0); idx.push_back(i); idx.push_back(i + 1); }
    SDL_RenderGeometry(r, nullptr, v.data(), (int)v.size(), idx.data(), (int)idx.size());
}

void Gfx::roundRect(float x, float y, float w, float h, float rad, Col c) {
    rad = std::fmin(rad, std::fmin(w, h) / 2);
    rect(x + rad, y, w - 2 * rad, h, c);
    rect(x, y + rad, rad, h - 2 * rad, c); rect(x + w - rad, y + rad, rad, h - 2 * rad, c);
    // corners as quarter fans
    float cx[4] = {x + rad, x + w - rad, x + w - rad, x + rad}, cy[4] = {y + rad, y + rad, y + h - rad, y + h - rad};
    for (int k = 0; k < 4; k++) {
        std::vector<SDL_Vertex> v; std::vector<int> idx; v.push_back(V(cx[k], cy[k], c));
        for (int i = 0; i <= 6; i++) { float a = 3.14159265f * (1 + 0.5f * k) + 1.5707963f * i / 6; v.push_back(V(cx[k] + rad * std::cos(a), cy[k] + rad * std::sin(a), c)); }
        for (int i = 1; i <= 6; i++) { idx.push_back(0); idx.push_back(i); idx.push_back(i + 1); }
        SDL_RenderGeometry(r, nullptr, v.data(), (int)v.size(), idx.data(), (int)idx.size());
    }
}

float Gfx::textWidth(const std::string& s, float size, bool bold) {
    float k = size / kAtlasPx, w = 0;
    for (unsigned char ch : s) { if (ch < 32 || ch > 126) ch = '?'; w += kAtlasGlyphs[bold][ch - 32].adv * k; }
    return w;
}

float Gfx::text(const std::string& s, float x, float y, float size, Col c, bool bold) {
    float k = size / kAtlasPx, pen = x, base = y + kAtlasAscent * k;
    SDL_SetTextureColorMod(font, c.r, c.g, c.b); SDL_SetTextureAlphaMod(font, c.a);
    for (unsigned char ch : s) {
        if (ch < 32 || ch > 126) ch = '?';
        const AtlasGlyph& g = kAtlasGlyphs[bold][ch - 32];
        if (ch != ' ') {
            SDL_Rect src{g.x, g.y, g.w, g.h};
            SDL_FRect dst{pen + g.ox * k, base + g.oy * k, g.w * k, g.h * k};
            SDL_RenderCopyF(r, font, &src, &dst);
        }
        pen += g.adv * k;
    }
    return pen - x;
}

void Gfx::clip(const SDL_FRect* rc) {
    if (!rc) { SDL_RenderSetClipRect(r, nullptr); return; }
    SDL_Rect c{(int)std::floor(rc->x), (int)std::floor(rc->y), (int)std::ceil(rc->w), (int)std::ceil(rc->h)};
    SDL_RenderSetClipRect(r, &c);
}

int Gfx::textWrap(const std::string& s, float x, float y, float w, float size, Col c, bool bold) {
    std::string line, word; int lines = 0;
    auto flush = [&]() { text(line, x, y + lines * (size + 4), size, c, bold); lines++; line.clear(); };
    for (size_t i = 0; i <= s.size(); i++) {
        if (i == s.size() || s[i] == ' ') {
            std::string t = line.empty() ? word : line + " " + word;
            if (!line.empty() && textWidth(t, size, bold) > w) { flush(); line = word; } else line = t;
            word.clear();
        } else word += s[i];
    }
    if (!line.empty()) flush();
    return lines;
}
