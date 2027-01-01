// Quagmire 3 - drawing the game with Sammy's own art, at Sammy's own 640 x 480 resolution.
// The picture is drawn into a 640 x 480 texture and then scaled up with sharp pixels.
#pragma once
#include <SDL.h>
#include "world.h"

struct Look {
    enum Sheet { ROBOT, ITEMS, MISC, PAD, HUD };          // the first five sheets; the rest are found by name
    SDL_Renderer* r = nullptr;
    static constexpr int kTexMax = 160;                  // Sammy's sheets, then Quagmire 3's backgrounds
    SDL_Texture* tex[kTexMax] = {};
    SDL_Texture* blueTex[kTexMax] = {};                  // (Quagmire 3) Sammy's sheets recoloured blue, for the blue hunter
    SDL_Texture* whiteTex[kTexMax] = {};
    SDL_Texture* charTex[3][kTexMax] = {};               // (Quagmire 3) the robot, arm and lives icon for each character: 0 Sammy
                                                         // 2026 (ours), 1 Sammy as he was, 2 Hum-Bot (the first Quagmire's)
    int character = 0; void setCharacter(int c);
    void laser(const float* xs, const float* ys, int n, bool solid);
    void barrel(float x, float y, float dx, float dy, float len);  // (Quagmire 3) the sniper's barrel, out from his hand
    Uint32 frameNo = 0;                                  // frames drawn (begin() counts them): the laser's movement   // (Quagmire 3) the sniper's laser (solid) or the scope's dotted path
    SDL_Texture* origTex[kTexMax] = {};                  // (Quagmire 3) Sammy's sheets in his old colours (his are re-coloured), for the red twin
    bool origOn = false;                 // (Quagmire 3) and pale white, for the white twin
    bool blueOn = false; bool whiteOn = false;           // (the copies are swapped in while it's drawn)
    int tw[kTexMax] = {}, th[kTexMax] = {};
    static const char* backgroundName(int n);                // "" for Sammy's own (1-10)
    int sheet(const char* name) const;                     // index of a sheet by name, or -1
    SDL_Texture* screen = nullptr;              // the 640 x 480 picture (on the Switch: wider, the level ox in from its left)
    int ox = 0;                                 // (Switch) where the level starts in that wider picture
    void setWide(int side);                     // (Switch) draw the level with `side` px more on each side, so what
                                                // moves past the level's edge is still seen on a 16:9 screen
    SDL_Rect levelSrc() const { return SDL_Rect{ox, 0, kLevelW, kLevelH}; }   // the level's own 640 x 480 in it
    bool init(SDL_Renderer* ren);
    void begin();                               // draw into the 640 x 480 picture
    void end();                                 // back to the window
    void background(int n);
    // (Quagmire 3, the Switch) the background, gently alive: it breathes in brightness and faint mist drifts and waves
    // over it - only the background; everything in front is drawn after, still. t in seconds; xShift: where this part
    // of the background sits in the wider picture (so the mist lines up across it); clip: the part to draw over
    void bgMotion(int n, float t, float xShift, SDL_Rect clip);
    float bgLum[kTexMax] = {};                           // each background's brightness (0-1), which sets the mist's strength
    SDL_Texture* mistTex[2] = {};
    void floor(const Floor& f);                                   // the editor's plain band (any slope)
    void floorTiles(const Floor& f, int tiles, const std::vector<std::pair<float, bool>>* traps = nullptr, Uint8 a = 255, const std::vector<bool>* seen = nullptr);   // Sammy's tiles (seen: trapdoors that show)
    void wall(const Wall& w, int tiles, Uint8 a = 255);
    void bar(const Bar& b, Uint8 a = 255);
    void sign(const Sign& g, Uint8 a = 255);
    void lockButtons(const Lock& k, const Sammy* s, Uint8 a = 255);
    void arm(const Sammy& s);
    void ladder(const Ladder& d);
    void lift(const QR& at, bool wide, int tiles = 2, Uint8 alpha = 255);   // a lift's bar (Sammy's platform tile set)
    void wheel(const Wheel& w, const std::vector<SDL_Point>& ends, Uint8 alpha = 255);   // (Quagmire 3) a carousel's hub and spokes
    void startDome(const Level& L);
    void exitDome(const Level& L);
    void pad(const Level& L, const Pad& p);
    void item(const Item& it, Uint8 alpha = 255);
    bool itemPicture(int sammyNo, int& sheetNo, QR& src) const;      // Sammy's picture for his item 1-13
    void itemIcon(int type, float x, float y, float w, float h);     // palette picture (render target: window)
    void tint(int mode);                                 // (Quagmire 3) 0 as drawn, 1 red (red twin), 2 blue (blue hunter), 3 yellow (its flash), 4 white (white twin)
    void sammy(const Sammy& s, Uint8 alpha = 255);
    void thief(const Sammy& t);                          // (Quagmire 3) the key thief, in play
    void thiefStanding(float cx, float bottom, bool right, Uint8 alpha);   // (and as placed, in the editor)
    void sammyStanding(float x, float y, Uint8 alpha);
    void rocks(const Sammy& s);
    void enemy(const Enemy& e, const std::vector<Plat>& plats, Uint8 alpha = 255);   // as placed (editor): its first tick
    void foeBack(const Foe& f, Uint8 alpha = 255);          // what it leaves in the background
    void foe(const Foe& f, Uint8 alpha = 255);              // while playing
    void drops(const Sammy& s);                             // items dropped by enemies
    int foeSheet(int type) const;
    void piece(int sheet, const QR& src, const QR& dst, Uint8 alpha = 255);
    void enemyIcon(int type, float x, float y, float w, float h);   // palette picture, in window points (render target: window)
    void hud(const Sammy* s);
    static SDL_Color levelBoxColour(int background);   // the level box's outer line: Sammy's per-set colour (CODE 4 $2D9C)                   // the status bar (s may be null in the editor)
    static float floorTop(const Level& L, float x, float y, float reach);   // floor surface under (x, y), or y
private:
    void blit(int sheet, int sx, int sy, int w, int h, float dx, float dy, bool flip = false, Uint8 alpha = 255);
};
