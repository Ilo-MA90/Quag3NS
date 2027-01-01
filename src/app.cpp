// Quagmire 3 - level editor and play-test, in one window.
// Edit mode: draw floors, place Sammy's start, the exit teleporter, items and teleporter pairs. P plays the level, Esc comes back.
#define SDL_MAIN_HANDLED
#include "softblur.h"
#include "gfx.h"
#include "look.h"
#include "original.h"
#include "sound.h"
#include "world.h"
#include <cstring>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <ctime>
#ifdef __SWITCH__
#include <switch.h>
#endif

namespace fs = std::filesystem;
int selftest(const std::string& dir);

// ---------------- colours ----------------
static const Col C_BG = rgb(0x121419), C_PANEL = rgb(0x1a1d25), C_LINE = rgb(0x2a2e3a), C_TEXT = rgb(0xebe8df), C_MUTED = rgb(0x9a9daa),
    C_FIELD = rgb(0x0d0f15), C_GRID = rgb(0x1b1f29), C_FLOOR = rgb(0xc9ccd4), C_FLOOR_UNDER = rgb(0xa3322a), C_GOAL = rgb(0x6fcf7a),
    C_GOAL_UNDER = rgb(0x2f8f43), C_YELLOW = rgb(0xf2c230), C_BLUE = rgb(0x3b6fd8), C_CYAN = rgb(0x4fd1e8), C_ORANGE = rgb(0xf08a3c),
    C_PAD = rgb(0xb07cf0), C_SEL = rgb(0xffffff), C_RED = rgb(0xe0574a);

// ---------------- files ----------------
#ifdef NINJA_EL
#include "ninja_levels.inc"          // (Ninja El: its one level, the arena)
static const CampaignLevel kTraining[] = {{"", ""}}; static const int kTrainingCount = 0;   // (no training levels)
#define GAME_NAME "Ninja El"
#else
#include "campaign_levels.inc"
#define GAME_NAME "Quagmire 3"
#endif
// (Quagmire 3) the Steam Deck build (-DQ3_DECK, on Linux): the Switch's game, with the Deck's own button names
#ifdef Q3_DECK
static std::string D(std::string t) {
    static const char* sw[][2] = {{"ZR / R / ZL / L", "R2 / R1 / L2 / L1"}, {"Press + ", "Press Menu "}, {"+: pause", "Menu: pause"},
                                  {"-: menu", "View: menu"}, {"A / B / -: back", "A / B / View: back"}, {"B / -: back", "B / View: back"}};
    for (auto& r : sw) for (size_t i; (i = t.find(r[0])) != std::string::npos;) t.replace(i, strlen(r[0]), r[1]);
    if (t == "+") return "Menu button"; if (t == "-") return "View button"; if (t == "ZR") return "R2";
    return t; }
#else
static const std::string& D(const std::string& t) { return t; }
#endif
// (a path "campaign:NNN" is one of the game's own levels, inside the program)
static std::string readFile(const fs::path& p) {
    const std::string n = p.string();
    if (n.rfind("campaign:", 0) == 0) { for (int i = 0; i < kCampaignCount; i++) if (n.compare(9, std::string::npos, kCampaign[i].name) == 0) return kCampaign[i].text;
        for (int i = 0; i < kTrainingCount; i++) if (n.compare(9, std::string::npos, kTraining[i].name) == 0) return kTraining[i].text; return ""; }   // (and the training levels)
    std::ifstream f(p, std::ios::binary); std::stringstream ss; ss << f.rdbuf(); return ss.str(); }
static bool writeFile(const fs::path& p, const std::string& s) { std::ofstream f(p, std::ios::binary); f << s; return (bool)f; }

static fs::path homeDir() {
    if (const char* h = std::getenv("Q3_HOME")) return h;                    // tests: use another folder
#ifdef __SWITCH__
#ifdef NINJA_EL
    return "sdmc:/switch/NinjaEl";
#endif
    return "sdmc:/switch/Quagmire3";                                        // Switch: on the SD card
#endif
    const char* home = std::getenv("HOME");
#ifdef _WIN32
    if (!home) home = std::getenv("USERPROFILE");
#endif
    return fs::path(home ? home : ".") / "Documents" / GAME_NAME;
}
static fs::path bundledLevels() {                                     // (the self-test's levels, when none are named)
#ifdef __SWITCH__
    return "romfs:/levels";
#endif
    char* b = SDL_GetBasePath();                                            // in the Mac app: .../Contents/Resources/
    fs::path p = b ? fs::path(b) / "levels" : fs::path("levels");
    SDL_free(b);
    return p;
}

#include "title_anim.h"
#include "intro_art.inc"

// ---------------- the app ----------------
enum Tool { T_SELECT, T_FLOOR, T_START, T_GOAL, T_LADDER, T_LIFT, T_WALL, T_BAR, T_TRAP, T_SIGN, T_LOCK, T_BOOST, T_FUEL, T_PAD, T_ENEMY, T_WHEEL, T_ERASE, T_COUNT };
static const char* kToolName[T_COUNT] = {"Select / move", "Floor", "Start", "Exit", "Ladder", "Lift", "Wall", "Bar", "Trapdoor", "Sign", "Code lock", "Boost item", "Items", "Teleporters", "Enemies", "Carousel", "Erase"};
static const char* kToolKey[T_COUNT] = {"V", "F", "S", "O", "D", "I", "W", "A", "J", "Q", "C", "B", "U", "T", "N", "", "E"};
static const SDL_Keycode kToolSym[T_COUNT] = {SDLK_v, SDLK_f, SDLK_s, SDLK_o, SDLK_d, SDLK_i, SDLK_w, SDLK_a, SDLK_j, SDLK_q, SDLK_c, SDLK_b, SDLK_u, SDLK_t, SDLK_n, -1, SDLK_e};

struct Sel { enum K { NONE, START, FLOOR, POINT, ITEM, PAD, ENEMY, EXIT, LADDER, LIFT, WALL, BAR, SIGN, LOCK, ACID, WHEEL } k = NONE; int i = -1, p = -1; };

struct Button { SDL_FRect rc; int id; };

struct App {
    SDL_Window* win = nullptr; SDL_Renderer* ren = nullptr; Gfx g; Look look;
    fs::path home, levelDir, paramsPath;
    std::vector<fs::path> files; int cur = 0;
    Level L; bool dirty = false; std::string status; Uint32 statusT = 0;
    Params P;
    std::vector<std::string> undo, redo;
    // editor
    Tool tool = T_SELECT; Sel sel; bool snap = true, showTrail = true, help = false;
    std::vector<Vec2> draft; bool drafting = false, pressing = false, draftFree = false;
    bool dragging = false, dragMoved = false; Vec2 dragFrom; std::string dragUndo;
    int padPending = -1;                                   // index of a placed pad waiting for its partner
    int enemyType = 3;                                     // enemy the Enemies tool places
    int itemType = ITEM_HEALTH;                            // item the Items tool places
    static constexpr int kItemPalette[] = {ITEM_HEALTH, ITEM_FULLHEALTH, ITEM_LIFE, ITEM_POINTS, ITEM_POISON, ITEM_DEADLY, ITEM_HALFSCORE,
                                           ITEM_ZEROSCORE, ITEM_AMMO5, ITEM_AMMO3, ITEM_AMMO10, ITEM_FUEL, ITEM_INVINCIBLE, ITEM_SCROLL, ITEM_KEY, ITEM_SNIPER, ITEM_SCOPE};
    static constexpr int kItemPaletteN = (int)(sizeof kItemPalette / sizeof kItemPalette[0]);
    Uint32 lastClickT = 0; float lastClickX = -99, lastClickY = -99;
    bool renaming = false; std::string nameEdit; int signEdit = -1;   // signEdit: the sign whose message is being typed
    int quizEdit = -1, quizStep = 0; std::vector<std::string> quizDraft;   // a white twin's question being typed: which one, which part
    // play
    bool playing = false; Sammy sam; Input held; bool jumpQ = false, rotorQ = false, fireQ = false, hatQ = false; int deadT = 0, playFrames = 0;
    float snAng = 0; bool snAngSet = false;                 // (Quagmire 3) the sniper's aim, any angle
    static constexpr int kPadStartAim = 8;                          // (Quagmire 3) the right stick's aim at a level's start: his arm forward, the shot a little up
    float padAim = kAimLevel; bool padAiming = false; float padStickY = 0, padStickX = 0; bool trigHeld = false;   // controller aim (right stick), stays where it is left
    SDL_Cursor* crossCursor = nullptr; SDL_Cursor* arrowCursor = nullptr;
    std::vector<Vec2> lastTrail; std::string lastResult;
    SDL_GameController* pad = nullptr;
    // layout (window points)
    float W = 1280, H = 800, fx = 0, fy = 0, fs_ = 1, panelX = 0;
    std::vector<Button> buttons;
    float mx = 0, my = 0;                                  // mouse in window points
    // scripted test runs
    std::vector<std::string> script; size_t sline = 0; int swait = 0; bool quit = false;

    // ---------- coordinates ----------
    void layout() {
        int w, h; SDL_GetWindowSize(win, &w, &h); W = (float)w; H = (float)h;
        if (playing) {                                          // playing: the game fills the window, like the original
            panelX = W;
            fs_ = std::max(0.3f, std::min(W / kLevelW, H / kLevelH));
            float d = std::max(1.0f, g.dpi); if (fs_ * d >= 1 && !switchUI) fs_ = std::floor(fs_ * d) / d;   // (the Switch's 720 lines: 1.5x)
            fx = (W - kLevelW * fs_) / 2; fy = (H - kLevelH * fs_) / 2;
            return;
        }
        if (switchUI) {                                         // the Switch's level menu: the chosen level on the right
            panelX = W; fs_ = std::min((W * 0.58f) / kLevelW, (H - 170) / kLevelH);
            fx = W - kLevelW * fs_ - 40; fy = 110;
            return;
        }
        const float top = 52, m = 14, panelW = 286;
        panelX = W - panelW;
        float aw = panelX - 2 * m, ah = H - top - m - 24;
        fs_ = std::max(0.3f, std::min(aw / kLevelW, ah / kLevelH));
        float d = std::max(1.0f, g.dpi); if (fs_ * d >= 1) fs_ = std::floor(fs_ * d) / d;   // whole screen pixels per game pixel: sharp
        fx = m + (aw - kLevelW * fs_) / 2; fy = top;
    }
    float sx(float x) const { return fx + x * fs_; }
    float sy(float y) const { return fy + y * fs_; }
    Vec2 toWorld(float px, float py) const { return {(px - fx) / fs_, (py - fy) / fs_}; }
    Vec2 mouseWorld(bool snapIt) const {
        Vec2 w = toWorld(mx, my);
        if (snapIt && snap) { w.x = std::round(w.x / 10) * 10; w.y = std::round(w.y / 10) * 10; }
        return w;
    }
    bool inField(float px, float py) const { return px >= fx && py >= fy && px < fx + kLevelW * fs_ && py < fy + kLevelH * fs_; }

    // ---------- files ----------
    void scanFiles() {
        files.clear();
        std::error_code ec;
        for (auto& e : fs::directory_iterator(levelDir, ec)) if (e.path().extension() == ".q3l") files.push_back(e.path());
        std::sort(files.begin(), files.end());
    }
    void setStatus(const std::string& s) { status = s; statusT = SDL_GetTicks(); }
    void loadParams() {
        P = Params();
        if (fs::exists(paramsPath)) { std::string t = readFile(paramsPath); ::loadParams(t, P); if (t.find("settings v2") == std::string::npos) writeFile(paramsPath, saveParams(P)); }
        else writeFile(paramsPath, saveParams(P));
        P.lockRandom = true;                                    // (Quagmire 3: a new code each time you enter a level)
        P.noFlyer = true;                                       // (Quagmire 3: never drawn, so it's gone: no chime, no hidden bonus)
        P.jumpHold = 6;                                         // (Quagmire 3: a jump tap while braking or turning is kept a fifth of a second)
        P.trapFix = true;                                       // (Quagmire 3: no invisible walls for the rotor at x -12 and 26)
        P.batHurt = 2;                                          // (Quagmire 3: a bat drains half as fast again, 45 a second)
        P.mineKills = true;                                     // (Quagmire 3: one blast and he's gone)
        P.lockFx = true;                                        // (Quagmire 3: its own lock sounds)
        P.armStep = 3;                                          // (Quagmire 3: the arm goes up for a bar three times as fast)
        P.barFall = true;                                       // (Quagmire 3: struck down on a bar, he falls and dies where he lands)
        P.duckFire = true;                                      // (Quagmire 3: ducked, fire throws straight ahead from his gun)
        P.landClunk = true;                                     // (Quagmire 3: the first Quagmire's clunk on landing from a drop)
        P.barHold = 30;                                         // (Quagmire 3: a second's hold on a caught bar)
        P.ammoMax = 10;                                         // (Quagmire 3: at most 10 rocks, so they're worth saving)
    }
    bool openLevel(int i) {
        if (files.empty()) return false;
        cur = std::max(0, std::min((int)files.size() - 1, i));
        std::string err; Level n;
        if (!n.load(readFile(files[cur]), &err)) { setStatus("Could not open " + files[cur].filename().string() + ": " + err); n = Level(); n.name = files[cur].stem().string(); }
        L = n; dirty = false; undo.clear(); redo.clear(); sel = Sel(); draft.clear(); drafting = false; padPending = -1;
        lastTrail.clear(); lastResult.clear();
        {                                                       // (on the Switch too, so levels play as the editor now shows them)
            int k = fitAllWalks(true), m = 0;
            for (auto& it : L.items) {                          // (the old fuel-can tool left cans floating a little above the floor)
                QR b = itemBox(it); float y;
                if (floorBelow({(b.l + b.r) / 2.0f, (float)b.b - 1}, 12, y) && std::round(y) != b.b) { it.p.y += std::round(y) - b.b; m++; }
            }
            if ((k || m) && !switchUI) { dirty = true; std::string t;
                if (k) t = std::to_string(k) + (k == 1 ? " enemy's walk" : " enemies' walks") + " shortened to stay on its floor";
                if (m) t += (t.empty() ? "" : "; ") + std::to_string(m) + (m == 1 ? " item" : " items") + " put down on the floor";
                setStatus(t); }
        }
        return true;
    }
    void save() {
        if (files.empty()) return;
        if (writeFile(files[cur], L.save())) { dirty = false; setStatus("Saved " + files[cur].filename().string()); }
        else setStatus("Could not save " + files[cur].string());
    }
    void autosave() { if (dirty) save(); }
    static int leadingNumber(const fs::path& p) { return std::atoi(p.filename().string().c_str()); }
    std::string fileNameFor(int number, const std::string& name) {
        std::string clean; for (char c : name) clean += (c == '/' || c == '\\' || c == ':') ? '-' : c;
        char b[16]; snprintf(b, sizeof b, "%03d ", number); return b + clean + ".q3l";
    }
    void newLevel() {
        autosave();
        int n = 0; for (auto& f : files) n = std::max(n, leadingNumber(f));
        Level fresh; fresh.name = "New Level";
        fresh.start = {60, 380}; Floor f; f.pts = {{20, 400}, {300, 400}}; fresh.floors.push_back(f);
        Floor gf; gf.pts = {{460, 400}, {620, 400}}; fresh.floors.push_back(gf); fresh.build(); fresh.exit = {580, 400};
        fs::path p = levelDir / fileNameFor(n + 1, fresh.name);
        writeFile(p, fresh.save()); scanFiles();
        for (size_t i = 0; i < files.size(); i++) if (files[i] == p) openLevel((int)i);
        setStatus("Made " + p.filename().string());
    }
    void renameLevel(const std::string& name) {
        if (name.empty() || files.empty()) return;
        pushUndo(); L.name = name; dirty = true;
        int num = leadingNumber(files[cur]);
        fs::path np = levelDir / fileNameFor(num, name);
        std::error_code ec;
        if (np != files[cur] && !fs::exists(np)) { fs::rename(files[cur], np, ec); if (!ec) files[cur] = np; }
        save(); scanFiles();
        for (size_t i = 0; i < files.size(); i++) if (files[i] == np) cur = (int)i;
    }

    // ---------- undo ----------
    void pushUndo() { undo.push_back(L.save()); if (undo.size() > 200) undo.erase(undo.begin()); redo.clear(); }
    void changed() { L.build(); dirty = true; }
    void doUndo() { if (undo.empty()) return; padPending = -1; redo.push_back(L.save()); L.load(undo.back()); undo.pop_back(); sel = Sel(); dirty = true; setStatus("Undone"); }
    void doRedo() { if (redo.empty()) return; padPending = -1; undo.push_back(L.save()); L.load(redo.back()); redo.pop_back(); sel = Sel(); dirty = true; setStatus("Redone"); }

    // ---------- hit tests (world units) ----------
    float pick() const { return 8 / fs_; }
    static float distSeg(Vec2 p, const Seg& s, float* along = nullptr) {
        float t = (p.x - s.x1) * s.tx + (p.y - s.y1) * s.ty; t = std::max(0.0f, std::min(s.len, t));
        float x = s.x1 + s.tx * t, y = s.y1 + s.ty * t; if (along) *along = t;
        return std::hypot(p.x - x, p.y - y);
    }
    static QR enemyBox(const Enemy& e) {                   // the box to select an enemy by, and to frame it
        QR b = placedBox(e);
        if (e.type == 24) b = mkRect((int)e.x, (int)e.y, (int)e.x + 40, (int)e.y + 8);
        if (e.type == 16) b = mkRect((int)e.x, (int)e.y, (int)e.x + 29, (int)e.y + 47);
        if (e.type == 6) b = mkRect((int)e.x, (int)e.y, (int)e.x + 13, (int)e.y + 9);
        return b;
    }
    Sel hitTest(Vec2 w) const {
        Sel best; float bd = 1e9f; float r = pick();
        auto consider = [&](Sel s, float d, float lim) { if (d < lim && d < bd) { bd = d; best = s; } };
        consider({Sel::START, 0, -1}, std::hypot(w.x - L.start.x, w.y - (L.start.y - 18)), r + 14);
        if (L.hasExit()) consider({Sel::EXIT, 0, -1}, std::hypot(w.x - L.exit.x, w.y - (L.exit.y - 40)), r + 18);
        for (size_t i = 0; i < L.items.size(); i++) consider({Sel::ITEM, (int)i, -1}, std::hypot(w.x - L.items[i].p.x, w.y - L.items[i].p.y), r + 8);
        for (size_t i = 0; i < L.ladders.size(); i++) {
            const Ladder& d = L.ladders[i];
            if (w.y >= d.yTop && w.y <= d.yBot) consider({Sel::LADDER, (int)i, -1}, std::fabs(w.x - (d.x + 9)), r + 9);
        }
        for (size_t i = 0; i < L.lifts.size(); i++) { QR b = liftBox(L.lifts[i]);
            if (w.x >= b.l - 3 && w.x <= b.r + 3 && w.y >= b.t - 5 && w.y <= b.b + 5) consider({Sel::LIFT, (int)i, -1}, std::fabs(w.y - (b.t + 3)), r + 9); }
        for (size_t i = 0; i < L.walls.size(); i++) { const Wall& d = L.walls[i];
            if (w.y >= d.top - 3 && w.y <= d.bot + 3) consider({Sel::WALL, (int)i, -1}, std::fabs(w.x - (d.x + 4)), r + 5); }
        for (size_t i = 0; i < L.wheels.size(); i++) {                 // (a carousel: by its hub, or one of its platforms)
            const Wheel& c = L.wheels[i]; consider({Sel::WHEEL, (int)i, -1}, std::hypot(w.x - c.x, w.y - c.y), r + 9);
            for (int k = 0; k < c.arms; k++) { QR b; wheelArm(c, k, (float)c.start, b); if (w.x >= b.l - 3 && w.x <= b.r + 3 && w.y >= b.t - 5 && w.y <= b.b + 5) consider({Sel::WHEEL, (int)i, -1}, std::fabs(w.y - (b.t + 3)), r + 9); } }
        for (size_t i = 0; i < L.bars.size(); i++) { const Bar& b = L.bars[i];
            if (w.x >= b.l - 3 && w.x <= b.r + 3) consider({Sel::BAR, (int)i, -1}, std::fabs(w.y - (b.y + 1)), r + 4); }
        for (size_t i = 0; i < L.signs.size(); i++) consider({Sel::SIGN, (int)i, -1}, std::hypot(w.x - (L.signs[i].x + 4), w.y - (L.signs[i].y - 40)), r + 8);
        if (L.lock.on) { QR a = lockButton(L.lock, 0), b = lockButton(L.lock, (int)L.lock.colours.size() - 1);
            if (w.x >= a.l - 3 && w.x <= b.r + 3 && w.y >= a.t - 3 && w.y <= a.b + 3) consider({Sel::LOCK, 0, -1}, 1, 999); }
        for (size_t i = 0; i < L.pads.size(); i++) consider({Sel::PAD, (int)i, -1}, std::hypot(w.x - L.pads[i].p.x, w.y - (L.pads[i].p.y - 3)), r + 8);
        for (size_t i = 0; i < L.enemies.size(); i++) { QR b = enemyBox(L.enemies[i]);
            if (w.x >= b.l - 3 && w.x <= b.r + 3 && w.y >= b.t - 3 && w.y <= b.b + 3) consider({Sel::ENEMY, (int)i, -1}, std::hypot(w.x - (b.l + b.r) / 2.0f, w.y - (b.t + b.b) / 2.0f) * 0.5f, 999); }
        if (L.acid.on) { consider({Sel::ACID, 0, 0}, std::fabs(w.y - L.acid.start), r + 4); consider({Sel::ACID, 0, 1}, std::fabs(w.y - L.acid.stop), r + 4); }
        if (best.k != Sel::NONE) return best;
        for (size_t i = 0; i < L.floors.size(); i++) for (size_t p = 0; p < L.floors[i].pts.size(); p++)
            consider({Sel::POINT, (int)i, (int)p}, std::hypot(w.x - L.floors[i].pts[p].x, w.y - L.floors[i].pts[p].y), r * 0.9f);
        if (best.k != Sel::NONE) return best;
        for (size_t i = 0; i < L.floors.size(); i++) for (auto& s : L.floors[i].segs) consider({Sel::FLOOR, (int)i, -1}, distSeg(w, s), r);
        return best;
    }
    // the floor surface under a point (within reach below it), for setting items and pads down on floors
    bool floorBelow(Vec2 w, float reach, float& y) const {
        bool f = false;
        for (auto& F : L.floors) for (auto& s : F.segs) {
            float x1 = std::min(s.x1, s.x2), x2 = std::max(s.x1, s.x2);
            if (w.x < x1 || w.x > x2 || std::fabs(s.tx) < 0.2f) continue;
            float yy = s.y1 + (w.x - s.x1) / s.tx * s.ty;
            if (yy >= w.y - 6 && yy - w.y <= reach && (!f || yy < y)) { y = yy; f = true; }
        }
        return f;
    }
    // the floor surface above a point (for bats, which hang under floors)
    bool floorAbove(Vec2 w, float reach, float& y) const {
        bool f = false;
        for (auto& F : L.floors) for (auto& s : F.segs) {
            float x1 = std::min(s.x1, s.x2), x2 = std::max(s.x1, s.x2);
            if (w.x < x1 || w.x > x2 || std::fabs(s.tx) < 0.2f) continue;
            float yy = s.y1 + (w.x - s.x1) / s.tx * s.ty;
            if (yy <= w.y + 6 && w.y - yy <= reach && (!f || yy > y)) { y = yy; f = true; }
        }
        return f;
    }

    // ---------- floors ----------
    static void simplify(std::vector<Vec2>& pts, float eps) {           // fewer points, same shape (Ramer-Douglas-Peucker)
        if (pts.size() < 3) return;
        std::vector<bool> keep(pts.size(), false); keep.front() = keep.back() = true;
        std::vector<std::pair<size_t, size_t>> st{{0, pts.size() - 1}};
        while (!st.empty()) {
            auto [a, b] = st.back(); st.pop_back();
            Seg s{pts[a].x, pts[a].y, pts[b].x, pts[b].y, 0, 0, 0};
            float dx = s.x2 - s.x1, dy = s.y2 - s.y1; s.len = std::hypot(dx, dy); if (s.len < 1e-3f) s.len = 1e-3f; s.tx = dx / s.len; s.ty = dy / s.len;
            float md = 0; size_t mi = a;
            for (size_t i = a + 1; i < b; i++) { float d = distSeg(pts[i], s); if (d > md) { md = d; mi = i; } }
            if (md > eps) { keep[mi] = true; st.push_back({a, mi}); st.push_back({mi, b}); }
        }
        std::vector<Vec2> o; for (size_t i = 0; i < pts.size(); i++) if (keep[i]) o.push_back(pts[i]);
        pts = o;
    }
    static void smooth(std::vector<Vec2>& pts) {                         // rounder curve through the same area (Chaikin), ends kept
        if (pts.size() < 3) return;
        for (int it = 0; it < 2; it++) {
            std::vector<Vec2> o{pts.front()};
            for (size_t i = 0; i + 1 < pts.size(); i++) {
                Vec2 a = pts[i], b = pts[i + 1];
                o.push_back({a.x * 0.75f + b.x * 0.25f, a.y * 0.75f + b.y * 0.25f});
                o.push_back({a.x * 0.25f + b.x * 0.75f, a.y * 0.25f + b.y * 0.75f});
            }
            o.push_back(pts.back()); pts = o;
        }
        simplify(pts, 0.25f);
    }
    void finishFloor() {
        if (draftFree) simplify(draft, 0.6f);
        if (draft.size() >= 2) { pushUndo(); Floor f; f.pts = draft; L.floors.push_back(f); changed(); sel = {Sel::FLOOR, (int)L.floors.size() - 1, -1}; setStatus("Floor added - press M to smooth it into a curve"); }
        draft.clear(); drafting = false; pressing = false; draftFree = false;
    }

    // ---------- play ----------
    void startPlay(bool fromMouse) {
        if (drafting) finishFloor();
        autosave(); loadParams(); L.build();
        Vec2 at = L.start;
        if (fromMouse && inField(mx, my)) at = toWorld(mx, my);
        { std::string here = cur >= 0 && cur < (int)files.size() ? files[cur].string() : std::string();   // (a new visit: its messages again)
          if (!switchUI || here != msgFor) { msgSeen.assign(L.signs.size(), 0); msgFor = here; } msgHold = 0; }
        sam = newSammy(L, at); playing = true; deadT = 0; playFrames = 0; held = Input(); jumpQ = rotorQ = fireQ = hatQ = false; padHatHeld = false; padAiming = false; signKey = 0; signClick = false; signPad = 255; quizSel = 0; quizRows.clear();
        if (switchUI) { padAiming = true; padAim = (float)kPadStartAim; nxLogical = 0; }   // (no pointer: the right stick aims; Quagmire 3: from forward, a little up,
                                                                                        //  not Sammy's own start, his arm straight up)
        sam.backOK = !training && !L.survival && cur > 0 && cur % 5 != 0 && cur < (int)files.size();   // (back a level by the start teleporter, as in Sammy: not
                                                                                      //  from level 1 or a checkpoint level, 6, 11 ...)
        if (crossCursor) SDL_SetCursor(crossCursor);
    }
    void stopPlay() {
        playing = false; lastTrail = sam.trail;
        if (arrowCursor) SDL_SetCursor(arrowCursor);
        char b[128];
        if (sam.won) snprintf(b, sizeof b, "Level complete in %.2f s", playFrames / 60.0);
        else if (sam.dead) snprintf(b, sizeof b, "Fell off after %.2f s", playFrames / 60.0);
        else snprintf(b, sizeof b, "Stopped after %.2f s", playFrames / 60.0);
        lastResult = b;
    }
    bool padJumpHeld = false, padRotorHeld = false, padFireHeld = false, padHatHeld = false; int wonT = 0;
    // (Quagmire 3) message signs (types 4, 5): which have opened on this visit to the level, and how long the open one has
    // been up (a press closes it only after kMsgHold frames)
    std::vector<char> msgSeen; std::string msgFor; int msgHold = 0;
    bool msgUp() const { return playing && sam.signNow >= 0 && sam.signNow < (int)L.signs.size() && L.signs[sam.signNow].isMessage(); }
    bool msgLocked() const { return msgUp() && msgHold < kMsgHold; }
    void msgOpen() {                                                 // a message sign whose time has come opens (the game waits)
        if (sam.signNow >= 0 || sam.won || sam.dead || sam.health <= 0) return;
        msgSeen.resize(L.signs.size(), 0);
        const int cx = (sam.r.l + sam.r.r) / 2;
        for (size_t i = 0; i < L.signs.size(); i++) {
            const Sign& g = L.signs[i]; if (!g.isMessage() || msgSeen[i]) continue;
            bool now = false;
            if (g.type == 4) now = sam.st == 0;                     // (he has beamed in, landed and stands: he can move)
            else { const int x = (int)std::lround(g.x) + 4, y = (int)std::lround(g.y);
                   now = cx >= x - kMsgZoneW && cx <= x + kMsgZoneW && sam.r.b >= y - kMsgZoneH && sam.r.t <= y; }
            if (now) { msgSeen[i] = 1; sam.signNow = (int)i; msgHold = 0; return; }
        }
    }
    static constexpr int kMsgZoneW = 14, kMsgZoneH = 90;            // (a message at a spot: Sammy's middle within 14 px across, over 90 px up)
    SDL_Keycode signKey = 0; bool signClick = false; Uint8 signPad = 255;                   // the key / click that closed a sign's message, until let go
    // (Quagmire 3) a white twin's question: the answer picked so far, and where the answers are drawn (for the mouse)
    int quizSel = 0; std::vector<SDL_FRect> quizRows;
    bool quizUp() const { return playing && sam.signNow >= kQuizBase; }
    int quizCount() const { int e = sam.signNow - kQuizBase; return e >= 0 && e < (int)L.enemies.size() ? std::max(0, (int)quizParts(L.enemies[e]).size() - 1) : 0; }
    void quizMove(int d) { int n = quizCount(); if (n > 0) quizSel = (quizSel + d + n) % n; }
    void quizAnswer() {                                     // the answer goes to the game; the question closes
        int n = quizCount(); sam.quizFor = sam.signNow - kQuizBase; sam.quizPick = n > 0 ? std::max(0, std::min(n - 1, quizSel)) + 1 : 1;
        sam.signNow = -1; quizSel = 0; quizRows.clear();
    }
    void nxNextLevel() {                                            // on to the next level (or back one), keeping score, lives and the rest
        Sammy carry = sam; const bool back = sam.wentBack;
        autosave(); openLevel(back ? cur - 1 : cur + 1); startPlay(false);
        if (back && L.hasExit()) { placeSammy(L, sam, L.exit); sam.pr = sam.r; }   // (back: he beams in under that level's exit, fresh: its items all back)
        sam.score = carry.score; sam.shownScore = carry.score; sam.lives = carry.lives; sam.health = carry.health; sam.gas = carry.gas; sam.ammo = carry.ammo;
        setStatus("Level " + std::to_string(cur + 1) + ": " + L.name);
        if (!back) nxReached(cur + 1);
    }
    void stepPlay() {
        Input in = held; in.jumpPressed = jumpQ; in.rotorPressed = rotorQ; in.firePressed = fireQ; in.hatPressed = hatQ; jumpQ = rotorQ = fireQ = hatQ = false;
        in.hatHeld = padHatHeld; in.qNoRotor = switchUI;            // (the Switch: the rotor is on L3 alone)
        in.aim = aimNow();
        {   // shot power (as in the Quagmire ports): the right stick across, towards the way Sammy faces = up to 35% further,
            // away = up to 35% shorter; it counts at the moment the rock leaves his hand, and springs back to normal
            float ax = std::fabs(padStickX);
            in.power = ax > 0.3f ? (padStickX > 0 ? 1.f : -1.f) * (sam.face == 1 ? 1.f : -1.f) * std::min(1.f, (ax - 0.3f) / 0.5f) : 0.f; }
        if (sam.sniper) {   // (Quagmire 3) the sniper rifle: the right stick (or, on the Mac, the pointer) points the shot, any angle
            if (!snAngSet) { snAng = sam.face ? 0.0f : 3.14159265f; snAngSet = true; }
            if (padStickX * padStickX + padStickY * padStickY > 0.35f * 0.35f) snAng = std::atan2(padStickY, padStickX);
            else if (!switchUI && !padAiming) { Vec2 w = toWorld(mx, my); float hx = (sam.r.l + sam.r.r) / 2.0f, hy = sam.r.t + 15.0f;
                if (std::fabs(w.x - hx) + std::fabs(w.y - hy) > 6) snAng = std::atan2(w.y - hy, w.x - hx); }
            in.snAim = true; in.snAng = snAng; in.power = 0;
            const float deg = std::fabs(std::atan2(std::cos(snAng), -std::sin(snAng))) * 57.2958f;   // (from straight up, 0-180)
            in.aim = std::max(2, std::min(kAimBands, deg <= 90 ? 2 + (int)std::lround(deg * 7 / 90) : 9 + (int)std::lround((deg - 90) * 8 / 90)));
        } else snAngSet = false;
        {   // what is held down right now (Sammy polls his keys every tick)
            const Uint8* ks = SDL_GetKeyboardState(nullptr);
            in.jumpHeld = held.jumpHeld || (ks[SDL_SCANCODE_SPACE] && signKey != SDLK_SPACE) || padJumpHeld;
            in.rotorHeld = held.rotorHeld || (ks[SDL_SCANCODE_Q] && signKey != SDLK_q) || padRotorHeld;
            in.fireHeld = ((SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK) != 0 && !signClick) || padFireHeld || trigHeld;
        }
        if (switchUI && transPhase == 0 && !sam.won && sam.st == 55 && sam.sub >= kEarlySub && sam.jt >= 2 && sam.termIdx == 0
            && L.hasExit() && cur + 1 < (int)files.size() && nxSnapshot()) { transPhase = 1; transT = 0; earlyBlur = true; }
            // (beaming away into the exit: the blur starts while he goes, and the beam finishes unseen behind it)
        if (switchUI && transPhase == 1) {                              // blurring the level left: then the next loads, unseen
            if (earlyBlur && !sam.won && (sam.dead || sam.st != 55)) { earlyBlur = false; transPhase = 0; }   // (never: but not stuck)
        }
        if (switchUI && transPhase == 1) {
            if (transT < kBlurT) { nxBlurStep(); transT++; }
            if (transT >= kBlurT && (!earlyBlur || sam.won)) { wonT = 0; earlyBlur = false; nxNextLevel(); transPhase = 2; transT = 0; return; }
            if (!earlyBlur) return;
        }
        if (switchUI && transPhase == 2 && ++transT >= kFadeT) transPhase = 0;
        if (switchUI && (paused || menuOpen)) return;
#ifdef NINJA_EL
        if (switchUI && sam.dead && goT == 0) { newHi = sam.score > hiScore; if (newHi) { hiScore = sam.score; nxSaveHi(); } }   // (the game is over: a new best?)
#endif
        if (switchUI && sam.dead) {                                     // the game is over
            ++goT;
            if (goT > 200) { if (campaign) { nxToTitle(); fadeLen = kGoReturn; fadeT = 0; } else nxGoToLevels(); }   // (the title comes in as slowly)
            return; }
        if (sam.dead) { if (++deadT > 50) { Vec2 st = L.start; lastTrail = sam.trail; sam = newSammy(L, st); deadT = 0; playFrames = 0; } return; }
        if (sam.won) {                                          // through the exit teleporter: on to the next level file
            if (switchUI && transPhase == 1) return;            // (the blur's already going: above)
            if (++wonT < 40) return;
            const bool more = sam.wentBack ? cur > 0 : cur + 1 < (int)files.size();
            if (switchUI && transPhase == 0 && more && nxSnapshot()) { transPhase = 1; transT = 0; wonT = 40; return; }   // (blur first: below)
            if (transPhase == 1) return;
            wonT = 0;
            if (more) {
                nxNextLevel();
            } else { stopPlay(); setStatus("That was the last level - well done"); if (switchUI) { fadeA = 255; if (training) nxToTitle(); else if (campaign) { nxMode = 2; endT = 0; } } }   // (training's last lesson: back to the title)
            return;
        }
        if (switchUI && sam.st == 1) { sam.aim = kPadStartAim; padAim = (float)kPadStartAim; }   // (Quagmire 3) beaming in (a level's start, a life
                                                                        //  lost): his arm is already forward, a little up, not lowered from straight up
        if (transPhase == 0) msgOpen();                                // (Quagmire 3) a message sign's time: it opens
        if (sam.signNow >= 0) { if (msgUp()) msgHold++; return; }     // a sign's message is up: the game waits (as in Sammy)
        stepSammy(L, sam, P, in);
        if (training && sam.lives < 3) sam.lives = 3;                // (Quagmire 3: training: lives never run out) playFrames++;
        for (int id : sam.sounds) Sound::play(id);
        {   // (Quagmire 3) the angel's singing: as loud, and as echoing, as the nearest singing angel is near
            float nearest = 1e9f; const float sx = (sam.r.l + sam.r.r) / 2.0f, sy = (sam.r.t + sam.r.b) / 2.0f;
            for (const Foe& f : sam.foes) if (f.type == 28 && f.st == 20) nearest = std::min(nearest, std::hypot(f.w30 - sx, f.w32 - sy));
            Sound::angelVoice(nearest > 1e8f ? 0.0f : 1.0f - (nearest - 30) / 290.0f);
        }
    }

    // ---------- input ----------
    int aimNow() const { int b = padAiming ? (int)std::lround(padAim) : aimBandFromY(toWorld(mx, my).y);   // Sammy: the pointer's height aims
        return std::max(2, b); }   // (Quagmire 3: the top is band 2, straight up; band 1 leans forward again)   // Sammy: the pointer's height aims
    void selectTool(Tool t) {
        if (drafting) finishFloor();
        if (padPending >= 0 && t != T_PAD) { cancelPad(); }
        tool = t; sel = Sel();
    }
    void cancelPad() { if (padPending >= 0 && padPending < (int)L.pads.size()) { L.pads.erase(L.pads.begin() + padPending); changed(); } padPending = -1; }
    void deleteSel() {
        if (sel.k == Sel::NONE) return;
        pushUndo();
        if (sel.k == Sel::FLOOR) L.floors.erase(L.floors.begin() + sel.i);
        else if (sel.k == Sel::POINT) { auto& f = L.floors[sel.i]; if (f.pts.size() > 2) f.pts.erase(f.pts.begin() + sel.p); else L.floors.erase(L.floors.begin() + sel.i); }
        else if (sel.k == Sel::ITEM) L.items.erase(L.items.begin() + sel.i);
        else if (sel.k == Sel::ENEMY) L.enemies.erase(L.enemies.begin() + sel.i);
        else if (sel.k == Sel::EXIT) L.exit = {-1, -1};
        else if (sel.k == Sel::LADDER) L.ladders.erase(L.ladders.begin() + sel.i);
        else if (sel.k == Sel::LIFT) { L.lifts.erase(L.lifts.begin() + sel.i);
            if (L.lock.liftT == sel.i) L.lock.liftT = -1; else if (L.lock.liftT > sel.i) L.lock.liftT--; }
        else if (sel.k == Sel::WALL) { L.walls.erase(L.walls.begin() + sel.i);
            if (L.lock.wallT == sel.i) L.lock.wallT = -1; else if (L.lock.wallT > sel.i) L.lock.wallT--; }
        else if (sel.k == Sel::BAR) L.bars.erase(L.bars.begin() + sel.i);
        else if (sel.k == Sel::WHEEL) L.wheels.erase(L.wheels.begin() + sel.i);
        else if (sel.k == Sel::SIGN) L.signs.erase(L.signs.begin() + sel.i);
        else if (sel.k == Sel::LOCK) L.lock = Lock();
        else if (sel.k == Sel::ACID) L.acid.on = false;
        else if (sel.k == Sel::PAD) { int pr = L.pads[sel.i].pair; L.pads.erase(std::remove_if(L.pads.begin(), L.pads.end(), [&](const Pad& p) { return p.pair == pr; }), L.pads.end()); }
        else { undo.pop_back(); return; }                                // the start can't be deleted
        sel = Sel(); changed();
    }
    void nudge(float dx, float dy) {
        if (sel.k == Sel::NONE) return;
        pushUndo(); moveSel(dx, dy);
        if (sel.k == Sel::ENEMY) { settleEnemy(L.enemies[sel.i]); fitWalk(L.enemies[sel.i], false); }   // (arrow keys move it along; it stays on a floor)
        if (sel.k == Sel::FLOOR || sel.k == Sel::POINT) fitAllWalks(true);
        changed();
    }
    // what stands on a floor stays standing on one: Sammy's enemies walk the floor they were put on, to its ends; one
    // that isn't on a floor has none to walk (it would wander off and float), and items sit on floors too
    static bool floorYAt(const Floor& F, float x, float& y) {
        for (auto& sg : F.segs) { float x1 = std::min(sg.x1, sg.x2), x2 = std::max(sg.x1, sg.x2);
            if (x < x1 || x > x2 || std::fabs(sg.tx) < 0.2f) continue; y = sg.y1 + (x - sg.x1) / sg.tx * sg.ty; return true; }
        return false;
    }
    float enemyMidX(const Enemy& e) const { QR b = placedBox(e); return e.x + (b.r - b.l) / 2.0f; }
    bool standsOn(const Enemy& e, const Floor& F) const {        // standing on (or for a bat, hanging under) this floor
        const EnemyInfo* in = enemyInfo(e.type); if (!in || !in->onFloor) return false;
        float y; return floorYAt(F, enemyMidX(e), y) && std::fabs(std::round(y) + in->placeA - e.y) < 1.5f;
    }
    bool itemOn(const Item& it, const Floor& F) const { float y; QR b = itemBox(it); return floorYAt(F, (b.l + b.r) / 2.0f, y) && std::fabs(std::round(y) - b.b) < 1.5f; }
    void settleEnemy(Enemy& e) {                                // onto the floor under it (a bat: under the floor above it)
        const EnemyInfo* in = enemyInfo(e.type); if (!in || !in->onFloor) return;
        Vec2 c{enemyMidX(e), e.y - in->placeA}; float y;
        if (e.type == 7 || e.type == 10) { if (floorAbove({c.x, c.y + 10}, 400, y)) e.y = std::round(y) + in->placeA; }
        else if (floorBelow({c.x, c.y - 10}, 480, y) || floorBelow({c.x, -100}, 2000, y)) e.y = std::round(y) + in->placeA;
    }
    void settleItem(Item& it) {
        QR b = itemBox(it); float y, cx = (b.l + b.r) / 2.0f;
        if (floorBelow({cx, (float)b.b - 10}, 480, y) || floorBelow({cx, -100}, 2000, y)) it.p.y += std::round(y) - b.b;
    }
    // the red bird's and somersaulter's walks: as long as their floor (Sammy's own levels set them so)
    void patrolWorld(std::vector<Plat>& plats, std::vector<Plat>& bars, std::vector<QR>& walls) const {
        plats = levelPlats(L); bars = barPlats(L); walls.clear();
        for (size_t i = 0; i < 8; i++) { if (i < L.walls.size()) { const Wall& w = L.walls[i]; int x = (int)std::lround(w.x); walls.push_back(mkRect(x, (int)std::lround(w.top), x + 8, (int)std::lround(w.bot))); } else walls.push_back(QR()); }
    }
    bool fitWalk(Enemy& e, bool onlyIfTooLong) {               // true if changed
        std::vector<Plat> plats, bars; std::vector<QR> walls; patrolWorld(plats, bars, walls);
        int n = enemyFitWalk(e, plats, &bars, &walls); if (n < 2) return false;
        if (onlyIfTooLong && e.wA >= 2 && e.wA <= n) return false;
        if (e.wA == n) return false;
        e.wA = n; return true;
    }
    int fitAllWalks(bool onlyIfTooLong) { int k = 0; for (auto& e : L.enemies) if (fitWalk(e, onlyIfTooLong)) k++; return k; }
    void moveSel(float dx, float dy) {
        if (sel.k == Sel::FLOOR) {                              // a floor carries what stands on it
            for (auto& e : L.enemies) if (standsOn(e, L.floors[sel.i])) { e.x += dx; e.y += dy; }
            for (auto& it : L.items) if (itemOn(it, L.floors[sel.i])) { it.p.x += dx; it.p.y += dy; }
        }
        if (sel.k == Sel::START) { L.start.x += dx; L.start.y += dy; }
        if (sel.k == Sel::EXIT) { L.exit.x += dx; L.exit.y += dy; }
        else if (sel.k == Sel::FLOOR) for (auto& p : L.floors[sel.i].pts) { p.x += dx; p.y += dy; }
        else if (sel.k == Sel::POINT) { L.floors[sel.i].pts[sel.p].x += dx; L.floors[sel.i].pts[sel.p].y += dy; }
        else if (sel.k == Sel::ITEM) { L.items[sel.i].p.x += dx; L.items[sel.i].p.y += dy; }
        else if (sel.k == Sel::PAD) { L.pads[sel.i].p.x += dx; L.pads[sel.i].p.y += dy; }
        else if (sel.k == Sel::LADDER) { L.ladders[sel.i].x += dx; }
        else if (sel.k == Sel::LIFT) { Lift& d = L.lifts[sel.i]; d.x += dx; d.y += dy; float m = d.horiz ? dx : dy; d.lo += (int)std::lround(m); d.hi += (int)std::lround(m); }
        else if (sel.k == Sel::ENEMY) { L.enemies[sel.i].x += dx; L.enemies[sel.i].y += dy; }
        else if (sel.k == Sel::WALL) { Wall& d = L.walls[sel.i]; d.x += dx; d.top += dy; d.bot += dy; }
        else if (sel.k == Sel::BAR) { Bar& b = L.bars[sel.i]; b.l += dx; b.r += dx; b.y += dy; }
        else if (sel.k == Sel::WHEEL) { L.wheels[sel.i].x += dx; L.wheels[sel.i].y += dy; }
        else if (sel.k == Sel::SIGN) { L.signs[sel.i].x += dx; L.signs[sel.i].y += dy; }
        else if (sel.k == Sel::LOCK) { L.lock.x += dx; L.lock.y += dy; }
        else if (sel.k == Sel::ACID) {                                  // its lines move up and down (it stops above where it starts)
            if (sel.p == 0) L.acid.start = std::max(L.acid.stop + 10, std::min((float)kLevelH + 20, L.acid.start + dy));
            else L.acid.stop = std::max(0.0f, std::min(L.acid.start - 10, L.acid.stop + dy)); }
    }

    void mouseDown(int button, bool dbl) {
        // panel buttons
        // (not while playing: the panel isn't shown then, and a click is a throw. Its buttons used to stay live,
        // invisible, so a throw over where "next level" had been swapped the level under the game)
        if (!playing) for (auto& b : buttons) if (mx >= b.rc.x && my >= b.rc.y && mx < b.rc.x + b.rc.w && my < b.rc.y + b.rc.h) { pressButton(b.id); return; }
        if (quizUp()) {                                     // a white twin's question: a click on an answer gives it
            for (size_t i = 0; i < quizRows.size(); i++) { const SDL_FRect& q = quizRows[i];
                if (mx >= q.x && mx < q.x + q.w && my >= q.y && my < q.y + q.h) { quizSel = (int)i; quizAnswer(); signClick = true; } }
            return;
        }
        if (playing && sam.signNow >= 0) { if (!msgLocked()) { sam.signNow = -1; signClick = true; } return; }   // a click also goes on from a sign's message
        if (playing) { if (button == SDL_BUTTON_LEFT) { fireQ = true; padAiming = false; } return; }
        if (!inField(mx, my)) return;
        Vec2 w = mouseWorld(false), ws = mouseWorld(true);
        if (button == SDL_BUTTON_RIGHT) { if (drafting) finishFloor(); else if (padPending >= 0) cancelPad(); return; }
        switch (tool) {
        case T_SELECT: {
            sel = hitTest(w);
            if (dbl && sel.k == Sel::FLOOR) {                              // double-click a floor: add a bend point there
                auto& f = L.floors[sel.i]; float best = 1e9f; size_t at = 0;
                for (size_t i = 0; i + 1 < f.pts.size(); i++) { Seg s{f.pts[i].x, f.pts[i].y, f.pts[i + 1].x, f.pts[i + 1].y, 0, 0, 0}; float dx = s.x2 - s.x1, dy = s.y2 - s.y1; s.len = std::max(1e-3f, std::hypot(dx, dy)); s.tx = dx / s.len; s.ty = dy / s.len; float d = distSeg(w, s); if (d < best) { best = d; at = i + 1; } }
                pushUndo(); f.pts.insert(f.pts.begin() + at, w); changed(); sel = {Sel::POINT, sel.i, (int)at}; setStatus("Point added - drag it to bend the floor");
                return;
            }
            if (sel.k != Sel::NONE) { dragging = true; dragMoved = false; dragFrom = (sel.k == Sel::POINT) ? ws : w; dragUndo = L.save(); }
            break;
        }
        case T_FLOOR:
            if (dbl && drafting) { finishFloor(); return; }
            if (!drafting) { drafting = true; draft.clear(); draftFree = false; }
            if (draft.empty() || std::hypot(draft.back().x - ws.x, draft.back().y - ws.y) > 2) draft.push_back(ws);
            pressing = true;
            break;
        case T_START: pushUndo(); { float y; L.start = floorBelow(w, 200, y) ? Vec2{w.x, y - 4} : w; } changed(); break;
        case T_GOAL: {                                                // the exit teleporter: its dome hangs over the floor clicked
            float y; if (!floorBelow(w, 200, y)) { setStatus("Click just above a floor: the exit hangs over it"); break; }
            pushUndo(); L.exit = {ws.x, y}; changed(); setStatus("Exit placed: in play, stand under it and press Q");
            break;
        }
        case T_LADDER: {                                              // between the floor at (or just above) the click and the next one down
            float top, bot;
            if (!floorAbove(w, 400, top)) { setStatus("Click on a floor, or just under one: the ladder goes down from it"); break; }
            if (!floorBelow({w.x, top + 20}, 470, bot)) { setStatus("There is no floor below that one for the ladder to reach"); break; }
            pushUndo(); Ladder d; d.x = std::round(ws.x - 9); d.yTop = top; d.yBot = bot;
            L.ladders.push_back(d); changed(); sel = {Sel::LADDER, (int)L.ladders.size() - 1, -1};
            setStatus("Ladder placed: W climbs it (standing in front of it), S climbs down from the top");
            break;
        }
        case T_LIFT: {                                                // a lift going across, 60 px each way of where it starts
            if ((int)L.lifts.size() >= kMaxLifts) { setStatus("Sammy has room for 5 lifts in a level"); break; }
            pushUndo(); Lift d; d.x = std::round(ws.x - 15); d.y = std::round(ws.y - 3);
            d.lo = (int)std::max(0.0f, d.x - 60); d.hi = (int)std::min((float)kLevelW, d.x + 31 + 60);
            L.lifts.push_back(d); changed(); sel = {Sel::LIFT, (int)L.lifts.size() - 1, -1};
            setStatus("Lift placed: X makes it go up and down, W wide, 9 / 0 speed, - / = how far it goes");
            break;
        }
        case T_WHEEL: {                                               // (Quagmire 3) a carousel turning about the click
            pushUndo(); Wheel c; c.x = std::round(ws.x); c.y = std::round(ws.y);
            L.wheels.push_back(c); changed(); sel = {Sel::WHEEL, (int)L.wheels.size() - 1, -1};
            setStatus("Carousel placed: 9 / 0 speed (and direction), - / = size, Shift - / = arms, Z wide platforms, X turns it the other way");
            break;
        }
        case T_WALL: {                                                // from the click down to the floor below (or 100 px)
            if ((int)L.walls.size() >= kMaxWalls) { setStatus("Sammy has room for 8 walls in a level"); break; }
            float y; pushUndo(); Wall d; d.x = std::round(ws.x - 4); d.top = std::round(ws.y);
            d.bot = floorBelow({w.x, w.y + 10}, 470, y) ? std::round(y) : d.top + 100;
            L.walls.push_back(d); changed(); sel = {Sel::WALL, (int)L.walls.size() - 1, -1};
            setStatus("Wall placed: X makes it a thin rail (rocks pass it) or a pillar (they break); - / = its height");
            break;
        }
        case T_BAR: {
            if ((int)L.bars.size() >= kMaxBars) { setStatus("Sammy has room for 6 bars in a level"); break; }
            pushUndo(); Bar b; b.l = std::round(ws.x - 50); b.r = b.l + 100; b.y = std::round(ws.y);
            L.bars.push_back(b); changed(); sel = {Sel::BAR, (int)L.bars.size() - 1, -1};
            setStatus("Bar placed: Sammy grabs it with his arm up (Q while jumping); - / = its length");
            break;
        }
        case T_TRAP: {                                                // a trapdoor in the floor clicked (or take one away)
            int fi = -1; float best = 1e9f;
            for (size_t i = 0; i < L.floors.size(); i++) for (auto& s : L.floors[i].segs) { float d = distSeg(w, s); if (d < best) { best = d; fi = (int)i; } }
            if (fi < 0 || best > 12) { setStatus("Click on a floor to put a trapdoor in it"); break; }
            pushUndo(); auto& tr = L.floors[fi].traps; float x = std::round(ws.x - 9);
            auto it = std::find_if(tr.begin(), tr.end(), [&](float v) { return w.x >= v - 6 && w.x <= v + 24; });
            auto& seen = L.floors[fi].trapSeen; seen.resize(tr.size(), false);
            if (it != tr.end() && (SDL_GetModState() & KMOD_SHIFT)) {          // Shift-click: hidden <-> shows (a worn patch)
                size_t k = (size_t)(it - tr.begin()); seen[k] = !seen[k];
                setStatus(seen[k] ? "Trapdoor shows: a darker worn patch with two rivets gives it away" : "Trapdoor hidden, as in Sammy"); }
            else if (it != tr.end()) { seen.erase(seen.begin() + (it - tr.begin())); tr.erase(it); setStatus("Trapdoor taken away"); }
            else if (tr.size() >= 3) { undo.pop_back(); setStatus("Sammy has room for 3 trapdoors in a floor"); break; }
            else { tr.push_back(x); seen.push_back(false); setStatus("Trapdoor (hidden): it drops open when anything rolls onto it. Shift-click it to let it show"); }
            changed(); break;
        }
        case T_SIGN: {
            if ((int)L.signs.size() >= kMaxSigns) { setStatus("Sammy has room for 5 signs in a level"); break; }
            float y; if (!floorBelow(w, 120, y)) { setStatus("Click just above a floor: the sign hangs over it"); break; }
            pushUndo(); Sign g; g.x = std::round(ws.x - 4); g.y = std::round(y); g.text = "Hello!";
            L.signs.push_back(g); changed(); sel = {Sel::SIGN, (int)L.signs.size() - 1, -1}; startSignEdit();
            break;
        }
        case T_LOCK: {
            float y; if (!floorBelow(w, 120, y)) { setStatus("Click just above a floor: the lock's buttons go over it"); break; }
            pushUndo(); bool had = L.lock.on; Lock k = L.lock; k.on = true; k.x = std::round(ws.x - 5); k.y = std::round(y);
            if (!had) { k.colours = {1, 2, 3}; k.len = 3; k.kinds = 3; k.liftT = k.wallT = -1; }
            L.lock = k; changed(); sel = {Sel::LOCK, 0, -1};
            setStatus("Code lock: 9 / 0 buttons, - / = code length, X what it opens (a lift appears or a wall goes)");
            break;
        }
        case T_BOOST: case T_FUEL: {                                   // (it sits on the floor under the pointer, as in Sammy)
            pushUndo(); Item it; it.type = tool == T_BOOST ? ITEM_BOOST : itemType; float y;
            QR b0 = itemBox(Item{it.type, {0, 0}}); float h = (float)(b0.b - b0.t);
            it.p = floorBelow(w, 200, y) ? Vec2{ws.x, std::round(y) - h / 2} : w;
            L.items.push_back(it); changed(); sel = {Sel::ITEM, (int)L.items.size() - 1, -1};
            setStatus(std::string(itemLabel(it.type)) + " placed - " + itemAbout(it.type)); break;
        }
        case T_PAD: {
            float y; Pad p; p.p = floorBelow(w, 120, y) ? Vec2{ws.x, y} : w;
            if (padPending < 0) { pushUndo(); p.pair = L.nextPair(); L.pads.push_back(p); padPending = (int)L.pads.size() - 1; setStatus("Now click where pad " + std::to_string(p.pair) + " leads to"); }
            else { p.pair = L.pads[padPending].pair; L.pads.push_back(p); padPending = -1; setStatus("Pads " + std::to_string(p.pair) + " linked - each one leads to the other"); }
            changed(); break;
        }
        case T_ENEMY: {
            const EnemyInfo* in = enemyInfo(enemyType); if (!in) break;
            pushUndo(); Enemy e; e.type = enemyType; e.w6 = in->w6; e.wA = in->wA; setEnemyFacing(e, true);
            QR b0 = placedBox(e); int bw = b0.r - b0.l, bh = std::max(1, b0.b - b0.t);
            float y; e.x = std::round(ws.x - bw / 2.0f);
            if (e.type == 7 || e.type == 10) e.y = floorAbove(w, 200, y) ? std::round(y) + in->placeA : std::round(w.y);          // bats hang under a floor
            else if (in->onFloor) e.y = floorBelow(w, 200, y) ? std::round(y) + in->placeA : std::round(w.y - bh / 2.0f);
            else if (e.type == 21) e.y = 0;                                                                       // icicles hang from the top
            else e.y = std::round(w.y - bh / 2.0f);
            if (e.type == 20) e.wA = (int)e.y;
            L.build(); fitWalk(e, false);                           // (a red bird / somersaulter walks its whole floor)
            if (e.type == kGhostType) e.text = "Who goes there?|A friend|A foe";
            L.enemies.push_back(e); changed(); sel = {Sel::ENEMY, (int)L.enemies.size() - 1, -1};
            setStatus(std::string(in->name) + " placed - " + in->about);
            if (e.type == kGhostType) startQuizEdit();
            break;
        }
        case T_ERASE: { Sel s = hitTest(w); if (s.k != Sel::NONE && s.k != Sel::START) { sel = s; if (sel.k == Sel::POINT) sel.k = Sel::FLOOR; deleteSel(); } break; }
        default: break;
        }
    }
    void mouseMove() {
        if (quizUp()) { for (size_t i = 0; i < quizRows.size(); i++) { const SDL_FRect& q = quizRows[i];   // (the answer under the pointer)
            if (mx >= q.x && mx < q.x + q.w && my >= q.y && my < q.y + q.h) quizSel = (int)i; } }
        if (playing) return;
        if (tool == T_FLOOR && drafting && pressing) {                     // dragging while drawing: a freehand curve
            Vec2 w = mouseWorld(false);
            if (std::hypot(draft.back().x - w.x, draft.back().y - w.y) >= 6) { draft.push_back(w); draftFree = true; }
        }
        if (dragging) {
            Vec2 w = mouseWorld(sel.k == Sel::POINT);
            float dx = w.x - dragFrom.x, dy = w.y - dragFrom.y;
            if (dx || dy) { moveSel(dx, dy); dragFrom = w; dragMoved = true; L.build(); }
        }
    }
    void mouseUp() {
        pressing = false; signClick = false;
        if (dragging) {
            dragging = false;
            if (dragMoved) {
                if (sel.k == Sel::ENEMY && sel.i < (int)L.enemies.size()) { settleEnemy(L.enemies[sel.i]); fitWalk(L.enemies[sel.i], false); }
                if (sel.k == Sel::FLOOR || sel.k == Sel::POINT) fitAllWalks(true);   // (a shorter floor: shorter walks)
                if (sel.k == Sel::ITEM && sel.i < (int)L.items.size()) settleItem(L.items[sel.i]);
                undo.push_back(dragUndo); redo.clear(); changed();
            }
        }
    }

    enum { B_ITEM0 = 400, B_ENEMY0 = 300, B_TOOL0 = 100, B_PLAY = 1, B_SAVE, B_NEW, B_PREV, B_NEXT, B_RENAME, B_UNDO, B_REDO, B_SNAP, B_SMOOTH, B_HELP, B_FOLDER, B_BG, B_TILES, B_ACID, B_ORDER, B_ORD_SAVE, B_ORD_CANCEL, B_ORD_LOOK };
    void pressButton(int id) {
        if (id >= B_TOOL0 && id < B_TOOL0 + T_COUNT) { selectTool((Tool)(id - B_TOOL0)); return; }
        if (id >= B_ITEM0 && id < B_ITEM0 + kItemPaletteN) { itemType = kItemPalette[id - B_ITEM0]; if (tool != T_FUEL) selectTool(T_FUEL); return; }
        if (id >= B_ENEMY0 && id < B_ENEMY0 + kEnemyTypeCount) { enemyType = kEnemyTypes[id - B_ENEMY0].type; if (tool != T_ENEMY) selectTool(T_ENEMY); return; }
        switch (id) {
        case B_PLAY: if (playing) stopPlay(); else startPlay(false); break;
        case B_SAVE: save(); break;
        case B_NEW: newLevel(); break;
        case B_PREV: autosave(); openLevel(cur - 1); break;
        case B_NEXT: autosave(); openLevel(cur + 1); break;
        case B_RENAME: startRename(); break;
        case B_UNDO: doUndo(); break;
        case B_REDO: doRedo(); break;
        case B_SNAP: snap = !snap; break;
        case B_SMOOTH: smoothSel(); break;
        case B_HELP: help = !help; break;
        case B_FOLDER: setStatus("Levels are in " + levelDir.string()); break;
        case B_ORDER: ordOpenScreen(); break;
        case B_ORD_SAVE: ordSave(); break;
        case B_ORD_CANCEL: ordClose(); setStatus("Order unchanged"); break;
        case B_ORD_LOOK: ordLook = !ordLook; break;
        case B_BG: nextBackground(); break;
        case B_TILES: pushUndo(); L.tiles = L.tiles % kTileSets + 1; changed(); break;
        case B_ACID: pushUndo(); L.acid.on = !L.acid.on; if (L.acid.on) { L.acid = Acid(); L.acid.on = true; sel = {Sel::ACID, 0, 1}; } else if (sel.k == Sel::ACID) sel = Sel();
            changed(); setStatus(L.acid.on ? "Rising acid on - drag its two lines to set where it starts and stops; 9 / 0 delay, - / = speed" : "Rising acid off"); break;
        }
    }
    void nextBackground(int step = 1) {                         // 1-10 Sammy's own, 11-32 Quagmire 3's
        pushUndo(); L.background = (L.background - 1 + step + kBackgroundCount) % kBackgroundCount + 1; dirty = true;
        const char* nm = Look::backgroundName(L.background);
        setStatus("Background " + std::to_string(L.background) + (*nm ? std::string(": ") + nm + " (Quagmire 3's own)" : std::string(" (Sammy's own: he uses 1 for levels 1-5, 2 for 6-10, then one per ten levels)"))); }
    void smoothSel() {
        if (sel.k != Sel::FLOOR && sel.k != Sel::POINT) { setStatus("Select a floor first, then press M to smooth it"); return; }
        pushUndo(); smooth(L.floors[sel.i].pts); sel = {Sel::FLOOR, sel.i, -1}; changed(); setStatus("Floor smoothed");
    }
    void startRename() { if (playing) return; renaming = true; signEdit = -1; nameEdit = L.name; SDL_StartTextInput(); }
    void startQuizEdit() {                                  // a white twin's question, then its answers, one at a time
        if (playing || sel.k != Sel::ENEMY || L.enemies[sel.i].type != kGhostType) return;
        quizEdit = sel.i; quizStep = 0; quizDraft = quizParts(L.enemies[sel.i]); quizDraft.resize(5);
        renaming = true; signEdit = -1; nameEdit = quizDraft[0]; SDL_StartTextInput();
    }
    void quizNext() {                                       // Enter: this part is kept; on to the next (an empty answer after two ends it)
        for (auto& c : nameEdit) if (c == '|') c = '/';
        int answers = 0; for (int i = 1; i < quizStep; i++) if (!quizDraft[i].empty()) answers++;
        if (quizStep >= 1 && nameEdit.empty() && answers < 2) { setStatus("He needs at least two answers"); return; }
        quizDraft[quizStep] = nameEdit;
        bool done = quizStep == 4 || (quizStep >= 3 && nameEdit.empty());
        if (!done) { quizStep++; nameEdit = quizDraft[quizStep]; return; }
        std::string t = quizDraft[0]; int n = 0;
        for (int i = 1; i < 5; i++) { if (quizDraft[i].empty()) break; t += "|" + quizDraft[i]; n++; }
        if (quizEdit >= 0 && quizEdit < (int)L.enemies.size()) {
            pushUndo(); Enemy& e = L.enemies[quizEdit]; e.text = t; e.w6 = std::max(1, std::min(n, e.w6)); changed();
            setStatus("Question saved - 9 / 0 picks which answer is right (now answer " + std::to_string(e.w6) + ")");
        }
        renaming = false; quizEdit = -1; SDL_StopTextInput();
    }
    void startSignEdit() { if (playing || sel.k != Sel::SIGN) return; renaming = true; signEdit = sel.i; nameEdit = L.signs[sel.i].text; SDL_StartTextInput(); }

    void key(SDL_Keycode k, Uint16 mod, bool down, bool repeat) {
        bool cmd = (mod & (KMOD_GUI | KMOD_CTRL)) != 0, shift = (mod & KMOD_SHIFT) != 0;
        if (renaming) {
            if (!down) return;
            if (quizEdit >= 0 && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) { quizNext(); return; }
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                renaming = false; SDL_StopTextInput();
                if (signEdit >= 0) { if (signEdit < (int)L.signs.size()) { pushUndo(); L.signs[signEdit].text = nameEdit; changed(); } signEdit = -1; }
                else renameLevel(nameEdit);
            }
            else if (k == SDLK_ESCAPE) { renaming = false; signEdit = -1; quizEdit = -1; SDL_StopTextInput(); }
            else if (k == SDLK_BACKSPACE && !nameEdit.empty()) nameEdit.pop_back();
            return;
        }
        if (ordOpen) {                                                      // (Quagmire 3) the Order Levels screen: Esc cancels, Cmd S saves
            if (down && k == SDLK_ESCAPE) { ordClose(); setStatus("Order unchanged"); }
            else if (down && cmd && k == SDLK_s) ordSave();
            return;
        }
        if (down && !repeat && cmd && k == SDLK_o && !playing && !switchUI) { ordOpenScreen(); return; }
        if (down && !repeat && ((cmd && k == SDLK_f) || k == SDLK_F11)) {      // full screen on/off
            bool fsNow = (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
            SDL_SetWindowFullscreen(win, fsNow ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); return;
        }
        if (quizUp()) {                                                     // a white twin's question: up / down picks, Enter / Space / Q answers
            if (down) {
                if (k == SDLK_UP || k == SDLK_w) quizMove(-1);
                else if (k == SDLK_DOWN || k == SDLK_s) quizMove(1);
                else if (!repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE || k == SDLK_q)) { quizAnswer(); signKey = k; }
                return;
            }
        }                                                                   // (a key let go still lets go: below)
        else if (playing && sam.signNow >= 0 && down) {                     // a sign's message is up: any key goes on
            if (!repeat && !msgLocked()) { sam.signNow = -1; signKey = k; }   // (that press is the message's: the game doesn't see
            return;                                                         //  that key until it is let go, as in Sammy)
        }
        // (Quagmire 3) a key let go while a message was up still counts as let go: before, it was lost, and the game
        // went on thinking it held (Q held: he read the sign again and again; a direction: he stood pushing)
        if (signKey && k == signKey) { if (down) return; signKey = 0; }
        if (playing) {
            bool* h = nullptr;
            if (k == SDLK_a || k == SDLK_LEFT) h = &held.left;              // Sammy's own default keys: A D S W, Space, Q
            else if (k == SDLK_d || k == SDLK_RIGHT) h = &held.right;
            else if (k == SDLK_w || k == SDLK_UP) h = &held.up;
            else if (k == SDLK_s || k == SDLK_DOWN) h = &held.down;
            if (h) { *h = down; return; }
            if (k == SDLK_SPACE) held.jumpHeld = down;                      // held keys: Sammy polls them every tick
            if (k == SDLK_q) held.rotorHeld = down;
            if (!down || repeat) return;
            if (k == SDLK_SPACE) jumpQ = true;
            else if (k == SDLK_q) rotorQ = true;
            else if (k == SDLK_r && !campaign) { lastTrail = sam.trail; sam = newSammy(L); deadT = 0; playFrames = 0; }
            else if (k == SDLK_ESCAPE || k == SDLK_p || k == SDLK_TAB) stopPlay();
            return;
        }
        if (!down) return;
        if (cmd) {
            if (k == SDLK_s) save();
            else if (k == SDLK_z && shift) doRedo();
            else if (k == SDLK_z) doUndo();
            else if (k == SDLK_y) doRedo();
            else if (k == SDLK_n) newLevel();
            return;
        }
        for (int t = 0; t < T_COUNT; t++) if (k == kToolSym[t]) { if (t == T_BOOST && !P.momentum) return; selectTool((Tool)t); return; }
        switch (k) {
        case SDLK_p: case SDLK_TAB: startPlay(shift); break;
        case SDLK_RETURN: case SDLK_KP_ENTER: if (drafting) finishFloor(); break;
        case SDLK_ESCAPE: if (drafting) { draft.clear(); drafting = false; } else if (padPending >= 0) cancelPad(); else sel = Sel(); break;
        case SDLK_DELETE: case SDLK_BACKSPACE: if (drafting && !draft.empty()) { draft.pop_back(); if (draft.empty()) drafting = false; } else deleteSel(); break;
        case SDLK_m: smoothSel(); break;
        case SDLK_g: snap = !snap; setStatus(snap ? "Snap to grid on (10 px)" : "Snap to grid off"); break;
        case SDLK_l: showTrail = !showTrail; break;
        case SDLK_k: nextBackground(shift ? -1 : 1); break;   // (Shift+K: back)
        case SDLK_x: if (sel.k == Sel::ENEMY) { pushUndo(); L.enemies[sel.i].face = L.enemies[sel.i].face ? 0 : 1; changed(); }
            else if (sel.k == Sel::LIFT) {                                 // across <-> up and down (the travel goes with it)
                pushUndo(); Lift& d = L.lifts[sel.i]; QR b = liftBox(d); int before = d.horiz ? b.l - d.lo : b.t - d.lo, after = d.horiz ? d.hi - b.r : d.hi - b.b;
                d.horiz = !d.horiz; b = liftBox(d);
                if (d.horiz) { d.lo = b.l - before; d.hi = b.r + after; } else { d.lo = b.t - before; d.hi = b.b + after; }
                changed(); }
            else if (sel.k == Sel::WALL && shift) {                        // (Quagmire 3) Shift+X: plain, locked (a key opens it), a target gate, an enemy gate
                pushUndo(); Wall& d = L.walls[sel.i]; d.lock = (d.lock + 1) % 4; changed();
                setStatus(d.lock == 1 ? "Locked wall: Sammy with a key opens it by rolling into it" : d.lock == 2 ? "Target gate: it opens when every target in the level is lit (and any gold ninja is down)" : d.lock == 3 ? "Enemy gate: it opens when every enemy that can be killed is gone (red twins and blue hunters too)" : "A plain wall"); }
            else if (sel.k == Sel::WALL) { pushUndo(); L.walls[sel.i].style = L.walls[sel.i].style ? 0 : 1; changed(); setStatus(L.walls[sel.i].style ? "Pillar: rocks break on it" : "Rail: rocks pass through it"); }
            else if (sel.k == Sel::WHEEL) { pushUndo(); L.wheels[sel.i].speed = -L.wheels[sel.i].speed; changed(); setStatus(L.wheels[sel.i].speed >= 0 ? "Turns clockwise" : "Turns anticlockwise"); }
            else if (sel.k == Sel::FLOOR || sel.k == Sel::POINT) { pushUndo(); auto& f = L.floors[sel.i]; f.style = f.style ? 0 : 1; changed(); setStatus(f.style ? "Floor: rocks pass through it" : "Solid floor: rocks break on it"); }
            else if (sel.k == Sel::LOCK) {                                 // what the lock opens: nothing, a lift (appears), a wall (goes)
                pushUndo(); Lock& kk = L.lock; int n = 1 + (int)L.lifts.size() + (int)L.walls.size();
                int cur = kk.liftT >= 0 ? 1 + kk.liftT : kk.wallT >= 0 ? 1 + (int)L.lifts.size() + kk.wallT : 0; cur = (cur + 1) % n;
                kk.liftT = kk.wallT = -1; if (cur >= 1 && cur <= (int)L.lifts.size()) kk.liftT = cur - 1; else if (cur > (int)L.lifts.size()) kk.wallT = cur - 1 - (int)L.lifts.size();
                changed(); }
            break;
        case SDLK_z: if (sel.k == Sel::LIFT) { pushUndo(); Lift& d = L.lifts[sel.i]; d.wide = !d.wide; if (d.horiz) d.hi += d.wide ? 31 : -31; changed(); }
            else if (sel.k == Sel::WHEEL) { pushUndo(); L.wheels[sel.i].wide = !L.wheels[sel.i].wide; changed(); }
            break;
        case SDLK_y: pushUndo(); L.tiles = L.tiles % kTileSets + 1; changed(); setStatus("Platform style " + std::to_string(L.tiles) + " of " + std::to_string(kTileSets) + (L.tiles <= 5 ? " (Sammy's)" : " (Quagmire 3's)")); break;
        case SDLK_9: case SDLK_0:
            if (sel.k == Sel::ENEMY) { pushUndo(); auto& e = L.enemies[sel.i]; e.w6 += (k == SDLK_9 ? -1 : 1) * ((e.type == 4 || e.type == 8) ? 5 : 1); if (e.type == 4) e.w6 = std::max(30, e.w6);
                if (e.type == kGhostType) { int n = std::max(1, (int)quizParts(e).size() - 1); e.w6 = std::max(1, std::min(n, e.w6)); }
                changed(); }
            else if (sel.k == Sel::LIFT) {                                  // speed 1-4 px a tick; 0 turns it round
                pushUndo(); Lift& d = L.lifts[sel.i]; int s = std::abs(d.speed), dir = d.speed < 0 ? -1 : 1;
                if (k == SDLK_0) s = std::min(4, s + 1); else if (s > 1) s--; else dir = -dir;
                d.speed = s * dir; changed(); }
            else if (sel.k == Sel::SIGN) { pushUndo(); auto& gg = L.signs[sel.i]; gg.type = (gg.type + (k == SDLK_0 ? 0 : 3)) % 5 + 1; changed(); }   // (4, 5: Quagmire 3's message signs)
            else if (sel.k == Sel::WHEEL) { pushUndo(); auto& c = L.wheels[sel.i]; c.speed = std::max(-360, std::min(360, c.speed + (k == SDLK_0 ? 5 : -5))); changed(); }
            else if (sel.k == Sel::ACID) { pushUndo(); L.acid.delay = std::max(0, std::min(60, L.acid.delay + (k == SDLK_9 ? -1 : 1))); changed(); }
            else if (sel.k == Sel::LOCK) {                                  // 2-5 buttons
                pushUndo(); auto& c = L.lock.colours; if (k == SDLK_0 && c.size() < 5) c.push_back((int)c.size() + 1); else if (k == SDLK_9 && c.size() > 2) c.pop_back();
                L.lock.kinds = (int)c.size(); changed(); }
            break;
        case SDLK_MINUS: case SDLK_EQUALS:
            if (sel.k == Sel::ITEM && L.items[sel.i].type != ITEM_BOOST) {   // a placed item: what it is (it stays on its floor)
                pushUndo(); Item& it = L.items[sel.i]; QR b = itemBox(it); int i = 0; while (i < kItemPaletteN && kItemPalette[i] != it.type) i++;
                it.type = kItemPalette[(i + (k == SDLK_MINUS ? kItemPaletteN - 1 : 1)) % kItemPaletteN];
                QR b2 = itemBox(it); it.p.y += (float)(b.b - b2.b); changed(); setStatus(std::string(itemLabel(it.type)) + " - " + itemAbout(it.type)); }
            else if (tool == T_FUEL && sel.k != Sel::ENEMY && sel.k != Sel::LIFT && sel.k != Sel::WALL && sel.k != Sel::BAR) {
                int i = 0; while (i < kItemPaletteN && kItemPalette[i] != itemType) i++; itemType = kItemPalette[(i + (k == SDLK_MINUS ? kItemPaletteN - 1 : 1)) % kItemPaletteN]; }
            else if (sel.k == Sel::ENEMY) { pushUndo(); auto& e = L.enemies[sel.i]; e.wA += k == SDLK_MINUS ? -1 : 1; if (e.type == 3 || e.type == 1) e.wA = std::max(2, e.wA);
                Enemy t = e; if (fitWalk(t, true)) { e.wA = t.wA; setStatus("That's as far as its floor goes"); } changed(); }
            else if (sel.k == Sel::LIFT) {                                  // how far it travels: 10 px more or less at each end
                pushUndo(); Lift& d = L.lifts[sel.i]; QR b = liftBox(d); int st = k == SDLK_MINUS ? -10 : 10;
                int a0 = d.horiz ? b.l : b.t, a1 = d.horiz ? b.r : b.b, top = d.horiz ? kLevelW : kLevelH;
                d.lo = std::max(-50, std::min(a0, d.lo - st)); d.hi = std::min(top + 50, std::max(a1, d.hi + st)); changed(); }
            else if (sel.k == Sel::WALL) { pushUndo(); auto& d = L.walls[sel.i]; d.bot = std::max(d.top + 20, d.bot + (k == SDLK_MINUS ? -10 : 10)); changed(); }
            else if (sel.k == Sel::BAR) { pushUndo(); auto& b = L.bars[sel.i]; b.r = std::max(b.l + 20, b.r + (k == SDLK_MINUS ? -10 : 10)); changed(); }
            else if (sel.k == Sel::WHEEL) { pushUndo(); auto& c = L.wheels[sel.i];
                if (shift) c.arms = std::max(1, std::min(kMaxWheelArms, c.arms + (k == SDLK_MINUS ? -1 : 1))); else c.radius = std::max(20, std::min(300, c.radius + (k == SDLK_MINUS ? -10 : 10)));
                changed(); }
            else if (sel.k == Sel::LOCK) { pushUndo(); L.lock.len = std::max(1, std::min(8, L.lock.len + (k == SDLK_MINUS ? -1 : 1))); changed(); }
            else if (sel.k == Sel::ACID) { pushUndo(); L.acid.speed = std::max(1, std::min(120, L.acid.speed + (k == SDLK_MINUS ? -1 : 1) * (shift ? 5 : 1))); changed(); }
            else if (tool == T_ENEMY) { int i = 0; while (i < kEnemyTypeCount && kEnemyTypes[i].type != enemyType) i++; i = (i + (k == SDLK_MINUS ? kEnemyTypeCount - 1 : 1)) % kEnemyTypeCount; enemyType = kEnemyTypes[i].type; }
            break;
        case SDLK_h: case SDLK_SLASH: help = !help; break;
        case SDLK_r: if (sel.k == Sel::SIGN) startSignEdit(); else if (sel.k == Sel::ENEMY && L.enemies[sel.i].type == kGhostType) startQuizEdit(); else startRename(); break;
        case SDLK_LEFTBRACKET: autosave(); openLevel(cur - 1); break;
        case SDLK_RIGHTBRACKET: autosave(); openLevel(cur + 1); break;
        case SDLK_LEFT: nudge(shift ? -10.0f : -1.0f, 0); break;
        case SDLK_RIGHT: nudge(shift ? 10.0f : 1.0f, 0); break;
        case SDLK_UP: nudge(0, shift ? -10.0f : -1.0f); break;
        case SDLK_DOWN: nudge(0, shift ? 10.0f : 1.0f); break;
        default: break;
        }
    }
    void padButton(Uint8 b, bool down) {                                    // game controller
        if (!playing) { if (down && b == SDL_CONTROLLER_BUTTON_START) startPlay(false); return; }
        if (quizUp()) {                                                     // a white twin's question: the d-pad picks, A / X / R answers
            if (down) {
                if (b == SDL_CONTROLLER_BUTTON_DPAD_UP) quizMove(-1);
                else if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) quizMove(1);
                else if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_X || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) { quizAnswer(); signPad = b; }
                return;
            }
        }                                                                   // (a button let go still lets go: below)
        else if (sam.signNow >= 0 && down) { if (!msgLocked()) { sam.signNow = -1; signPad = b; } return; }  // a sign's message: a button goes on
        // (Quagmire 3) a button let go while a message was up still counts as let go: before, it was lost, and the game
        // went on thinking it held (X held: he read the sign again and again; the d-pad: he stood pushing, shaking)
        if (b == signPad) { if (down) return; signPad = 255; }                        // (and isn't the game's until let go)
        switch (b) {
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: held.left = down; break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: held.right = down; break;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: held.up = down; break;
        case SDL_CONTROLLER_BUTTON_A: case SDL_CONTROLLER_BUTTON_B: if (down) jumpQ = true; padJumpHeld = down; break;
        case SDL_CONTROLLER_BUTTON_X: case SDL_CONTROLLER_BUTTON_Y: if (down) rotorQ = true; padRotorHeld = down; break;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: if (down) hatQ = true; padHatHeld = down; break;   // the rotor's own button
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: if (down) fireQ = true; padFireHeld = down; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: held.down = down; break;
        case SDL_CONTROLLER_BUTTON_START: if (down) stopPlay(); break;
        case SDL_CONTROLLER_BUTTON_BACK: if (down) { sam = newSammy(L); playFrames = 0; } break;
        default: break;
        }
    }

    // ---------- the Switch (Quagmire 3 NX): the same buttons, pause, menu and picture options as the Sammy port ----------
    // (Q3_SWITCHUI=1 shows all of it on a computer, for testing)
    bool switchUI = false; int menuTop = 0; SDL_Joystick* joy = nullptr; Uint32 padHeld = 0, nxLogical = 0;
    bool menuOpen = false, paused = false, docked = false; int page = 0, mainSel = 0, fadeA = 0, goT = 0, dockCheck = 0;
    // (Quagmire 3) the Game Over: one steady fade to black by kGoBlack; then the title comes in slowly (fadeLen frames, eased)
    int fadeLen = 0, fadeT = 0;
    static constexpr int kGoReturn = 60, kGoBlack = 175;
    static float ease(float x) { x = std::max(0.0f, std::min(1.0f, x)); return x * x * (3 - 2 * x); }   // (smooth start, smooth end)
    int nxFilter = 1, nxScan = 0, nxChar = 0; bool nxSound = true, nxMotion = true;   // (nxChar: 0 Sammy 2026, 1 Sammy Original, 2 Hum-Bot)
      // (nxMotion: the background's breathing and mist)
               // Picture: 0 Smooth, 1 Sharp; Scanlines: 0 Off, 1 Light, 2 Strong
    SDL_Texture* canvas = nullptr; SDL_Texture* mid = nullptr; int midK = 0;
    // (Quagmire 3, Switch) between levels: the last picture of the level just left blurs (the next one loads behind
    // it, so its loading isn't seen), then crossfades into the new one. Phase 1 blurring, 2 crossfading.
    SDL_Texture* snapTex = nullptr; int transPhase = 0, transT = 0;
    std::vector<uint8_t> snapPx, snapHud;                           // (the picture, blurred a step more each frame: softblur.h; its status bar)
    SDL_FRect nxDst{0, 0, 0, 0};                                    // where the level picture goes on the screen
    // (The first blur shrank the picture to a quarter and a tenth and stretched it back: that made blocks and shimmer.
    // Now the picture is read back once and blurred properly, a step a frame, at full size.)
    static constexpr int kBlurT = 18, kFadeT = 18, kBlurR = 3;      // frames: blurring, crossfading; blur radius a frame
    static constexpr int kEarlySub = 41;                            // beaming away into the exit: the blur starts at this step (gone at 44,
                                                                    //  through at 50: 2 frames a step, so the blur's 18 frames end as he goes through)
    bool earlyBlur = false;
    bool nxSnapshot() {                                             // the screen's level picture, read back to be blurred
        if (!canvas) return false;
        if (!snapTex) {
            snapTex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, kCanvasW, kLevelH);
            if (!snapTex) return false;
            SDL_SetTextureScaleMode(snapTex, SDL_ScaleModeLinear); SDL_SetTextureBlendMode(snapTex, SDL_BLENDMODE_BLEND);
        }
        snapPx.assign((size_t)kCanvasW * kLevelH * 4, 0); snapHud.clear();
        SDL_Texture* old = SDL_GetRenderTarget(ren); SDL_SetRenderTarget(ren, canvas);
        int ok = SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ABGR8888, snapPx.data(), kCanvasW * 4);
        SDL_SetRenderTarget(ren, old);
        if (ok != 0) return false;
        for (size_t i = 3; i < snapPx.size(); i += 4) snapPx[i] = 255;
        SDL_UpdateTexture(snapTex, nullptr, snapPx.data(), kCanvasW * 4); return true;
    }
    void nxBlurStep() {                                             // one frame's more blur (phase 1)
        if (!snapTex || snapPx.empty()) return;
        // the whole picture blurs but the status bar, which stays sharp (it's the same in the next level): under it, for the
        // blur, the level is filled in from just above and below it, so nothing dark bleeds out round it
        const int hx0 = kSideX, hx1 = kSideX + kLevelW, hy0 = 396, hy1 = 448;
        if (snapHud.empty()) { snapHud.resize((size_t)(hx1 - hx0) * (hy1 - hy0) * 4);
            for (int y = hy0; y < hy1; y++) std::copy_n(&snapPx[((size_t)y * kCanvasW + hx0) * 4], (hx1 - hx0) * 4, &snapHud[(size_t)(y - hy0) * (hx1 - hx0) * 4]); }
        for (int y = hy0; y < hy1; y++) { float f = (y - hy0 + 1) / (float)(hy1 - hy0 + 1);
            for (int x = hx0; x < hx1; x++) for (int c = 0; c < 3; c++) snapPx[((size_t)y * kCanvasW + x) * 4 + c] =
                (uint8_t)(snapPx[((size_t)(hy0 - 1) * kCanvasW + x) * 4 + c] * (1 - f) + snapPx[((size_t)hy1 * kCanvasW + x) * 4 + c] * f + 0.5f); }
        softBlurStep(snapPx.data(), kCanvasW, kLevelH, kBlurR);
        for (int y = hy0; y < hy1; y++) std::copy_n(&snapHud[(size_t)(y - hy0) * (hx1 - hx0) * 4], (hx1 - hx0) * 4, &snapPx[((size_t)y * kCanvasW + hx0) * 4]);
        SDL_UpdateTexture(snapTex, nullptr, snapPx.data(), kCanvasW * 4);
    }
    void nxDrawSnapshot(float blur, float a) {                      // the picture of the level left: blur 0..1 (for the dimming), opacity 0..1
        if (!snapTex || a <= 0) return;
        SDL_SetTextureAlphaMod(snapTex, (Uint8)(255 * std::min(1.0f, a))); SDL_RenderCopyF(ren, snapTex, nullptr, &nxDst); SDL_SetTextureAlphaMod(snapTex, 255);
        g.rect(nxDst.x, nxDst.y, nxDst.w, nxDst.h * 396 / kLevelH, rgb(0x000000, (Uint8)(255 * a * 0.15f * blur)));   // (the level a little darker as it goes:
        float sy = nxDst.h / kLevelH, sx = nxDst.w / kCanvasW;                                                           //  all round the status bar)
        g.rect(nxDst.x, nxDst.y + 396 * sy, kSideX * sx, (kLevelH - 396) * sy, rgb(0x000000, (Uint8)(255 * a * 0.15f * blur)));
        g.rect(nxDst.x + (kSideX + kLevelW) * sx, nxDst.y + 396 * sy, (kCanvasW - kSideX - kLevelW) * sx, (kLevelH - 396) * sy, rgb(0x000000, (Uint8)(255 * a * 0.15f * blur)));
        g.rect(nxDst.x + kSideX * sx, nxDst.y + 448 * sy, kLevelW * sx, (kLevelH - 448) * sy, rgb(0x000000, (Uint8)(255 * a * 0.15f * blur)));
    }
    static constexpr int kCanvasW = 854, kSideX = 107;             // 16:9 at Sammy's 480 lines: the level in the middle, its background continued at the sides
    static constexpr const char* kBuild = "v0.0.17";
    // the game (as the Quagmire and Sammy ports): a title screen, + starts a new game, the levels in order; every 5th
    // level is a checkpoint, kept in progress.txt (the furthest level reached), and Level Select starts at any one reached
    int nxMode = 3;                                                 // not playing: 0 the title screen, 1 My Levels (the SD card's), 2 the end, 3 the start-up card
    int introT = 0; SDL_Texture* logoTex = nullptr;                 // (the first Quagmire's CelluSoft card and its fanfare)
    bool campaign = false; int bestLevel = 1, myCur = 0, lvlSel = 0, endT = 0;
    std::vector<fs::path> campFiles, myFiles;
    // (Quagmire 3) training: the levels numbered 900 and up, played in order from the title menu's Training page; lives
    // never run out; the furthest lesson reached is kept in training.txt; the last one goes back to the title
    bool training = false; int trainBest = 1; std::vector<fs::path> trainFiles;
    // (Quagmire 3) the first Start: Training Mode or a new game? Asked once, until one is chosen (start-choice.txt), and
    // only with nothing played yet
    fs::path nxChosePath() const { return home / "start-choice.txt"; }
    bool nxAskStart() const { std::error_code ec; return !trainFiles.empty() && bestLevel <= 1 && trainBest <= 1 && !fs::exists(nxChosePath(), ec); }
    fs::path nxTrainPath() const { return home / "training.txt"; }
    std::string trainName(int i) const {                            // a lesson's name: its level's name line
        std::istringstream in(readFile(trainFiles[i])); std::string ln;
        while (std::getline(in, ln)) if (ln.rfind("name ", 0) == 0) return ln.substr(5);
        return "Lesson " + std::to_string(i + 1); }
    void nxLoadTraining() { std::ifstream f(nxTrainPath()); int b = 1; if (f >> b && b >= 1) trainBest = std::max(1, std::min(b, (int)trainFiles.size())); }
    void nxStartTraining(int lesson) {
        if (trainFiles.empty()) return;
        Sound::stopIntro(); Sound::playStart();
        if (playing) stopPlay();
        if (!campaign) { myFiles = files; myCur = cur; }
        campaign = training = true; files = trainFiles; openLevel(lesson - 1); nxMode = 0; page = 0;
        nxPlay(); nxReached(lesson);
    }
    bool quitSting = false;                                         // (Return to Title from a game played the poison's sting)
    titleanim::Title titleAnim;                                     // (the title screen, gently animated)
    fs::path nxProgressPath() const { return home / "progress.txt"; }
    long hiScore = 0; bool newHi = false;                         // (Ninja El) the best score, kept on the SD card
    fs::path nxHiPath() const { return home / "highscore.txt"; }
    void nxLoadHi() { std::ifstream f(nxHiPath()); long v = 0; if (f >> v && v > 0) hiScore = v; }
    void nxSaveHi() { std::ofstream(nxHiPath()) << hiScore << "\n"; }
    void nxLoadProgress() { std::ifstream f(nxProgressPath()); int b = 1; if (f >> b && b >= 1) bestLevel = std::max(1, std::min(b, (int)campFiles.size())); }
    void nxSaveProgress() { std::ofstream(nxProgressPath()) << bestLevel << "\n"; }
    std::vector<int> nxCheckpoints() const { std::vector<int> v; for (int l = 1; l <= (int)campFiles.size(); l += 5) if (l <= bestLevel) v.push_back(l); if (v.empty()) v.push_back(1); return v; }
    void nxReached(int lvl) { if (training) { if (lvl > trainBest) { trainBest = lvl; std::ofstream(nxTrainPath()) << trainBest << "\n"; } return; }
                              if (campaign && lvl > bestLevel) { bestLevel = lvl; nxSaveProgress(); } }
    void nxMakeTitle() {
        if (logoTex) { SDL_DestroyTexture(logoTex); logoTex = nullptr; }
        { SDL_RWops* rw = SDL_RWFromConstMem(kLogoBmp, (int)sizeof kLogoBmp); SDL_Surface* s = rw ? SDL_LoadBMP_RW(rw, 1) : nullptr;
          if (s) { logoTex = SDL_CreateTextureFromSurface(ren, s); SDL_FreeSurface(s); if (logoTex) SDL_SetTextureScaleMode(logoTex, SDL_ScaleModeNearest); } }
        titleAnim.init(ren);                                        // the title screen, in layers (title_anim.h)
    }
    void nxLeaveCampaign() { if (campaign) { campaign = training = false; files = myFiles; openLevel(myCur); } msgFor.clear(); }
    void nxStartCampaign(int lvl) {                                 // a new game at level lvl (1, or a checkpoint)
        if (campFiles.empty()) return;
        Sound::stopIntro(); Sound::playStart();                    // (a new game, or from Level Select: the Start sound)
        if (playing) stopPlay();
        if (!campaign) { myFiles = files; myCur = cur; }
        campaign = true; training = false; files = campFiles; openLevel(lvl - 1); nxMode = 0; page = 0;
        nxPlay(); nxReached(lvl);
    }
    void nxToTitle() { transPhase = 0; if (playing) stopPlay(); nxLeaveCampaign(); nxMode = 0; menuOpen = paused = false; goT = 0; endT = 0; page = 0; fadeA = 255; }
    enum { NB_A, NB_B, NB_X, NB_Y, NB_LSTICK, NB_RSTICK, NB_L, NB_R, NB_ZL, NB_ZR, NB_PLUS, NB_MINUS, NB_DL, NB_DU, NB_DR, NB_DD,
           NB_SL = 16, NB_SU, NB_SR, NB_SD };                      // (libnx's SDL joystick button order; 16-19: the left stick as a d-pad)
    float u() const { return H / 720.0f; }                          // size of the Switch's menus: 1 in handheld, 1.5 docked
    fs::path nxSettingsPath() const { return home / "switch-settings.txt"; }
    void nxLoadSettings() { std::ifstream f(nxSettingsPath()); int a, b, c, d; if (f >> a >> b >> c) { nxFilter = a & 1; nxScan = std::max(0, std::min(2, b)); nxSound = c != 0; if (f >> d) nxMotion = d != 0; int e; if (f >> e) nxChar = std::max(0, std::min(2, e)); } Sound::setMuted(!nxSound); look.setCharacter(nxChar); }
    void nxSaveSettings() { std::ofstream(nxSettingsPath()) << nxFilter << " " << nxScan << " " << (nxSound ? 1 : 0) << " " << (nxMotion ? 1 : 0) << " " << nxChar << "\n"; }
    // 0 Resume, 7 Level Select (the title screen), 8 My Levels (the title screen), 1 Level List (playing one of My Levels),
    // 2 Sound, 5 Picture, 6 Scanlines, 3 Controls, 9 Return to Title (4, Restart Level, is no more)
    std::vector<int> nxItems() const {
        std::vector<int> v = {0};
        bool title = !playing && nxMode == 0;
#ifndef NINJA_EL
        if (title) v.push_back(7);                                   // (My Levels is gone from the Switch: the Mac is for trying levels)
        if (title && !trainFiles.empty()) v.push_back(12);           // (Quagmire 3: Training)
#endif
        if (playing && !campaign) v.push_back(1);
        v.push_back(11); v.push_back(2); v.push_back(5); v.push_back(6); v.push_back(10); v.push_back(3);   // (11: the character)
        // (4 Restart Level is gone: it gave every life back, so it undid the checkpoints)
        if (playing || nxMode == 1) v.push_back(9);
        return v;
    }
    void nxGoToLevels() { if (playing) stopPlay(); nxLeaveCampaign(); nxMode = 1; menuOpen = paused = false; goT = 0; fadeA = 255; }
    void nxPlay() { transPhase = 0; menuOpen = paused = false; goT = 0; fadeA = 255; startPlay(false); nxLogical = 0; }
    void switchButton(int b, bool down) {
        if (menuOpen) {                                             // the - menu
            if (!down) return;
            const int was[4] = {page, mainSel, lvlSel, (int)menuOpen};
            menuButton(b);
            if (!menuOpen && campaign && playing && (was[0] == 1 || was[0] == 3 || was[0] == 4)) return;   // (a game started from Level Select: the Start sound plays)
            if (quitSting) { quitSting = false; return; }                // (the sting instead of the click)
            if (b == NB_A || b == NB_PLUS) Sound::playClick(true);
            else if (page != was[0] || mainSel != was[1] || lvlSel != was[2] || (int)menuOpen != was[3]) Sound::playClick(false);
            return;
        }
        menuKeys(b, down);
    }
    void menuButton(int b) {
        {
            std::vector<int> it = nxItems();
            if (page == 2) { if (b == NB_A || b == NB_B || b == NB_MINUS) page = 0; return; }
            if (page == 4) {                                        // the first Start: Training Mode, or Start New Game
                if (b == NB_DU || b == NB_SU || b == NB_DD || b == NB_SD) mainSel = 1 - std::max(0, std::min(1, mainSel));
                else if (b == NB_B || b == NB_MINUS) { menuOpen = false; page = 0; }
                else if (b == NB_A || b == NB_PLUS) { std::ofstream(nxChosePath()) << (mainSel == 0 ? "training" : "game") << "\n";
                                                      menuOpen = false; page = 0; if (mainSel == 0) nxStartTraining(1); else nxStartCampaign(1); }
                return;
            }
            if (page == 1 || page == 3) {                           // Level Select: the checkpoints reached (columns of 10); Training: the lessons reached
                std::vector<int> cp; if (page == 3) for (int l = 1; l <= trainBest; l++) cp.push_back(l); else cp = nxCheckpoints();
                int n = (int)cp.size();
                lvlSel = std::max(0, std::min(lvlSel, n - 1));
                if (b == NB_DU || b == NB_SU) lvlSel = (lvlSel + n - 1) % n;
                else if (b == NB_DD || b == NB_SD) lvlSel = (lvlSel + 1) % n;
                else if ((b == NB_DR || b == NB_SR) && lvlSel + 10 < n) lvlSel += 10;
                else if ((b == NB_DL || b == NB_SL) && lvlSel >= 10) lvlSel -= 10;
                else if (b == NB_B || b == NB_MINUS) page = 0;
                else if (b == NB_A || b == NB_PLUS) { menuOpen = false; if (page == 3) nxStartTraining(cp[lvlSel]); else nxStartCampaign(cp[lvlSel]); }
                return;
            }
            if (b == NB_DU || b == NB_SU) mainSel = (mainSel + (int)it.size() - 1) % (int)it.size();
            else if (b == NB_DD || b == NB_SD) mainSel = (mainSel + 1) % (int)it.size();
            else if (b == NB_B || b == NB_MINUS || b == NB_PLUS) menuOpen = false;
            else if (b == NB_A) {
                int id = it[std::min(mainSel, (int)it.size() - 1)];
                if (id == 0) menuOpen = false;
                else if (id == 1) nxGoToLevels();
                else if (id == 2) { nxSound = !nxSound; Sound::setMuted(!nxSound); nxSaveSettings(); }
                else if (id == 5) { nxFilter ^= 1; nxSaveSettings(); }
                else if (id == 6) { nxScan = (nxScan + 1) % 3; nxSaveSettings(); }
                else if (id == 10) { nxMotion = !nxMotion; nxSaveSettings(); }
                else if (id == 11) { nxChar = (nxChar + 1) % 3; look.setCharacter(nxChar); nxSaveSettings(); }
                else if (id == 3) page = 2;
                else if (id == 4) nxPlay();
                else if (id == 7) { page = 1; lvlSel = (int)nxCheckpoints().size() - 1; }
                else if (id == 12) { page = 3; lvlSel = trainBest - 1; }
                else if (id == 8) nxGoToLevels();
                else if (id == 9) { bool inGame = playing; nxToTitle(); if (inGame) { Sound::play(409); quitSting = true; } }   // (leaving a game: the poison's sting)
            }
            return;
        }
    }
    void menuKeys(int b, bool down) {
        if (!playing && nxMode == 3) {                              // the start-up card: a button skips to its fade out
            if (down && (b == NB_PLUS || b == NB_A || b == NB_B || b == NB_MINUS) && introT < kIntroIn + kIntroHold) introT = kIntroIn + kIntroHold;
            return;
        }
        if (!playing && nxMode == 0) {                              // the title screen: + (or A) starts a new game
            if (!down) return;
            if ((b == NB_PLUS || b == NB_A) && nxAskStart()) { menuOpen = true; page = 4; mainSel = 0; Sound::playClick(true); }   // (the first time: which way in?)
            else if (b == NB_PLUS || b == NB_A) nxStartCampaign(1);
            else if (b == NB_MINUS) { menuOpen = true; page = 0; mainSel = 0; Sound::playClick(false); }
            return;
        }
        if (!playing && nxMode == 2) {                              // the end: back to the title
            if (down && endT > 90 && (b == NB_PLUS || b == NB_A || b == NB_B)) nxToTitle();
            return;
        }
        if (!playing) {                                             // My Levels: the list of the SD card's levels
            if (!down) return;
            if (b == NB_B) { nxToTitle(); return; }
            int n = (int)files.size();
            if ((b == NB_DU || b == NB_SU) && n) openLevel((cur + n - 1) % n);
            else if ((b == NB_DD || b == NB_SD) && n) openLevel((cur + 1) % n);
            else if ((b == NB_DL || b == NB_SL) && n) openLevel(std::max(0, cur - 8));
            else if ((b == NB_DR || b == NB_SR) && n) openLevel(std::min(n - 1, cur + 8));
            else if ((b == NB_A || b == NB_PLUS) && n) nxPlay();
            else if (b == NB_MINUS) { menuOpen = true; page = 0; mainSel = 0; }
            return;
        }
        if (goT > 0) return;                                        // the Game Over card
        if (sam.signNow < 0) {
            if (b == NB_PLUS) { if (down) paused = !paused; return; }
            if (b == NB_MINUS) { if (down) { menuOpen = true; page = 0; mainSel = 0; paused = false; Sound::playClick(false); } return; }
        }
    }
    void nxGameKeys() {                                             // the buttons the game sees, from what is held (the Sammy port's layout)
        auto H_ = [&](int b) { return (padHeld >> b) & 1u; };
        Uint32 now = 0;
        if (H_(NB_DL) | H_(NB_SL)) now |= 1;
        if (H_(NB_DR) | H_(NB_SR)) now |= 2;
        if (H_(NB_DU) | H_(NB_SU) | H_(NB_Y)) now |= 4;              // Up or Y: climb ladders (and up with the rotor)
        if (H_(NB_DD) | H_(NB_SD)) now |= 8;                         // down: duck
        if (H_(NB_A) | H_(NB_B)) now |= 16;                          // A or B: jump
        if (H_(NB_X)) now |= 32;                                      // X: Sammy's "Q" (rotor, read, press, arm)
        if (H_(NB_L) | H_(NB_R) | H_(NB_ZL) | H_(NB_ZR)) now |= 64;  // L, R, ZL, ZR: throw
        if (sam.signNow >= 0) { for (int bb : {NB_PLUS, NB_MINUS, NB_Y, NB_DU, NB_DD, NB_DL, NB_DR, NB_SU, NB_SD, NB_SL, NB_SR, NB_RSTICK}) if (H_(bb)) now |= 128; }             // (+ also goes on from a sign's message)
        if (H_(NB_LSTICK)) now |= 256;                               // L3 (press the left stick): the rotor, and only the rotor
        static const Uint8 code[9] = {SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN,
                                      SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_GUIDE,
                                      SDL_CONTROLLER_BUTTON_LEFTSTICK};
        Uint32 ch = now ^ nxLogical; nxLogical = now;
        for (int i = 0; i < 9; i++) if (ch & (1u << i)) padButton(code[i], (now >> i) & 1);
    }
    void switchPoll() {                                             // the Joy-Cons, read every frame
#ifdef Q3_DECK
        // (the Steam Deck: its controls as a game controller, each button by its label: A, B, X, Y as on the Switch;
        // L1 / R1 / L2 / R2 for L / R / ZL / ZR; Menu for +, View for -; the sticks and their clicks the same)
        if (!pad) return;
        Uint32 now = 0;
        static const struct { int sdl, nb; } kMap[] = {{SDL_CONTROLLER_BUTTON_A, NB_A}, {SDL_CONTROLLER_BUTTON_B, NB_B}, {SDL_CONTROLLER_BUTTON_X, NB_X},
            {SDL_CONTROLLER_BUTTON_Y, NB_Y}, {SDL_CONTROLLER_BUTTON_LEFTSTICK, NB_LSTICK}, {SDL_CONTROLLER_BUTTON_RIGHTSTICK, NB_RSTICK},
            {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, NB_L}, {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, NB_R}, {SDL_CONTROLLER_BUTTON_START, NB_PLUS},
            {SDL_CONTROLLER_BUTTON_BACK, NB_MINUS}, {SDL_CONTROLLER_BUTTON_DPAD_LEFT, NB_DL}, {SDL_CONTROLLER_BUTTON_DPAD_UP, NB_DU},
            {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, NB_DR}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, NB_DD}};
        for (auto& m : kMap) if (SDL_GameControllerGetButton(pad, (SDL_GameControllerButton)m.sdl)) now |= 1u << m.nb;
        if (SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000) now |= 1u << NB_ZL;
        if (SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000) now |= 1u << NB_ZR;
        auto ax = [&](SDL_GameControllerAxis a) { return SDL_GameControllerGetAxis(pad, a) / 32767.f; };
        float lx = ax(SDL_CONTROLLER_AXIS_LEFTX), ly = ax(SDL_CONTROLLER_AXIS_LEFTY);
        if (lx < -0.5f) now |= 1u << NB_SL;
        if (lx > 0.5f) now |= 1u << NB_SR;
        if (ly < -0.6f) now |= 1u << NB_SU;
        if (ly > 0.6f) now |= 1u << NB_SD;
        float ry = ax(SDL_CONTROLLER_AXIS_RIGHTY); padStickY = (std::fabs(ry) < 0.2f || paused || menuOpen) ? 0 : ry;
        { float rx = ax(SDL_CONTROLLER_AXIS_RIGHTX); padStickX = (paused || menuOpen) ? 0 : rx; }
        Uint32 ch = now ^ padHeld;
        for (int b = 0; b < 20; b++) if (ch & (1u << b)) { bool d = (now >> b) & 1; padHeld = d ? (padHeld | (1u << b)) : (padHeld & ~(1u << b)); switchButton(b, d); }
        nxAfterButtons();
#else
        if (!joy) return;
        Uint32 now = 0;
        for (int i = 0; i < 16 && i < SDL_JoystickNumButtons(joy); i++) if (SDL_JoystickGetButton(joy, i)) now |= 1u << i;
        float lx = SDL_JoystickGetAxis(joy, 0) / 32767.f, ly = SDL_JoystickGetAxis(joy, 1) / 32767.f;
        if (lx < -0.5f) now |= 1u << NB_SL;
        if (lx > 0.5f) now |= 1u << NB_SR;
        if (ly < -0.6f) now |= 1u << NB_SU;
        if (ly > 0.6f) now |= 1u << NB_SD;
        float ry = SDL_JoystickGetAxis(joy, 3) / 32767.f; padStickY = (std::fabs(ry) < 0.2f || paused || menuOpen) ? 0 : ry;
        { float rx = SDL_JoystickGetAxis(joy, 2) / 32767.f; padStickX = (paused || menuOpen) ? 0 : rx; }
        Uint32 ch = now ^ padHeld;
        for (int b = 0; b < 20; b++) if (ch & (1u << b)) { bool d = (now >> b) & 1; padHeld = d ? (padHeld | (1u << b)) : (padHeld & ~(1u << b)); switchButton(b, d); }
        nxAfterButtons();
#endif
    }
    void nxAfterButtons() { if (playing && !menuOpen && !paused && goT == 0) nxGameKeys(); }
    void nxVideo(bool first) {                                      // docked 1920x1080, handheld 1280x720 (checked twice a second)
#ifdef __SWITCH__
        bool d = appletGetOperationMode() == AppletOperationMode_Console;
        if (!first && d == docked) return;
        docked = d;
        if (!first) { if (canvas) SDL_DestroyTexture(canvas); if (mid) SDL_DestroyTexture(mid); canvas = mid = nullptr;
                      if (snapTex) SDL_DestroyTexture(snapTex); snapTex = nullptr; transPhase = 0; SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); }
        win = SDL_CreateWindow(GAME_NAME, 0, 0, d ? 1920 : 1280, d ? 1080 : 720, SDL_WINDOW_FULLSCREEN);
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
        if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!first) { g.init(ren, win); look.init(ren); look.setCharacter(nxChar); if (switchUI) look.setWide(kSideX); nxMakeTitle(); fadeA = 255; }
#else
        (void)first;
#endif
    }
    // the level picture for the Switch: Sammy's 640 x 480 in the middle of a 16:9 picture, his background continued at the sides,
    // then enlarged: Smooth = straight up with smoothing; Sharp = whole-number enlargement with crisp pixels, then smoothly to the screen
    void nxPresentLevel() {
        int ow, oh; SDL_GetRendererOutputSize(ren, &ow, &oh);
        if (!canvas) { canvas = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, kCanvasW, kLevelH); }
        if (!canvas) { SDL_FRect d{fx, fy, kLevelW * fs_, kLevelH * fs_}; SDL_Rect ls = look.levelSrc(); SDL_RenderCopyF(ren, look.screen, &ls, &d); return; }
        SDL_SetRenderTarget(ren, canvas); SDL_RenderSetScale(ren, 1, 1); SDL_RenderSetClipRect(ren, nullptr);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren);
        if (look.ox == kSideX) SDL_RenderCopy(ren, look.screen, nullptr, nullptr);   // the level, drawn 16:9 already: its sides
        else {                                                       // (and everything that goes past its edges) included
            char nm[8]; snprintf(nm, sizeof nm, "bg%d", std::max(1, std::min(kBackgroundCount, L.background))); int bi = look.sheet(nm);
            if (bi >= 0 && look.tex[bi]) {
                int tw = look.tw[bi], th = look.th[bi];
                for (int y = 0; y < kLevelH; y += th) for (int x = -((kSideX + tw - 1) / tw) * tw; x < kLevelW + kSideX; x += tw) {
                    SDL_Rect dd{kSideX + x, y, tw, th}; SDL_RenderCopy(ren, look.tex[bi], nullptr, &dd); }
            }
            if (nxMotion) look.bgMotion(L.background, SDL_GetTicks() / 1000.0f, 0, SDL_Rect{0, 0, kCanvasW, kLevelH});
            SDL_Rect lv{kSideX, 0, kLevelW, kLevelH}; SDL_RenderCopy(ren, look.screen, nullptr, &lv);
        }
        float s = (float)oh / kLevelH; SDL_FRect dst{(ow - kCanvasW * s) / 2, 0, kCanvasW * s, (float)oh};
        // the level box: in the screen's top left corner (14, 10), not the level's (on a screen narrower than 16:9, the
        // Steam Deck's 16:10, the picture's sides go past the screen's: the box comes in by as much)
        if (playing) drawLevelBox(14 - 4 + (dst.x < 0 ? (int)std::ceil(-dst.x / s) : 0), 10 - 4);
        SDL_Texture* src = canvas;
        int K = std::max(1, (int)std::ceil(s - 0.01f));
        if (nxFilter == 1 || nxScan > 0) {                           // Sharp (and scanlines): whole-number enlargement first
            if (!mid || midK != K) { if (mid) SDL_DestroyTexture(mid); mid = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, kCanvasW * K, kLevelH * K); midK = K; }
            if (mid) {
                SDL_SetTextureScaleMode(canvas, nxFilter == 1 ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
                SDL_SetRenderTarget(ren, mid); SDL_RenderCopy(ren, canvas, nullptr, nullptr);
                if (nxScan > 0) {                                        // one dark band per picture row
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(ren, 0, 0, 0, nxScan == 1 ? 70 : 140);
                    int bh = std::max(1, K / 3);
                    for (int y = 0; y < kLevelH; y++) { SDL_Rect b{0, y * K + K - bh, kCanvasW * K, bh}; SDL_RenderFillRect(ren, &b); }
                }
                src = mid;
            }
        } else SDL_SetTextureScaleMode(canvas, SDL_ScaleModeLinear);
        SDL_SetTextureScaleMode(src, SDL_ScaleModeLinear);
        SDL_SetRenderTarget(ren, nullptr); g.updateScale(win);
        SDL_RenderCopyF(ren, src, nullptr, &dst);
        fs_ = s; fx = dst.x + kSideX * s; fy = 0;                     // (for what is drawn over it: the sign's message)
        nxDst = dst;
    }
    void nxPanel(float cx, float cy, float w, float h) {            // the Sammy port's light-grey Mac window
        g.rect(cx - w / 2 - 3, cy - h / 2 - 3, w + 6, h + 6, rgb(0x303030)); g.rect(cx - w / 2 - 1, cy - h / 2 - 1, w + 2, h + 2, rgb(0xF4F4F4));
        g.rect(cx - w / 2, cy - h / 2, w, h, rgb(0xCCCCCC));
        g.rect(cx - w / 2 + 1, cy + h / 2 - 2, w - 1, 2, rgb(0x808080)); g.rect(cx + w / 2 - 2, cy - h / 2 + 1, 2, h - 1, rgb(0x808080));
    }
    void drawNxMenu() {
        const float k = u();
        g.rect(0, 0, W, H, rgb(0x000000, 150));
        std::vector<std::string> items; std::vector<std::pair<std::string, std::string>> ctl;
#ifdef NINJA_EL
        if (page == 2) ctl = {{"D-pad / left stick", "run"}, {"A or B", "crouch and spring (steer in the air)"}, {"ZR / R / ZL / L", "kick and chop"},
                              {"Up or Y", "taunt"}, {"+", "pause"}, {"-", "this menu"}};
        else
#endif
        if (page == 2) ctl = {{"D-pad / left stick", "move, down = duck"}, {"Up or Y", "climb ladders; fly up with the rotor"}, {"A or B", "jump"},
                              {"X", "teleporters, signs, buttons, pick up, bars"}, {"L3 (press left stick)", "rotor out / away"}, {"Right stick up/down", "aim (stays where you leave it)"},
                              {"Right stick left/right", "shot power (the way you face = further)"},
                              {"ZR / R / ZL / L", "throw (hold to keep throwing)"}, {"+", "pause"}, {"-", "this menu"}};
        else if (page == 1) { for (int l : nxCheckpoints()) { char b[40]; snprintf(b, sizeof b, l == 1 ? "Level 1  (new game)" : "Level %d", l); items.push_back(b); } }
        else if (page == 4) items = {"Training Mode", "Start New Game"};
        else if (page == 3) { for (int l = 1; l <= trainBest && l <= (int)trainFiles.size(); l++) { std::string nm = trainName(l - 1); items.push_back(std::to_string(l) + "  " + nm); } }
        else for (int id : nxItems()) items.push_back(id == 0 ? "Resume" : id == 1 ? "Level List" : id == 7 ? "Level Select" : id == 12 ? "Training" : id == 8 ? "My Levels" : id == 9 ? "Return to Title"
                                        : id == 2 ? (nxSound ? "Sound:  On" : "Sound:  Off")
                                        : id == 5 ? (nxFilter ? "Picture:  Sharp" : "Picture:  Smooth") : id == 6 ? (nxScan == 0 ? "Scanlines:  Off" : nxScan == 1 ? "Scanlines:  Light" : "Scanlines:  Strong") : id == 10 ? (nxMotion ? "Background motion:  On" : "Background motion:  Off")
                                        : id == 11 ? (nxChar == 1 ? "Character:  Sammy Original" : nxChar == 2 ? "Character:  Hum-Bot" : "Character:  Sammy 2026")
                                        : id == 3 ? "Controls" : "Restart Level");
        int n = page == 2 ? (int)ctl.size() : (int)items.size();
        const bool grid = page == 1 || page == 3;
        const int cols = grid ? std::max(1, (n + 9) / 10) : 1, rows = grid ? std::min(n, 10) : n;   // (columns of 10: 101 levels make 21 checkpoints)
        float rowH = 31 * k, head = 70 * k, foot = 38 * k, w = (page == 2 ? 640 : page == 3 ? (cols >= 3 ? 1000 : cols == 2 ? 760 : 420) : page == 1 && cols >= 3 ? 760 : page == 1 && cols == 2 ? 560 : 380) * k, h = head + foot + rows * rowH;
        float cx = W / 2, cy = H / 2, x0 = cx - w / 2, y0 = cy - h / 2;
        nxPanel(cx, cy, w, h);
        if (page == 2 || page == 1 || page == 3 || page == 4) { const char* tt = page == 2 ? "CONTROLS" : page == 3 ? "TRAINING" : page == 4 ? "WELCOME!" : "LEVEL SELECT"; float tw = g.textWidth(tt, 26 * k, true); g.text(tt, cx - tw / 2, y0 + 16 * k, 26 * k, rgb(0x9B2257), true); }
        else { float tq = g.textWidth("QUAGMIRE 3", 26 * k, true), tn = g.textWidth(
#ifdef Q3_DECK
            "DECK"
#else
            "NX"
#endif
            , 15 * k, true), sx0 = cx - (tq + 8 * k + tn) / 2;
               g.text("QUAGMIRE 3", sx0, y0 + 16 * k, 26 * k, rgb(0x9B2257), true); 
#ifdef Q3_DECK
               g.text("DECK", sx0 + tq + 8 * k, y0 + 26 * k, 15 * k, rgb(0x9B2257), true);
#else
               g.text("NX", sx0 + tq + 8 * k, y0 + 26 * k, 15 * k, rgb(0x9B2257), true);
#endif
 }
        float y = y0 + head;
        for (int i = 0; i < n; i++) {
            if (page == 2) { g.text(D(ctl[i].first), x0 + 26 * k, y, 17 * k, rgb(0x202020), true); g.text(ctl[i].second, x0 + 26 * k + 230 * k, y, 17 * k, rgb(0x202020)); }
            else if (grid) {                                        // columns of checkpoints (or lessons)
                int c = i / 10, r = i % 10; float cw = (w - 20 * k) / cols, xx = x0 + 10 * k + c * cw, yy = y0 + head + r * rowH;
                bool sel = i == lvlSel;
                if (sel) g.rect(xx, yy - 4 * k, cw, rowH - 2 * k, rgb(0xA33B68));
                float tw = g.textWidth(items[i], 18 * k); g.text(items[i], xx + cw / 2 - tw / 2, yy, 18 * k, sel ? rgb(0xFFFFFF) : rgb(0x202020));
                continue;
            }
            else {
                bool sel = i == mainSel;
                if (sel) g.rect(x0 + 10 * k, y - 4 * k, w - 20 * k, rowH - 2 * k, rgb(0xA33B68));
                float tw = g.textWidth(items[i], 18 * k); g.text(items[i], cx - tw / 2, y, 18 * k, sel ? rgb(0xFFFFFF) : rgb(0x202020));
            }
            y += rowH;
        }
        const char* hint = page == 2 ? "A / B / -: back" : page == 4 ? "D-pad: choose    A: select    B: back" : grid ? "D-pad: choose    A: play    B / -: back" : "D-pad: choose    A: select    B / -: back";
        float hw = g.textWidth(D(hint), 14 * k); g.text(D(hint), cx - hw / 2, y0 + h - 28 * k, 14 * k, rgb(0x505050));
        float bw = g.textWidth(kBuild, 11 * k); g.text(kBuild, x0 + w - bw - 8 * k, y0 + 5 * k, 11 * k, rgb(0x707070));
    }
    void drawNxPaused() {
        const float k = u();
        g.rect(0, 0, W, H, rgb(0x000000, 120));
        float t = g.textWidth("PAUSED", 40 * k, true); g.text("PAUSED", W / 2 - t / 2, H / 2 - 40 * k, 40 * k, rgb(0xFFFFFF), true);
        float t2 = g.textWidth(D("Press + to resume"), 18 * k); g.text(D("Press + to resume"), W / 2 - t2 / 2, H / 2 + 16 * k, 18 * k, rgb(0xD0D0D0));
    }
    void drawNxGameOver() {
        // (Quagmire 3) one fade, start to finish: from the moment the game is over (the laugh) the screen darkens at one
        // steady rate all the way to black by frame kGoBlack; GAME OVER comes up over it, and goes at the end
        const float k = u();
        g.rect(0, 0, W, H, rgb(0x000000, (Uint8)std::lround(255 * std::min(1.0f, goT / (float)kGoBlack))));   // (at one even rate: no quick drop, no slow tail)
        const int a = (int)std::lround(255 * ease(goT / 30.0f) * (1 - ease((goT - (kGoBlack - 40)) / 40.0f)));
        float t = g.textWidth("GAME OVER", 52 * k, true);
        g.text("GAME OVER", W / 2 - t / 2 + 3 * k, H / 2 - 30 * k + 3 * k, 52 * k, rgb(0x5A0F1E, (Uint8)a), true);
        g.text("GAME OVER", W / 2 - t / 2, H / 2 - 30 * k, 52 * k, rgb(0xD8DAE2, (Uint8)a), true);
#ifdef NINJA_EL
        { std::string sc = "Score  " + std::to_string(sam.score) + "     Wave  " + std::to_string(sam.wave);
          float tw = g.textWidth(sc, 22 * k, true); g.text(sc, W / 2 - tw / 2, H / 2 + 40 * k, 22 * k, rgb(0xD8DAE2, (Uint8)a), true);
          if (newHi) { const char* nh = "NEW HIGH SCORE!"; float t2 = g.textWidth(nh, 26 * k, true); g.text(nh, W / 2 - t2 / 2, H / 2 + 76 * k, 26 * k, rgb(0xE0302A, (Uint8)a), true); } }
#endif
    }
    void drawNxTitle() {                                            // the title screen: the picture, filling the screen (16:9)
        const float k = u();
        g.clear(rgb(0x000000));
        if (titleAnim.ok) { float s = std::min(W / 960.0f, H / 540.0f), w = 960 * s, h = 540 * s; SDL_FRect d{(W - w) / 2, (H - h) / 2, w, h};
            titleAnim.draw(SDL_GetTicks() / 1000.0f, d);
#ifdef NINJA_EL
            { std::string hs = "HIGH SCORE  " + std::to_string(hiScore); float ts = 15 * k, tw = g.textWidth(hs, ts, true), x = W / 2 - tw / 2, y = d.y + d.h * 0.945f;
              g.text(hs, x + 2 * k, y + 2 * k, ts, rgb(0x000000, 200), true); g.text(hs, x, y, ts, rgb(0xE8E4F0), true); }
#endif
        }
        else { float t = g.textWidth("QUAGMIRE 3", 52 * k, true); g.text("QUAGMIRE 3", W / 2 - t / 2, H / 2 - 60 * k, 52 * k, rgb(0xD8DAE2), true);
               float t2 = g.textWidth("Press +", 20 * k); g.text("Press +", W / 2 - t2 / 2, H / 2 + 20 * k, 20 * k, rgb(0xD0D0D0)); }
        const char* hint = "-  menu";
        float hw = g.textWidth(hint, 13 * k); g.text(hint, W - hw - 18 * k, H - 26 * k, 13 * k, rgb(0xB0B0B0));
    }
    // The first Quagmire's start-up (CODE 2 $1DCC): on black, the "CelluSoft Presents" card, in the middle at its own
    // size (the 640 x 480 screen's scale), fading in over 50 ticks as the fanfare starts, held 200 ticks (or until a
    // button), fading out over 50; then the title screen.
    static constexpr int kIntroIn = 50, kIntroHold = 200, kIntroOut = 50;
    void drawNxIntro() {
        if (introT == 0) Sound::playIntro();
        introT++;
        g.clear(rgb(0x000000));
        int a = introT < kIntroIn ? introT * 255 / kIntroIn : introT < kIntroIn + kIntroHold ? 255 : std::max(0, (kIntroIn + kIntroHold + kIntroOut - introT) * 255 / kIntroOut);
#ifdef NINJA_EL
        { const float k = u(); const char* a1 = "SERENADE SOFTWARE"; const char* a2 = "presents";       // (Ninja El's card)
          float t1 = g.textWidth(a1, 40 * k, true), t2 = g.textWidth(a2, 18 * k);
          g.text(a1, W / 2 - t1 / 2, H / 2 - 34 * k, 40 * k, rgb(0xE8E4F0, (Uint8)a), true); g.text(a2, W / 2 - t2 / 2, H / 2 + 22 * k, 18 * k, rgb(0xA8A0C0, (Uint8)a)); }
#else
        if (logoTex) { float sc = std::min(W / 640.0f, H / 480.0f), w = kLogoW * sc, h = kLogoH * sc;
            SDL_FRect d{(W - w) / 2, (H - h) / 2, w, h}; SDL_SetTextureAlphaMod(logoTex, (Uint8)a); SDL_RenderCopyF(ren, logoTex, nullptr, &d); }
#endif
        if (introT >= kIntroIn + kIntroHold + kIntroOut + 8) { nxMode = 0; fadeA = 255; }
    }
    void drawNxEnd() {                                              // after the last level
        const float k = u(); endT++;
        g.clear(rgb(0x000000));
        int a = std::min(255, endT * 4);
        float t = g.textWidth("THE END", 52 * k, true);
        g.text("THE END", W / 2 - t / 2 + 3 * k, H / 2 - 60 * k + 3 * k, 52 * k, rgb(0x5A0F1E, (Uint8)a), true);
        g.text("THE END", W / 2 - t / 2, H / 2 - 60 * k, 52 * k, rgb(0xD8DAE2, (Uint8)a), true);
        char b[64]; snprintf(b, sizeof b, "Score  %ld", sam.score);
        float t2 = g.textWidth(b, 22 * k); g.text(b, W / 2 - t2 / 2, H / 2 + 10 * k, 22 * k, rgb(0xFCF305, (Uint8)a));
        if (endT > 90) { std::string h = D("Press + for the title screen"); float t3 = g.textWidth(h, 16 * k); g.text(h, W / 2 - t3 / 2, H / 2 + 60 * k, 16 * k, rgb(0xB0B0B0)); }
    }
    void drawMenu() {                                               // the list of levels
        const float k = u();
        g.clear(rgb(0x0b0d12));
        float tq = g.textWidth("QUAGMIRE 3", 40 * k, true);
        g.text("QUAGMIRE 3", 40 * k, 26 * k, 40 * k, rgb(0xD8DAE2), true); g.text("NX", 40 * k + tq + 10 * k, 44 * k, 20 * k, rgb(0xA33B68), true);
        g.text("Choose a level", 40 * k, 78 * k, 16 * k, C_MUTED);
        int n = (int)files.size(); const int rows = 13;
        if (cur < menuTop) menuTop = cur;
        if (cur >= menuTop + rows) menuTop = cur - rows + 1;
        float y = 120 * k;
        for (int i = menuTop; i < n && i < menuTop + rows; i++) {
            bool on = i == cur;
            if (on) g.rect(32 * k, y - 4 * k, 400 * k, 34 * k, rgb(0xA33B68));
            std::string name = files[i].stem().string(); if (name.size() > 34) name = name.substr(0, 33) + "...";
            g.text(name, 46 * k, y + 3 * k, 18 * k, on ? rgb(0xFFFFFF) : C_TEXT, on);
            y += 40 * k;
        }
        if (!n) g.text("No levels: put .q3l files in sdmc:/switch/Quagmire3/Levels", 46 * k, 124 * k, 16 * k, C_TEXT);
        if (n) {                                                    // the chosen level, as it will look
            SDL_FRect fr{fx, fy, kLevelW * fs_, kLevelH * fs_};
            drawField();
            { SDL_Rect ls = look.levelSrc(); SDL_RenderCopyF(ren, look.screen, &ls, &fr); }
            g.text(L.name, fr.x, fr.y - 30 * k, 18 * k, C_TEXT, true);
            std::vector<std::string> v = notLikeSammy(L, P);
            g.text(v.empty() ? "Everything here is in Sammy" : "Has things Sammy didn't have", fr.x, fr.y + fr.h + 10 * k, 14 * k, v.empty() ? C_GOAL : C_ORANGE);
        }
        g.text("A  play        Up / Down  choose        -  menu", 40 * k, H - 66 * k, 15 * k, C_TEXT, true);
        g.text("Your levels: copy .q3l files from the Mac into  sdmc:/switch/Quagmire3/Levels", 40 * k, H - 40 * k, 13 * k, C_MUTED);
    }
    void drawSwitch() {                                             // one frame of the Switch's screen
        if (++dockCheck >= 30) { dockCheck = 0; nxVideo(false); layout(); }
        if (playing && transPhase == 1) {                           // (between levels: the one left, blurring)
            g.clear(rgb(0x000000)); nxDrawSnapshot((transT + 1) / (float)kBlurT, 1.0f);
        } else if (playing) {
            g.clear(rgb(0x000000));
            drawField();                                            // (into Sammy's 640 x 480 picture)
            nxPresentLevel();
            if (transPhase == 2) nxDrawSnapshot(1.0f, 1.0f - transT / (float)kFadeT);   // (and the new one coming through it)
            drawSign();
            if (goT > 0) drawNxGameOver();
            else if (paused) drawNxPaused();
        } else if (nxMode == 0) drawNxTitle();
        else if (nxMode == 2) drawNxEnd();
        else if (nxMode == 3) drawNxIntro();
        else drawMenu();
        if (menuOpen) drawNxMenu();
        if (fadeA > 0) g.rect(0, 0, W, H, rgb(0x000000, (Uint8)fadeA));
    }

    // ---------- drawing ----------
    // The level is drawn at Sammy's own 640 x 480 with his art (look.cpp), then scaled up; editor marks go on top.
    // Sammy's level box (CODE 2 $3E5A), drawn into the scenery when a level starts: "Level N  name" in Chicago 12, black,
    // baseline at (9, 17), in a white box from (4, 4) to 13 px past the text's width, 17 high, lined in black, with an
    // outer line in the set's colour. (Chicago isn't ours to ship, so the nearest of our fonts stands in for it.)
    void drawLevelBox(float ox = 0, float oy = 0) {               // (ox, oy: moved, for the Switch's wider picture)
        int n = cur + 1;                                            // (Sammy stops counting at 100; Quagmire 3 has one more)
        std::string txt = std::string(training ? "Training " : "Level ") + std::to_string(n) + "  " + L.name;
        if (L.survival) txt = "Wave " + std::to_string(std::max(1, sam.wave)) + "    Score " + std::to_string(sam.score);   // (Ninja El)
        const float size = 12; float w = g.textWidth(txt, size, true);
        int right = (int)std::ceil(w) + 13;
        SDL_Color oc = Look::levelBoxColour(L.background);
        g.frame(ox + 3, oy + 3, right - 3 + 1, 21 - 3 + 1, Col{oc.r, oc.g, oc.b, 255});
        g.rect(ox + 4, oy + 4, right - 4, 21 - 4, rgb(0xffffff));
        g.frame(ox + 4, oy + 4, right - 4, 21 - 4, rgb(0x000000));
        g.text(txt, ox + 9, oy + 17 - kAtlasAscentPx(size), size, rgb(0x000000), true);
    }
    static float kAtlasAscentPx(float size) { return 29.0f / 32.0f * size; }
    void drawField() {
        SDL_FRect fr{fx, fy, kLevelW * fs_, kLevelH * fs_};
        look.begin();
        look.background(L.background);
        if (switchUI && nxMotion) look.bgMotion(L.background, SDL_GetTicks() / 1000.0f, (float)look.ox, SDL_Rect{-look.ox, 0, kLevelW + 2 * look.ox, kLevelH});   // (only the background moves: the sides too)
        for (auto& d : L.ladders) look.ladder(d);                 // (the floors go over the ladders' ends)
        for (size_t i = 0; i < L.walls.size(); i++) {                 // walls (one a lock opens is gone once it opens)
            if (playing && (i >= sam.walls.size() || !sam.walls[i].on)) continue;
            look.wall(L.walls[i], L.tiles);
        }
        for (size_t i = 0; i < L.floors.size(); i++) {
            std::vector<std::pair<float, bool>> tr;
            for (size_t k = 0; k < L.floors[i].traps.size(); k++) tr.push_back({L.floors[i].traps[k], playing && i < sam.trapOpen.size() && k < sam.trapOpen[i].size() && sam.trapOpen[i][k]});
            look.floorTiles(L.floors[i], L.tiles, &tr, 255, &L.floors[i].trapSeen);
        }
        for (auto& b : L.bars) look.bar(b);
        for (auto& sg : L.signs) look.sign(sg);
        look.lockButtons(L.lock, playing ? &sam : nullptr);
        if (playing && !switchUI) drawLevelBox();                   // (part of the scenery, as in Sammy: sprites go over it; the Switch puts it nearer its screen's corner)
        for (size_t i = 0; i < L.wheels.size(); i++) {               // (Quagmire 3) carousels: hub and spokes, then the platforms
            std::vector<SDL_Point> ends;
            if (playing) { for (auto& d : sam.lifts) if (d.wheel == (int)i) ends.push_back(SDL_Point{(d.r.l + d.r.r) / 2, (d.r.t + d.r.b) / 2}); }
            else for (int k = 0; k < L.wheels[i].arms; k++) { QR b; wheelArm(L.wheels[i], k, (float)L.wheels[i].start, b); ends.push_back(SDL_Point{(b.l + b.r) / 2, (b.t + b.b) / 2}); }
            look.wheel(L.wheels[i], ends);
            if (!playing) for (int k = 0; k < L.wheels[i].arms; k++) { QR b; wheelArm(L.wheels[i], k, (float)L.wheels[i].start, b); look.lift(b, L.wheels[i].wide, L.tiles); }
        }
        if (playing) { for (auto& d : sam.lifts) if (d.on) look.lift(d.r, d.wide, L.tiles); }
        else for (size_t i = 0; i < L.lifts.size(); i++) look.lift(liftBox(L.lifts[i]), L.lifts[i].wide, L.tiles, (Uint8)((int)i == L.lock.liftT && L.lock.on ? 110 : 255));
        look.startDome(L); look.exitDome(L);
        for (auto& p : L.pads) look.pad(L, p);
        for (size_t i = 0; i < L.items.size(); i++) if (!playing || (i < sam.itemsLeft.size() && sam.itemsLeft[i])) look.item(L.items[i]);
        if (playing) { for (auto& f : sam.foes) look.foeBack(f); look.drops(sam); for (auto& f : sam.foes) look.foe(f); look.sammy(sam); look.arm(sam); look.rocks(sam);
            if ((sam.sniper || sam.scope) && !sam.dead && sam.health > 0 && sam.ninjaT == 0 && sam.ammo > 0 && (sam.st == 12 || sam.st == 13 || sam.st == 14) && !sam.won) {
                static float lx[400], ly[400]; int n = rockPath(L, sam, lx, ly, 400); look.laser(lx, ly, n, sam.sniper); }   // (only while his arm is up to throw: the sniper's laser, the scope's line)
            if (sam.sniper && !sam.dead && sam.health > 0 && sam.ninjaT == 0 && (sam.st == 12 || sam.st == 13 || sam.st == 14) && !sam.won) {   // (Quagmire 3: the sniper's barrel on his arm)
                float hx, hy, ux, uy; sniperBarrel(sam, hx, hy, ux, uy); look.barrel(hx, hy, ux, uy, kBarrelLen); }
                       for (auto& t : sam.twins) {      // the red twins and blue hunters
                           if (t.twinKind == 3) { look.tint(0); look.thief(t); continue; }   // (the key thief: his own pictures)
                           look.tint(t.flashT > 0 && (t.flashT / 2) % 2 == 0 ? 3 : t.twinKind == 2 ? 4 : t.twinKind == 1 ? 2 : 1);
                           Uint8 a = 255;                                // (the white twin: a slow, faint flicker)
                           if (t.twinKind == 2) a = (Uint8)(175 + 55 * std::sin(sam.t * 0.11) + 15 * std::sin(sam.t * 0.53));
                           look.sammy(t, a); look.arm(t); look.rocks(t); }
                       if (!sam.twins.empty()) look.tint(0); }
        else { std::vector<Plat> pl = levelPlats(L); for (auto& e : L.enemies) look.enemy(e, pl); look.sammyStanding(L.start.x, Look::floorTop(L, L.start.x, L.start.y, 400), 255); }
        if (playing && L.acid.on && sam.acidY < kLevelH) {             // (Quagmire 3) the rising acid: bubbling green, a rippling top
            float y = sam.acidY; double t = sam.t;
            const int ox = look.ox;                                     // (on the Switch the acid spans the sides too)
            g.rect(0, y, kLevelW + 2 * ox, kLevelH - y, rgb(0x2e8f2a, 175));
            for (int x = -ox; x < kLevelW + ox; x += 6) {
                float y1 = y + 1.6f * (float)std::sin((x + t * 3) * 0.09), y2 = y + 1.6f * (float)std::sin((x + 6 + t * 3) * 0.09);
                g.line((float)(x + ox), y1, (float)(x + ox) + 6, y2, 2.5f, rgb(0xa8ff6a, 230), false); }
            for (int i = 0; i < 14; i++) {                              // bubbles, rising to the top
                float depth = kLevelH - y - 8; if (depth < 6) break;
                float bx = (float)((i * 97 + (int)(t * 0.7) * (i % 3 + 1)) % kLevelW);
                float by = y + 6 + depth - std::fmod((float)(t * (1.5 + i % 4) + i * 53), depth);
                g.circle(bx + look.ox, by, 1.5f + (i % 3), rgb(0xc8ff9a, 150)); }
        }
        look.hud(playing ? &sam : nullptr);
        { char b[16]; snprintf(b, sizeof b, "%ld", playing ? sam.score : 0L);          // Sammy: the score at (554, 428), size 18, yellow
          g.text(b, 554 + look.ox, 428 - 17, 18, rgb(0xFCF305)); }
        look.end(); g.updateScale(win);
        if (switchUI || ordThumb) return;                      // (the Order Levels screen's pictures: just the level)                                   // (the Switch puts the picture on the screen itself: nxPresentLevel)
        { SDL_Rect ls = look.levelSrc(); SDL_RenderCopyF(ren, look.screen, &ls, &fr); }
        g.clip(&fr);
        // last run's path
        const auto& tr = playing ? sam.trail : lastTrail;
        if (!playing && !switchUI && showTrail && tr.size() > 1) { Col c = C_YELLOW; c.a = 110; for (size_t i = 3; i < tr.size(); i += 3) g.line(sx(tr[i - 3].x), sy(tr[i - 3].y - 5), sx(tr[i].x), sy(tr[i].y - 5), 1.5f, c, false); }
        if (!playing && !switchUI) {
            // teleporter pad links and numbers
            for (size_t i = 0; i < L.pads.size(); i++) for (size_t j = i + 1; j < L.pads.size(); j++) if (L.pads[i].pair == L.pads[j].pair) {
                Col c = C_PAD; c.a = (sel.k == Sel::PAD && (sel.i == (int)i || sel.i == (int)j)) ? 230 : 120;
                g.dashed(sx(L.pads[i].p.x), sy(L.pads[i].p.y - 6), sx(L.pads[j].p.x), sy(L.pads[j].p.y - 6), 1.5f, c);
            }
            for (auto& p : L.pads) { std::string n = std::to_string(p.pair); float w = g.textWidth(n, 12, true) + 8;
                g.roundRect(sx(p.p.x) - w / 2, sy(p.p.y - 12) - 20, w, 16, 4, rgb(0x2a1840, 220)); g.text(n, sx(p.p.x) - w / 2 + 4, sy(p.p.y - 12) - 19, 12, C_TEXT, true); }
            if (L.acid.on) {                                          // the rising acid: where it starts (and the pool below), where it stops
                bool s0 = sel.k == Sel::ACID && sel.p == 0, s1 = sel.k == Sel::ACID && sel.p == 1;
                g.rect(sx(0), sy(L.acid.start), kLevelW * fs_, std::max(0.0f, sy(kLevelH) - sy(L.acid.start)), rgb(0x2e8f2a, 90));
                g.dashed(sx(0), sy(L.acid.start), sx(kLevelW), sy(L.acid.start), s0 ? 3.0f : 2.0f, rgb(0x8be35a, s0 ? 255 : 170));
                g.dashed(sx(0), sy(L.acid.stop), sx(kLevelW), sy(L.acid.stop), s1 ? 3.0f : 2.0f, rgb(0x8be35a, s1 ? 255 : 170), 3, 6);
                g.text("acid starts here", sx(6), sy(L.acid.start) - 16, 12, rgb(0x8be35a));
                g.text("acid stops here", sx(6), sy(L.acid.stop) - 16, 12, rgb(0x8be35a)); }
            // selection and hover
            if (sel.k == Sel::FLOOR || sel.k == Sel::POINT) { auto& f = L.floors[sel.i]; Col c = C_YELLOW; c.a = 90;
                for (size_t i = 0; i + 1 < f.pts.size(); i++) g.line(sx(f.pts[i].x), sy(f.pts[i].y) + 2 * fs_, sx(f.pts[i + 1].x), sy(f.pts[i + 1].y) + 2 * fs_, 8 * fs_, c);
                for (size_t p = 0; p < f.pts.size(); p++) { auto& q = f.pts[p]; bool on = sel.k == Sel::POINT && sel.p == (int)p;
                    g.rect(sx(q.x) - 3.5f, sy(q.y) - 3.5f, 7, 7, on ? C_YELLOW : C_SEL); g.rect(sx(q.x) - 2, sy(q.y) - 2, 4, 4, C_FIELD); } }
            Sel hov = (tool == T_SELECT || tool == T_ERASE || tool == T_GOAL) && inField(mx, my) && !dragging ? hitTest(mouseWorld(false)) : Sel();
            if (hov.k == Sel::FLOOR || hov.k == Sel::POINT) { Col c = tool == T_ERASE ? C_RED : C_YELLOW; c.a = 110; auto& f = L.floors[hov.i];
                for (size_t i = 0; i + 1 < f.pts.size(); i++) g.line(sx(f.pts[i].x), sy(f.pts[i].y) + 2 * fs_, sx(f.pts[i + 1].x), sy(f.pts[i + 1].y) + 2 * fs_, 9 * fs_, c); }
            if (hov.k == Sel::ITEM || hov.k == Sel::PAD || hov.k == Sel::START) { Vec2 p = hov.k == Sel::ITEM ? L.items[hov.i].p : hov.k == Sel::PAD ? Vec2{L.pads[hov.i].p.x, L.pads[hov.i].p.y - 6} : Vec2{L.start.x, L.start.y - 18}; g.ring(sx(p.x), sy(p.y), 16 * fs_, 2, tool == T_ERASE ? C_RED : C_YELLOW); }
            if (sel.k == Sel::ITEM) g.ring(sx(L.items[sel.i].p.x), sy(L.items[sel.i].p.y), 12 * fs_, 2, C_SEL);
            auto box = [&](float l, float tt, float r2, float b2, bool on, bool ho) { if (on || ho) g.frame(sx(l) - 3, sy(tt) - 3, (r2 - l) * fs_ + 6, (b2 - tt) * fs_ + 6, on ? C_SEL : (tool == T_ERASE ? C_RED : C_YELLOW), 2); };
            for (int i = 0; i < (int)L.walls.size(); i++) { auto& d = L.walls[i]; box(d.x, d.top, d.x + 8, d.bot, sel.k == Sel::WALL && sel.i == i, hov.k == Sel::WALL && hov.i == i); }
            for (int i = 0; i < (int)L.bars.size(); i++) { auto& b = L.bars[i]; box(b.l, b.y, b.r, b.y + 3, sel.k == Sel::BAR && sel.i == i, hov.k == Sel::BAR && hov.i == i); }
            for (auto& sg : L.signs) if (sg.isMessage()) {                 // (Quagmire 3) message signs: unseen in the game; here a speech box (and type 5's spot)
                if (sg.type == 5) { const float zx = sg.x + 4; g.frame(sx(zx - kMsgZoneW), sy(sg.y - kMsgZoneH), 2 * kMsgZoneW * fs_, kMsgZoneH * fs_, rgb(0xf4f1e4, 120), 1); }
                g.roundRect(sx(sg.x - 3), sy(sg.y - 47), 14 * fs_, 13 * fs_, 3, rgb(0xf4f1e4, 235)); g.frame(sx(sg.x - 3), sy(sg.y - 47), 14 * fs_, 13 * fs_, rgb(0x000000), 1);
                const char* mk = sg.type == 4 ? "i" : "!"; float tw = g.textWidth(mk, 10 * fs_, true); g.text(mk, sx(sg.x + 4) - tw / 2, sy(sg.y - 46), 10 * fs_, rgb(0x101010), true); }
            for (int i = 0; i < (int)L.signs.size(); i++) { auto& sg = L.signs[i]; box(sg.x, sg.y - 44, sg.x + 8, sg.y - 35, sel.k == Sel::SIGN && sel.i == i, hov.k == Sel::SIGN && hov.i == i); }
            if (L.lock.on) { QR a = lockButton(L.lock, 0), b2 = lockButton(L.lock, (int)L.lock.colours.size() - 1); box(a.l, a.t, b2.r, b2.b, sel.k == Sel::LOCK, hov.k == Sel::LOCK);
                if (sel.k == Sel::LOCK) { Col c = C_CYAN; c.a = 200; float lx = (a.l + b2.r) / 2.0f, ly = a.b;
                    if (L.lock.liftT >= 0 && L.lock.liftT < (int)L.lifts.size()) { QR q = liftBox(L.lifts[L.lock.liftT]); g.dashed(sx(lx), sy(ly), sx((q.l + q.r) / 2.0f), sy(q.t), 1.5f, c, 5, 4); }
                    if (L.lock.wallT >= 0 && L.lock.wallT < (int)L.walls.size()) { auto& d = L.walls[L.lock.wallT]; g.dashed(sx(lx), sy(ly), sx(d.x + 4), sy(d.top), 1.5f, c, 5, 4); } } }
            for (auto& f : L.floors) for (size_t k = 0; k < f.traps.size(); k++) { float tx = f.traps[k], y; if (floorYAt(f, tx + 9, y)) g.frame(sx(tx), sy(y) - 2, 18 * fs_, 4 + 8 * fs_, f.seen(k) ? rgb(0x7ee08a, 200) : rgb(0xffb000, 160), f.seen(k) ? 2.5f : 1.5f); }
            for (size_t i = 0; i < L.enemies.size(); i++) {                // red birds: show the walk
                const Enemy& e = L.enemies[i]; if (e.type != 3) continue;
                float dir = enemyFacesRight(e) ? 1.0f : -1.0f, len = (e.wA - 1) * 8.0f + 1, cx = e.x + 15.5f, y = e.y + 30;
                float a = cx, b = a + dir * len;
                Col c = C_YELLOW; c.a = (sel.k == Sel::ENEMY && sel.i == (int)i) ? 220 : 90;
                g.dashed(sx(std::min(a, b)), sy(y), sx(std::max(a, b)), sy(y), 2, c, 5, 4);
                g.rect(sx(a) - 1, sy(y) - 4, 2, 8, c); g.rect(sx(b) - 1, sy(y) - 4, 2, 8, c);
            }
            if (sel.k == Sel::ENEMY) { QR b = enemyBox(L.enemies[sel.i]); g.frame(sx(b.l) - 2, sy(b.t) - 2, (b.r - b.l) * fs_ + 4, std::max(4, b.b - b.t) * fs_ + 4, C_SEL, 2); }
            if (sel.k == Sel::ENEMY || hov.k == Sel::ENEMY) {           // how far it goes along its floor (red: past an end)
                const Enemy& e = L.enemies[sel.k == Sel::ENEMY ? sel.i : hov.i];
                const int t = e.type; bool walker = t == 3 || t == 1 || t == 12 || t == 23 || t == 22 || t == 19 || t == 15;   // (the ones that walk a floor)
                std::vector<Plat> plats, bars; std::vector<QR> walls; if (walker) patrolWorld(plats, bars, walls);
                int l, r, fl, fr;
                if (walker && enemyPatrol(e, plats, &bars, &walls, l, r, fl, fr) && r - l > (placedBox(e).r - placedBox(e).l) + 2) {
                    QR b = enemyBox(e); int half = (placedBox(e).r - placedBox(e).l) / 2;
                    bool off = fr > fl && (l + half < fl || r - half > fr);
                    float yy = sy(b.b) + 4; Col c = off ? C_RED : C_YELLOW;
                    g.line(sx(l), yy, sx(r), yy, 2, c, false); g.line(sx(l), yy - 4, sx(l), yy + 4, 2, c, false); g.line(sx(r), yy - 4, sx(r), yy + 4, 2, c, false);
                }
            }
            if (hov.k == Sel::ENEMY) { QR b = enemyBox(L.enemies[hov.i]); g.frame(sx(b.l) - 3, sy(b.t) - 3, (b.r - b.l) * fs_ + 6, std::max(4, b.b - b.t) * fs_ + 6, tool == T_ERASE ? C_RED : C_YELLOW, 2); }
            if (sel.k == Sel::PAD) for (auto& p : L.pads) if (p.pair == L.pads[sel.i].pair) g.frame(sx(p.p.x - 23), sy(p.p.y - 14), 46 * fs_, 16 * fs_, C_SEL, 2);
            if (sel.k == Sel::START) g.ring(sx(L.start.x), sy(L.start.y - 18), 20 * fs_, 2, C_SEL);
            for (int i = 0; i < (int)L.ladders.size(); i++) if ((sel.k == Sel::LADDER && sel.i == i) || (hov.k == Sel::LADDER && hov.i == i)) {
                const Ladder& d = L.ladders[i];
                g.frame(sx(d.x) - 3, sy(d.yTop) - 3, 24 * fs_, (d.yBot - d.yTop) * fs_ + 6, sel.k == Sel::LADDER && sel.i == i ? C_SEL : (tool == T_ERASE ? C_RED : C_YELLOW), 2);
            }
            for (int i = 0; i < (int)L.wheels.size(); i++) {                // (carousels: the circle they go round, the hub ringed)
                const Wheel& c = L.wheels[i]; bool on = sel.k == Sel::WHEEL && sel.i == i, ho = hov.k == Sel::WHEEL && hov.i == i;
                Col cc = C_CYAN; cc.a = on ? 230 : 110;
                for (int s2 = 0; s2 < 48; s2 += 2) { float a0 = s2 * 6.2831853f / 48, a1 = (s2 + 1) * 6.2831853f / 48;
                    g.dashed(sx(c.x + c.radius * std::cos(a0)), sy(c.y + c.radius * std::sin(a0)), sx(c.x + c.radius * std::cos(a1)), sy(c.y + c.radius * std::sin(a1)), 1.5f, cc); }
                if (on || ho) g.ring(sx(c.x), sy(c.y), 12 * fs_, 2, on ? C_SEL : (tool == T_ERASE ? C_RED : C_YELLOW));
            }
            for (int i = 0; i < (int)L.lifts.size(); i++) {                 // lifts: where they go to and fro
                const Lift& d = L.lifts[i]; QR b = liftBox(d); bool on = sel.k == Sel::LIFT && sel.i == i, ho = hov.k == Sel::LIFT && hov.i == i;
                Col c = C_CYAN; c.a = on ? 230 : 120;
                if (d.horiz) { float y = b.t + 3; g.dashed(sx(d.lo), sy(y), sx(d.hi), sy(y), 1.5f, c, 5, 4); g.rect(sx(d.lo) - 1, sy(y) - 5, 2, 10, c); g.rect(sx(d.hi) - 1, sy(y) - 5, 2, 10, c); }
                else { float x = (b.l + b.r) / 2.0f; g.dashed(sx(x), sy(d.lo), sx(x), sy(d.hi), 1.5f, c, 5, 4); g.rect(sx(x) - 5, sy(d.lo) - 1, 10, 2, c); g.rect(sx(x) - 5, sy(d.hi) - 1, 10, 2, c); }
                if (on || ho) g.frame(sx(b.l) - 3, sy(b.t) - 3, (b.r - b.l) * fs_ + 6, 6 * fs_ + 6, on ? C_SEL : (tool == T_ERASE ? C_RED : C_YELLOW), 2);
            }
            if (L.hasExit() && (sel.k == Sel::EXIT || hov.k == Sel::EXIT)) { QR b = teleporterBox(L, L.exit); g.frame(sx(b.l) - 3, sy(b.t) - 3, 33 * fs_, 24 * fs_, sel.k == Sel::EXIT ? C_SEL : (tool == T_ERASE ? C_RED : C_YELLOW), 2); }
            { float ft = Look::floorTop(L, L.start.x, L.start.y, 400); if (std::fabs(ft - L.start.y) > 8) g.dashed(sx(L.start.x), sy(L.start.y), sx(L.start.x), sy(ft - 44), 1.5f, rgb(0xffffff, 120)); }
            // the floor being drawn
            if (drafting && !draft.empty()) {
                for (size_t i = 0; i + 1 < draft.size(); i++) g.line(sx(draft[i].x), sy(draft[i].y), sx(draft[i + 1].x), sy(draft[i + 1].y), 3, C_YELLOW);
                Vec2 m = mouseWorld(!pressing);
                if (!pressing) g.dashed(sx(draft.back().x), sy(draft.back().y), sx(m.x), sy(m.y), 2, C_YELLOW);
                for (auto& q : draft) if (draft.size() < 40) g.rect(sx(q.x) - 2, sy(q.y) - 2, 4, 4, C_SEL);
            }
            if (inField(mx, my) && (tool == T_FLOOR || tool == T_START || tool == T_BOOST || tool == T_FUEL || tool == T_PAD)) {
                Vec2 m = mouseWorld(true); Col c = C_SEL; c.a = 160;
                g.line(sx(m.x) - 7, sy(m.y), sx(m.x) + 7, sy(m.y), 1, c, false); g.line(sx(m.x), sy(m.y) - 7, sx(m.x), sy(m.y) + 7, 1, c, false);
            }
            // the status bar area: floors there are hidden in the game
            { Col c = C_SEL; c.a = 60; g.dashed(fx, sy(396), fx + fr.w, sy(396), 1, c, 4, 6); }
        } else if (playing && (sam.won || sam.dead)) {
            g.rect(fr.x, fr.y + fr.h / 2 - 50, fr.w, 100, rgb(0x0a0c11, 210));
            const char* t = sam.won ? "GOAL!" : "Game over";
            g.text(t, fr.x + fr.w / 2 - g.textWidth(t, 40, true) / 2, fr.y + fr.h / 2 - 40, 40, sam.won ? C_GOAL : C_RED, true);
            const char* s2 = sam.won ? (switchUI ? "On to the next level..." : "R to play again   Esc to edit") : "No lives left - starting again...";
            g.text(s2, fr.x + fr.w / 2 - g.textWidth(s2, 15) / 2, fr.y + fr.h / 2 + 12, 15, C_TEXT);
        }
        g.clip(nullptr);
        if (!switchUI) g.frame(fr.x - 1, fr.y - 1, fr.w + 2, fr.h + 2, playing ? C_YELLOW : C_LINE);
    }
    bool button(float x, float y, float w, float h, int id, const std::string& label, bool on = false, const char* keyHint = nullptr, Col swatch = {0, 0, 0, 0}) {
        bool hov = mx >= x && my >= y && mx < x + w && my < y + h;
        g.roundRect(x, y, w, h, 6, on ? rgb(0x2c3242) : hov ? rgb(0x232733) : C_PANEL);
        if (on) g.frame(x, y, w, h, C_YELLOW);
        float tx = x + 10;
        if (swatch.a) { g.roundRect(x + 9, y + h / 2 - 5, 10, 10, 2, swatch); tx = x + 26; }
        g.text(label, tx, y + h / 2 - 8.5f, 14, on ? C_YELLOW : C_TEXT, on);
        if (keyHint) { float kw = g.textWidth(keyHint, 12, true) + 10; g.roundRect(x + w - kw - 6, y + h / 2 - 9, kw, 18, 4, C_LINE); g.text(keyHint, x + w - kw - 1, y + h / 2 - 7.5f, 12, C_MUTED, true); }
        buttons.push_back({{x, y, w, h}, id});
        return hov;
    }
    // ---------- (Quagmire 3) the Order Levels screen ----------
    // Every level numbered 1-899 in the Levels folder as a picture, five to a row (a row is a block of 5: they share a
    // look). Drag one to a new place; Save renumbers the files to match (after copying the whole folder to a backup),
    // and, with the box ticked, a level moved into another block takes that block's background and platforms.
    struct OrdLv { fs::path file; int num = 0; std::string name; int bg = 1, tiles = 1; SDL_Texture* tex = nullptr; };
    std::vector<OrdLv> ord; bool ordOpen = false, ordThumb = false, ordLook = true; int ordDrag = -1, ordTarget = -1;
    float ordScroll = 0, ordGrabX = 0, ordGrabY = 0;
    static constexpr float kOrdTop = 64, kOrdLeft = 96, kOrdGap = 12;
    float ordTW() const { return std::max(80.0f, (W - kOrdLeft - 24 - 4 * kOrdGap) / 5); }
    float ordTH() const { return ordTW() * 396 / kLevelW; }
    float ordCellH() const { return ordTH() + 30; }
    void ordCell(int i, float& x, float& y) const { x = kOrdLeft + (i % 5) * (ordTW() + kOrdGap); y = kOrdTop + 12 + (i / 5) * ordCellH() - ordScroll; }
    float ordMaxScroll() const { return std::max(0.0f, kOrdTop + 12 + ((int)ord.size() + 4) / 5 * ordCellH() + 20 - H); }
    void ordOpenScreen() {
        if (playing || switchUI) return;
        autosave();
        ordClose(); Level keep = L; const bool keepDirty = dirty; const int tw = 256, th = 158;
        for (auto& f : files) {
            int n = leadingNumber(f); if (n < 1 || n >= 900) continue;      // (the training levels, 900 up, keep their own order)
            Level lv; std::string err; if (!lv.load(readFile(f), &err)) continue;
            OrdLv o; o.file = f; o.num = n; o.name = lv.name; o.bg = lv.background; o.tiles = lv.tiles;
            L = lv; ordThumb = true; drawField(); ordThumb = false;           // (the level as the editor draws it, without its marks)
            o.tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, tw, th);
            if (o.tex) { SDL_SetTextureScaleMode(o.tex, SDL_ScaleModeLinear); SDL_SetRenderTarget(ren, o.tex);
                SDL_Rect src = look.levelSrc(); src.h = 396; SDL_RenderCopy(ren, look.screen, &src, nullptr); SDL_SetRenderTarget(ren, nullptr); }
            ord.push_back(o);
        }
        L = keep; dirty = keepDirty;
        std::sort(ord.begin(), ord.end(), [](const OrdLv& a, const OrdLv& b) { return a.num < b.num; });
        if (ord.size() < 2) { ordClose(); setStatus("Fewer than two numbered levels: nothing to order"); return; }
        ordOpen = true; ordScroll = std::max(0.0f, std::min(ordMaxScroll(), (cur / 5) * ordCellH() - 120)); ordDrag = -1;
        setStatus("Drag the levels into the order you want, then Save");
    }
    void ordClose() { for (auto& o : ord) if (o.tex) SDL_DestroyTexture(o.tex); ord.clear(); ordOpen = false; ordDrag = -1; }
    int ordIndexAt(float px, float py) const {                    // the place a dropped level would take
        float rowF = (py - (kOrdTop + 12) + ordScroll) / ordCellH(), colF = (px - kOrdLeft + kOrdGap / 2) / (ordTW() + kOrdGap);
        int row = std::max(0, (int)std::floor(rowF)), col = std::max(0, std::min(4, (int)std::floor(colF)));
        return std::max(0, std::min((int)ord.size() - 1, row * 5 + col));
    }
    bool ordEvent(const SDL_Event& e) {
        if (e.type == SDL_MOUSEMOTION) { mx = (float)e.motion.x; my = (float)e.motion.y; if (ordDrag >= 0) ordTarget = ordIndexAt(mx, my); return true; }
        if (e.type == SDL_MOUSEWHEEL) { ordScroll = std::max(0.0f, std::min(ordMaxScroll(), ordScroll - e.wheel.y * 60.0f)); return true; }
        if (e.type == SDL_MOUSEBUTTONDOWN) { mx = (float)e.button.x; my = (float)e.button.y; ordDown(); return true; }
        if (e.type == SDL_MOUSEBUTTONUP) { ordUp(); return true; }
        return false;                                               // (keys go to key(): Esc, Cmd S)
    }
    void ordDown() {
        for (auto& b : buttons) if (mx >= b.rc.x && my >= b.rc.y && mx < b.rc.x + b.rc.w && my < b.rc.y + b.rc.h) { pressButton(b.id); return; }
        if (my < kOrdTop) return;
        for (int i = 0; i < (int)ord.size(); i++) { float x, y; ordCell(i, x, y);
            if (mx >= x && mx < x + ordTW() && my >= y && my < y + ordTH() + 22) { ordDrag = i; ordTarget = i; ordGrabX = mx - x; ordGrabY = my - y; return; } }
    }
    void ordUp() {
        if (ordDrag >= 0 && ordTarget >= 0 && ordTarget != ordDrag) { OrdLv o = ord[ordDrag]; ord.erase(ord.begin() + ordDrag); ord.insert(ord.begin() + ordTarget, o); }
        ordDrag = -1; ordTarget = -1;
    }
    void ordSave() {
        bool moved = false; for (int i = 0; i < (int)ord.size(); i++) if (ord[i].num != i + 1) moved = true;
        if (!moved) { ordClose(); setStatus("Order unchanged"); return; }
        std::error_code ec;
        char stamp[32]; std::time_t now = std::time(nullptr); std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H%M%S", std::localtime(&now));
        fs::path bk = home / (std::string("Levels backup ") + stamp); fs::create_directories(bk, ec);
        for (auto& e : fs::directory_iterator(levelDir, ec)) if (e.path().extension() == ".q3l") fs::copy_file(e.path(), bk / e.path().filename(), ec);
        if (ec) { setStatus("Could not make the backup, so nothing was changed: " + ec.message()); return; }
        // each block's look, as the blocks are now (the one most of its levels have)
        std::map<int, std::map<std::pair<int, int>, int>> votes;
        for (auto& o : ord) votes[(o.num - 1) / 5][{o.bg, o.tiles}]++;
        auto blockLook = [&](int b, std::pair<int, int>& lk) { auto it = votes.find(b); if (it == votes.end()) return false;
            int best = -1; for (auto& v : it->second) if (v.second > best) { best = v.second; lk = v.first; } return true; };
        const std::string openName = cur >= 0 && cur < (int)files.size() ? files[cur].filename().string() : "";
        std::string reopen; int looked = 0;
        std::vector<std::pair<fs::path, fs::path>> moves;            // (each to a temporary name first: no name is in use twice)
        for (int i = 0; i < (int)ord.size(); i++) {
            OrdLv& o = ord[i]; const int n = i + 1;
            std::string t = readFile(o.file);
            std::pair<int, int> lk;
            if (ordLook && (o.num - 1) / 5 != (n - 1) / 5 && blockLook((n - 1) / 5, lk) && (lk.first != o.bg || lk.second != o.tiles)) {
                Level lv; std::string err; if (lv.load(t, &err)) { lv.background = lk.first; lv.tiles = lk.second; t = lv.save(); looked++; } }
            fs::path tmp = levelDir / (".order-" + std::to_string(n) + ".tmp");
            if (!writeFile(tmp, t)) { setStatus("Could not write " + tmp.string() + " (the backup is in " + bk.string() + ")"); return; }
            fs::path to = levelDir / fileNameFor(n, o.name);
            if (o.file.filename().string() == openName) reopen = to.filename().string();
            moves.push_back({tmp, to});
        }
        for (auto& o : ord) fs::remove(o.file, ec);
        for (auto& m : moves) fs::rename(m.first, m.second, ec);
        ordClose(); scanFiles();
        int at = 0; for (int i = 0; i < (int)files.size(); i++) if (files[i].filename().string() == reopen) at = i;
        openLevel(at);
        setStatus("New order saved" + std::string(looked ? " (" + std::to_string(looked) + (looked == 1 ? " level takes its new block's look)" : " levels take their new block's look)") : "") + ". Backup: " + bk.filename().string());
    }
    void drawOrder() {
        buttons.clear(); g.clear(C_BG);
        const float tw = ordTW(), th = ordTH();
        std::vector<int> show; for (int i = 0; i < (int)ord.size(); i++) if (i != ordDrag) show.push_back(i);   // (the dragged one's place: where it would land)
        if (ordDrag >= 0) show.insert(show.begin() + std::max(0, std::min((int)show.size(), ordTarget)), -1);
        g.clip(nullptr);
        for (int row = 0; row * 5 < (int)show.size(); row++) {          // the blocks of 5: a label each
            float x, y; ordCell(row * 5, x, y); if (y + th < kOrdTop || y > H) continue;
            char b[32]; snprintf(b, sizeof b, "%d-%d", row * 5 + 1, row * 5 + 5); g.text(b, 18, y + th / 2 - 8, 14, C_MUTED, true);
        }
        for (int k = 0; k < (int)show.size(); k++) {
            float x, y; ordCell(k, x, y); if (y + th + 24 < kOrdTop || y > H) continue;
            if (show[k] < 0) { g.frame(x, y, tw, th, C_YELLOW, 2); continue; }   // (where the dragged level will go)
            const OrdLv& o = ord[show[k]];
            if (o.tex) { SDL_FRect d{x, y, tw, th}; SDL_RenderCopyF(ren, o.tex, nullptr, &d); }
            g.frame(x, y, tw, th, C_LINE, 1);
            std::string lab = std::to_string(k + 1) + "  " + o.name; while (lab.size() > 4 && g.textWidth(lab, 13) > tw) lab.pop_back();
            g.text(lab, x, y + th + 4, 13, C_TEXT);
            if (o.num != k + 1) { std::string w = "was " + std::to_string(o.num); float ww = g.textWidth(w, 12, true); g.text(w, x + tw - ww, y + th + 4, 12, C_YELLOW, true); }
        }
        if (ordDrag >= 0) { const OrdLv& o = ord[ordDrag]; float x = mx - ordGrabX, y = my - ordGrabY;   // the level being dragged, under the pointer
            if (o.tex) { SDL_SetTextureAlphaMod(o.tex, 220); SDL_FRect d{x, y, tw, th}; SDL_RenderCopyF(ren, o.tex, nullptr, &d); SDL_SetTextureAlphaMod(o.tex, 255); }
            g.frame(x, y, tw, th, C_YELLOW, 2); g.text(o.name, x, y + th + 4, 13, C_YELLOW, true);
            if (my > H - 40) ordScroll = std::min(ordMaxScroll(), ordScroll + 12); else if (my < kOrdTop + 30) ordScroll = std::max(0.0f, ordScroll - 12);   // (near an edge: it scrolls)
        }
        g.rect(0, 0, W, kOrdTop, rgb(0x161920)); g.rect(0, kOrdTop, W, 1, C_LINE);   // the bar along the top
        g.text("Order levels", 18, 12, 20, C_TEXT, true);
        g.text("Drag a level to move it. Each row is a block of 5. Scroll for more.", 18, 38, 13, C_MUTED);
        float bx = W - 18 - 170; button(bx, 14, 170, 34, B_ORD_SAVE, "Save order", false, "Cmd S");
        bx -= 130; button(bx, 14, 120, 34, B_ORD_CANCEL, "Cancel", false, "Esc");
        bx -= 390; button(bx, 14, 380, 34, B_ORD_LOOK, std::string(ordLook ? "[x]" : "[  ]") + "  Moved levels take their new block's look", ordLook);
        if (!status.empty() && SDL_GetTicks() - statusT < 4000) { g.rect(0, H - 30, W, 30, rgb(0x161920)); float sw = g.textWidth(status, 13); g.text(status, W / 2 - sw / 2, H - 22, 13, C_YELLOW); }
    }
    void drawPanel() {
        buttons.clear();
        g.rect(panelX, 0, W - panelX, H, rgb(0x161920)); g.rect(panelX, 0, 1, H, C_LINE);
        float x = panelX + 14, w = W - panelX - 28, y = 14;
        // play button
        button(x, y, w, 40, B_PLAY, playing ? "Stop  (Esc)" : "Play level  (P)", playing);
        y += 52;
        if (playing) {
            g.text("Controls", x, y, 13, C_MUTED, true); y += 22;
            const char* rows[][2] = {{"A / D", "roll left / right"}, {"Space", "jump"}, {"S", "duck"}, {"W", "up (climb with the rotor)"}, {"Q", "use, read, press, arm up, rotor"},
                                     {"Mouse height", "aim (like Sammy)"}, {"Click", "throw a rock"}, {"R", "restart"}, {"Esc", "back to editing"}};
            for (auto& r : rows) { g.text(r[0], x, y, 14, C_TEXT, true); g.text(r[1], x + 108, y, 14, C_MUTED); y += 22; }
            y += 10;
            g.text("NOW", x, y, 11, C_MUTED, true); y += 18;
            { float v = sam.mode == Sammy::GROUND ? sam.sp : std::fabs(sam.vx); char b[96];
              snprintf(b, sizeof b, "Speed %.1fx base", v / kBase); g.text(b, x, y, 14, v > kBase * 1.05f ? C_CYAN : C_TEXT, true); y += 22;
              snprintf(b, sizeof b, "Rocks %d   Gas %d", sam.ammo, sam.gas); g.text(b, x, y, 14, C_TEXT); y += 22;
              snprintf(b, sizeof b, "Health %d   Lives %d", std::max(0, sam.health), sam.lives); g.text(b, x, y, 14, sam.hurtT ? C_RED : C_TEXT); y += 22;
              snprintf(b, sizeof b, "Score %ld", sam.score); g.text(b, x, y, 14, C_TEXT); y += 22;
              int ab = aimNow(); snprintf(b, sizeof b, "Aim %s%d   Time %.2f s", ab < kAimLevel ? "up " : ab > kAimLevel ? "down " : "level ", std::abs(kAimLevel - ab), playFrames / 60.0); g.text(b, x, y, 14, C_TEXT); y += 22; }
            if (sam.lastJump >= 0) { char b[64]; snprintf(b, sizeof b, "Last jump: %.0f px", sam.lastJump); g.text(b, x, y, 14, C_TEXT); y += 22; }

            return;
        }
        g.text("TOOLS", x, y, 11, C_MUTED, true); y += 18;
        Col sw[T_COUNT] = {{0, 0, 0, 0}, C_FLOOR, C_YELLOW, C_GOAL, C_MUTED, rgb(0xb4bccb), rgb(0x9aa3b5), rgb(0xdd0806), rgb(0x7a5a3a), C_CYAN, C_ORANGE, C_CYAN, C_ORANGE, C_PAD, C_RED, rgb(0xc8c8d0), {0, 0, 0, 0}};
        float hw = (w - 8) / 2;
        int col = 0;                                            // (the boost item only with momentum on)
        for (int t = 0; t < T_COUNT; t++) { if (t == T_BOOST && !P.momentum) continue; button(x + col * (hw + 8), y, hw, 28, B_TOOL0 + t, kToolName[t], tool == t, kToolKey[t], sw[t]); if (col) y += 32; col ^= 1; }
        if (col) y += 32;
        y += 6;
        if (tool == T_FUEL) {                                              // picture palette of Sammy's items
            g.text("ITEMS", x, y, 11, C_MUTED, true); y += 18;
            const int cols = 4; float cw = (w - (cols - 1) * 6) / cols, ch = 44;
            for (int i = 0; i < kItemPaletteN; i++) {
                float cx = x + (i % cols) * (cw + 6), cy = y + (i / cols) * (ch + 6);
                bool on = kItemPalette[i] == itemType, hov = mx >= cx && my >= cy && mx < cx + cw && my < cy + ch;
                g.roundRect(cx, cy, cw, ch, 5, on ? rgb(0x2c3242) : hov ? rgb(0x232733) : rgb(0x1d2029));
                if (on) g.frame(cx, cy, cw, ch, C_YELLOW);
                static const char* kShort[kItemPaletteN] = {"+60", "full", "life", "5000", "-45", "deadly", "half pts", "0 pts", "ammo 5", "ammo 3", "ammo 10", "fuel", "invinc.", "scroll", "key", "sniper", "scope"};
                static_assert(sizeof kShort / sizeof kShort[0] == kItemPaletteN, "a label for every item in the palette");
                look.itemIcon(kItemPalette[i], cx + 3, cy + 3, cw - 6, ch - 20);
                float tw = g.textWidth(kShort[i], 10); g.text(kShort[i], cx + (cw - tw) / 2, cy + ch - 15, 10, i < 4 ? C_GOAL : i < 8 ? C_RED : C_MUTED);
                buttons.push_back({{cx, cy, cw, ch}, B_ITEM0 + i});
            }
            y += ((kItemPaletteN + cols - 1) / cols) * (ch + 6) + 4;
            g.text(itemLabel(itemType), x, y, 15, C_TEXT, true); y += 20;
            g.textWrap(itemAbout(itemType), x, y, w, 12, C_MUTED); y += 36;
            return;
        }
        if (sel.k == Sel::ITEM) {                                          // the selected item
            g.text("SELECTED ITEM", x, y, 11, C_MUTED, true); y += 18;
            g.text(itemLabel(L.items[sel.i].type), x, y, 14, C_TEXT, true); y += 20;
            g.textWrap(itemAbout(L.items[sel.i].type), x, y, w, 12, C_MUTED); y += 34;
            if (L.items[sel.i].type != ITEM_BOOST) { g.text("- / = changes what it is", x, y, 12, C_MUTED); y += 24; }
        }
        if (tool == T_ENEMY) {                                             // picture palette of every enemy
            g.text("ENEMIES", x, y, 11, C_MUTED, true); y += 18;
            const int cols = 4; float cw = (w - (cols - 1) * 6) / cols, ch = 46;
            for (int i = 0; i < kEnemyTypeCount; i++) {
                float cx = x + (i % cols) * (cw + 6), cy = y + (i / cols) * (ch + 6);
                bool on = kEnemyTypes[i].type == enemyType, hov = mx >= cx && my >= cy && mx < cx + cw && my < cy + ch;
                g.roundRect(cx, cy, cw, ch, 5, on ? rgb(0x2c3242) : hov ? rgb(0x232733) : rgb(0x1d2029));
                if (on) g.frame(cx, cy, cw, ch, C_YELLOW);
                look.enemyIcon(kEnemyTypes[i].type, cx + 3, cy + 3, cw - 6, ch - 6);
                buttons.push_back({{cx, cy, cw, ch}, B_ENEMY0 + i});
            }
            y += ((kEnemyTypeCount + cols - 1) / cols) * (ch + 6) + 4;
            const EnemyInfo* in = enemyInfo(enemyType);
            if (in) { g.text(in->name, x, y, 15, C_TEXT, true); y += 20;
                g.textWrap(in->about, x, y, w, 12, C_MUTED); y += 36; }
            return;
        }
        if (sel.k == Sel::ENEMY) {                                         // the selected enemy
            const Enemy& e = L.enemies[sel.i]; const EnemyInfo* in = enemyInfo(e.type);
            g.text("SELECTED ENEMY", x, y, 11, C_MUTED, true); y += 18;
            if (in) { g.text(std::string(in->name) + (enemyFacesRight(e) ? "  (facing right)" : "  (facing left)"), x, y, 14, C_TEXT, true); y += 20;
                char b[128];
                if (*in->set6) { snprintf(b, sizeof b, "%s: %d   (9 / 0)", in->set6, e.w6); g.text(b, x, y, 12, C_TEXT); y += 18; }
                if (*in->setA) { snprintf(b, sizeof b, "%s: %d   (- / =)", in->setA, e.wA); g.text(b, x, y, 12, C_TEXT); y += 18; }
                if (e.type == kGhostType) {                       // his question and answers (the right one ticked)
                    std::vector<std::string> q = quizParts(e);
                    y += 2 + 16 * g.textWrap("\"" + q[0] + "\"", x, y, w, 12, C_YELLOW);
                    for (size_t i = 1; i < q.size(); i++) y += 16 * g.textWrap(std::string((int)i == e.w6 ? "[right] " : "  ") + std::to_string(i) + ". " + q[i], x, y, w, 12, (int)i == e.w6 ? C_TEXT : C_MUTED);
                    g.text("R: type the question and answers", x, y + 2, 12, C_MUTED); y += 22;
                }
                { int n = g.textWrap(in->about, x, y, w, 12, C_MUTED); y += std::max(34, 16 * n + 4); }
                g.text("X turns it round", x, y, 12, C_MUTED); y += 24; }
        }
        if (sel.k == Sel::LIFT) {                                          // the selected lift
            const Lift& d = L.lifts[sel.i]; char b[128];
            g.text("SELECTED LIFT", x, y, 11, C_MUTED, true); y += 18;
            g.text(std::string(d.horiz ? "Goes across" : "Goes up and down") + (d.wide ? ", wide" : ", narrow"), x, y, 14, C_TEXT, true); y += 20;
            snprintf(b, sizeof b, "Speed %d px a tick, starting %s   (9 / 0)", std::abs(d.speed), d.horiz ? (d.speed > 0 ? "right" : "left") : (d.speed > 0 ? "down" : "up")); g.text(b, x, y, 12, C_TEXT); y += 18;
            snprintf(b, sizeof b, "Travels %d to %d   (- / =)", d.lo, d.hi); g.text(b, x, y, 12, C_TEXT); y += 18;
            g.text("X: across / up and down    Z: wide / narrow", x, y, 12, C_MUTED); y += 24;
        }
        if (sel.k == Sel::WALL) { const Wall& d = L.walls[sel.i]; char b[96];
            g.text("SELECTED WALL", x, y, 11, C_MUTED, true); y += 18;
            g.text(d.style ? "Pillar (rocks break on it)" : "Rail (rocks pass through it)", x, y, 14, C_TEXT, true); y += 20;
            if (d.lock) { g.text(d.lock == 1 ? "Locked: a key opens it" : d.lock == 2 ? "Target gate: opens when every target is lit" : "Enemy gate: opens when the enemies are down", x, y, 12, C_YELLOW); y += 18; }
            snprintf(b, sizeof b, "From %d down to %d   (- / =)", (int)d.top, (int)d.bot); g.text(b, x, y, 12, C_TEXT); y += 18;
            g.text("X: pillar / rail. Shift+X: plain / locked / target gate.", x, y, 12, C_MUTED); y += 24; }
        if (sel.k == Sel::WHEEL) { const Wheel& c = L.wheels[sel.i]; char b[128];
            g.text("SELECTED CAROUSEL", x, y, 11, C_MUTED, true); y += 18;
            snprintf(b, sizeof b, "%d arms, %s platforms", c.arms, c.wide ? "wide" : "narrow"); g.text(b, x, y, 14, C_TEXT, true); y += 20;
            snprintf(b, sizeof b, "Size %d px out   (- / =)   Arms (Shift - / =)", c.radius); g.text(b, x, y, 12, C_TEXT); y += 18;
            snprintf(b, sizeof b, "%d degrees a second, %s   (9 / 0)", std::abs(c.speed), c.speed >= 0 ? "clockwise" : "anticlockwise"); g.text(b, x, y, 12, C_TEXT); y += 18;
            g.text("X: the other way    Z: wide / narrow. The hub and spokes don't collide.", x, y, 12, C_MUTED); y += 24; }
        if (sel.k == Sel::BAR) { const Bar& b = L.bars[sel.i]; char s[96];
            g.text("SELECTED BAR", x, y, 11, C_MUTED, true); y += 18;
            snprintf(s, sizeof s, "%d px long at height %d   (- / =)", (int)(b.r - b.l), (int)b.y); g.text(s, x, y, 12, C_TEXT); y += 18;
            g.textWrap("In play, Q while jumping or falling puts Sammy's arm up; it catches the bar and he hangs. Space drops.", x, y, w, 12, C_MUTED); y += 40; }
        if (sel.k == Sel::SIGN) { const Sign& sg = L.signs[sel.i];
            g.text("SELECTED SIGN", x, y, 11, C_MUTED, true); y += 18;
            g.textWrap(sg.text, x, y, w, 13, C_TEXT); y += 38;
            if (sg.type == 4) { g.textWrap("Intro message: unseen; opens by itself once Sammy has beamed in and can move (once a visit)", x, y, w, 12, C_YELLOW); y += 34; }
            else if (sg.type == 5) { g.textWrap("Message at this spot: unseen; opens when Sammy comes to the box around it (once a visit)", x, y, w, 12, C_YELLOW); y += 34; }
            g.textWrap("Words in [ ] become each control: [move] [jump] [throw] [aim] [power] [action] [up] [down] [rotor] [sniperaim] [pause]", x, y, w, 11, C_MUTED); y += 32;
            g.text("R: edit the message    9 / 0: colour, or message", x, y, 12, C_MUTED); y += 24; }
        if (sel.k == Sel::ACID) { char b[128];
            g.text("RISING ACID", x, y, 11, C_MUTED, true); y += 18;
            snprintf(b, sizeof b, "Starts rising after %d s   (9 / 0)", L.acid.delay); g.text(b, x, y, 12, C_TEXT); y += 18;
            snprintf(b, sizeof b, "Rises %d px a second   (- / =)", L.acid.speed); g.text(b, x, y, 12, C_TEXT); y += 18;
            g.textWrap("Drag its lines: where it starts, where it stops. It kills Sammy (even invincible) and the red and blue robots, and drops back when he loses a life.", x, y, w, 12, C_MUTED); y += 58; }
        if (sel.k == Sel::LOCK) { const Lock& k = L.lock; char b[128];
            g.text("SELECTED CODE LOCK", x, y, 11, C_MUTED, true); y += 18;
            snprintf(b, sizeof b, "%d buttons (9 / 0), a code of %d presses (- / =)", (int)k.colours.size(), k.len); g.text(b, x, y, 12, C_TEXT); y += 18;
            std::string op = k.liftT >= 0 ? "Opens: lift " + std::to_string(k.liftT + 1) + " appears" : k.wallT >= 0 ? "Opens: wall " + std::to_string(k.wallT + 1) + " goes" : "Opens: nothing yet";
            g.text(op + "   (X)", x, y, 12, C_TEXT); y += 18;
            g.textWrap("A new random code each time the level starts. A wrong code just starts it again.", x, y, w, 12, C_MUTED); y += 40; }
        button(x, y, hw, 28, B_UNDO, "Undo"); button(x + hw + 8, y, hw, 28, B_REDO, "Redo"); y += 34;
        button(x, y, hw, 28, B_SNAP, snap ? "Snap: on" : "Snap: off", false, "G"); button(x + hw + 8, y, hw, 28, B_SMOOTH, "Smooth", false, "M"); y += 42;
        g.text("LEVEL", x, y, 11, C_MUTED, true); y += 18;
        std::string fn = files.empty() ? "(no file)" : files[cur].filename().string();
        g.text(L.name, x, y, 16, C_TEXT, true); y += 22;
        std::string pos = files.empty() ? "" : "Level " + std::to_string(cur + 1) + " of " + std::to_string(files.size());
        g.text(pos + (dirty ? "  -  not saved" : ""), x, y, 13, dirty ? C_YELLOW : C_MUTED); y += 24;
        button(x, y, hw, 28, B_PREV, "< Prev", false, "["); button(x + hw + 8, y, hw, 28, B_NEXT, "Next >", false, "]"); y += 34;
        button(x, y, hw, 28, B_SAVE, "Save", false, "Cmd S"); button(x + hw + 8, y, hw, 28, B_NEW, "New", false, "Cmd N"); y += 34;
        button(x, y, hw, 28, B_RENAME, "Rename", false, "R"); button(x + hw + 8, y, hw, 28, B_HELP, "Help", help, "H"); y += 34;
        button(x, y, hw, 28, B_BG, "Background " + std::to_string(L.background), false, "K"); button(x + hw + 8, y, hw, 28, B_TILES, "Platforms " + std::to_string(L.tiles), false, "Y"); y += 34;
        button(x, y, hw, 28, B_ACID, L.acid.on ? "Acid: on" : "Acid: off", L.acid.on); button(x + hw + 8, y, hw, 28, B_ORDER, "Order levels", false); y += 40;
        {   // what in this level Sammy itself couldn't have (then it can't play exactly as it would in Sammy)
            std::vector<std::string> v = notLikeSammy(L, P);
            g.text("AS IN SAMMY?", x, y, 11, C_MUTED, true); y += 18;
            if (v.empty()) { g.text("Yes: everything here is in Sammy", x, y, 13, C_GOAL); y += 24; }
            else {
                g.text(std::to_string(v.size()) + (v.size() == 1 ? " thing" : " things") + " Sammy can't have:", x, y, 13, C_ORANGE, true); y += 18;
                for (size_t i = 0; i < v.size() && i < 4; i++) { g.textWrap("- " + v[i], x, y, w, 12, C_TEXT); y += 16 * std::max(1.0f, std::ceil(g.textWidth("- " + v[i], 12) / w)); }
                if (v.size() > 4) { g.text("and " + std::to_string(v.size() - 4) + " more", x, y, 12, C_MUTED); y += 16; }
                y += 8;
            }
        }
        if (!lastResult.empty()) { g.text("LAST TEST", x, y, 11, C_MUTED, true); y += 18; g.text(lastResult, x, y, 13, C_TEXT); y += 20; }
        (void)fn;
    }
    void drawTop() {
        g.text("Quagmire 3", 16, 14, 20, C_YELLOW, true);
        float x = 16 + g.textWidth("Quagmire 3", 20, true) + 10;
        g.text(playing ? "Play test" : "Level editor", x, 17, 16, C_MUTED);
        std::string hint;
        if (renaming) hint = "";
        else if (playing) hint = "A D roll, Space jumps, S ducks, W up. Q uses a teleporter, reads a sign, presses a lock button, picks up, puts the arm up (jumping) or starts the rotor.";
        else switch (tool) {
            case T_SELECT: hint = "Click to select, drag to move. Double-click a floor to add a bend point. Delete removes."; break;
            case T_FLOOR: hint = drafting ? "Click for corners, drag for curves. Enter, double-click or right-click to finish." : "Click to start a floor. Click for straight pieces, drag for curves."; break;
            case T_START: hint = "Click where Sammy starts. He drops onto the floor below."; break;
            case T_GOAL: hint = "Click above a floor to put the exit teleporter there. In play: stand under it, press Q."; break;
            case T_LADDER: hint = "Click on a floor (or just under it): a ladder goes down from it to the next floor below."; break;
            case T_LIFT: hint = "Click to place a lift. Selected: X across / up and down, Z wide, 9 / 0 speed, - / = how far it goes."; break;
            case T_WALL: hint = "Click where a wall's top goes: it reaches down to the floor below. Selected: X rail / pillar, - / = height."; break;
            case T_BAR: hint = "Click to place a bar. In play Sammy jumps with his arm up (Q) to hang from it. Selected: - / = length."; break;
            case T_TRAP: hint = "Click on a floor to put a trapdoor in it (click it again to take it away). Up to 3 a floor."; break;
            case T_SIGN: hint = "Click above a floor for a sign, then type its message. Q next to it in play shows it. Selected: R edits, 9 / 0 colour."; break;
            case T_LOCK: hint = "Click above a floor for the code lock. Selected: 9 / 0 buttons, - / = code length, X what it opens."; break;
            case T_BOOST: hint = "Click to place a boost item: top speed for a few seconds."; break;
            case T_FUEL: hint = "Pick an item in the panel (or - / =), then click to place it on a floor. Sammy ducks to pick it up."; break;
            case T_PAD: hint = padPending >= 0 ? "Now click where this pad leads. Esc cancels." : "Click above a floor for one teleporter, then for its partner. Q under one takes Sammy to the other."; break;
            case T_ENEMY: hint = "Pick an enemy in the panel, then click to place it on a floor. X turns it round."; break;
            case T_ERASE: hint = "Click anything to remove it."; break;
            default: break;
        }
        float hx = fx + 2, hy = fy + kLevelH * fs_ + 6;
        if (SDL_GetTicks() - statusT < 4000 && !status.empty()) g.text(status, hx, hy, 13, C_YELLOW);
        else g.text(hint, hx, hy, 13, C_MUTED);
        if (inField(mx, my) && !playing) { Vec2 m = mouseWorld(tool != T_SELECT); char b[32]; snprintf(b, sizeof b, "%d, %d", (int)std::lround(m.x), (int)std::lround(m.y)); g.text(b, fx + kLevelW * fs_ - g.textWidth(b, 13), hy, 13, C_MUTED); }
        if (renaming) {
            float w = 420, h = 110, x0 = (W - w) / 2, y0 = H / 2 - h / 2;
            g.rect(0, 0, W, H, rgb(0, 140)); g.roundRect(x0, y0, w, h, 10, C_PANEL); g.frame(x0, y0, w, h, C_LINE);
            std::string what = signEdit >= 0 ? "Sign message (a | starts a new line)" : "Level name";
            if (quizEdit >= 0) what = quizStep == 0 ? "White twin: his question" : "Answer " + std::to_string(quizStep) + (quizStep >= 3 ? " (leave it empty to stop at " + std::to_string(quizStep - 1) + ")" : "");
            g.text(what, x0 + 16, y0 + 14, 13, C_MUTED, true);
            g.roundRect(x0 + 16, y0 + 36, w - 32, 32, 6, C_FIELD);
            std::string shown = nameEdit; while (shown.size() > 6 && g.textWidth(shown, 16) > w - 60) shown.erase(0, 1);
            float tw = g.text(shown, x0 + 26, y0 + 43, 16, C_TEXT);
            if ((SDL_GetTicks() / 500) % 2) g.rect(x0 + 27 + tw, y0 + 42, 1.5f, 20, C_YELLOW);
            g.text(quizEdit >= 0 ? (quizStep < 4 ? "Enter for the next part, Esc to cancel" : "Enter to save, Esc to cancel") : "Enter to save, Esc to cancel", x0 + 16, y0 + 80, 13, C_MUTED);
        }
        if (help && !playing) drawHelp();
    }
    // a sign's words, with [rotor], [action] and [up] put in as this machine's buttons (the Switch has its own layout)
    std::string signWords(std::string t) const {
        const char* sub[][3] = {{"[rotor]", "L3 (press the left stick)", "Q"}, {"[action]", "X", "Q"}, {"[up]", "Up", "W"},
            // (Quagmire 3: for the training levels' messages: each control as the Switch and the Mac have it)
            {"[move]", "the left stick (or the d-pad)", "A and D"}, {"[left]", "left", "A"}, {"[right]", "right", "D"}, {"[down]", "down", "S"},
            {"[jump]", "A", "Space"}, {"[throw]", "ZR", "a click"}, {"[aim]", "the right stick (up and down)", "the mouse"},
            {"[power]", "the right stick (left and right)", "a controller's right stick (left and right)"},
            {"[sniperaim]", "the right stick", "the mouse"}, {"[pause]", "+", "Esc"}, {"[menu]", "-", "Esc"}};
        for (auto& r : sub) for (size_t p; (p = t.find(r[0])) != std::string::npos;) { std::string w = switchUI ? std::string(D(r[1])) : std::string(r[2]); t.replace(p, std::strlen(r[0]), w); }
        return t;
    }
    void drawSign() {
        // (the Switch and Deck: the box and its words grow with the level's enlargement, so they read at the same size
        //  as the level itself, handheld or on a TV; on the Mac, as they were)
        const float K = switchUI ? std::max(1.0f, fs_) : 1.0f;
        const float fsz = 15 * K, lh = 20 * K, rh0 = 22 * K, pad = 16 * K, hint = 12 * K;
        if (quizUp()) {                                                     // a white twin's question, in a sign's box (the game waits)
            std::vector<std::string> parts = quizParts(L.enemies[sam.signNow - kQuizBase]);
            float w = std::min(460.0f * K, kLevelW * fs_ - 40 * K), x0 = fx + (kLevelW * fs_ - w) / 2, y0 = fy + kLevelH * fs_ * 0.24f;
            auto rowsOf = [&](const std::string& s, float width) { return std::max(1.0f, std::ceil(g.textWidth(s, fsz) / width)); };
            float h = 64 * K + lh * rowsOf(parts[0], w - 2 * pad) + 8 * K;
            for (size_t i = 1; i < parts.size(); i++) h += rh0 * rowsOf(parts[i], w - 56 * K);
            g.roundRect(x0, y0, w, h, 8 * K, rgb(0xf4f1e4, 245)); g.frame(x0, y0, w, h, rgb(0x000000), 2 * K);
            float y = y0 + pad; g.textWrap(parts[0], x0 + pad, y, w - 2 * pad, fsz, rgb(0x101010)); y += lh * rowsOf(parts[0], w - 2 * pad) + 8 * K;
            quizRows.clear();
            for (size_t i = 1; i < parts.size(); i++) {
                float rh = rh0 * rowsOf(parts[i], w - 56 * K); bool on = (int)i - 1 == quizSel;
                quizRows.push_back({x0 + 10 * K, y - 3 * K, w - 20 * K, rh});
                if (on) g.roundRect(x0 + 10 * K, y - 3 * K, w - 20 * K, rh, 5 * K, rgb(0xd8d0b0, 255));
                g.text(on ? ">" : "", x0 + 20 * K, y, fsz, rgb(0x101010), true);
                g.textWrap(parts[i], x0 + 40 * K, y, w - 56 * K, fsz, rgb(0x101010)); y += rh;
            }
            g.text(switchUI ? "Up / down to choose, A to answer" : "Up / down (or the mouse) to choose, Enter to answer", x0 + pad, y0 + h - 26 * K, hint, rgb(0x606060));
            return;
        }
        if (playing && sam.signNow >= 0 && sam.signNow < (int)L.signs.size()) {   // a sign's message (the game waits)
            std::string tx = signWords(L.signs[sam.signNow].text); for (auto& c : tx) if (c == '|') c = '\n';
            float w = std::min(460.0f * K, kLevelW * fs_ - 40 * K), x0 = fx + (kLevelW * fs_ - w) / 2, y0 = fy + kLevelH * fs_ * (L.signs[sam.signNow].isMessage() ? 0.07f : 0.28f);   // (a message: high up, clear of the play)
            std::vector<std::string> lines; { std::string cur; for (char c : tx) { if (c == '\n') { lines.push_back(cur); cur.clear(); } else cur += c; } lines.push_back(cur); }
            float h = 64 * K; for (auto& ln : lines) h += lh * std::max(1.0f, std::ceil(g.textWidth(ln, fsz) / (w - 2 * pad)));
            g.roundRect(x0, y0, w, h, 8 * K, rgb(0xf4f1e4, 245)); g.frame(x0, y0, w, h, rgb(0x000000), 2 * K);
            float y = y0 + pad; for (auto& ln : lines) { g.textWrap(ln, x0 + pad, y, w - 2 * pad, fsz, rgb(0x101010)); y += lh * std::max(1.0f, std::ceil(g.textWidth(ln, fsz) / (w - 2 * pad))); }
            if (L.signs[sam.signNow].isMessage()) {                       // (Quagmire 3: a message: a press goes on only after a moment)
                if (msgHold >= kMsgHold) g.text(switchUI ? "Press any button to go on" : "Press any key or click to go on", x0 + pad, y0 + h - 26 * K, hint, rgb(0x606060));
                else { float bw = (w - 2 * pad) * msgHold / (float)kMsgHold; g.rect(x0 + pad, y0 + h - 20 * K, bw, 3 * K, rgb(0xb0a890)); }
            } else
            g.text(switchUI ? "Press A to go on" : "Press any key or click to go on", x0 + pad, y0 + h - 26 * K, hint, rgb(0x606060));
        }
    }
    void drawHelp() {
        float w = 600, h = 560, x0 = fx + (kLevelW * fs_ - w) / 2, y0 = fy + 20;
        g.roundRect(x0, y0, w, h, 10, rgb(0x0a0c11, 235)); g.frame(x0, y0, w, h, C_LINE);
        float y = y0 + 16;
        g.text("Keys", x0 + 18, y, 18, C_YELLOW, true); y += 32;
        const char* rows[][2] = {
            {"V F S O D I", "tools: select, floor, start, exit, ladder, lift"}, {"W A J Q C", "wall, bar, trapdoor, sign, code lock"},
            {"B U T N E", "boost, fuel, teleporters, enemies, erase"}, {"Y", "platform style (Sammy's 5 tile sets)"},
            {"P", "play the level from Sammy's start"}, {"Shift P", "play from the mouse pointer"},
            {"Esc", "stop playing / cancel what you are doing"},
            {"Enter", "finish the floor you are drawing"}, {"M", "smooth the selected floor into a curve"},
            {"Arrows", "nudge the selection 1 px (Shift: 10 px)"}, {"Delete", "remove the selection"},
            {"G", "snap to a 10 px grid on/off"}, {"L", "show the last test's path on/off"},
            {"Cmd Z / Shift Cmd Z", "undo / redo"}, {"Cmd S", "save (also saved when you play or change level)"},
            {"Cmd N", "new level"}, {"[  ]", "previous / next level"}, {"R", "rename the level"}, {"K", "next background"},
            {"X  Z", "the selected thing's other kind (the panel says); Z: lift wide"}, {"9 / 0  - / =", "the selected thing's settings"},
            {"Playing", "A D roll, Space jump, S duck, W up, Q use / read / press / arm up / rotor"}};
        for (auto& r : rows) { g.text(r[0], x0 + 18, y, 14, C_TEXT, true); g.text(r[1], x0 + 178, y, 14, C_MUTED); y += 23; }
        g.text("Levels are saved in Documents / Quagmire 3 / Levels", x0 + 18, y + 6, 13, C_MUTED);
    }
    void draw() {
        layout(); g.updateScale(win);
        if (switchUI) {
            // (Quagmire 3) the title theme on the title screen and its menus; starting a game (or leaving the title
            // any other way) fades it slowly out
            Sound::music(!playing && (nxMode == 0 || nxMode == 1) ? Sound::kMusicTitle : Sound::kMusicNone, 4.0f, 0.3f);
            drawSwitch(); SDL_RenderPresent(ren); return; }
        if (playing) {                                          // just the game, on black
            buttons.clear();                                    // (no panel buttons while playing)
            g.clear(rgb(0x000000));
            drawField(); drawSign();
            if (playFrames < 240) g.text(L.name + (switchUI ? D("      (+: pause    -: menu)") : "      (Esc: back to the editor    R: restart    Cmd+F: full screen)"), fx + 8, fy + 6, 13, rgb(0xffffff, (Uint8)std::min(255, (240 - playFrames) * 2)));
            if (sam.dead) g.text("GAME OVER", fx + kLevelW * fs_ / 2 - 60, fy + kLevelH * fs_ / 2 - 20, 24, rgb(0xffff00));
            SDL_RenderPresent(ren);
            return;
        }
        if (ordOpen) { drawOrder(); SDL_RenderPresent(ren); return; }   // (Quagmire 3: the Order Levels screen)
        g.clear(C_BG);
        drawField(); drawPanel(); drawTop();
        SDL_RenderPresent(ren);
    }

    // ---------- scripted runs (for testing): Q3_SCRIPT=file ----------
    SDL_Keycode keyByName(const std::string& n) { SDL_Keycode k = SDL_GetKeyFromName(n.c_str()); return k; }
    void runScript() {
        if (swait > 0) { swait--; return; }
        while (sline < script.size()) {
            std::istringstream ls(script[sline++]); std::string c; ls >> c;
            if (c.empty() || c[0] == '#') continue;
            auto toPt = [&](float x, float y) { layout(); mx = sx(x); my = sy(y); };
            if (c == "wait") { ls >> swait; return; }
            else if (c == "key" || c == "keydown" || c == "keyup") {
                std::string n; ls >> n; Uint16 mod = 0;
                while (n.find('+') != std::string::npos) { std::string m = n.substr(0, n.find('+')); n = n.substr(n.find('+') + 1); if (m == "cmd") mod |= KMOD_GUI; if (m == "shift") mod |= KMOD_SHIFT; }
                SDL_Keycode k = keyByName(n);
                if (c != "keyup") key(k, mod, true, false);
                if (c != "keydown") key(k, mod, false, false);
            } else if (c == "click" || c == "rclick" || c == "dclick") { float x, y; ls >> x >> y; toPt(x, y); mouseDown(c == "rclick" ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT, c == "dclick"); mouseUp(); }
            else if (c == "press") { float x, y; ls >> x >> y; toPt(x, y); mouseDown(SDL_BUTTON_LEFT, false); }
            else if (c == "move") { float x, y; ls >> x >> y; toPt(x, y); mouseMove(); }
            else if (c == "release") { mouseUp(); }
            else if (c == "button") { int id; ls >> id; pressButton(id); }
            else if (c == "nx") { int b, d; ls >> b >> d; padHeld = d ? (padHeld | (1u << b)) : (padHeld & ~(1u << b)); switchButton(b, d != 0); nxAfterButtons(); }   // a Joy-Con button (Switch menu tests)
            else if (c == "shot") {
                std::string f; ls >> f; draw();
                int pw, ph; SDL_GetRendererOutputSize(ren, &pw, &ph);
                SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, pw, ph, 32, SDL_PIXELFORMAT_ARGB8888);
                SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch); SDL_SaveBMP(s, f.c_str()); SDL_FreeSurface(s);
            } else if (c == "fshot") {                                       // the level picture alone, at Sammy's 640 x 480
                std::string f; ls >> f; draw();
                SDL_SetRenderTarget(ren, look.screen);
                SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, kLevelW, kLevelH, 32, SDL_PIXELFORMAT_ARGB8888);
                { SDL_Rect ls = look.levelSrc(); SDL_RenderReadPixels(ren, &ls, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch); } SDL_SaveBMP(s, f.c_str()); SDL_FreeSurface(s);
                SDL_SetRenderTarget(ren, nullptr);
            } else if (c == "things") { for (auto& e : L.enemies) printf("enemy %d at %.0f,%.0f\n", e.type, e.x, e.y); for (auto& it : L.items) { QR b = itemBox(it); printf("item %s box %d %d %d %d\n", itemLabel(it.type), b.l, b.t, b.r, b.b); }
                for (auto& f : sam.foes) printf("foe %d r %d %d %d %d\n", f.type, f.r.l, f.r.t, f.r.r, f.r.b); fflush(stdout);
            } else if (c == "clickpx") { ls >> mx >> my; mouseDown(SDL_BUTTON_LEFT, false); mouseUp();
            } else if (c == "print") { std::string rest; std::getline(ls, rest); printf("%s | playing=%d won=%d dead=%d x=%.0f y=%.0f gas=%d floors=%zu items=%zu pads=%zu dirty=%d file=%s\n", rest.c_str(), playing, sam.won, sam.dead, sam.x, sam.y, sam.gas, L.floors.size(), L.items.size(), L.pads.size(), dirty, files.empty() ? "" : files[cur].filename().string().c_str()); fflush(stdout); }
            else if (c == "quit") { quit = true; return; }
        }
    }

    int run(int argc, char** argv) {
        for (int i = 1; i < argc; i++) if (std::string(argv[i]) == "--selftest") return selftest(i + 1 < argc ? argv[i + 1] : bundledLevels().string());
        if (const char* sc = std::getenv("Q3_SCRIPT")) { std::istringstream in(readFile(sc)); std::string l; while (std::getline(in, l)) script.push_back(l); }
        SDL_SetMainReady();
#ifdef __SWITCH__
        romfsInit(); switchUI = true;
#endif
#ifdef Q3_DECK
        switchUI = true;                                              // (the Steam Deck: the Switch's game)
        SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "1");
#endif
        if (std::getenv("Q3_SWITCHUI")) switchUI = true;
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK | SDL_INIT_EVENTS) != 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
        if (!getenv("Q3_SCRIPT")) Sound::init();                          // Sammy's sounds (the game runs without them too)
#ifdef __SWITCH__
        nxVideo(true);
#else
#ifdef Q3_DECK
        win = SDL_CreateWindow(GAME_NAME, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 800,
                               std::getenv("Q3_WINDOWED") ? SDL_WINDOW_RESIZABLE : SDL_WINDOW_FULLSCREEN_DESKTOP);   // (the Deck: its whole screen)
        SDL_ShowCursor(SDL_DISABLE);
#else
        win = SDL_CreateWindow(GAME_NAME, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, switchUI ? 720 : 800, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
#endif
#endif
        if (!win) { fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
        if (!switchUI) SDL_SetWindowMinimumSize(win, 900, 620);
        crossCursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_CROSSHAIR); arrowCursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
        if (!ren) ren = SDL_CreateRenderer(win, -1, std::getenv("Q3_SCRIPT") ? SDL_RENDERER_SOFTWARE : (SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));
        if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!ren || !g.init(ren, win) || !look.init(ren)) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
        if (switchUI) look.setWide(kSideX);                              // (the level drawn 16:9: what goes past its edge is seen)
#ifndef NINJA_EL
        if (switchUI) { gPlayL = -kSideX; gPlayR = kLevelW + kSideX; }  // (and all of it played: Sammy, his rocks and the enemies
#endif                                                                  //  go right out to the screen's edges)
        // folders: Documents/Quagmire 3/Levels (your own level files, for the editor)
        home = homeDir(); levelDir = home / "Levels"; paramsPath = home / "physics.txt";
        std::error_code ec; fs::create_directories(levelDir, ec);
        scanFiles();
        if (files.empty()) newLevel();
        loadParams();
        openLevel(0);
        if (switchUI) {
            nxLoadSettings(); nxLoadHi();
            for (int i = 0; i < kCampaignCount; i++) campFiles.push_back(fs::path(std::string("campaign:") + kCampaign[i].name));   // (inside the program)
            for (int i = 0; i < kTrainingCount; i++) trainFiles.push_back(fs::path(std::string("campaign:") + kTraining[i].name));   // (Quagmire 3: training, 900 up)
            nxLoadProgress(); nxLoadTraining(); nxMakeTitle();
        }
#ifdef Q3_DECK
        for (int i = 0; i < SDL_NumJoysticks() && !pad; i++) if (SDL_IsGameController(i)) pad = SDL_GameControllerOpen(i);   // (the Deck's controls)
        if (false)
#endif
        if (switchUI) { for (int i = 0; i < SDL_NumJoysticks() && !joy; i++) joy = SDL_JoystickOpen(i); }   // (the Switch: raw Joy-Con buttons)
        else for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) { pad = SDL_GameControllerOpen(i); break; }

        Uint64 freq = SDL_GetPerformanceFrequency(), last = SDL_GetPerformanceCounter(); double acc = 0, avgDt = 1.0 / 60; unsigned frameNo = 0;
        bool vsync = false; { SDL_RendererInfo ri; if (SDL_GetRendererInfo(ren, &ri) == 0) vsync = (ri.flags & SDL_RENDERER_PRESENTVSYNC) != 0; }
        const bool scripted = !script.empty();
        while (!quit) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (switchUI && e.type != SDL_QUIT && e.type != SDL_JOYDEVICEADDED) continue;   // (the Switch: Joy-Cons only, read below)
                if (ordOpen && e.type != SDL_QUIT && ordEvent(e)) continue;   // (the Order Levels screen takes the mouse)
                switch (e.type) {
                case SDL_QUIT: quit = true; break;
                case SDL_KEYDOWN: key(e.key.keysym.sym, e.key.keysym.mod, true, e.key.repeat != 0); break;
                case SDL_KEYUP: key(e.key.keysym.sym, e.key.keysym.mod, false, false); break;
                case SDL_TEXTINPUT: if (renaming && nameEdit.size() < (signEdit >= 0 ? 200u : quizEdit >= 0 ? (quizStep == 0 ? 140u : 60u) : 48u)) nameEdit += e.text.text; break;
                case SDL_MOUSEMOTION: mx = (float)e.motion.x; my = (float)e.motion.y; mouseMove(); break;
                case SDL_MOUSEBUTTONDOWN: {
                    mx = (float)e.button.x; my = (float)e.button.y;
                    Uint32 now = SDL_GetTicks(); bool dbl = e.button.clicks >= 2 || (now - lastClickT < 350 && std::hypot(mx - lastClickX, my - lastClickY) < 5);
                    lastClickT = now; lastClickX = mx; lastClickY = my;
                    if (!renaming) mouseDown(e.button.button, dbl);
                    break;
                }
                case SDL_MOUSEBUTTONUP: mouseUp(); break;
#ifdef Q3_DECK
                case SDL_CONTROLLERDEVICEADDED: if (!pad) pad = SDL_GameControllerOpen(e.cdevice.which); break;   // (a controller connected later)
                case SDL_CONTROLLERDEVICEREMOVED: if (pad && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) == e.cdevice.which) {
                    SDL_GameControllerClose(pad); pad = nullptr; for (int i = 0; i < SDL_NumJoysticks() && !pad; i++) if (SDL_IsGameController(i)) pad = SDL_GameControllerOpen(i); } break;
#else
                case SDL_CONTROLLERDEVICEADDED: if (!pad && !switchUI) pad = SDL_GameControllerOpen(e.cdevice.which); break;
#endif
#ifndef Q3_DECK
                case SDL_JOYDEVICEADDED: if (switchUI && !joy) joy = SDL_JoystickOpen(e.jdevice.which); break;
                case SDL_CONTROLLERBUTTONDOWN: padButton(e.cbutton.button, true); break;
                case SDL_CONTROLLERBUTTONUP: padButton(e.cbutton.button, false); break;
                case SDL_CONTROLLERAXISMOTION:
                    if (playing && e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) { held.left = e.caxis.value < -16000; held.right = e.caxis.value > 16000; }
                    if (playing && e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) { held.up = e.caxis.value < -20000; held.down = e.caxis.value > 20000; }
                    if (playing && e.caxis.axis == SDL_CONTROLLER_AXIS_RIGHTY) padStickY = e.caxis.value / 32767.0f;
                    if (playing && e.caxis.axis == SDL_CONTROLLER_AXIS_RIGHTX) padStickX = e.caxis.value / 32767.0f;
                    if (playing && e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT && e.caxis.value > 16000 && !trigHeld) { fireQ = true; } if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) trigHeld = e.caxis.value > 16000;
                    break;
#else
                case SDL_JOYDEVICEADDED: case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP: case SDL_CONTROLLERAXISMOTION: break;   // (the Deck: read each frame, as the Switch's)
#endif
                default: break;
                }
            }
            if (switchUI) { switchPoll();                                   // (screen changes come in from black over a quarter second;
                if (fadeLen > 0 && fadeA > 0) { fadeT++; fadeA = (int)std::lround(255 * (1 - ease(fadeT / (float)fadeLen))); if (fadeT >= fadeLen) { fadeLen = 0; fadeA = 0; } }   //  after a Game Over, slowly)
                else { fadeLen = 0; fadeA = std::max(0, fadeA - 17); } }
            if (std::fabs(padStickY) > 0.25f && playing && !sam.sniper) { if (!padAiming) { padAim = (float)aimNow(); padAiming = true; } padAim = std::max(2.0f, std::min((float)kAimBands, padAim + padStickY * 0.25f)); }
            if (scripted) { runScript(); if (playing) stepPlay(); if (quit) break; continue; }   // one game step per script frame, no drawing
            Uint64 now = SDL_GetPerformanceCounter(); double dt = (double)(now - last) / freq; last = now;
            if (dt > 0 && dt < 0.1) avgDt = avgDt * 0.95 + dt * 0.05;      // how often the screen is actually refreshing
            // The game steps 60 times a second (the Mac's ticks); Sammy moves every 2nd step, as in the original. On a
            // 60 Hz (or 120 Hz) screen the steps are locked to the screen's refreshes, so every one of Sammy's moves
            // shows for exactly the same time: stepping by the clock instead makes some moves show for one refresh
            // and others for three, which is what makes motion judder.
            const double kMacTick = 1.0 / 60.1475;
            if (avgDt > 0.0150 && avgDt < 0.0185) { if (playing) stepPlay(); acc = 0; }
            else if (avgDt > 0.0075 && avgDt < 0.0092) { if (playing && (frameNo & 1)) stepPlay(); acc = 0; }
            else { acc += dt; if (acc > 0.25) acc = 0.25; while (acc >= kMacTick) { acc -= kMacTick; if (playing) stepPlay(); } }
            frameNo++;
            draw();
            if (!vsync) SDL_Delay(1);                                       // (with vsync the screen refresh paces drawing)
        }
        autosave();
        if (pad) SDL_GameControllerClose(pad);
        SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit();
        return 0;
    }
};

int main(int argc, char** argv) {
    static App app;
    return app.run(argc, argv);
}
