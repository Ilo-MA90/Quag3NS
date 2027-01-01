// (Quagmire 3, the Switch) the title screen, gently alive: the picture in layers (title_anim.inc, made by
// tools/make_title_anim.py from the title art), put together each frame on the graphics chip - nothing here works
// pixel by pixel on the processor, so it costs the Switch next to nothing:
//   the clouds drift slowly; the small stars twinkle, a few faint ones drift across; the bright cross-stars shimmer
//   and flare; the planet's bands turn behind its ring; a soft glint crosses QUAGMIRE and fades by its E; the
//   horizon breathes; mist creeps along it; now and then one faint ripple spreads from the figure; Press Start
//   pulses, slow and deep.
#pragma once
#include <SDL.h>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#ifdef NINJA_EL
#include "ninja_title.inc"            // (Ninja El's title: the same moving parts, where its picture has them)
#else
#include "title_anim.inc"
#endif
// where the moving parts are (a title's layers can say otherwise)
#ifndef TITLE_MIST_Y
#define TITLE_MIST_Y 278
#endif
#ifndef TITLE_GLINT_X0
#define TITLE_GLINT_X0 150
#define TITLE_GLINT_X1 640
#endif
#ifndef TITLE_RIPPLE_X
#define TITLE_RIPPLE_X 851
#define TITLE_RIPPLE_Y 381
#define TITLE_RIPPLE_CLIP 378
#endif
#ifndef TITLE_DRIFT_MAXY
#define TITLE_DRIFT_MAXY 300
#endif
#include "qoi.h"

#ifdef TITLE_HI
static constexpr int kTitleK = 2;     // (Quagmire 3) the picture is put together at twice its size, for a TV's 1920 x 1080: its
static bool titleHiLayer(const char* n) { return !std::strcmp(n, "base") || !std::strcmp(n, "objects") || !std::strcmp(n, "press") || !std::strcmp(n, "ringfront"); }
#else                                 //  detailed layers are stored enlarged and sharpened; the soft ones (clouds, mist...) as they were
static constexpr int kTitleK = 1;
static bool titleHiLayer(const char*) { return false; }
#endif
namespace titleanim {
using ::qoiDecode;

struct Layer { SDL_Texture* t = nullptr; int x = 0, y = 0, w = 0, h = 0; };

class Title {
public:
    bool ok = false;
    // make the textures (again after the renderer changes)
    void init(SDL_Renderer* r) {
        free(); ren = r; ok = true;
        for (int i = 0; i < kTitleLayerCount; i++) {
            const TitleLayer& L = kTitleLayers[i]; int w, h; std::vector<Uint8> px;
#ifdef TITLE_B64
            std::vector<unsigned char> raw = fromBase64(L.qoi);      // (Quagmire 3's layers are kept as base64 text)
            if (raw.empty() || !qoiDecode(raw.data(), (unsigned)raw.size(), w, h, px)) { ok = false; continue; }
#else
            if (!qoiDecode(L.qoi, L.len, w, h, px)) { ok = false; continue; }
#endif
            SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);   // (bytes R,G,B,A)
            if (!t) { ok = false; continue; }
            SDL_UpdateTexture(t, nullptr, px.data(), w * 4);
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
            const int k = titleHiLayer(L.name) ? kTitleK : 1;          // (an enlarged layer still covers its place in the 960 x 540 picture)
            layers.push_back({t, L.x, L.y, w / k, h / k}); names.push_back(L.name);
        }
        // the glint: a soft band of light, 48 px across (it is turned to lean as it crosses)
        { std::vector<Uint8> g(48 * 4 * 4); for (int y = 0; y < 4; y++) for (int x = 0; x < 48; x++) {
              float v = std::exp(-((x - 23.5f) * (x - 23.5f)) / (2 * 9.0f * 9.0f)); Uint8* q = &g[(y * 48 + x) * 4]; q[0] = q[1] = q[2] = (Uint8)(255 * v); q[3] = 255; }
          glintBand = SDL_CreateTexture(r, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, 48, 4);
          if (glintBand) { SDL_UpdateTexture(glintBand, nullptr, g.data(), 48 * 4); SDL_SetTextureBlendMode(glintBand, SDL_BLENDMODE_ADD); } }
        canvas = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 960 * kTitleK, 540 * kTitleK);
        const Layer* lm = get("logomask"); if (lm) glintT = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, lm->w, lm->h);
        planetT = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 95, 95);
        if (planetT) SDL_SetTextureBlendMode(planetT, SDL_BLENDMODE_BLEND);
        if (glintT) SDL_SetTextureBlendMode(glintT, SDL_BLENDMODE_ADD);
        if (!canvas || !get("base")) ok = false;
        // the drifting stars and the twinkle of each small star: fixed, from a seed
        Uint32 sd = 12345u; auto rnd = [&]() { sd = sd * 1664525u + 1013904223u; return (sd >> 8) / 16777216.0f; };
        drift.clear(); for (int i = 0; i < 34; i++) drift.push_back({rnd() * 960, 5 + rnd() * 280, 1.5f + rnd() * 4, (rnd() - 0.5f) * 0.5f, rnd() * 20, 0.35f + rnd() * 0.5f, rnd() < 0.33f});
        dotPh.clear(); dotPe.clear(); for (int i = 0; i < kTitleDotCount; i++) { dotPh.push_back(rnd()); dotPe.push_back(0.8f + rnd() * 1.4f); }
        starPh.clear(); starPe.clear(); for (int i = 0; i < kTitleStarCount; i++) { starPh.push_back(rnd()); starPe.push_back(2.5f + rnd() * 2.5f); }
        nextRipple = 9 + rnd() * 8; rippleAt = -100;
    }
    void free() {
        for (auto& l : layers) if (l.t) SDL_DestroyTexture(l.t);
        layers.clear(); names.clear();
        for (SDL_Texture** t : {&canvas, &glintT, &planetT, &glintBand}) if (*t) { SDL_DestroyTexture(*t); *t = nullptr; }
        ok = false;
    }
    // draw the title at time s (seconds since it was shown) into dst on the current target
    void draw(float s, const SDL_FRect& dst) {
        if (!ok) return;
        SDL_Texture* prev = SDL_GetRenderTarget(ren);
        SDL_SetRenderTarget(ren, canvas); SDL_RenderSetScale(ren, (float)kTitleK, (float)kTitleK); SDL_RenderSetClipRect(ren, nullptr);
        const float TAU = 6.2831853f;
        blit("base", 0, 0, 255, SDL_BLENDMODE_NONE);
        // the clouds: drifting slowly about where they are painted (up to ~20 px), never showing an edge
        { float dx = 14 * std::sin(TAU * s / 20) + 5 * std::sin(TAU * s / 8.6f), dy = 3 * std::cos(TAU * s / 20) + 1.5f * std::sin(TAU * s / 11);
          blit("nebula", dx, dy, 255, SDL_BLENDMODE_BLEND); }
        blit("stars", 0, 0, 255, SDL_BLENDMODE_ADD);
        // the small stars twinkle: brighter and back, each at its own pace (in 6 steps, so 6 batches of points)
        {
            std::vector<SDL_FPoint> b[6];
            for (int i = 0; i < kTitleDotCount; i++) {
                float k = 0.5f + 0.5f * std::sin(TAU * (s / dotPe[i] + dotPh[i])); int q = (int)(k * 5.99f);
                b[q].push_back({(float)kTitleDots[i][0] + 0.5f, (float)kTitleDots[i][1] + 0.5f});
            }
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_ADD);
            for (int q = 1; q < 6; q++) if (!b[q].empty()) { SDL_SetRenderDrawColor(ren, 255, 255, 255, (Uint8)(q * 26)); SDL_RenderDrawPointsF(ren, b[q].data(), (int)b[q].size()); }
        }
        // a few faint stars drift slowly across, fading in and out
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        for (auto& d : drift) {
            float age = std::fmod(s + d.life0, 20.0f), a = std::pow(std::sin(3.14159265f * age / 20), 2.0f) * d.br;
            float x = d.x - d.v * (age - 10), y = d.y + d.v * d.ang * (age - 10);
            float fade = std::min(1.0f, std::max(0.0f, (TITLE_DRIFT_MAXY - y) / 25));
            if (x < 1 || x > 958 || y < 1) continue;
            SDL_SetRenderDrawColor(ren, 242, 247, 255, (Uint8)(255 * std::min(1.0f, a * 1.6f) * fade));
            SDL_FRect p{x - (d.big ? 1.0f : 0.5f), y - (d.big ? 1.0f : 0.5f), d.big ? 2.0f : 1.0f, d.big ? 2.0f : 1.0f}; SDL_RenderFillRectF(ren, &p);
        }
        // the bright cross-stars: always shimmering a little, flaring now and then
        if (const Layer* fl = get("flares")) for (int i = 0; i < kTitleStarCount; i++) {
            float k = 0.5f + 0.5f * std::sin(TAU * (s / starPe[i] + starPh[i]));
            k = 0.25f + 0.75f * std::pow(std::max(0.0f, (k - 0.3f) / 0.7f), 1.5f);
            const short* bx = kTitleStars[i]; if (bx[3] > fl->h) continue;
            SDL_Rect sr{bx[0], bx[1], bx[2] - bx[0], bx[3] - bx[1]}; SDL_FRect dr{(float)bx[0], (float)bx[1], (float)sr.w, (float)sr.h};
            SDL_SetTextureBlendMode(fl->t, SDL_BLENDMODE_ADD); SDL_SetTextureAlphaMod(fl->t, (Uint8)(255 * k)); SDL_RenderCopyF(ren, fl->t, &sr, &dr);
        }
        blit("objects", 0, 0, 255, SDL_BLENDMODE_BLEND);                // the logo, title, moon, planet, figure (they stay)
        // the planet's bands turn: a row at a time across its disc, lit as the planet is, under the front of its ring
        if (const Layer* bd = get("bands")) if (planetT) {
            SDL_SetRenderTarget(ren, planetT); SDL_RenderSetScale(ren, 1, 1); SDL_SetRenderDrawColor(ren, 0, 0, 0, 0); SDL_RenderClear(ren);
            const float cx = 47.5f, cy = 47.5f, r = 46.5f; float off = std::fmod(s * 6, 1920.0f);
            SDL_SetTextureBlendMode(bd->t, SDL_BLENDMODE_NONE); SDL_SetTextureAlphaMod(bd->t, 255);
            for (int y = 0; y < 95; y++) {
                float dy = (y + 0.5f - cy) / r; if (std::fabs(dy) >= 1) continue;
                float hw = r * std::sqrt(1 - dy * dy); int v = (int)((dy + 1) / 2 * 105);
                SDL_Rect sr{(int)off, v, 480, 1};                         // (a quarter of the strip's 1920 is the side we see)
                if (sr.x + sr.w > 1920) sr.x = 1920 - sr.w;
                SDL_FRect dr{cx - hw, (float)y, 2 * hw, 1}; SDL_RenderCopyF(ren, bd->t, &sr, &dr);
            }
            if (const Layer* ps = get("planetshade")) { SDL_SetTextureBlendMode(ps->t, SDL_BLENDMODE_MOD); SDL_RenderCopy(ren, ps->t, nullptr, nullptr); }
            SDL_SetRenderTarget(ren, canvas); SDL_RenderSetScale(ren, (float)kTitleK, (float)kTitleK);
            SDL_SetTextureAlphaMod(planetT, 140); SDL_FRect pd{869 - 47.0f, 61 - 47.0f, 95, 95}; SDL_RenderCopyF(ren, planetT, nullptr, &pd);
            blit("ringfront", 0, 0, 255, SDL_BLENDMODE_BLEND);
        }
        // the glint across QUAGMIRE: every 5 s, soft, gone by its E
        if (const Layer* lm = get("logomask")) if (glintT && glintBand) {
            float g = std::fmod(s, 5.0f) / 1.6f;
            if (g < 1) {
                float fade = std::sin(1.5707963f * std::min(g / 0.25f, 1.0f)) * std::pow(1 - g, 1.3f);
                SDL_SetRenderTarget(ren, glintT); SDL_RenderSetScale(ren, 1, 1); SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren);
                float bx = TITLE_GLINT_X0 + g * (TITLE_GLINT_X1 - TITLE_GLINT_X0) - lm->x;
                SDL_FRect br{bx - 24, -120, 48, (float)lm->h + 240}; SDL_RenderCopyExF(ren, glintBand, nullptr, &br, 31.0, nullptr, SDL_FLIP_NONE);
                SDL_SetTextureBlendMode(lm->t, SDL_BLENDMODE_MOD); SDL_RenderCopy(ren, lm->t, nullptr, nullptr);
                SDL_SetRenderTarget(ren, canvas); SDL_RenderSetScale(ren, (float)kTitleK, (float)kTitleK);
                SDL_SetTextureAlphaMod(glintT, (Uint8)(255 * 0.30f * fade)); SDL_FRect gd{(float)lm->x, (float)lm->y, (float)lm->w, (float)lm->h}; SDL_RenderCopyF(ren, glintT, nullptr, &gd);
            }
        }
        // the horizon breathes
        blit("glow", 0, 0, (Uint8)(255 * (0.22f + 0.22f * std::sin(TAU * s / 5))), SDL_BLENDMODE_ADD);
        // (Ninja El) the moon's glow swells and fades; the castle's windows flicker
        blit("moonglow", 0, 0, (Uint8)(255 * (0.55f + 0.45f * std::sin(TAU * s / 7))), SDL_BLENDMODE_ADD);
        blit("lights", 0, 0, (Uint8)(255 * 0.35f * (0.75f + 0.15f * std::sin(TAU * s / 0.9f) + 0.1f * std::sin(TAU * s / 0.37f + 1.3f))), SDL_BLENDMODE_ADD);
        // mist creeping along it
        if (const Layer* m = get("mist")) {
            float mo = std::fmod(s * 12, 1920.0f);
            SDL_SetTextureBlendMode(m->t, SDL_BLENDMODE_BLEND); SDL_SetTextureAlphaMod(m->t, (Uint8)(255 * 0.24f));
            for (float x0 : {-mo, 1920 - mo}) { SDL_FRect d{x0, (float)TITLE_MIST_Y, 1920, 96}; SDL_RenderCopyF(ren, m->t, nullptr, &d); }
        }
        // now and then, one faint ripple from the figure
        if (s > nextRipple) { rippleAt = nextRipple; nextRipple += 15 + std::fmod(rippleAt * 7.31f, 10.0f); }
        if (const Layer* rp = get("ripple")) { float q = (s - rippleAt) / 4.0f;
            if (q >= 0 && q < 1) {
                float rx = 30 + q * 90, ry = rx * 0.16f, a = (1 - q) * std::sin(1.5707963f * std::min(q / 0.15f, 1.0f)) * 0.07f;
                SDL_Rect clip{0, TITLE_RIPPLE_CLIP, 960, 540 - TITLE_RIPPLE_CLIP}; SDL_RenderSetClipRect(ren, &clip);
                SDL_SetTextureBlendMode(rp->t, SDL_BLENDMODE_ADD); SDL_SetTextureAlphaMod(rp->t, (Uint8)(255 * std::min(1.0f, a)));
                SDL_FRect d{TITLE_RIPPLE_X - rx * 1.03f, TITLE_RIPPLE_Y - ry * 1.10f, rx * 2.06f, ry * 2.2f}; SDL_RenderCopyF(ren, rp->t, nullptr, &d);
                SDL_RenderSetClipRect(ren, nullptr); } }
        // Press Start: a slow, deep pulse
        { float k = 0.5f + 0.5f * std::cos(TAU * s / 3.33f); float p = 0.28f + 0.72f * std::pow(k, 1.6f);
          blit("press", 0, 0, (Uint8)(255 * (1 - p)), SDL_BLENDMODE_BLEND); }
        SDL_SetRenderTarget(ren, prev); SDL_RenderSetScale(ren, 1, 1);
        SDL_SetTextureBlendMode(canvas, SDL_BLENDMODE_NONE); SDL_SetTextureScaleMode(canvas, SDL_ScaleModeLinear);
        SDL_RenderCopyF(ren, canvas, nullptr, &dst);
    }
private:
    static std::vector<unsigned char> fromBase64(const char* t) {
        static const std::string al = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        int map[256]; for (int& m : map) m = -1; for (int i = 0; i < 64; i++) map[(unsigned char)al[i]] = i;
        std::vector<unsigned char> out; out.reserve(std::strlen(t) * 3 / 4);
        unsigned acc = 0; int bits = 0;
        for (const char* p = t; *p; p++) { int v = map[(unsigned char)*p]; if (v < 0) continue;
            acc = (acc << 6) | (unsigned)v; bits += 6; if (bits >= 8) { bits -= 8; out.push_back((unsigned char)((acc >> bits) & 0xFF)); } }
        return out;
    }
    struct Drift { float x, y, v, ang, life0, br; bool big; };
    SDL_Renderer* ren = nullptr;
    std::vector<Layer> layers; std::vector<std::string> names;
    SDL_Texture *canvas = nullptr, *glintT = nullptr, *planetT = nullptr, *glintBand = nullptr;
    std::vector<Drift> drift; std::vector<float> dotPh, dotPe, starPh, starPe;
    float nextRipple = 12, rippleAt = -100;
    const Layer* get(const char* n) const { for (size_t i = 0; i < names.size(); i++) if (names[i] == n) return &layers[i]; return nullptr; }
    void blit(const char* n, float dx, float dy, Uint8 a, SDL_BlendMode m) {
        const Layer* l = get(n); if (!l) return;
        SDL_SetTextureBlendMode(l->t, m); SDL_SetTextureAlphaMod(l->t, a);
        SDL_FRect d{l->x + dx, l->y + dy, (float)l->w, (float)l->h}; SDL_RenderCopyF(ren, l->t, nullptr, &d);
    }
};

}  // namespace titleanim
