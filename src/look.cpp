// Sammy's art and where each piece goes, as measured in the original game (see tools/make_sammy_art.py).
#include "look.h"
#include "qoi.h"
#include "bg_mist.inc"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <vector>
#include "sammy_art.inc"
#include "q3_backgrounds.inc"
#include "quagmire_art.inc"
static const int kNinjaScrollTicks = 900;                            // (the scroll's 30 s, as world.cpp)

// (Switch) on the wide picture everything is drawn ox to the right of where the level says: these do it for every
// drawing call in this file (the macros below send them here; a name in brackets is the real SDL call)
static int gOx = 0;
static int lookCopy(SDL_Renderer* r, SDL_Texture* t, const SDL_Rect* s, const SDL_Rect* d) { if (!d || !gOx) return (SDL_RenderCopy)(r, t, s, d); SDL_Rect e = *d; e.x += gOx; return (SDL_RenderCopy)(r, t, s, &e); }
static int lookCopyF(SDL_Renderer* r, SDL_Texture* t, const SDL_Rect* s, const SDL_FRect* d) { if (!d || !gOx) return (SDL_RenderCopyF)(r, t, s, d); SDL_FRect e = *d; e.x += gOx; return (SDL_RenderCopyF)(r, t, s, &e); }
static int lookCopyEx(SDL_Renderer* r, SDL_Texture* t, const SDL_Rect* s, const SDL_Rect* d, double an, const SDL_Point* c, SDL_RendererFlip fl) { if (!d || !gOx) return (SDL_RenderCopyEx)(r, t, s, d, an, c, fl); SDL_Rect e = *d; e.x += gOx; return (SDL_RenderCopyEx)(r, t, s, &e, an, c, fl); }
static int lookCopyExF(SDL_Renderer* r, SDL_Texture* t, const SDL_Rect* s, const SDL_FRect* d, double an, const SDL_FPoint* c, SDL_RendererFlip fl) { if (!d || !gOx) return (SDL_RenderCopyExF)(r, t, s, d, an, c, fl); SDL_FRect e = *d; e.x += gOx; return (SDL_RenderCopyExF)(r, t, s, &e, an, c, fl); }
static int lookFill(SDL_Renderer* r, const SDL_Rect* q) { if (!q || !gOx) return (SDL_RenderFillRect)(r, q); SDL_Rect e = *q; e.x += gOx; return (SDL_RenderFillRect)(r, &e); }
static int lookLine(SDL_Renderer* r, int x1, int y1, int x2, int y2) { return (SDL_RenderDrawLine)(r, x1 + gOx, y1, x2 + gOx, y2); }
static int lookPoint(SDL_Renderer* r, int x, int y) { return (SDL_RenderDrawPoint)(r, x + gOx, y); }
static int lookClip(SDL_Renderer* r, const SDL_Rect* q) { if (!q || !gOx) return (SDL_RenderSetClipRect)(r, q); SDL_Rect e = *q; e.x += gOx; return (SDL_RenderSetClipRect)(r, &e); }
#define SDL_RenderCopy lookCopy
#define SDL_RenderCopyF lookCopyF
#define SDL_RenderCopyEx lookCopyEx
#define SDL_RenderCopyExF lookCopyExF
#define SDL_RenderFillRect lookFill
#define SDL_RenderDrawLine lookLine
#define SDL_RenderDrawPoint lookPoint
#define SDL_RenderSetClipRect lookClip
#include <cstring>

int Look::sheet(const char* name) const {
    for (int i = 0; i < kArtSheetCount && i < kTexMax; i++) if (!std::strcmp(kArtSheets[i].name, name)) return i;
    for (int i = 0; i < kQuagArtCount; i++) if (!std::strcmp(kQuagArtSheets[i].name, name)) return kArtSheetCount + kQ3BackgroundCount + i;   // the first Quagmire's
    int n; if (std::sscanf(name, "bg%d", &n) == 1 && n > 10 && n - 11 < kQ3BackgroundCount && kArtSheetCount + n - 11 < kTexMax) return kArtSheetCount + n - 11;   // Quagmire 3's backgrounds
    return -1;
}
static_assert(kArtSheetCount + kQ3BackgroundCount + kQuagArtCount <= Look::kTexMax, "more pictures than Look can hold: raise kTexMax");
const char* Look::backgroundName(int n) { return n > 10 && n - 11 < kQ3BackgroundCount ? kQ3Backgrounds[n - 11].name : ""; }

// (Quagmire 3) Sammy, years on: his yellow body is old brass (the orange shadow gone to rust), his blue arms
// and legs silver, his green joint bands red. A swap of his palette only: every pixel stays where Sammy's art has it.
// Done on his frames, the arm he raises for a bar, and the small Sammy in the lives counter (misc 4,0 - 29,32).
static void sammyColours(std::vector<Uint8>& px, int w, int x0, int y0, int x1, int y1) {
    static const Uint8 swap[][6] = {
        {255, 255, 0, 212, 190, 128}, {255, 204, 0, 170, 140, 78}, {255, 102, 0, 118, 72, 44},   // body: old brass, its rusty shadow
        {102, 153, 255, 214, 218, 224}, {102, 102, 255, 150, 156, 166},                         // arms and legs: silver
        {0, 238, 0, 196, 44, 34}, {0, 187, 0, 160, 36, 28}, {0, 119, 0, 110, 24, 20}};           // joint bands: red
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        Uint8* p = &px[((size_t)y * w + x) * 4]; if (!p[3]) continue;
        for (auto& s : swap) if (p[0] == s[0] && p[1] == s[1] && p[2] == s[2]) { p[0] = s[3]; p[1] = s[4]; p[2] = s[5]; break; }
    }
}

void Look::setCharacter(int c) {                                 // (Quagmire 3) whose robot sheet, arm and lives icon are drawn
    tint(0);                                                       // (every swapped-in copy back first)
    character = c < 0 || c > 2 ? 0 : c;
    for (int i = 0; i < kTexMax; i++) if (charTex[character][i]) tex[i] = charTex[character][i];
}
bool Look::init(SDL_Renderer* ren) {
    r = ren;
    for (int i = 0; i < kQ3BackgroundCount && kArtSheetCount + i < kTexMax; i++) {      // Quagmire 3's backgrounds (bg11 on)
        const Q3Background& b = kQ3Backgrounds[i]; int k = kArtSheetCount + i;
        tex[k] = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STATIC, b.w, b.h);
        if (!tex[k]) return false;
        SDL_UpdateTexture(tex[k], nullptr, b.rgb, b.w * 3);
        SDL_SetTextureScaleMode(tex[k], SDL_ScaleModeNearest);
        tw[k] = b.w; th[k] = b.h;
        double sum = 0; for (int p = 0; p < b.w * b.h; p++) { const unsigned char* c = (const unsigned char*)b.rgb + p * 3; sum += 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]; }
        bgLum[k] = (float)(sum / (b.w * (double)b.h) / 255.0);
    }
    { const unsigned char* m[2] = {kMistA, kMistB}; unsigned ml[2] = {(unsigned)sizeof kMistA, (unsigned)sizeof kMistB};
      for (int i = 0; i < 2; i++) { int w, h; std::vector<Uint8> px;
          if (!qoiDecode(m[i], ml[i], w, h, px)) continue;
          mistTex[i] = SDL_CreateTexture(r, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
          if (mistTex[i]) { SDL_UpdateTexture(mistTex[i], nullptr, px.data(), w * 4); SDL_SetTextureBlendMode(mistTex[i], SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(mistTex[i], SDL_ScaleModeLinear); } } }
    for (int j = 0; j < kArtSheetCount + kQuagArtCount; j++) {     // Sammy's sheets, then the first Quagmire's (after the backgrounds)
        const bool q = j >= kArtSheetCount; const int i = q ? kArtSheetCount + kQ3BackgroundCount + (j - kArtSheetCount) : j;
        const ArtSheet& a = q ? kQuagArtSheets[j - kArtSheetCount] : kArtSheets[j];
        std::vector<Uint8> px((size_t)a.w * a.h * 4);
        size_t o = 0;
        for (unsigned k = 0; k + 4 < a.len && o < px.size(); k += 5)
            for (int n = 0; n < a.rle[k] && o < px.size(); n++) { px[o] = a.rle[k + 1]; px[o + 1] = a.rle[k + 2]; px[o + 2] = a.rle[k + 3]; px[o + 3] = a.rle[k + 4]; o += 4; }
        if (!q && !std::strncmp(a.name, "bg", 2)) { double sum = 0; for (size_t p = 0; p + 3 < px.size(); p += 4) sum += 0.299 * px[p] + 0.587 * px[p + 1] + 0.114 * px[p + 2];
            bgLum[i] = (float)(sum / std::max<size_t>(1, px.size() / 4) / 255.0); }
        const std::vector<Uint8> orig = px;                        // (Sammy's own colours: the twins and the hunter are made from these)
        std::vector<Uint8> asWas = px;                             // (Quagmire 3) Sammy as he was, for the character choice
        if (!q && !std::strcmp(a.name, "hud") && a.w >= 640)            // (Quagmire 3) the status bar's last column is white in
            for (int y = 0; y < a.h; y++) { Uint8* p = &px[((size_t)y * a.w + 639) * 4]; p[0] = p[1] = p[2] = 0; }   // Sammy's art: a line now the screen goes on past it
        bool recoloured = !q && (!std::strcmp(a.name, "robot") || !std::strcmp(a.name, "arm") || !std::strcmp(a.name, "misc"));
        if (!q && (!std::strcmp(a.name, "robot") || !std::strcmp(a.name, "arm"))) sammyColours(px, a.w, 0, 0, a.w, a.h);
        else if (!q && !std::strcmp(a.name, "misc")) {
            sammyColours(px, a.w, 4, 0, std::min(a.w, 29), std::min(a.h, 32));
            for (std::vector<Uint8>* v : {&px, &asWas}) {
            for (int y = 0; y < std::min(a.h, 32); y++) for (int x = 4; x < std::min(a.w, 29); x++) {   // (Quagmire 3) the life icon's
                Uint8* p = &(*v)[((size_t)y * a.w + x) * 4];                                            // border: rusty red, not cyan
                if (p[3] && p[0] == 0 && p[1] == 255 && p[2] == 255) { p[0] = 168; p[1] = 58; p[2] = 36; }
            }
            for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {     // (Quagmire 3) his rock (misc 0,0 - 4,4; the status bar's
                Uint8* p = &(*v)[((size_t)y * a.w + x) * 4]; if (!p[3]) continue;   // dots too): classic grey, light and dark,
                if (p[0] == 0x33 && p[1] == 0xcc && p[2] == 0xff) { p[0] = p[1] = p[2] = 184; }   // so it shows on dark and light
                else if (p[0] == 0x00 && p[1] == 0x66 && p[2] == 0xff) { p[0] = p[1] = p[2] = 92; }
            } }
        }
        if (recoloured && (origTex[i] = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, a.w, a.h))) {
            SDL_UpdateTexture(origTex[i], nullptr, orig.data(), a.w * 4);
            SDL_SetTextureBlendMode(origTex[i], SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(origTex[i], SDL_ScaleModeNearest);
        }
        tex[i] = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, a.w, a.h);
        if (!tex[i]) return false;
        SDL_UpdateTexture(tex[i], nullptr, px.data(), a.w * 4);
        if (recoloured) {                                          // (Quagmire 3) the three characters' versions of this sheet
            std::vector<Uint8> hb = asWas;                         // Hum-Bot: grey (the robot sheet and lives icon: below)
            if (!std::strcmp(a.name, "arm")) for (size_t k = 0; k + 3 < hb.size(); k += 4) { int l = (hb[k] * 30 + hb[k + 1] * 59 + hb[k + 2] * 11) / 100; hb[k] = hb[k + 1] = hb[k + 2] = (Uint8)l; }
            if (!std::strcmp(a.name, "robot") || !std::strcmp(a.name, "misc")) for (int j2 = 0; j2 < kQuagArtCount; j2++) {
                const ArtSheet& qa = kQuagArtSheets[j2]; const bool rob = !std::strcmp(a.name, "robot");
                if (std::strcmp(qa.name, rob ? "hbot" : "hbicon")) continue;
                std::vector<Uint8> qp((size_t)qa.w * qa.h * 4); size_t qo = 0;
                for (unsigned k = 0; k + 4 < qa.len && qo < qp.size(); k += 5)
                    for (int n = 0; n < qa.rle[k] && qo < qp.size(); n++) { qp[qo] = qa.rle[k + 1]; qp[qo + 1] = qa.rle[k + 2]; qp[qo + 2] = qa.rle[k + 3]; qp[qo + 3] = qa.rle[k + 4]; qo += 4; }
                const int ox = rob ? 0 : 4;                        // (the icon goes where Sammy's is: misc 4,0)
                for (int y = 0; y < qa.h && y < a.h; y++) for (int x = 0; x < qa.w && x + ox < a.w; x++)
                    std::memcpy(&hb[((size_t)y * a.w + x + ox) * 4], &qp[((size_t)y * qa.w + x) * 4], 4);
            }
            const std::vector<Uint8>* vs[3] = {&px, &asWas, &hb};
            for (int c = 0; c < 3; c++) {
                charTex[c][i] = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, a.w, a.h);
                if (!charTex[c][i]) continue;
                SDL_UpdateTexture(charTex[c][i], nullptr, vs[c]->data(), a.w * 4);
                SDL_SetTextureBlendMode(charTex[c][i], SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(charTex[c][i], SDL_ScaleModeNearest);
            }
        }
        SDL_SetTextureBlendMode(tex[i], SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex[i], SDL_ScaleModeNearest);
        tw[i] = a.w; th[i] = a.h;
        {   // a pale copy for the white twin: each colour's brightness, lifted towards white (the darkest lines stay grey)
            std::vector<Uint8> wp = orig;
            for (size_t k = 0; k + 3 < wp.size(); k += 4) {
                int lum = (wp[k] * 30 + wp[k + 1] * 59 + wp[k + 2] * 11) / 100, v = 120 + lum * 135 / 255;
                wp[k] = (Uint8)std::min(255, v - 6); wp[k + 1] = (Uint8)std::min(255, v - 2); wp[k + 2] = (Uint8)std::min(255, v + 6);
            }
            whiteTex[i] = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, a.w, a.h);
            if (whiteTex[i]) {
                SDL_UpdateTexture(whiteTex[i], nullptr, wp.data(), a.w * 4);
                SDL_SetTextureBlendMode(whiteTex[i], SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(whiteTex[i], SDL_ScaleModeNearest);
            }
        }
        // a blue copy for the blue hunter: each colour's brightness, in blue (black stays black). (Tinting can't do
        // it: Sammy is yellow, and yellow has no blue in it to keep)
        px = orig;
        for (size_t k = 0; k + 3 < px.size(); k += 4) {
            int lum = (px[k] * 30 + px[k + 1] * 59 + px[k + 2] * 11) / 100;
            px[k] = (Uint8)(lum * 30 / 100); px[k + 1] = (Uint8)(lum * 55 / 100); px[k + 2] = (Uint8)std::min(255, lum * 115 / 100);
        }
        blueTex[i] = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, a.w, a.h);
        if (blueTex[i]) {
            SDL_UpdateTexture(blueTex[i], nullptr, px.data(), a.w * 4);
            SDL_SetTextureBlendMode(blueTex[i], SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(blueTex[i], SDL_ScaleModeNearest);
        }
    }
    screen = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, kLevelW, kLevelH);
    if (!screen) return false;
    SDL_SetTextureScaleMode(screen, SDL_ScaleModeNearest);
    return true;
}

void Look::begin() { frameNo++; SDL_SetRenderTarget(r, screen); SDL_RenderSetScale(r, 1, 1); (SDL_RenderSetClipRect)(r, nullptr); gOx = ox; }
void Look::end() { SDL_SetRenderTarget(r, nullptr); gOx = 0; }
void Look::setWide(int side) {
    SDL_Texture* w = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, kLevelW + 2 * side, kLevelH);
    if (!w) return;                                                  // (stays 640 wide: what moves past the edge isn't seen)
    if (screen) SDL_DestroyTexture(screen);
    screen = w; ox = side; SDL_SetTextureScaleMode(screen, SDL_ScaleModeNearest);
}

void Look::blit(int sheet, int sx, int sy, int w, int h, float dx, float dy, bool flip, Uint8 alpha) {
    if (!tex[sheet]) return;
    SDL_Rect src{sx, sy, w, h};
    SDL_Rect dst{(int)std::lround(dx), (int)std::lround(dy), w, h};
    SDL_SetTextureAlphaMod(tex[sheet], alpha);
    SDL_RenderCopyEx(r, tex[sheet], &src, &dst, 0, nullptr, flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    SDL_SetTextureAlphaMod(tex[sheet], 255);
}

void Look::background(int n) {
    char nm[8]; snprintf(nm, sizeof nm, "bg%d", std::max(1, std::min(kBackgroundCount, n)));
    int i = sheet(nm);
    if (i < 0 || !tex[i]) return;
    for (int y = 0; y < kLevelH; y += th[i]) for (int x = -((ox + tw[i] - 1) / tw[i]) * tw[i]; x < kLevelW + ox; x += tw[i]) { SDL_Rect d{x, y, tw[i], th[i]}; SDL_RenderCopy(r, tex[i], nullptr, &d); }   // (on the Switch: the sides too)
}

// The background breathing and the mist over it (tried out on six backgrounds before it went in): the strength
// follows how bright the background is - the mist shows least on dark ones, where it stands out most.
void Look::bgMotion(int n, float t, float xShift, SDL_Rect clip) {
    char nm[8]; snprintf(nm, sizeof nm, "bg%d", std::max(1, std::min(kBackgroundCount, n)));
    int i = sheet(nm); if (i < 0) return;
    const float lum = bgLum[i], TAU = 6.2831853f;
    const float mistK = std::max(0.16f, std::min(0.55f, 0.10f + 0.62f * lum)), pulse = std::max(0.05f, std::min(0.10f, 0.04f + 0.08f * lum));
    SDL_RenderSetClipRect(r, &clip);
    // breathing: brighter and darker, once in 7 s
    float ps = std::sin(TAU * t / 7);
    if (ps > 0) { SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD); SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(255 * std::min(1.0f, pulse * ps * (0.5f + lum)))); }
    else { SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)(255 * std::min(1.0f, pulse * -ps * 1.5f))); }
    SDL_RenderFillRect(r, &clip);
    // the mist: two layers drifting opposite ways, each row slid a little by a slow wave (drawn in bands of 8 rows)
    struct M { float vx, ph, amp, k; } ms[2] = {{11.0f, 0.0f, 12.0f, 1.0f}, {-7.0f, 1.7f, 15.0f, 0.8f}};
    for (int m = 0; m < 2; m++) {
        SDL_Texture* mt = mistTex[m]; if (!mt) continue;
        SDL_SetTextureAlphaMod(mt, (Uint8)(255 * std::min(1.0f, mistK * ms[m].k)));
        for (int y = clip.y; y < clip.y + clip.h; y += 8) {
            float wave = ms[m].amp * std::sin(TAU * (y / 140.0f) + TAU * t / 7 + ms[m].ph);
            float u = std::fmod(clip.x + xShift + ms[m].vx * t + wave, 512.0f); if (u < 0) u += 512;
            float v = std::fmod(y * 0.9f + 2 * std::sin(TAU * t / 14 + ms[m].ph), 256.0f); if (v < 0) v += 256;
            for (float x = clip.x - u; x < clip.x + clip.w; x += 512) {
                SDL_Rect s{0, (int)v, 512, 7}; SDL_FRect d{x, (float)y, 512, 8}; SDL_RenderCopyF(r, mt, &s, &d);
            }
        }
    }
    SDL_RenderSetClipRect(r, nullptr); SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
}

// Sammy's thin platform: six rows of pixels - black, white, black, two of colour, black - under the walking surface.
// Quagmire 3 floors can slope and curve, so the band follows the floor pixel by pixel.
void Look::floor(const Floor& f) {
    static const SDL_Color red{221, 0, 0, 255};
    const SDL_Color c = red;
    const SDL_Color rows[6] = {{0, 0, 0, 255}, {255, 255, 255, 255}, {0, 0, 0, 255}, c, c, {0, 0, 0, 255}};
    for (int row = 0; row < 6; row++) {
        SDL_SetRenderDrawColor(r, rows[row].r, rows[row].g, rows[row].b, 255);
        for (auto& sg : f.segs) {
            bool flat = std::fabs(sg.tx) >= std::fabs(sg.ty);
            float nx = sg.ty, ny = -sg.tx;                     // the side Sammy stands on; the band goes the other way
            int ox = flat ? 0 : (nx > 0 ? -row : row), oy = flat ? (ny < 0 ? row : -row) : 0;
            SDL_RenderDrawLine(r, (int)std::floor(sg.x1) + ox, (int)std::floor(sg.y1) + oy, (int)std::floor(sg.x2) + ox, (int)std::floor(sg.y2) + oy);
        }
    }
}

// A ladder as Sammy draws it: 18 px wide, two rails (black, white, black) and grey rungs repeating every 4 rows,
// counted up from its bottom floor; each 4th row is a black line right across. The floors are drawn over its ends.
void Look::ladder(const Ladder& d) {
    int x = (int)std::lround(d.x), t = (int)std::lround(d.yTop), b = (int)std::lround(d.yBot);
    if (b <= t) return;
    auto fill = [&](int r8, int g8, int b8, int l, int tt, int w, int h) { SDL_SetRenderDrawColor(r, r8, g8, b8, 255); SDL_Rect q{l, tt, w, h}; SDL_RenderFillRect(r, &q); };
    for (int y = t; y < b; y++) {
        int k = (((y - b) % 4) + 4) % 4;
        if (k == 3) fill(0, 0, 0, x, y, 18, 1);
        else { int c = k == 0 ? 0x44 : k == 1 ? 0x77 : 0xaa; fill(c, c, c, x + 4, y, 10, 1); }
    }
    fill(0, 0, 0, x + 1, t, 1, b - t); fill(255, 255, 255, x + 2, t, 1, b - t); fill(0, 0, 0, x + 3, t, 1, b - t);
    fill(0, 0, 0, x + 14, t, 1, b - t); fill(255, 255, 255, x + 15, t, 1, b - t); fill(0, 0, 0, x + 16, t, 1, b - t);
}

static int tilesSheet(const Look& k, int n) { char nm[8]; snprintf(nm, sizeof nm, "tiles%d", std::max(1, std::min(kTileSets, n))); return k.sheet(nm); }

// A lift: Sammy copies it from the level's platform tile set (CODE 3 $1960): a 31 x 6 bar, or the 62 x 6 wide one.
void Look::lift(const QR& at, bool wide, int tiles, Uint8 a) {
    int s = tilesSheet(*this, tiles); if (s < 0) return;
    piece(s, wide ? mkRect(0, 33, 62, 39) : mkRect(19, 24, 50, 30), at, a);
}

// A floor in Sammy's tiles (CODE 2 $476C): 8 px deep under its top; a 29 px left end, 29 px middle pieces repeated (the
// last one cut short), a 29 px right end. Rocks pass through floors of the first column of tiles; the second column is
// the solid kind. Quagmire 3 floors can slope, so each column of the pattern goes under the floor where it is; on a flat
// floor that is exactly Sammy's picture. Open trapdoors leave a 30 px gap (from 6 px left of the hole).
void Look::floorTiles(const Floor& f, int tiles, const std::vector<std::pair<float, bool>>* traps, Uint8 a, const std::vector<bool>* seen) {
    int sh = tilesSheet(*this, tiles); if (sh < 0 || !tex[sh] || f.pts.size() < 2) return;
    float fl = f.pts[0].x, fr = fl; for (auto& p : f.pts) { fl = std::min(fl, p.x); fr = std::max(fr, p.x); }
    int l = (int)std::lround(fl), rr = (int)std::lround(fr), W = rr - l, sx0 = f.style == 0 ? 29 : 0;
    SDL_SetTextureAlphaMod(tex[sh], a);
    for (int c = 0; c < W; c++) {
        int x = l + c; float y;
        if (!floorYAt(f, x + 0.5f, y) && !floorYAt(f, (float)x, y)) continue;
        bool hole = false;
        if (traps) for (auto& t : *traps) if (t.second && x >= (int)std::lround(t.first) - 6 && x < (int)std::lround(t.first) + 24) hole = true;
        if (hole) continue;
        int sx, sy;
        if (c >= W - 29) { sx = sx0 + (c - (W - 29)); sy = 8; } else if (c < 29) { sx = sx0 + c; sy = 0; } else { sx = sx0 + (c - 29) % 29; sy = 16; }
        bool patch = false;                                       // (Quagmire 3) a trapdoor that shows: its 30 px are worn darker
        if (traps && seen) for (size_t k = 0; k < traps->size() && k < seen->size(); k++)
            if ((*seen)[k] && !(*traps)[k].second && x >= (int)std::lround((*traps)[k].first) - 6 && x < (int)std::lround((*traps)[k].first) + 24) patch = true;
        SDL_Rect s{sx, sy, 1, 8}, d{x, (int)std::floor(y), 1, 8};
        if (patch) SDL_SetTextureColorMod(tex[sh], 184, 184, 184);
        SDL_RenderCopy(r, tex[sh], &s, &d);
        if (patch) SDL_SetTextureColorMod(tex[sh], 255, 255, 255);
    }
    SDL_SetTextureAlphaMod(tex[sh], 255);
    if (traps && seen) for (size_t k = 0; k < traps->size() && k < seen->size(); k++) {   // and two rivets, near its ends
        if (!(*seen)[k] || (*traps)[k].second) continue;
        int tx = (int)std::lround((*traps)[k].first);
        for (int rx : {tx - 1, tx + 18}) { float y; if (!floorYAt(f, rx + 0.5f, y)) continue; int yy = (int)std::floor(y);
            SDL_SetRenderDrawColor(r, 230, 225, 210, a); SDL_RenderDrawPoint(r, rx, yy + 3);
            SDL_SetRenderDrawColor(r, 60, 50, 40, a); SDL_RenderDrawPoint(r, rx + 1, yy + 4); }
    }
}

// A wall (CODE 2 $4A88): 8 px wide, from the platform tile set: a 29 px top, 29 px middle pieces, a 29 px bottom.
// A pillar uses the first set of pieces, a rail the second.
void Look::wall(const Wall& w, int tiles, Uint8 a) {
    int sh = tilesSheet(*this, tiles); if (sh < 0) return;
    int x = (int)std::lround(w.x), t = (int)std::lround(w.top), b = (int)std::lround(w.bot), s0 = w.style ? 58 : 82;
    if (b <= t) return;
    piece(sh, mkRect(s0, 0, s0 + 8, 29), mkRect(x, t, x + 8, t + 29), a);
    piece(sh, mkRect(s0 + 16, 0, s0 + 24, 29), mkRect(x, b - 29, x + 8, b), a);
    int n = (b - 29 - (t + 29)) / 29;
    for (int k = 1; k <= n; k++) piece(sh, mkRect(s0 + 8, 0, s0 + 16, 29), mkRect(x, t + 29 * k, x + 8, t + 29 + 29 * k), a);
    int rest = (b - 29) - (t + 29 + 29 * std::max(0, n));
    if (n >= 0 && rest > 0) piece(sh, mkRect(s0 + 8, 0, s0 + 16, rest), mkRect(x, b - 29 - rest, x + 8, b - 29), a);
    int my = std::max((t + b) / 2, b - 30);                       // (Quagmire 3) a locked wall wears a lock, a target gate a target: low on it, in sight
    if (w.lock == 1) piece(sheet("padlock"), mkRect(0, 0, 9, 12), mkRect(x - 1, my - 6, x + 8, my + 6), a);
    else if (w.lock == 2) piece(sheet("target"), mkRect(0, 0, 14, 14), mkRect(x - 1, my - 5, x + 9, my + 5), a);
    else if (w.lock == 3) {                                       // an enemy gate wears a little skull
        static const char* kSkull[] = {".#######.", "#########", "##..#..##", "##..#..##", "#########", "####.####", ".#######.", "..#.#.#..", "..#####.."};
        for (int yy = 0; yy < 9; yy++) for (int xx = 0; xx < 9; xx++) {
            char c = kSkull[yy][xx]; int px = x - 1 + xx, py = my - 4 + yy;
            if (c == '#') { SDL_SetRenderDrawColor(r, 236, 230, 214, a); SDL_RenderDrawPoint(r, px, py); }
            else { SDL_SetRenderDrawColor(r, 30, 22, 20, a); if (yy >= 2 && yy <= 3 && xx >= 2 && xx <= 6 && xx != 4) SDL_RenderDrawPoint(r, px, py); }
        }
    }
}
// (Quagmire 3) a carousel's hub and spokes, drawn behind its platforms (only drawn: nothing collides with them). ends:
// where each platform's middle is now
void Look::wheel(const Wheel& w, const std::vector<SDL_Point>& ends, Uint8 a) {
    int cx = (int)std::lround(w.x), cy = (int)std::lround(w.y);
    for (const SDL_Point& e : ends) {
        for (int o = -1; o <= 1; o++) {                           // a spoke: dark edges, a lighter middle
            bool steep = std::abs(e.y - cy) > std::abs(e.x - cx);
            int dx = steep ? o : 0, dy = steep ? 0 : o;
            if (o == 0) SDL_SetRenderDrawColor(r, 150, 150, 158, a); else SDL_SetRenderDrawColor(r, 30, 30, 36, a);
            SDL_RenderDrawLine(r, cx + dx, cy + dy, e.x + dx, e.y + dy);
        }
    }
    piece(sheet("hub"), mkRect(0, 0, 13, 13), mkRect(cx - 6, cy - 6, cx + 7, cy + 7), a);
}

// A bar (CODE 2 $4D6E): three lines - black, red, black - with the top of Sammy's arm picture shrunk onto each end.
void Look::bar(const Bar& b, Uint8 a) {
    int l = (int)std::lround(b.l), rr = (int)std::lround(b.r), y = (int)std::lround(b.y);
    const SDL_Color c[3] = {{0, 0, 0, 255}, {221, 8, 6, 255}, {0, 0, 0, 255}};
    for (int k = 0; k < 3; k++) { SDL_SetRenderDrawColor(r, c[k].r, c[k].g, c[k].b, a); SDL_RenderDrawLine(r, l, y + k, rr, y + k); }
    int s = sheet("arm");
    piece(s, mkRect(0, 0, 5, 6), mkRect(l, y, l + 3, y + 3), a);
    piece(s, mkRect(0, 0, 5, 6), mkRect(rr - 2, y, rr + 1, y + 3), a);
}

// A sign (Sammy's info terminal, CODE 2 $437E): a little 8 x 9 terminal, blue, red or green, 44 px above its floor
void Look::sign(const Sign& g, Uint8 a) {
    if (g.isMessage()) return;                                       // (Quagmire 3: message signs aren't seen in the game)
    int t = std::max(1, std::min(3, g.type)), x = (int)std::lround(g.x), y = (int)std::lround(g.y);
    if (g.isReset() && tex[MISC]) SDL_SetTextureColorMod(tex[MISC], 120, 255, 140);   // (Quagmire 3) the item reset button: a sign, but green
    piece(MISC, mkRect(28 + 9 * (t - 1), 55, 36 + 9 * (t - 1), 64), mkRect(x, y - 44, x + 8, y - 35), a);
    if (g.isReset() && tex[MISC]) SDL_SetTextureColorMod(tex[MISC], 255, 255, 255);
}

// The code lock's buttons (CODE 2 $4228): 11 x 12, 14 px apart, 64 px above the floor; each in its colour, grey while
// pressed, all red-barred after a wrong code
void Look::lockButtons(const Lock& k, const Sammy* s, Uint8 a) {
    int sh = sheet("lock"); if (sh < 0 || !k.on) return;
    for (size_t i = 0; i < k.colours.size() && i < 5; i++) {
        int c = std::max(1, std::min(5, k.colours[i]));
        if (s && i < s->lockLook.size()) { int lk = s->lockLook[i]; if (lk == 1) c = 5; else if (lk == 3) c = 6; }
        QR b = lockButton(k, (int)i);
        piece(sh, mkRect(0, (c - 1) * 13, 11, (c - 1) * 13 + 12), b, a);
    }
}

// Sammy's arm, up to catch a bar (CODE 3 $1366): the arm picture, up to 11 px of it, above his head on the side he faces
void Look::arm(const Sammy& s) {
    if (!s.armUp || s.st == 30 || s.r.l > 480) return;
    int len = s.armT >= 20 ? s.armT - 20 : s.armT; len = std::min(11, len); if (len <= 0) return;
    int dl, dr; sammyNarrowing(s, dl, dr); int nl = s.r.l + dl, nr = s.r.r + dr, nt = s.r.t;
    QR d = s.face == 0 ? mkRect(nl + 3, nt - len, nl + 9, nt) : mkRect(nr - 9, nt - len, nr - 3, nt);
    if (s.st == 40 || s.st == 41) { int k = s.face == 0 ? 1 : -1; d.l += k; d.r += k; }
    piece(sheet("arm"), mkRect(0, 0, 5, len), d);
}

float Look::floorTop(const Level& L, float x, float y, float reach) {
    float best = 1e9f;
    for (auto& F : L.floors) for (auto& s : F.segs) {
        float x1 = std::min(s.x1, s.x2), x2 = std::max(s.x1, s.x2);
        if (x < x1 || x > x2 || std::fabs(s.tx) < 0.2f) continue;
        float yy = s.y1 + (x - s.x1) / s.tx * s.ty;
        if (yy >= y - 6 && yy - y <= reach && yy < best) best = yy;
    }
    return best < 1e8f ? best : y;
}

// Teleporter domes hang 52 px above the floor, as Sammy's do (the robot appears below the start dome).
void Look::startDome(const Level& L) {
    QR b = teleporterBox(L, L.start); blit(MISC, 30, 0, 27, 18, b.l, b.t);
}
void Look::exitDome(const Level& L) {
    if (!L.hasExit()) return;
    QR b = teleporterBox(L, L.exit); blit(MISC, 0, 46, 27, 18, b.l, b.t);
}
void Look::pad(const Level& L, const Pad& p) { QR b = teleporterBox(L, p.p); blit(MISC, 0, 46, 27, 18, b.l, b.t); }

// Sammy's item pictures (as he draws dropped and placed items): good potions all look alike, bad ones too
bool Look::itemPicture(int n, int& sh, QR& src) const {
    sh = sheet("tiles1");
    switch (n) {
    case 1: case 6: case 7: case 8: src = mkRect(107, 0, 112, 14); return true;
    case 2: case 9: case 10: case 11: src = mkRect(113, 0, 118, 14); return true;
    case 3: src = mkRect(107, 14, 117, 20); return true;
    case 4: src = mkRect(107, 21, 117, 26); return true;
    case 5: src = mkRect(107, 26, 117, 29); return true;
    case 12: sh = ITEMS; src = mkRect(0, 64, 11, 73); return true;
    case 13: sh = MISC; src = mkRect(38, 32, 45, 45); return true;
    }
    return false;
}
void Look::item(const Item& it, Uint8 a) {
    if (it.type == ITEM_KEY) { QR b = itemBox(it); int cx = (b.l + b.r) / 2; piece(sheet("key"), mkRect(0, 0, 13, 7), mkRect(cx - 6, b.b - 7, cx + 7, b.b), a); return; }   // (Quagmire 3)
    if (it.type == ITEM_SNIPER) { QR b = itemBox(it); int cx = (b.l + b.r) / 2; piece(sheet("sniper"), mkRect(0, 0, 17, 7), mkRect(cx - 8, b.b - 7, cx + 9, b.b), a); return; }
    if (it.type == ITEM_SCOPE) { QR b = itemBox(it); int cx = (b.l + b.r) / 2; piece(sheet("scope"), mkRect(0, 0, 15, 7), mkRect(cx - 7, b.b - 7, cx + 8, b.b), a); return; }
    if (it.type == ITEM_SCROLL) { QR b = itemBox(it); piece(sheet("scroll"), mkRect(0, 0, 7, 13), mkRect(b.l, b.b - 13, b.l + 7, b.b), a); return; }   // (Quagmire 3)
    int n = sammyItemNo(it.type); if (it.type == ITEM_AMMO10) n = 3; if (!n) n = 13;   // (the boost: Sammy's potion bottle, for now; 10 rocks: ammo 5's bottle)
    int sh; QR src; if (!itemPicture(n, sh, src)) return;
    QR b = itemBox(it); piece(sh, src, mkRect(b.l, b.b - (src.b - src.t), b.l + (src.r - src.l), b.b), a);
}
void Look::itemIcon(int type, float x, float y, float w, float h) {
    int n = sammyItemNo(type); if (type == ITEM_AMMO10) n = 3; if (!n) n = 13;
    int sh; QR src; if (!itemPicture(n, sh, src) || sh < 0) return;
    if (type == ITEM_SCROLL) { sh = sheet("scroll"); src = mkRect(0, 0, 7, 13); if (sh < 0) return; }
    if (type == ITEM_KEY) { sh = sheet("key"); src = mkRect(0, 0, 13, 7); if (sh < 0) return; }
    if (type == ITEM_SNIPER) { sh = sheet("sniper"); src = mkRect(0, 0, 17, 7); if (sh < 0) return; }
    if (type == ITEM_SCOPE) { sh = sheet("scope"); src = mkRect(0, 0, 15, 7); if (sh < 0) return; }
    float sw = (float)(src.r - src.l), shh = (float)(src.b - src.t), k = std::floor(std::min(3.0f, std::min(w / sw, h / shh)));
    if (k < 1) k = 1;
    SDL_Rect s{src.l, src.t, (int)sw, (int)shh}; SDL_FRect d{x + (w - sw * k) / 2, y + (h - shh * k) / 2, sw * k, shh * k};
    SDL_RenderCopyF(r, tex[sh], &s, &d);
}

// Sammy's robot frames on sheet 137 (facing right; the game mirrors them for left), as the original draws them.
struct Frame { short x, y, w, h; };
static const Frame F_STAND{187, 49, 17, 44}, F_FRONT{78, 49, 12, 44}, F_JUMP{114, 4, 12, 43};
static const Frame F_ROLL[3] = {{96, 4, 17, 44}, {78, 4, 17, 44}, {60, 4, 17, 44}};
static const Frame F_START[2] = {{35, 4, 11, 44}, {47, 4, 12, 44}};
static const Frame F_TURN[3] = {{0, 4, 11, 44}, {12, 4, 10, 44}, {23, 4, 11, 44}};
static const Frame F_DUCK[6] = {{99, 94, 12, 42}, {111, 94, 12, 39}, {123, 94, 12, 35}, {135, 94, 12, 30}, {147, 94, 12, 26}, {159, 94, 12, 23}};
static const Frame F_THROW[3] = {{205, 49, 17, 44}, {223, 49, 17, 44}, {241, 49, 17, 44}};
// rotor blades (sheet 186), spinning, with their x offset from the robot's left edge
struct Blade { Frame f; short dx; };
static const Blade B_SPIN[9] = {{{0, 32, 15, 7}, -2}, {{0, 24, 21, 7}, -5}, {{0, 16, 25, 7}, -7}, {{0, 8, 29, 7}, -9}, {{0, 0, 33, 7}, -11},
                                {{0, 40, 29, 7}, -9}, {{4, 48, 25, 7}, -7}, {{8, 56, 21, 7}, -5}, {{14, 64, 15, 7}, -2}};

void Look::sammyStanding(float x, float y, Uint8 a) { blit(ROBOT, F_STAND.x, F_STAND.y, F_STAND.w, F_STAND.h, x - F_STAND.w / 2.0f, y - F_STAND.h, false, a); }

void Look::tint(int mode) {                                         // every sheet: the robot, its arm and rotor, the rocks
    static const Uint8 c[5][3] = {{255, 255, 255}, {255, 50, 40}, {255, 255, 255}, {255, 240, 40}, {255, 255, 255}};
    int m = mode < 0 || mode > 4 ? 0 : mode;
    const bool wantOrig = m == 1 || m == 3;                             // red twin, flash: tinted over Sammy's old colours, as before
    if (origOn && !wantOrig) { for (int i = 0; i < kTexMax; i++) if (origTex[i]) std::swap(tex[i], origTex[i]); origOn = false; }
    if (whiteOn && m != 4) { for (int i = 0; i < kTexMax; i++) if (whiteTex[i]) std::swap(tex[i], whiteTex[i]); whiteOn = false; }
    if ((m == 2) != blueOn) {                                           // blue: Sammy's sheets' blue copies, swapped in
        for (int i = 0; i < kTexMax; i++) if (blueTex[i]) std::swap(tex[i], blueTex[i]);
        blueOn = m == 2;
    }
    if (m == 4 && !whiteOn) { for (int i = 0; i < kTexMax; i++) if (whiteTex[i]) std::swap(tex[i], whiteTex[i]); whiteOn = true; }   // white: the pale copies
    if (wantOrig && !origOn) { for (int i = 0; i < kTexMax; i++) if (origTex[i]) std::swap(tex[i], origTex[i]); origOn = true; }
    for (int i = 0; i < kTexMax; i++) if (tex[i]) SDL_SetTextureColorMod(tex[i], c[m][0], c[m][1], c[m][2]);
}
// (Quagmire 3) the key thief: three walking poses (38 x 42 each, facing right, the coat's foot at x 13), his
// shuffle stepping on as he moves; the wide stride in the air; on a ladder he turns to and fro as he climbs. He
// taunts by turning to and fro; struck, he flickers; downed, he sinks and fades. A key he has bobs over his hat.
void Look::thiefStanding(float cx, float bottom, bool right, Uint8 a) {
    int sh = sheet("thief"); if (sh < 0) return;
    blit(sh, 0, 0, 38, 42, right ? cx - 13 : cx - 25, bottom - 42, !right, a);
}
void Look::thief(const Sammy& t) {
    int sh = sheet("thief"); if (sh < 0) return;
    const int cx = (t.r.l + t.r.r) / 2;
    bool right = t.face == 1;
    int pose = 0;
    const bool air = t.st == 7 || t.st == 10 || t.st == 11, ladder = t.st >= 20 && t.st <= 25;
    if (air) pose = 1;
    else if (ladder) right = ((t.r.t / 8) % 2) == 0;
    else if (t.r.l != t.pr.l) pose = (std::abs(cx) / 6) % 3;
    if (t.thiefTaunt) right = ((t.t / 14) % 2) == 0;
    Uint8 a = 255;
    if (t.stunT > 0 || t.thiefInvT > 0) a = ((t.t / 2) % 2) ? 90 : 255;
    float dx = right ? cx - 13.0f : cx - 25.0f;
    if (t.twinZap || t.st == 30) {                                     // downed: he sinks into the floor, fading
        int k = std::min(20, t.thiefDieT); if (k >= 20) return;
        int h = 42 - k * 2; a = (Uint8)(255 - k * 12);
        SDL_Rect src{0, 0, 38, h}; SDL_Rect dst{(int)std::lround(dx), t.r.b - h, 38, h};
        SDL_SetTextureAlphaMod(tex[sh], a);
        SDL_RenderCopyEx(r, tex[sh], &src, &dst, 0, nullptr, right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
        SDL_SetTextureAlphaMod(tex[sh], 255);
        return;
    }
    blit(sh, pose * 38, 0, 38, 42, dx, (float)(t.r.b - 42), !right, a);
    if (t.thiefSnatchT > 0) {                                          // the snatch: a quick white ring
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(25 * t.thiefSnatchT));
        int rad = 8 + (10 - t.thiefSnatchT) * 2; int hy = t.r.b - 34;
        for (int i = 0; i < 24; i++) { double u = i * 6.2832 / 24, v = (i + 1) * 6.2832 / 24;
            SDL_RenderDrawLine(r, cx + (int)(rad * std::cos(u)), hy + (int)(rad * std::sin(u)), cx + (int)(rad * std::cos(v)), hy + (int)(rad * std::sin(v))); }
    }
    if (t.keys > 0) {                                                  // the key he has, over his hat
        int k = sheet("key"); if (k < 0) return;
        float hx = right ? dx + 24 : dx + 38 - 24;
        blit(k, 0, 0, 13, 7, hx - 6, (float)(t.r.b - 42 - 10 - ((t.t / 8) % 2) * 2), false, 255);
    }
}
void Look::sammy(const Sammy& s, Uint8 a) {
    if (s.dead) return;
    for (auto& q : s.puffs) {                                       // (Ninja El) where enemies come in, or go
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        int k = 18 - q.t; float sp = 1 + k / 10.0f; Uint8 al = (Uint8)(a * 0.62f * q.t / 18);
        static const int P[5][2] = {{0, 0}, {-7, 4}, {7, 4}, {-4, -7}, {5, -6}};
        for (auto& o : P) { int rad = 3 + k; SDL_SetRenderDrawColor(r, 220, 220, 228, al);
            SDL_Rect b{(int)(q.x + o[0] * sp) - rad, (int)(q.y + o[1] * sp) - rad, rad * 2, rad * 2}; SDL_RenderFillRect(r, &b); }
    }
    if (s.nPuffT > 0) {                                            // (Quagmire 3) the ninja scroll's puff of smoke, as he changes
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        int k = 18 - s.nPuffT; float sp = 1 + k / 10.0f; Uint8 al = (Uint8)(a * 0.62f * s.nPuffT / 18);
        static const int P[5][2] = {{0, 0}, {-7, 4}, {7, 4}, {-4, -7}, {5, -6}};
        for (auto& q : P) { int rad = 3 + k; SDL_SetRenderDrawColor(r, 220, 220, 228, al);
            SDL_Rect b{(int)(s.nPuffX + q[0] * sp) - rad, (int)(s.nPuffY + q[1] * sp) - rad, rad * 2, rad * 2}; SDL_RenderFillRect(r, &b); }
    }
    if (s.ninjaT > 0) {                                            // (Quagmire 3) the ninja scroll: he is the ninja, in Sammy's colours
        int sh = sheet("ninjap"); if (sh < 0 || !tex[sh]) return;
        if ((s.ninjaT < 90 || s.safeT > 0) && (s.ninjaT / 4 + s.safeT / 4) % 2) a = (Uint8)(a / 2);   // (his last three seconds, or just back: he flickers)
        int cx = (int)std::lround(s.nx), b = (int)std::lround(s.ny);
        SDL_Rect src{s.nFrame * 20, s.face ? 0 : 40, 20, 40}, dst{cx - 10, b - 40, 20, 40};
        SDL_SetTextureAlphaMod(tex[sh], a); SDL_RenderCopy(r, tex[sh], &src, &dst); SDL_SetTextureAlphaMod(tex[sh], 255);
        if (s.ninjaT > kNinjaScrollTicks) return;                  // (Ninja El: no time limit, no bar)
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);        // his time: a bar over his head that empties
        SDL_SetRenderDrawColor(r, 0, 0, 0, (Uint8)(a * 0.7f)); SDL_Rect bk{cx - 11, b - 47, 22, 4}; SDL_RenderFillRect(r, &bk);
        SDL_SetRenderDrawColor(r, 170, 110, 240, a); SDL_Rect bar{cx - 10, b - 46, std::max(1, 20 * s.ninjaT / 900), 2}; SDL_RenderFillRect(r, &bar);
        return;
    }
    if (s.hurtT > 0 && (s.t / 3) % 2) a = (Uint8)(a / 2);         // being hurt: flickers
    // Sammy's picture drawn into his box (stretched if they differ, as CopyMask does)
    // (the original draws left-facing pictures from a mirrored copy of the whole sheet, so it is the same picture flipped)
    QR fr = s.fr;
    int sw = fr.r - fr.l, sh = fr.b - fr.t, dw = s.r.r - s.r.l, dh = s.r.b - s.r.t;
    if (sw > 0 && sh > 0 && dw > 0 && dh > 0 && tex[ROBOT]) {
        SDL_Rect src{fr.l, fr.t, sw, sh}, dst{s.r.l, s.r.t, dw, dh};
        SDL_SetTextureAlphaMod(tex[ROBOT], a);
        if (s.slowT > 0) SDL_SetTextureColorMod(tex[ROBOT], 170, 235, 150);   // (Quagmire 3: a zombie's touch, a sickly green)
    SDL_RenderCopyEx(r, tex[ROBOT], &src, &dst, 0, nullptr, s.face ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL);
    if (s.slowT > 0) SDL_SetTextureColorMod(tex[ROBOT], 255, 255, 255);
        SDL_SetTextureAlphaMod(tex[ROBOT], 255);
    }
    // the rotor (CODE 3 $1136): blades centred over his (narrowed) box, 6 px above his head; the mast as it rises
    int dl, dr; sammyNarrowing(s, dl, dr);
    int nl = s.r.l + dl, nr = s.r.r + dr, nt = s.r.t;
    if (s.rotor) {
        // the picture drawn is the one before the blade counter moved on: indexed by the counter's new value 20..29
        static const short B[10][5] = {{14, 64, 29, 71, 15}, {16, 32, 25, 39, 9}, {0, 32, 15, 39, 15}, {0, 24, 21, 31, 21}, {0, 16, 25, 23, 25},
                                       {0, 8, 29, 15, 29}, {0, 0, 33, 7, 33}, {0, 40, 29, 47, 29}, {4, 48, 29, 55, 25}, {8, 56, 29, 63, 21}};
        int k = std::max(0, std::min(9, s.rsub - 20)); const short* b = B[k];
        int w = b[4], x = nl - (w - (nr - nl)) / 2;
        blit(ITEMS, b[0], b[1], b[2] - b[0], b[3] - b[1], (float)x, (float)(nt - 6), false, a);
    } else if (s.runfold && s.rsub > 0) {                          // unfolding (1..7) or folding away (17..10)
        int h = s.rsub < 10 ? s.rsub - 1 : s.rsub + 1 - 10;        // (drawn before the counter moved on)
        h = std::max(0, std::min(9, h));
        if (h > 0) blit(ITEMS, 16, 32, 9, h, (float)(nl + 1), (float)(nt - h), false, a);
    }
}

// one piece of an enemy sheet drawn into a box (Sammy's CopyMask: stretched if the sizes differ)
void Look::piece(int sh, const QR& src, const QR& dst, Uint8 a) {
    if (sh < 0 || !tex[sh]) return;
    int sw = src.r - src.l, shh = src.b - src.t, dw = dst.r - dst.l, dh = dst.b - dst.t;
    if (sw <= 0 || shh <= 0 || dw <= 0 || dh <= 0) return;
    SDL_Rect s{src.l, src.t, sw, shh}, d{dst.l, dst.t, dw, dh};
    SDL_SetTextureAlphaMod(tex[sh], a);
    SDL_RenderCopy(r, tex[sh], &s, &d);
    SDL_SetTextureAlphaMod(tex[sh], 255);
}
int Look::foeSheet(int type) const { const EnemyInfo* in = enemyInfo(type == 25 ? 16 : type); return in ? sheet(type == 25 ? "pic214" : in->sheet) : -1; }

// what an enemy leaves in the background (posts, nests, pads, wrecks): drawn behind everything that moves
void Look::foeBack(const Foe& f, Uint8 a) {
    int sh = foeSheet(f.type);
    for (auto& st : f.stamps) piece(sh, st.src, st.dst, a);
    if (f.beam) { SDL_SetRenderDrawColor(r, 252, 243, 5, a);   // QuickDraw yellow (ForeColor 69)
                  SDL_Rect b{f.beamR.l, f.beamR.t, f.beamR.r - f.beamR.l, f.beamR.b - f.beamR.t}; SDL_RenderFillRect(r, &b); }
}
void Look::foe(const Foe& f, Uint8 a) {
    int sh = foeSheet(f.type);
    if (f.visible()) piece(sh, f.f, f.r, (Uint8)(a * f.alpha / 255));
    if (f.yOn) piece(sh, f.yf, f.yr, a);
    if (f.xOn) piece(sh, f.xf, f.xr, a);
}
// an enemy in the editor: exactly as it looks on its first tick in the game
void Look::enemy(const Enemy& e, const std::vector<Plat>& plats, Uint8 a) {
    if (e.type == kThiefType) { QR b = placedBox(e); thiefStanding(b.l + 6.0f, (float)b.b, enemyFacesRight(e), a); return; }   // (Quagmire 3) the key thief
    if (robotType(e.type)) {                                         // the red twin / blue hunter / white twin: Sammy standing, in colour
        QR b = placedBox(e); tint(e.type == kTwinType ? 1 : e.type == kGhostType ? 4 : 2);
        blit(ROBOT, F_STAND.x, F_STAND.y, F_STAND.w, F_STAND.h, b.l + 6 - F_STAND.w / 2.0f, (float)b.b - F_STAND.h, !enemyFacesRight(e), a);
        tint(0); return;
    }
    Foe f = makeFoe(e, 2, plats);
    FoeWorld w; int hp = 131, gas = 0, lives = 3, ammo = 10; long score = 0;
    std::vector<RockView> none; std::vector<Foe> one;
    w.sam = mkRect(-500, -500, -483, -456); w.health = &hp; w.score = &score; w.gas = &gas; w.lives = &lives; w.ammo = &ammo;
    w.sState = 1; w.plats = &plats; w.rocks = &none; w.foes = &one; w.rng = 1;
    stepFoe(f, w);
    foeBack(f, a);
    bool onScreen = f.r.b > 0 && f.r.r > 0 && f.r.l < kLevelW && f.r.t < kLevelH;
    if (f.visible() && f.f.r > f.f.l && f.r.r > f.r.l && onScreen) { foe(f, a); return; }
    const EnemyInfo* in = enemyInfo(e.type); if (!in) return;   // not showing yet on its first tick: show its picture faintly
    QR box = placedBox(e);
    if (e.type == 24) box = mkRect((int)e.x, (int)e.y, (int)e.x + 40, (int)e.y + 8);
    if (e.type == 4 || e.type == 11 || e.type == 13) return;     // their posts / base / pad are already drawn
    piece(foeSheet(e.type), mkRect(in->fx, in->fy, in->fx + in->fw, in->fy + in->fh), mkRect(box.l, box.t, box.l + in->fw, box.t + in->fh), (e.type == 21 || e.type == 24) ? a : (Uint8)(a / 2));
}
// items dropped by enemies (Sammy's item pictures are in the platform tile set)
void Look::drops(const Sammy& s) {
    for (auto& d : s.drops) {
        if (!d.on) continue;
        if (d.type == kDropKey) { QR b = dropBox(d.type, d.x, d.y); piece(sheet("key"), mkRect(0, 0, 13, 7), b); continue; }   // (a key a thief dropped)
        QR src; int ps;
        if (!itemPicture(d.type, ps, src)) itemPicture(13, ps, src);
        QR b = dropBox(d.type, d.x, d.y);                              // Sammy places it by its left edge, on the floor
        int w = src.r - src.l, h = src.b - src.t, x = b.l, y = b.b - h;
        piece(ps, src, mkRect(x, y, x + w, y + h));
    }
}
void Look::enemyIcon(int type, float x, float y, float w, float h) {
    const EnemyInfo* in = enemyInfo(type); if (!in) return;
    if (type == kThiefType) { int sh = sheet("thief"); if (sh < 0) return;
        float k = std::min(w / 38, h / 42); k = k >= 1 ? std::floor(std::min(k, 3.0f)) : k;
        SDL_Rect src{0, 0, 38, 42}; SDL_FRect dst{x + (w - 38 * k) / 2, y + (h - 42 * k) / 2, 38 * k, 42 * k}; SDL_RenderCopyF(r, tex[sh], &src, &dst); return; }
    if (robotType(type)) { tint(type == kTwinType ? 1 : type == kGhostType ? 4 : 2); type = -1; }   // (drawn as below, in colour)
    int sh = sheet(in->sheet); if (sh < 0) return;
    float k = std::min(w / in->fw, h / in->fh); k = k >= 1 ? std::floor(std::min(k, 3.0f)) : k;
    SDL_Rect src{in->fx, in->fy, in->fw, in->fh};
    SDL_FRect dst{x + (w - in->fw * k) / 2, y + (h - in->fh * k) / 2, in->fw * k, in->fh * k};
    SDL_RenderCopyF(r, tex[sh], &src, &dst);
    if (type == -1) tint(0);
}
void Look::laser(const float* xs, const float* ys, int n, bool solid) {   // (Quagmire 3) the sniper's laser, or the scope's dotted path
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);              // (drawn with the macros above: on the wide screen, ox along too)
    const Uint32 t = frameNo * 1000u / 60u;                          // (milliseconds, from the frames drawn: steady, 60 a second)
    if (solid) {                                                     // a steady line, with bright pulses running out along it
        for (int k = 1; k < n; k++) {
            SDL_SetRenderDrawColor(r, 255, 40, 30, 60); SDL_RenderDrawLine(r, (int)xs[k - 1], (int)ys[k - 1] + 1, (int)xs[k], (int)ys[k] + 1);
            SDL_SetRenderDrawColor(r, 255, 40, 30, 170); SDL_RenderDrawLine(r, (int)xs[k - 1], (int)ys[k - 1], (int)xs[k], (int)ys[k]);
        }
        const int gap = 9, ph = (int)(t / 40 % gap);                 // (one step of the path every 40 ms: a pulse each 9 steps)
        for (int k = ph; k < n; k += gap) { SDL_SetRenderDrawColor(r, 255, 150, 120, 235); SDL_Rect d{(int)xs[k] - 1, (int)ys[k] - 1, 3, 3}; SDL_RenderFillRect(r, &d); }
        if (n > 0) { const int p = 3 + (int)(t / 120 % 2); SDL_SetRenderDrawColor(r, 255, 90, 70, 230); SDL_Rect d{(int)xs[n - 1] - p / 2, (int)ys[n - 1] - p / 2, p, p}; SDL_RenderFillRect(r, &d); }   // (its dot, glinting)
    } else {                                                         // dots that march from his hand to the path's end, again and again
        const int gap = 3; const float ph = (float)(t % 240) / 240.0f * gap;
        for (float f = ph; f < n - 1; f += gap) {
            int k = (int)f; float u = f - k;
            float x = xs[k] + (xs[k + 1] - xs[k]) * u, y = ys[k] + (ys[k + 1] - ys[k]) * u;
            Uint8 al = (Uint8)(120 + 115 * std::min(1.0f, f / 6.0f));     // (they come up out of his hand)
            SDL_SetRenderDrawColor(r, 255, 40, 30, al); SDL_Rect d{(int)std::lround(x) - 1, (int)std::lround(y) - 1, 2, 2}; SDL_RenderFillRect(r, &d);
        }
    }
}
void Look::barrel(float x, float y, float dx, float dy, float len) {   // (Quagmire 3) the sniper's long barrel, from his hand the way he aims
    float m = std::sqrt(dx * dx + dy * dy); if (m < 0.01f) return; dx /= m; dy /= m;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    auto stamp = [&](float a, float off, int sz, Uint8 cr, Uint8 cg, Uint8 cb) {   // (a little square along it, off to one side)
        SDL_SetRenderDrawColor(r, cr, cg, cb, 255);
        SDL_Rect d{(int)std::floor(x + dx * a - dy * off - sz / 2.0f + 0.5f), (int)std::floor(y + dy * a + dx * off - sz / 2.0f + 0.5f), sz, sz}; SDL_RenderFillRect(r, &d); };
    for (float a = -1.0f; a <= len; a += 0.5f) stamp(a, 0.0f, 2, 44, 46, 54);              // (dark gun-metal, two pixels thick)
    const float up = dx >= 0 ? -0.5f : 0.5f;                                              // (lit along its upper side)
    for (float a = 0.5f; a <= len - 2.0f; a += 0.5f) stamp(a, up, 1, 150, 156, 170);
    stamp(len, 0.0f, 2, 18, 18, 22);                                                      // (its muzzle)
}
void Look::rocks(const Sammy& s) {                               // a rock, or the pieces of one breaking up (CODE 3 $1EF2)
    for (auto& sh : s.shots) { if (!sh.on) continue; QR f = sh.fr.r > sh.fr.l ? sh.fr : mkRect(0, 0, 4, 4); piece(MISC, f, sh.r); }
    for (auto& g : s.ghostRocks) piece(MISC, mkRect(0, 0, 4, 4), g.r);   // (off the side of Sammy's screen: seen on the wide one)
}

// Sammy's status bar at y 396: health (red, x 75-139), gas (green from x 153, 1 px per 10 gas), lives, rocks (10 dots).
// The level box's outer line is the colour Sammy gives each set of levels (CODE 4 $2D9C, A5-$6BE): QuickDraw's red,
// but yellow on backgrounds 3 and 5 and green on 4. Quagmire 3's own backgrounds get red, unless red would not show up
// on the picture behind the box; then whichever of yellow and green stands out more.
SDL_Color Look::levelBoxColour(int n) {
    const SDL_Color red{221, 8, 6, 255}, yellow{252, 243, 5, 255}, green{0, 128, 17, 255};
    if (n == 3 || n == 5) return yellow;
    if (n == 4) return green;
    if (n <= 10 || n - 11 >= kQ3BackgroundCount) return red;
    const Q3Background& b = kQ3Backgrounds[n - 11];
    long sr = 0, sg = 0, sb = 0, cnt = 0;
    for (int y = 0; y < std::min(b.h, 26); y++) for (int x = 0; x < std::min(b.w, 220); x++) {
        const unsigned char* p = b.rgb + ((size_t)y * b.w + x) * 3; sr += p[0]; sg += p[1]; sb += p[2]; cnt++; }
    if (!cnt) return red;
    auto dist = [&](SDL_Color c) { double dr = sr / (double)cnt - c.r, dg = sg / (double)cnt - c.g, db = sb / (double)cnt - c.b; return dr * dr + dg * dg + db * db; };
    if (dist(red) > 110.0 * 110.0) return red;
    return dist(yellow) >= dist(green) ? yellow : green;
}

void Look::hud(const Sammy* s) {
    blit(HUD, 0, 0, 640, 52, 0, 396);
    { SDL_Rect box{75, 409, 65, 15}; SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderFillRect(r, &box); }
    int hpw = s ? std::max(0, s->health) * 65 / kHealthMax : 65;
    if (hpw > 0) { SDL_Rect hp{75, 409, hpw, 15}; SDL_SetRenderDrawColor(r, 255, 0, 0, 255); SDL_RenderFillRect(r, &hp); }
    int gas = s ? s->gas : 0;
    { SDL_Rect box{153, 409, 66, 15}; SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderFillRect(r, &box); }   // empty gas box is black
    if (gas > 0) { SDL_Rect g{153, 409, std::min(66, gas / 10), 15}; SDL_SetRenderDrawColor(r, 0, 255, 0, 255); SDL_RenderFillRect(r, &g); }
    for (int i = 0; i < (s ? std::min(3, s->lives) : 3); i++) blit(MISC, 4, 0, 25, 32, 240.0f + 30 * i, 406);
    int ammo = s ? s->ammo : kAmmoStart;
    for (int i = 0; i < std::min(10, ammo); i++) blit(MISC, 0, 0, 4, 4, 379.0f + 12 * (i % 5), 414.0f + 10 * (i / 5));   // (Quagmire 3 carries at most 10)
    if (s && s->sniper) piece(sheet("sniper"), mkRect(0, 0, 17, 7), mkRect(358, 411, 375, 418));    // (Quagmire 3: the sniper rifle,
    if (s && s->scope) piece(sheet("scope"), mkRect(0, 0, 15, 7), mkRect(359, 423, 374, 430));       //  the scope, on the status bar)
    if (s && s->keys > 0) { int k = sheet("key"); for (int i = 0; i < std::min(3, s->keys); i++) piece(k, mkRect(0, 0, 13, 7), mkRect(343, 411 + 9 * i, 356, 418 + 9 * i)); }   // (Quagmire 3: his keys)
}
