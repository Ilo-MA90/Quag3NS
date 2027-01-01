// Quagmire 3 - levels, the level file format, and Sammy's movement (ported from the Physics Lab).
#include "world.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <queue>
#include <functional>

void Floor::build() {
    segs.clear();
    if (pts.size() >= 2 && pts.back().x < pts.front().x) std::reverse(pts.begin(), pts.end());   // floors run left to right, so their top is always up
    for (size_t i = 0; i + 1 < pts.size(); i++) {
        Seg s{pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, 0, 0, 0};
        float dx = s.x2 - s.x1, dy = s.y2 - s.y1;
        s.len = std::sqrt(dx * dx + dy * dy);
        if (s.len < 0.01f) continue;                     // repeated point
        s.tx = dx / s.len; s.ty = dy / s.len;
        segs.push_back(s);
    }
}

// ---------- level files ----------
// A plain text file, one thing per line, so levels can also be read or fixed by hand:
//   quagmire3-level 1
//   name The Drop
//   start 52 60
//   floor 30,70 96,70 118,200          (a floor: its points, left to right or any order)
//   floor goal 480,240 560,240         (the goal floor)
//   item fuel 140 318                  (items: boost, fuel, health, poison, ammo5, ammo3, fullhealth, life, points,
//                                        deadly, halfscore, zeroscore, invincible: x, y of the middle of its picture)
//   pad 1 100 330                      (teleporter pads: two pads with the same number are linked)
//   lift 150 370 across narrow 1 120 205   (a lift: top-left at the start, across or updown, narrow or wide,
//                                           speed in px a tick, then its two limits)
static std::string num(float v) {
    char b[32];
    if (std::fabs(v - std::round(v)) < 0.05f) snprintf(b, sizeof b, "%d", (int)std::lround(v));
    else snprintf(b, sizeof b, "%.1f", v);
    return b;
}
static const char* kItemNames[ITEM_TYPES] = {"boost", "fuel", "health", "poison", "ammo5", "ammo3", "fullhealth", "life", "points",
                                             "deadly", "halfscore", "zeroscore", "invincible", "scroll", "key", "sniper", "scope", "ammo10"};
static const int kItemNo[ITEM_TYPES] = {0, 12, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 13, 0, 0, 0, 0, 0};
int sammyItemNo(int type) { return type >= 0 && type < ITEM_TYPES ? kItemNo[type] : 0; }
const char* itemLabel(int type) {
    static const char* n[ITEM_TYPES] = {"Boost", "Fuel can", "Potion: health +60", "Potion: health -45", "Ammo +5", "Ammo +3", "Potion: full health",
                                        "Potion: extra life", "Potion: 5000 points", "Potion: deadly", "Potion: halves score", "Potion: score to 0", "Invincibility", "Ninja scroll", "Key", "Sniper rifle", "Scope", "Ammo +10"};
    return type >= 0 && type < ITEM_TYPES ? n[type] : "";
}
const char* itemAbout(int type) {
    switch (type) {
    case ITEM_FUEL: return "450 gas for the rotor";
    case ITEM_AMMO5: case ITEM_AMMO3: return "rocks to throw (10 at most in Quagmire 3; 20 in Sammy)";
    case ITEM_AMMO10: return "Quagmire 3's own: 10 rocks to throw (10 at most: a full load); looks like ammo 5's rocks";
    case ITEM_INVINCIBLE: return "nothing hurts him for a while";
    case ITEM_BOOST: return "top speed for a few seconds (momentum on)";
    case ITEM_SCROLL: return "Quagmire 3's own: he is the ninja for 30 seconds (comes back if he dies)";
    case ITEM_KEY: return "Quagmire 3's own: opens a locked wall (rolling into it); shown on the status bar while he has it";
    case ITEM_SNIPER: return "Quagmire 3's own: his rocks fly straight and far, with a laser sight, until the next level";
    case ITEM_SCOPE: return "Quagmire 3's own: a red line shows where his rock will go, until the next level";
    default: return sammyItemNo(type) <= 8 ? "a good potion: it looks like the other good ones, as in Sammy" : "a bad potion: it looks like the other bad ones, as in Sammy";
    }
}

std::string Level::save() const {
    std::ostringstream o;
    o << "quagmire3-level 1\n";
    o << "name " << name << "\n";
    if (background != 1) o << "background " << background << "\n";
    if (tiles != 1) o << "tiles " << tiles << "\n";
    if (survival) o << "survival\n";
    if (acid.on) o << "acid " << num(acid.start) << " " << num(acid.stop) << " " << acid.delay << " " << acid.speed << "\n";
    o << "start " << num(start.x) << " " << num(start.y) << "\n";
    if (hasExit()) o << "exit " << num(exit.x) << " " << num(exit.y) << "\n";
    for (auto& f : floors) {
        if (f.pts.size() < 2) continue;
        o << "floor";
        for (auto& p : f.pts) o << " " << num(p.x) << "," << num(p.y);
        if (f.style == 0) o << " solid";
        for (size_t k = 0; k < f.traps.size(); k++) o << " trap=" << num(f.traps[k]) << (f.seen(k) ? ":seen" : "");
        o << "\n";
    }
    for (auto& it : items) o << "item " << kItemNames[it.type] << " " << num(it.p.x) << " " << num(it.p.y) << "\n";
    for (auto& p : pads) o << "pad " << p.pair << " " << num(p.p.x) << " " << num(p.p.y) << "\n";
    for (auto& d : ladders) o << "ladder " << num(d.x) << " " << num(d.yTop) << " " << num(d.yBot) << "\n";
    for (auto& d : lifts) o << "lift " << num(d.x) << " " << num(d.y) << " " << (d.horiz ? "across" : "updown") << " " << (d.wide ? "wide" : "narrow") << " " << d.speed << " " << d.lo << " " << d.hi << "\n";
    for (auto& w : walls) o << "wall " << num(w.x) << " " << num(w.top) << " " << num(w.bot) << " " << (w.style ? "pillar" : "rail") << (w.lock == 1 ? " locked" : w.lock == 2 ? " targets" : w.lock == 3 ? " enemies" : "") << "\n";
    for (auto& w : wheels) o << "wheel " << num(w.x) << " " << num(w.y) << " " << w.radius << " " << w.arms << " " << w.speed << " " << (w.wide ? "wide" : "narrow") << " " << w.start << "\n";
    for (auto& b : bars) o << "bar " << num(b.l) << " " << num(b.r) << " " << num(b.y) << "\n";
    for (auto& g : signs) { std::string tx = g.text; for (auto& c : tx) if (c == '\n') c = '|'; o << "sign " << num(g.x) << " " << num(g.y) << " " << g.type << " " << tx << "\n"; }
    if (lock.on) {
        o << "lock " << num(lock.x) << " " << num(lock.y) << " " << lock.len << " " << lock.kinds << " ";
        for (size_t i = 0; i < lock.colours.size(); i++) o << (i ? "," : "") << lock.colours[i];
        if (lock.liftT >= 0) o << " lift " << lock.liftT + 1; else if (lock.wallT >= 0) o << " wall " << lock.wallT + 1; else o << " none";
        o << "\n";
    }
    for (auto& e : enemies) o << "enemy " << e.type << " " << num(e.x) << " " << num(e.y) << " " << (enemyFacesRight(e) ? "right" : "left") << " " << e.w6 << " " << e.wA << (e.text.empty() ? "" : " q:" + e.text) << "\n";
    return o.str();
}

bool Level::load(const std::string& text, std::string* err) {
    Level L;
    std::istringstream in(text);
    std::string line; int n = 0; bool header = false;
    while (std::getline(in, line)) {
        n++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t a = line.find_first_not_of(" \t");
        if (a == std::string::npos || line[a] == '#') continue;
        std::istringstream ls(line.substr(a));
        std::string key; ls >> key;
        auto bad = [&](const char* why) { if (err) *err = "line " + std::to_string(n) + ": " + why; return false; };
        if (key == "quagmire3-level") { header = true; }
        else if (key == "name") { std::string rest; std::getline(ls, rest); size_t b = rest.find_first_not_of(' '); L.name = b == std::string::npos ? "" : rest.substr(b); }
        else if (key == "background") { if (!(ls >> L.background)) return bad("background needs a number 1-67"); L.background = std::max(1, std::min(kBackgroundCount, L.background)); }
        else if (key == "tiles") { if (!(ls >> L.tiles)) return bad("tiles needs a number 1-19"); L.tiles = std::max(1, std::min(kTileSets, L.tiles)); }
        else if (key == "wall") {
            Wall w; std::string st; if (!(ls >> w.x >> w.top >> w.bot)) return bad("wall needs x, top and bottom");
            if (ls >> st) w.style = st == "rail" ? 0 : 1;
            while (ls >> st) { if (st == "locked") w.lock = 1; else if (st == "targets") w.lock = 2; else if (st == "enemies") w.lock = 3; }   // (Quagmire 3's)
            L.walls.push_back(w);
        } else if (key == "wheel") {                                    // (Quagmire 3) a carousel
            Wheel w; std::string sz;
            if (!(ls >> w.x >> w.y >> w.radius >> w.arms >> w.speed)) return bad("wheel needs x, y, radius, arms and speed (degrees a second)");
            if (ls >> sz) w.wide = sz == "wide";
            ls >> w.start;
            w.radius = std::max(20, std::min(300, w.radius)); w.arms = std::max(1, std::min(kMaxWheelArms, w.arms)); w.speed = std::max(-360, std::min(360, w.speed));
            L.wheels.push_back(w);
        } else if (key == "bar") {
            Bar b; if (!(ls >> b.l >> b.r >> b.y)) return bad("bar needs left, right and y"); L.bars.push_back(b);
        } else if (key == "sign") {
            Sign g; if (!(ls >> g.x >> g.y >> g.type)) return bad("sign needs x, y and a type");
            std::string rest; std::getline(ls, rest); size_t b0 = rest.find_first_not_of(' '); g.text = b0 == std::string::npos ? "" : rest.substr(b0);
            for (auto& c : g.text) if (c == '|') c = '\n';
            L.signs.push_back(g);
        } else if (key == "survival") { L.survival = true;
        } else if (key == "acid") {
            Acid a; a.on = true;
            if (!(ls >> a.start >> a.stop >> a.delay >> a.speed)) return bad("acid needs: start height, stop height, delay (seconds), speed (px a second)");
            a.delay = std::max(0, std::min(60, a.delay)); a.speed = std::max(1, std::min(120, a.speed)); L.acid = a;
        } else if (key == "lock") {
            Lock k; std::string cols, tk; int n = -1;
            if (!(ls >> k.x >> k.y >> k.len >> k.kinds >> cols)) return bad("lock needs x, y, code length, kinds and colours");
            k.colours.clear(); { std::istringstream cs(cols); std::string c; while (std::getline(cs, c, ',')) if (!c.empty()) k.colours.push_back(std::atoi(c.c_str())); }
            if (ls >> tk) { if (tk == "lift" && (ls >> n)) k.liftT = n - 1; else if (tk == "wall" && (ls >> n)) k.wallT = n - 1; }
            k.on = !k.colours.empty(); L.lock = k;
        }
        else if (key == "start") { if (!(ls >> L.start.x >> L.start.y)) return bad("start needs x and y"); }
        else if (key == "exit") { if (!(ls >> L.exit.x >> L.exit.y)) return bad("exit needs x and y"); }
        else if (key == "floor") {
            Floor f; std::string tok;
            while (ls >> tok) {
                if (tok == "goal") { f.goal = true; continue; }
                if (tok == "solid") { f.style = 0; continue; }
                if (tok.rfind("trap=", 0) == 0) { if (f.traps.size() < 3) { f.traps.push_back(std::strtof(tok.c_str() + 5, nullptr)); f.trapSeen.push_back(tok.find(":seen") != std::string::npos); } continue; }
                Vec2 p; char c;
                std::istringstream ts(tok);
                if (!(ts >> p.x >> c >> p.y) || c != ',') return bad("floor points are written x,y");
                f.pts.push_back(p);
            }
            if (f.pts.size() < 2) return bad("a floor needs at least two points");
            L.floors.push_back(f);
        } else if (key == "item") {
            std::string t; Item it;
            if (!(ls >> t >> it.p.x >> it.p.y)) return bad("item needs a type, x and y");
            it.type = -1; for (int i = 0; i < ITEM_TYPES; i++) if (t == kItemNames[i]) it.type = i;
            if (it.type < 0) return bad("unknown item type");
            L.items.push_back(it);
        } else if (key == "enemy") {
            Enemy e; std::string face;
            if (!(ls >> e.type >> e.x >> e.y)) return bad("enemy needs a type, x and y");
            const EnemyInfo* in = enemyInfo(e.type);
            if (in) { e.w6 = in->w6; e.wA = in->wA; }
            if (ls >> face) {
                std::vector<int> v; int k; while (ls >> k) v.push_back(k);
                if (!ls.eof()) { ls.clear(); std::string rest; std::getline(ls, rest);    // (a white twin's question: q:...)
                                 size_t q = rest.find("q:"); if (q != std::string::npos) e.text = rest.substr(q + 2); }
                if (v.size() >= 4) { e.w6 = v[0]; e.wA = v[2]; }             // older files: Sammy's four record words
                else { if (v.size() > 0) e.w6 = v[0]; if (v.size() > 1) e.wA = v[1]; }
                setEnemyFacing(e, face != "left");
            } else setEnemyFacing(e, true);
            L.enemies.push_back(e);
        } else if (key == "pad") {
            Pad p; if (!(ls >> p.pair >> p.p.x >> p.p.y)) return bad("pad needs a number, x and y");
            L.pads.push_back(p);
        } else if (key == "ladder") {
            Ladder d; if (!(ls >> d.x >> d.yTop >> d.yBot)) return bad("ladder needs x, top y and bottom y");
            L.ladders.push_back(d);
        } else if (key == "lift") {
            Lift d; std::string dir, w;
            if (!(ls >> d.x >> d.y >> dir >> w >> d.speed >> d.lo >> d.hi)) return bad("lift needs x, y, across/updown, narrow/wide, speed and two limits");
            d.horiz = dir != "updown"; d.wide = w == "wide";
            L.lifts.push_back(d);
        } else return bad(("unknown word '" + key + "'").c_str());
    }
    if (!header) { if (err) *err = "not a Quagmire 3 level file"; return false; }
    L.build();
    // older files marked a "goal" floor: its middle becomes the exit teleporter, and it is an ordinary floor again
    if (!L.hasExit()) for (auto& f : L.floors) if (f.goal && f.pts.size() >= 2) {
        float x = (f.pts.front().x + f.pts.back().x) / 2; L.exit = {x, floorUnder(L, {x, std::min(f.pts.front().y, f.pts.back().y) - 2})}; break;
    }
    for (auto& f : L.floors) f.goal = false;
    *this = L;
    return true;
}

float floorUnder(const Level& L, Vec2 p) {
    float best = 1e9f;
    for (auto& F : L.floors) for (auto& s : F.segs) {
        float x1 = std::min(s.x1, s.x2), x2 = std::max(s.x1, s.x2);
        if (p.x < x1 || p.x > x2 || std::fabs(s.x2 - s.x1) < 1e-3f) continue;
        float yy = s.y1 + (p.x - s.x1) / (s.x2 - s.x1) * (s.y2 - s.y1);
        if (yy >= p.y - 6 && yy < best) best = yy;
    }
    return best < 1e8f ? best : p.y;
}
QR teleporterBox(const Level& L, Vec2 at) {
    int fy = (int)std::lround(floorUnder(L, at)), l = (int)std::lround(at.x - 13.5f);
    return mkRect(l, fy - 70, l + 27, fy - 52);
}

bool teleporterNo(const Level& L, int k, Vec2& at) {
    std::vector<Vec2> t{L.start}; if (L.hasExit()) t.push_back(L.exit); for (auto& p : L.pads) t.push_back(p.p);
    if (k < 1 || k > (int)t.size()) return false;
    at = t[k - 1]; return true;
}
bool floorYAt(const Floor& f, float x, float& y) {
    for (auto& s : f.segs) {
        float x1 = std::min(s.x1, s.x2), x2 = std::max(s.x1, s.x2);
        if (x < x1 || x > x2) continue;
        y = std::fabs(s.x2 - s.x1) < 1e-3f ? std::min(s.y1, s.y2) : s.y1 + (x - s.x1) / (s.x2 - s.x1) * (s.y2 - s.y1);
        return true;
    }
    return false;
}
void Level::build() {
    // an electric beam fires high when it faces one way and low when it faces the other (its "face", as in Sammy),
    // whatever its posts look like: so a one-emitter pylon is turned to fire from its emitter (style 1 has it at the
    // top, style 2 at the bottom; style 3 has both and picks at random). Sammy's own levels always matched.
    for (auto& e : enemies) if (e.type == 4 && (e.wA == 1 || e.wA == 2)) e.face = e.wA == 1 ? 1 : 0;
    for (auto& f : floors) f.build();
    // each ladder hooks onto the floors nearest its two ends (at its middle), and its ends follow those floors
    for (auto& d : ladders) {
        auto nearest = [&](float want) { int best = -1; float bd = 14;
            for (size_t i = 0; i < floors.size(); i++) { float y; if (floorYAt(floors[i], d.x + 9, y) && std::fabs(y - want) < bd) { bd = std::fabs(y - want); best = (int)i; } }
            return best; };
        d.top = nearest(d.yTop); d.bot = nearest(d.yBot);
        if (d.top == d.bot) d.bot = -1;
        float y; if (d.top >= 0 && floorYAt(floors[d.top], d.x + 9, y)) d.yTop = y;
        if (d.bot >= 0 && floorYAt(floors[d.bot], d.x + 9, y)) d.yBot = y;
    }
}
int ladderTopY(const Level& L, const Ladder& d) { (void)L; return (int)std::lround(d.yTop); }
int ladderBotY(const Level& L, const Ladder& d) { (void)L; return (int)std::lround(d.yBot); }

// a lift's box at the start (CODE 2 $3FAC): 31 x 6, or 62 x 6 when wide
QR liftBox(const Lift& d) { int l = (int)std::lround(d.x), t = (int)std::lround(d.y); return mkRect(l, t, l + (d.wide ? 62 : 31), t + 6); }
// (Quagmire 3) a carousel's arm k: its platform's box, the wheel turned to angDeg (its first arm's angle; the arms are
// spaced evenly). The platform's middle is on the circle; it stays level.
void wheelArm(const Wheel& w, int k, float angDeg, QR& box) {
    float a = (angDeg + 360.0f * k / std::max(1, w.arms)) * 3.14159265f / 180.0f;
    int pw = w.wide ? 62 : 31, cx = (int)std::lround(w.x + w.radius * std::cos(a)), cy = (int)std::lround(w.y + w.radius * std::sin(a));
    box = mkRect(cx - pw / 2, cy - 3, cx - pw / 2 + pw, cy + 3);
}
static void wheelLifts(const Level& L, Sammy& s) {               // each carousel's platforms, as lifts after the level's own
    for (size_t i = 0; i < L.wheels.size(); i++) {
        const Wheel& w = L.wheels[i];
        for (int k = 0; k < std::max(1, std::min(kMaxWheelArms, w.arms)); k++) {
            LiftRT d; wheelArm(w, k, (float)w.start, d.r); d.p = d.home = d.r; d.wide = w.wide; d.horiz = false; d.speed = 0;
            d.wheel = (int)i; d.wCx = w.x; d.wCy = w.y; d.wR = (float)w.radius;
            d.wAng = (w.start + 360.0f * k / std::max(1, w.arms)) * 3.14159265f / 180.0f;
            d.wStep = w.speed / 30.0f * 3.14159265f / 180.0f;           // (degrees a second; the lifts move 30 times a second)
            d.fixed = d.r.l; s.lifts.push_back(d);
        }
    }
}
LiftRT liftStart(const Lift& d) {
    LiftRT r; r.r = r.p = r.home = liftBox(d); r.speed = d.speed; r.lo = d.lo; r.hi = d.hi; r.horiz = d.horiz; r.wide = d.wide;
    r.fixed = d.horiz ? r.r.t : r.r.l;                                  // (Sammy's +$1E: the height of one going across)
    return r;
}

int Level::nextPair() const { int m = 0; for (auto& p : pads) m = std::max(m, p.pair); return m + 1; }

// ---------- movement settings file ----------
std::string saveParams(const Params& P) {
    char b[1024];
    snprintf(b, sizeof b,
        "# Quagmire 3 movement settings. Change a number, save, and press P in the editor to try it.\n"
        "# Delete this file to go back to the agreed defaults. (settings v2)\n"
        "momentum %d            # 0: Sammy's own speed everywhere (as the original); 1: hills, boost and ramp jumps (the rest below)\n"
        "top_speed %.2f        # top speed as a multiple of Sammy's base speed\n"
        "downhill_gain %.2f    # speed gained per frame on a steep downhill\n"
        "speed_fade %.2f       # seconds for extra speed to fade back to base on flat ground\n"
        "uphill_slowdown %.0f   # percent slower than base on a steep uphill\n"
        "climb_drain %.2f      # extra speed lost per frame on a steep climb\n"
        "boost_length %.2f     # seconds the boost item holds top speed\n"
        "jump_grace %.0f         # frames after leaving a ramp lip in which a jump still counts\n",
        P.momentum ? 1 : 0, P.maxMult, P.gain, P.taperSec, P.uphillSlow, P.climbDrain, P.boostSec, P.coyote);
    return b;
}
bool loadParams(const std::string& text, Params& P) {
    std::istringstream in(text); std::string line;
    bool v2 = text.find("settings v2") != std::string::npos;      // (older files had a jump grace of 3: Sammy has none)
    while (std::getline(in, line)) {
        std::istringstream ls(line); std::string k; float v;
        if (!(ls >> k) || k[0] == '#' || !(ls >> v)) continue;
        if (k == "momentum") P.momentum = v != 0;
        else if (k == "top_speed") P.maxMult = std::max(1.0f, v);
        else if (k == "downhill_gain") P.gain = v;
        else if (k == "speed_fade") P.taperSec = std::max(0.05f, v);
        else if (k == "uphill_slowdown") P.uphillSlow = std::min(95.0f, std::max(0.0f, v));
        else if (k == "climb_drain") P.climbDrain = v;
        else if (k == "boost_length") P.boostSec = v;
        else if (k == "jump_grace" && v2) P.coyote = v;
    }
    return true;
}

// ---------- movement ----------
std::vector<Plat> levelPlats(const Level& L) {
    std::vector<Plat> out;
    for (size_t i = 0; i < L.floors.size(); i++)
        for (const Seg& g : L.floors[i].segs) {
            Plat p; p.on = true; p.floor = (int)i;
            p.l = (short)std::lround(std::min(g.x1, g.x2)); p.r = (short)std::lround(std::max(g.x1, g.x2));
            p.y = (short)std::lround(std::min(g.y1, g.y2));
            if (g.x1 <= g.x2) { p.x1 = g.x1; p.y1 = g.y1; p.x2 = g.x2; p.y2 = g.y2; } else { p.x1 = g.x2; p.y1 = g.y2; p.x2 = g.x1; p.y2 = g.y1; }
            if (p.r > p.l) out.push_back(p);
        }
    return out;
}

// the bars as platforms (for snakes, which crawl along bars)
std::vector<Plat> barPlats(const Level& L) {
    std::vector<Plat> out;
    for (auto& b : L.bars) { Plat p; p.on = true; p.l = (short)std::lround(b.l); p.r = (short)std::lround(b.r); p.y = (short)std::lround(b.y); out.push_back(p); }
    return out;
}
// every wall by its number (Sammy's wall table, gone ones too): x .. x+8, top .. bottom
std::vector<QR> wallBoxes(const Sammy& s) {
    std::vector<QR> out; for (auto& w : s.walls) out.push_back(mkRect(w.x, w.top, w.x + 8, w.bot)); return out;
}
// the floor under a point (the nearest surface at or below it, within reach); -1 if none
int floorBelowAt(const Level& L, float x, float y, float reach) {
    int best = -1; float by = 1e9f;
    for (size_t i = 0; i < L.floors.size(); i++) { float fy; if (floorYAt(L.floors[i], x, fy) && fy >= y - 6 && fy - y <= reach && fy < by) { by = fy; best = (int)i; } }
    return best;
}
QR signBox(const Sign& g) { int x = (int)std::lround(g.x), y = (int)std::lround(g.y); return mkRect(x, y - 44, x + 8, y - 35); }
QR lockButton(const Lock& k, int i) { int x = (int)std::lround(k.x) + 14 * i, y = (int)std::lround(k.y) - 64; return mkRect(x, y, x + 11, y + 12); }

// the level's walls, bars, trapdoors, signs and lock, as Sammy sets them up when a level starts
void levelObjects(const Level& L, Sammy& s) {
    s.walls.clear();
    for (size_t i = 0; i < L.walls.size() && i < (size_t)kMaxWalls; i++) {
        const Wall& w = L.walls[i]; WallRT r; r.x = (short)std::lround(w.x); r.top = (short)std::lround(w.top); r.bot = (short)std::lround(w.bot); r.style = w.style != 0; r.lock = (char)w.lock;
        if (w.lock == 2 && s.gateOpen) r.on = false;                   // (a target gate already opened stays open)
        if (w.lock == 3 && s.foeGateOpen) r.on = false;                // (and an enemy gate)
        s.walls.push_back(r);
    }
    while (s.walls.size() < (size_t)kMaxWalls) { WallRT r; r.on = false; s.walls.push_back(r); }
    { WallRT r; r.top = -10; r.bot = 560;                       // the sides (Sammy's walls 9, 10: a little past his screen's edges;
      const bool wide = gPlayL != 0 || gPlayR != kLevelW;          //  on the wide screen, right at its edges, so he stays in sight)
      r.x = (short)(wide ? gPlayR : 670); s.walls.push_back(r); r.x = (short)(wide ? gPlayL - 8 : -30); s.walls.push_back(r); }   // the sides (Sammy's walls 9, 10)
    s.bars.clear(); for (size_t i = 0; i < L.bars.size() && i < (size_t)kMaxBars; i++) s.bars.push_back(L.bars[i]);
    s.trapX.assign(L.floors.size(), {}); s.trapY.assign(L.floors.size(), {}); s.trapOpen.assign(L.floors.size(), {});
    for (size_t i = 0; i < L.floors.size(); i++) for (size_t k = 0; k < L.floors[i].traps.size() && k < 3; k++) {
        float x = L.floors[i].traps[k], y = 0; if (!floorYAt(L.floors[i], x + 9, y)) floorYAt(L.floors[i], x, y);
        s.trapX[i].push_back(x); s.trapY[i].push_back(std::round(y)); s.trapOpen[i].push_back(false);
    }
    s.signs.clear(); s.signFloor.clear();
    for (size_t i = 0; i < L.signs.size() && i < (size_t)kMaxSigns; i++) { s.signs.push_back(L.signs[i].isMessage() ? mkRect(-9999, -9999, -9998, -9998) : signBox(L.signs[i]));   // (Quagmire 3: a message sign can't be read with X: it opens by itself)
        s.signFloor.push_back(floorBelowAt(L, L.signs[i].x + 4, L.signs[i].y, 8)); }
    s.lockOn = false; s.lockBtns.clear(); s.lockCode.clear(); s.lockIn.clear(); s.lockLook.clear(); s.lockT = 0; s.lockLift = s.lockWall = -1;
    if (L.lock.on && !L.lock.colours.empty()) {
        s.lockOn = true; s.lockFloor = floorBelowAt(L, L.lock.x + 5, L.lock.y, 8);
        for (size_t i = 0; i < L.lock.colours.size() && i < 5; i++) { s.lockBtns.push_back(lockButton(L.lock, (int)i)); s.lockLook.push_back(0); }
        FoeWorld w; w.rng = s.rng;                                     // CODE 5 $2928: the code, drawn at random
        for (int k = 0; k < std::min(8, L.lock.len); k++) s.lockCode.push_back(w.random(std::max(1, std::min((int)s.lockBtns.size(), L.lock.kinds))));
        s.rng = w.rng; s.lockFresh = false;                            // (Quagmire 3: Params::lockRandom draws it again, really at random)
        s.lockLift = L.lock.liftT; s.lockWall = L.lock.wallT;
        if (!s.lockOpened && s.lockLift >= 0 && s.lockLift < (int)s.lifts.size()) s.lifts[s.lockLift].on = false;   // it appears when the code is right
        if (s.lockOpened && s.lockWall >= 0 && s.lockWall < (int)s.walls.size()) s.walls[s.lockWall].on = false;   // (opened before the level reloaded)
    }
}

static void rotorOff(Sammy& s);
static void throwRock(Sammy& s);
static void preciseStep(Shot& sh, int& ddx, int& ddy);
static bool sectQ(const QR& a, const QR& b) { return std::max(a.l, b.l) < std::min(a.r, b.r) && std::max(a.t, b.t) < std::min(a.b, b.b); }
#include "hunter.inc"                                              // the blue hunter's brain
#include "thief.inc"                                               // the key thief's
static constexpr int kAcidDrain = 40;   // (Quagmire 3) ticks the acid takes to sink back after a life lost (beaming in takes 43)
int gPlayL = 0, gPlayR = kLevelW;
static int gAmmoMax = 20;                                              // (Params::ammoMax, for the pick-ups)
// ---------- Quagmire 3's red twin ----------
// A second robot with Sammy's own movement, run with the player's keys mirrored (left for right; up, down, the aim,
// jumping and throwing as they are). It rolls as fast as Sammy but stands up from a duck all at once, and its rocks
// fly faster and kill. The robots can't pass through each other, and touching it hurts. The player's rocks stun it
// for a moment; falling off the level, it beams back in where it started; only a zapper beam (an electric beam
// enemy) gets rid of it, until Sammy loses a life.
void huntMapInfo(const Sammy& t, int& nodes, int& moves) {          // (for the self-test: the hunter's map's size)
    nodes = moves = 0; if (!t.hmap) return;
    nodes = (int)t.hmap->nodes.size(); for (auto& o : t.hmap->out) moves += (int)o.size();
}
static void placeTwin(const Level& L, Sammy& t) {
    rotorOff(t); t.runfold = false; t.rsub = 0; t.rst = 0;
    placeSammy(L, t, t.twinAt);
    t.face = t.twinFace;
    t.ammo = 99; t.aim = 2; t.health = kHealthMax; t.dieFlag = false; t.gas = 0; t.stunT = 0;
    t.mult = 1; t.fracX = 0; t.boost = 0; t.held = false; t.jumpBuf = false;
    t.armUp = false; t.onBar = false; t.invinc = false; t.invT = 0;
    t.kLeft = t.kRight = t.kUp = t.kDown = false; t.qJump = t.qFire = t.qRotor = t.qHat = false;
    t.flashT = 0; t.shots.clear();
    if (t.twinKind == 1) {                                         // the blue hunter doesn't beam in: it pulls itself
        if (t.st == 1) {                                            //  together (Sammy's dying, backwards), then waits 3 s
            t.r = mkRect(t.r.l, t.r.b - 44, t.r.l + 12, t.r.b);
            t.r.t += 29; t.r.r += 4;                                // (where Sammy's dying leaves his pieces)
            t.st = 32; t.sub = 1;
        }
        t.huntDelay = 21 + 90;
        t.brain = std::make_shared<HuntBrain>();
    }
    if (t.twinKind == 3) { t.brain = std::make_shared<HuntBrain>(); t.thiefGoal = -1; t.thiefChase = -1; t.thiefInvT = 0; }
}
static void makeTwins(const Level& L, Sammy& s) {
    std::vector<Sammy> old; old.swap(s.twins);
    std::shared_ptr<HuntMap> map;                                   // (the hunters' map: built once a level)
    for (auto& o : old) if (o.hmap) map = o.hmap;
    for (size_t i = 0; i < L.enemies.size() && i < s.foes.size(); i++) {
        const Enemy& e = L.enemies[i]; if (!robotType(e.type)) continue;
        if (s.foes[i].killed) continue;                                 // (zapped before the level reloaded: gone for good)
        Sammy t; t.isTwin = true; t.twinIdx = (int)i; t.rng = 1;
        t.twinKind = e.type == kHunterType ? 1 : e.type == kGhostType ? 2 : e.type == kThiefType ? 3 : 0;
        if (t.twinKind == 3) {                                         // the key thief: Sammy losing a life leaves him as he was
            bool kept = false;                                         //  (where he is, with any key he has)
            bool downed = false; for (auto& o : old) if (o.twinKind == 3 && o.twinIdx == (int)i && o.twinZap) downed = true;
            if (downed) { s.foes[i].killed = true; continue; }       // (struck down as Sammy died: gone for good)
            for (auto& o : old) if (o.twinKind == 3 && o.twinIdx == (int)i && !o.twinZap) {
                Sammy k = o; k.brain = std::make_shared<HuntBrain>(); k.thiefGoal = -1; k.thiefChase = -1; k.stunT = 0;
                if (!k.hmap) k.hmap = map ? map : buildHuntMap(L, k);
                if (!map) map = k.hmap;
                s.twins.push_back(k); kept = true; break; }
            if (kept) continue;
            t.thiefRange = e.w6 > 0 ? std::min(640, e.w6 * 10) : 160; t.thiefHitsMax = e.wA > 0 ? std::min(9, e.wA) : 2;
            t.huntRng = 4242u + 7919u * (unsigned)i;
        }
        t.twinAt = {(float)(std::lround(e.x) + 7.5f), (float)(std::lround(e.y) + 44)};
        t.twinFace = enemyFacesRight(e) ? 1 : 0;
        if (t.twinKind == 1) {
            t.hesitate = std::max(0, std::min(50, e.w6)); t.wobble = std::max(0, std::min(10, e.wA));
            t.huntRng = 12345u + 7919u * (unsigned)i;
        }
        t.lifts = s.lifts; t.walls = s.walls; t.bars = s.bars; t.trapOpen = s.trapOpen; t.trapX = s.trapX; t.trapY = s.trapY; t.plats = s.plats;
        placeTwin(L, t);
        if (t.twinKind == 1 || t.twinKind == 3) { if (!map) map = buildHuntMap(L, t); t.hmap = map; }
        s.twins.push_back(t);
    }
}
static int cxOf(const QR& r) { return (r.l + r.r) / 2; }
static bool sectT(const QR& a, const QR& b) { return std::max(a.l, b.l) < std::min(a.r, b.r) && std::max(a.t, b.t) < std::min(a.b, b.b); }

// the level's contents, as Sammy builds them when a level starts: he builds them twice over (CODE 2 $5058, then
// CODE 2 $3F92), and each time draws the lock's code and, for each enemy, Random(100) (its chance of being there)
// (a reload keeps the enemies killed for good as they are: they aren't built again)
static void buildContents(const Level& L, Sammy& s, bool reload = false) {
    for (int pass = 0; pass < 2; pass++) {
        s.lifts.clear();
        for (size_t i = 0; i < L.lifts.size() && i < (size_t)kMaxLifts; i++) s.lifts.push_back(liftStart(L.lifts[i]));
        wheelLifts(L, s);
        levelObjects(L, s);
        std::vector<Foe> old = s.foes; s.foes.clear();
        FoeWorld w; w.rng = s.rng;
        std::vector<Plat> bars = barPlats(L); std::vector<QR> walls = wallBoxes(s);
        for (size_t i = 0; i < L.enemies.size(); i++) {
            w.random(100);
            if (reload && i < old.size() && old[i].killed) {          // (its slot is emptied: all but +$C and the picture boxes)
                Foe k = old[i]; k.on = false; k.b2 = 0; k.type = 0; k.w6 = 0; k.st = 0; k.wA = 0;
                k.r = k.p = mkRect(0, 0, 0, 0); k.stamps.clear(); k.beam = false; k.xOn = k.yOn = false;   // (the level is drawn afresh)
                s.foes.push_back(k);
            }
            else {
                Foe f = makeFoe(L.enemies[i], enemySlot(i, L.enemies.size()), s.plats, &bars, &walls);
                if (reload && i < old.size()) {                     // (Sammy's constructor (CODE 5 $2D80) leaves the slot's
                    f.f = old[i].f;                                 //  picture, and the box at +$26 for most types, as they were)
                    if (f.type != 11 && f.type != 13) f.q = old[i].q;
                }
                if (robotType(f.type)) f.on = false;   // (red twins and blue hunters are run as robots, below)
                s.foes.push_back(f);
            }
        }
        s.rng = w.rng;
    }
    makeTwins(L, s);
}
Sammy newSammy(const Level& L, Vec2 at) { return newSammyR(L, 12345, at); }
Sammy newSammyR(const Level& L, uint32_t seed) { return newSammyR(L, seed, L.start); }
Sammy newSammyR(const Level& L, uint32_t seed, Vec2 at) {
    Sammy s; s.x = at.x; s.y = at.y; s.rng = seed;
    s.aim = 2;                                                          // (CODE 2 $534E: his arm starts aimed high)
    placeSammy(L, s, at);
    s.itemsLeft.assign(L.items.size(), true);
    s.plats = levelPlats(L);
    buildContents(L, s);
    s.acidY = L.acid.on ? L.acid.start : 9999; s.acidT = 0;
    return s;
}

// Sammy's box as the enemies see it
static QR sammyBox(const Sammy& s) { return s.r; }

// the bonus flyer (CODE 3 $0000), once a tick after the enemies
extern bool gNoFlyer;                                              // (sammy.cpp: Params::noFlyer)
static void flyerTick(Sammy& s, FoeWorld& w) {
    if (gNoFlyer) { s.flyOn = false; return; }                     // (Quagmire 3: no bonus flyer)
    auto sect = [](const QR& a, const QR& b) { return std::max(a.l, b.l) < std::min(a.r, b.r) && std::max(a.t, b.t) < std::min(a.b, b.b); };
    if (s.flyOn) {
        s.flyR.l += s.flyDx; s.flyR.t += s.flyDy; s.flyR.r += s.flyDx; s.flyR.b += s.flyDy;
        if (s.flyFrame > 22) s.flyFrame = 1;
        s.flyP = s.flyR;                                                // (drawn: frame flyFrame of column flyType)
        s.flyFrame++; s.flyT++;
        if ((s.flyR.l > gPlayR && s.flyDx > 0) || (s.flyR.r < gPlayL && s.flyDx < 0)) s.flyOn = false;
        bool rockHit = false;
        for (size_t i = 0; i < s.shots.size() && i < 5; i++) if (s.shots[i].on && sect(s.shots[i].r, s.flyR)) rockHit = true;
        if (!s.flyTaken && (sect(s.r, s.flyR) || rockHit)) {
            s.flyTaken = true;
            switch (s.flyType) {
            case 1: s.lives = 4; break;
            case 2: s.ammo = gAmmoMax; s.score += 5000; break;
            case 3: s.invinc = true; s.invT = 4000; s.health = kHealthMax; break;
            }
            w.sounds.push_back(431);
        }
        return;
    }
    if (s.flyCount >= 400 || s.st == 55) return;
    bool two = s.shots.size() >= 2 && s.shots[0].on && s.shots[0].dx > 0 && s.shots[1].on && s.shots[1].dx < 0;
    int r1 = w.random(100), r2 = w.random(100);
    if (two || (r1 == 7 && r2 == 24)) {
        s.flyCount += 150; s.flyOn = true;
        int l = w.random(655) - 15; s.flyR = mkRect(l, -15, l + 15, 0);
        s.flyDx = l < 320 ? 3 : -3; s.flyDy = 3; s.flyFrame = 1; s.flyT = 1; s.flyTaken = false; s.flyP = s.flyR;
        s.flyType = w.random(3);
        w.sounds.push_back(444);
    }
}

// one of Sammy's ticks for the enemies (every 2nd frame), in the original's order:
// enemies move, rocks move, enemies are drawn (their "last drawn" box is updated), rocks hit enemies
static void enemyTick(Sammy& s, bool present, const Params&) {
    std::vector<RockView> rocks;
    for (auto& sh : s.shots) { RockView v; v.r = sh.r; v.dx = sh.dx; v.age = sh.age; v.on = sh.on; /* (a rock breaking up still fills its slot: the wizard still dodges it) */ rocks.push_back(v); }
    FoeWorld w;
    w.sam = sammyBox(s);
    w.health = &s.health; w.samInvinc = s.invAtTick; w.score = &s.score; w.gas = &s.gas; w.lives = &s.lives; w.ammo = &s.ammo; w.samSlow = &s.slowT;
    w.sState = present ? s.st : 1;
    w.samGround = s.onPlat; w.samFloor = s.plat;                     // the original's own flags (enemies.h)
    w.samRotor = s.runfold; w.samLeft = s.face != 0; w.samTrack = s.onBar;
    w.samLift = s.onLift;
    if (s.onLift && s.plat >= 0 && s.plat < (int)s.lifts.size()) { w.samLiftH = s.lifts[s.plat].horiz; w.samLiftFix = s.lifts[s.plat].fixed; }
    std::vector<QR> lifts; for (auto& d : s.lifts) if (d.on) lifts.push_back(d.r); w.lifts = &lifts;
    w.liftsRT = &s.lifts;
    std::vector<QR> walls; for (auto& wl : s.walls) if (wl.on) walls.push_back(mkRect(wl.x, wl.top, wl.x + 8, wl.bot)); w.walls = &walls;
    std::vector<QR> wallsNo = wallBoxes(s); w.wallsNo = &wallsNo;
    sammyNarrowing(s, w.nL, w.nR);
    w.knockArg = &s;
    w.knockFn = [](void* p, FoeWorld& w) {                              // CODE 6 $10CC: off the bar, he drops
        Sammy& s = *(Sammy*)p;
        s.onBar = false; if (s.armT < 20) s.armT += 20;
        s.st = 7; s.sub = 10; s.jt = 9; s.r.b = (short)(s.r.t + 44);
        if (s.face == 0) s.r.l = (short)(s.r.r - 12); else s.r.r = (short)(s.r.l + 12);
        w.sam = s.r; w.sState = s.st;
    };
    w.plats = &s.plats; w.rocks = &rocks; w.foes = &s.foes; w.boss = s.boss; w.rng = s.rng;
    std::vector<QR> twinBoxes, hunterBoxes; std::vector<char> twinZap, hunterHit;
    for (auto& t : s.twins) {
        bool gone = t.twinZap || t.st == 30 || t.st == 1 || t.st == 32 || t.twinKind == 2;   // (not while dying or coming in; the white twin: never)
        twinBoxes.push_back(gone ? mkRect(0, 0, 0, 0) : t.r); twinZap.push_back(0);
        hunterBoxes.push_back(gone || t.twinKind != 1 ? mkRect(0, 0, 0, 0) : t.r); hunterHit.push_back(0);
    }
    if (!s.twins.empty()) { w.twins = &twinBoxes; w.twinZap = &twinZap; w.hunters = &hunterBoxes; w.hunterHit = &hunterHit; }
    for (auto& f : s.foes) stepFoe(f, w);
    for (size_t i = 0; i < s.twins.size(); i++) if (twinZap[i] || hunterHit[i]) {   // zapped (or a mine): it dies, gone until Sammy loses a life
        Sammy& t = s.twins[i]; t.twinZap = true; t.health = 0; t.stunT = 0;
    }
    flyerTick(s, w);                                                    // (the enemies' routine ends with it, CODE 3 $1950)
    s.boss = w.boss; s.rng = w.rng;
    for (int id : w.sounds) s.sounds.push_back(id);
    for (size_t i = 0; i + 2 < w.drops.size(); i += 3) s.drops.push_back({w.drops[i], (float)w.drops[i + 1], (float)w.drops[i + 2], true});
}
static void enemiesDrawn(Sammy& s) { for (auto& f : s.foes) if (f.visible()) f.p = f.r; }
static void rocksHitEnemies(Sammy& s) {
    std::vector<RockView> none;
    FoeWorld w; w.score = &s.score; w.health = &s.health; w.samInvinc = s.invAtTick; w.rocks = &none; w.rng = s.rng;
    // (CODE 3 $1B88: for each rock slot, each enemy in turn; a rock that hits is used up and the rocks after it move
    //  down a slot, so the enemies still to come in that turn meet the next rock, and that rock isn't tried against
    //  the ones before)
    for (size_t i = 0; i < s.shots.size(); i++) {
        if (s.shots[i].st >= 1000 || !s.shots[i].on) continue;
        for (auto& f : s.foes) {
            if (i >= s.shots.size()) break;
            if (rockHitsFoe(f, s.shots[i].r, w)) { s.events |= EV_SHOT_HIT; s.shots.erase(s.shots.begin() + i); }
        }
    }
    for (int id : w.sounds) s.sounds.push_back(id);   // (Quagmire 3: only the zombie and the angel make a sound when struck)
}


extern bool gLockFx;                                               // (sammy.cpp: Params::lockFx)
// Sammy's own item types (dropped by enemies): what they do when picked up, as in Sammy (CODE 6 $3E58)
static void pickUp(Sammy& s, int type) {                               // (CODE 6 $3E54, with Sammy's sound for each)
    switch (type) {
    case 1: s.health = std::min(kHealthMax, s.health + 60); s.sounds.push_back(414); break;
    case 2: s.health -= 45; s.sounds.push_back(409); break;
    case 3: s.ammo = std::min(gAmmoMax, s.ammo + 5); s.sounds.push_back(412); break;
    case 4: s.ammo = std::min(gAmmoMax, s.ammo + 3); s.sounds.push_back(412); break;
    case 6: s.health = kHealthMax; s.sounds.push_back(414); break;
    case 7: s.lives++; s.sounds.push_back(412); break;
    case 8: s.score += 5000; s.sounds.push_back(414); break;
    case 9: s.health = 0; s.sounds.push_back(409); break;
    case 10: s.score /= 2; s.sounds.push_back(409); break;
    case 11: s.score = 0; s.sounds.push_back(409); break;
    case 12: s.gas = std::min(kGasMax, s.gas + kFuelCan); s.sounds.push_back(432); break;
    case 13: s.invinc = true; s.invT = std::max(1280, s.invT + 1280); s.sounds.push_back(431); break;   // invincible (CODE 6 $3F88)
    case kDropKey: s.keys++; s.sounds.push_back(gLockFx ? 486 : 431); break;   // (Quagmire 3) a key a thief dropped
    }
}

static void rotorOff(Sammy& s) { if (s.rotor) { s.rotor = false; s.events |= EV_ROTOR_OFF; } }

// the items Sammy could pick up (CODE 2 $7126 looks through Sammy's 12 item slots): the level's, then dropped ones
QR itemBox(const Item& it) {
    int n = sammyItemNo(it.type); if (!n) n = 13;                  // (the boost has the invincibility bottle's size)
    QR d = dropBox(n, 0, 0); float w = (float)(d.r - d.l), h = (float)(d.b - d.t);
    int l = (int)std::lround(it.p.x - w / 2), t = (int)std::lround(it.p.y - h / 2); return mkRect(l, t, l + (int)w, t + (int)h);
}
static QR levelItemBox(const Item& it) { return itemBox(it); }
// a dropped item's box, as CODE 5 $2BD2 places Sammy's items: its left edge at x, sitting on the floor at y
QR dropBox(int type, float x, float y) {
    int dy = -14, w = 5, h = 14;
    switch (type) { case 3: dy = -6; w = 10; h = 6; break; case 4: dy = -5; w = 10; h = 5; break; case 5: dy = -3; w = 10; h = 3; break;
                    case 12: dy = -9; w = 11; h = 9; break; case 13: dy = -13; w = 7; h = 13; break;
                    case kDropKey: dy = -7; w = 13; h = 7; break; }   // (Quagmire 3: a key a thief dropped)
    int l = (int)std::lround(x), t = (int)std::lround(y) + dy; return mkRect(l, t, l + w, t + h);
}

// rocks (CODE 2 $755E): where a thrown rock starts (a 4 x 4 box by his hand) and its move per step for each aim band
static const signed char kRockDy[18] = {0, -7, -8, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8};
static const signed char kRockDx[18] = {0, 1, 0, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 1, 0};
Shot newRock(const Sammy& s) {
    int b = std::max(1, std::min(kAimBands, s.aim)), l, t;
    const QR& r = s.r;
    if (s.face == 1) {
        if (b <= 3) { l = r.l + 3; t = r.t - 1; } else if (b <= 7) { l = r.r + 1; t = r.t; } else if (b <= 11) { l = r.r + 1; t = r.t + 15; }
        else if (b <= 14) { l = r.r + 1; t = r.t + 23; } else { l = r.l + 3; t = r.t + 29; }
    } else {
        if (b <= 3) { l = r.r - 7; t = r.t - 1; } else if (b <= 7) { l = r.l - 5; t = r.t; } else if (b <= 11) { l = r.l - 5; t = r.t + 15; }
        else if (b <= 14) { l = r.l - 5; t = r.t + 23; } else { l = r.r - 7; t = r.t + 29; }
    }
    Shot sh{(float)(l + 2), (float)(t + 2), kRockDx[b] * (s.face ? 1 : -1), kRockDy[b], 0};
    sh.r = mkRect(l, t, l + 4, t + 4); sh.fr = mkRect(0, 0, 4, 4);
    return sh;
}
// (Quagmire 3) the sniper's barrel: from the hand in his aiming picture (one for each group of aims, facing right;
// mirrored facing left), the way he aims, kBarrelLen px long. Its rock leaves from the muzzle.
void sniperBarrel(const Sammy& s, float& hx, float& hy, float& dx, float& dy) {
    static const float kHand[5][2] = {{5.5f, 3.0f}, {13.0f, 9.5f}, {16.0f, 15.5f}, {14.0f, 21.0f}, {5.5f, 25.0f}};
    const int b = std::max(1, std::min(kAimBands, s.aim)), g = b <= 3 ? 0 : b <= 7 ? 1 : b <= 11 ? 2 : b <= 14 ? 3 : 4;
    hx = s.face == 1 ? s.r.l + kHand[g][0] : s.r.r - kHand[g][0]; hy = s.r.t + kHand[g][1];
    if (s.snSet) { dx = std::cos(s.snAng); dy = std::sin(s.snAng); }
    else { dx = (float)(kRockDx[b] * (s.face ? 1 : -1)); dy = (float)kRockDy[b]; float m = std::sqrt(dx * dx + dy * dy); if (m > 0) { dx /= m; dy /= m; } }
}
Shot aimedRock(const Sammy& s) {
    Shot t = newRock(s);
    if (s.shotPower != 0) {                                          // (Quagmire 3, as in the Quagmire ports) shot power, at the moment it leaves
        float f = 1.0f + 0.35f * std::max(-1.0f, std::min(1.0f, s.shotPower));
        t.dx = (int)std::lround(t.dx * f); t.dy = (int)std::lround(t.dy * f); }
    if (s.sniper) { t.straight = true; t.dx = (int)std::lround(t.dx * 1.5f); t.dy = (int)std::lround(t.dy * 1.5f); }   // (Quagmire 3: the sniper's: straight, half as fast again)
    if (s.sniper) {                                                  // (and from the muzzle, at the exact angle he aims, any way round)
        float hx, hy, ux, uy; sniperBarrel(s, hx, hy, ux, uy);
        const float mx = hx + ux * kBarrelLen, my = hy + uy * kBarrelLen; const int l = (int)std::lround(mx) - 2, tp = (int)std::lround(my) - 2;
        t.r = mkRect(l, tp, l + 4, tp + 4); t.x = l + 2.0f; t.y = tp + 2.0f;
        t.precise = true; t.fx = l + 2.0f; t.fy = tp + 2.0f; t.fdx = 12.0f * ux; t.fdy = 12.0f * uy;
        t.dx = (int)std::lround(t.fdx); t.dy = (int)std::lround(t.fdy);
    }
    return t;
}
// (Quagmire 3) the next rock's path, for the scope's red line and the sniper's laser: its centre each step, until it would
// leave the play area or break on a pillar or a solid floor, or meet an enemy (nothing is changed)
int rockPath(const Level& L, const Sammy& s, float* xs, float* ys, int maxN) {
    Shot sh = aimedRock(s); int n = 0;
    if (maxN > 0) { xs[0] = (sh.r.l + sh.r.r) / 2.0f; ys[0] = (sh.r.t + sh.r.b) / 2.0f; n = 1; }   // (from his hand)
    for (int step = 0; step < 400 && n < maxN; step++) {
        int ddx = sh.dx, dy = sh.dy + (sh.straight ? 0 : (2 * sh.age + 5) / 10);
        if (sh.precise) preciseStep(sh, ddx, dy);
        sh.r.l += ddx; sh.r.r += ddx; sh.r.t += dy; sh.r.b += dy; sh.age++;
        xs[n] = (sh.r.l + sh.r.r) / 2.0f; ys[n] = (sh.r.t + sh.r.b) / 2.0f; n++;
        if (sh.r.l > gPlayR || sh.r.r < gPlayL || sh.r.t > kLevelH || sh.r.b < -200) break;
        bool hit = false;
        for (auto& w : s.walls) if (w.on && w.style && sectQ(sh.r, mkRect(w.x - 2, w.top, w.x + 9, w.bot))) hit = true;
        for (const Floor& F : L.floors) {
            if (F.style == 1 || F.pts.size() < 2) continue;
            float fl = F.pts[0].x, fr = fl; for (auto& p : F.pts) { fl = std::min(fl, p.x); fr = std::max(fr, p.x); }
            int l = (int)std::lround(fl), r = (int)std::lround(fr); float yy;
            if (!(sh.r.r > l && sh.r.l < r) || !floorYAt(F, std::max(fl, std::min(fr, (sh.r.l + sh.r.r) / 2.0f)), yy)) continue;
            int y = (int)std::lround(yy); if (sectQ(sh.r, mkRect(l, y, r, y + 8))) hit = true;
        }
        for (const Foe& f : s.foes) if (f.on && !f.gone && sectQ(sh.r, f.r)) hit = true;
        if (hit) break;
    }
    return n;
}
static void throwRock(Sammy& s) {
    s.ammo--;
    for (auto& sh : s.shots) if (!sh.on) { sh = s.thrown; s.events |= EV_FIRE; return; }   // the first empty slot (CODE 2 $755E)
    if (s.shots.size() >= (size_t)kMaxShots) return;                  // (Sammy has room for 5 rocks in the air)
    s.events |= EV_FIRE;
    s.shots.push_back(s.thrown);
}
// one step of a rock (CODE 3 $1EF2): across by dx, down by dy plus round(age / 5); false once it is off the screen
// (Quagmire 3) the sniper's rock at any angle: its centre moves in fractions, its box by whole pixels after it
static void preciseStep(Shot& sh, int& ddx, int& ddy) {
    float nx = sh.fx + sh.fdx, ny = sh.fy + sh.fdy;
    ddx = (int)std::lround(nx) - (int)std::lround(sh.fx); ddy = (int)std::lround(ny) - (int)std::lround(sh.fy); sh.fx = nx; sh.fy = ny;
}
bool moveRock(Shot& sh) {
    int ddx = sh.dx, dy = sh.dy + (sh.straight ? 0 : (2 * sh.age + 5) / 10);
    if (sh.precise) preciseStep(sh, ddx, dy);
    sh.x += ddx; sh.y += dy; sh.age++; sh.r.l += ddx; sh.r.r += ddx; sh.r.t += dy; sh.r.b += dy;
    QR rr = mkRect((int)sh.x - 2, (int)sh.y - 2, (int)sh.x + 2, (int)sh.y + 2);
    return !(rr.l > gPlayR || rr.r < gPlayL || rr.t > kLevelH || rr.b < 0);
}

// CODE 3 $1EF2: each rock (one coming down, after 10 moves, on Sammy kills him - not while he is invincible); moves;
// breaks up on a pillar or a solid floor (opening a trapdoor it touches instead), 4 pictures; gone off the screen
// phase 2 of a rock's step: pillars and solid floors break it up; it counts a move; off the screen it's gone
static void rockHits(const Level& L, Sammy& s, Shot& sh, bool& gone) {
    auto breakUp = [&]() { sh.st = 1000; s.sounds.push_back(405); sh.fr = mkRect(38, 46, 45, 51); sh.r = mkRect(sh.r.l - 2, sh.r.t - 1, sh.r.r + 1, sh.r.b); };
    for (auto& w : s.walls) {                                            // a pillar
        if (!w.on || !w.style) continue;
        if (sectQ(sh.r, mkRect(w.x - 2, w.top, w.x + 9, w.bot)) && sh.st < 1000) breakUp();
    }
    for (size_t i = 0; i < L.floors.size(); i++) {                      // a solid floor (8 px thick, as drawn)
        const Floor& F = L.floors[i]; if (F.style == 1 || F.pts.size() < 2) continue;
        float fl = F.pts[0].x, fr = fl; for (auto& p : F.pts) { fl = std::min(fl, p.x); fr = std::max(fr, p.x); }
        int l = (int)std::lround(fl), r = (int)std::lround(fr); float yy;
        if (!(sh.r.r > l && sh.r.l < r) || !floorYAt(F, std::max(fl, std::min(fr, (sh.r.l + sh.r.r) / 2.0f)), yy)) continue;
        int y = (int)std::lround(yy);
        if (!(sectQ(sh.r, mkRect(l, y, r, y + 8)) && sh.st < 1000)) continue;
        if (sammyTrap(s, (int)i, sh.r)) continue;
        breakUp();
    }
    sh.age++;
    sh.x = (float)(sh.r.l + 2); sh.y = (float)(sh.r.t + 2);
    if (sh.r.l > gPlayR || sh.r.r < gPlayL || sh.r.t > kLevelH || sh.r.b < 0) gone = true;
}
// one rock, one step. 'done': it finished breaking up (Sammy then moves the rocks after it down a slot, and the one
// that takes its place is only checked and counted, not moved, this tick)
void rockStep(const Level& L, Sammy& s, Shot& sh, bool& gone) { bool done; rockStep2(L, s, sh, gone, done); }
void rockStep2(const Level& L, Sammy& s, Shot& sh, bool& gone, bool& done) {
    gone = done = false;
    QR me = mkRect(s.r.l + 4, s.r.t, s.r.r - 4, s.r.b);
    if (sectQ(me, sh.r) && sh.age > 10 && s.st != 0x37 && s.st != 1 && !s.invinc) s.health = 0;
    int ddx = sh.dx, dy = sh.dy + (sh.straight ? 0 : (2 * sh.age + 5) / 10);   // (Quagmire 3: the sniper's rocks don't fall)
    if (sh.precise) preciseStep(sh, ddx, dy);
    sh.r.l += ddx; sh.r.r += ddx; sh.r.t += dy; sh.r.b += dy;
    sh.fr = mkRect(0, 0, 4, 4);
    switch (sh.st) {
    case 1000: sh.st++; sh.fr = mkRect(28, 46, 37, 53); sh.r = mkRect(sh.r.l - 1, sh.r.t - 1, sh.r.r + 1, sh.r.b + 1); break;
    case 1001: sh.st++; sh.fr = mkRect(38, 46, 45, 51); sh.r = mkRect(sh.r.l + 1, sh.r.t + 1, sh.r.r - 1, sh.r.b - 1); break;
    case 1002: sh.st++; sh.fr = mkRect(46, 46, 51, 50); sh.r = mkRect(sh.r.l + 1, sh.r.t + 1, sh.r.r - 1, sh.r.b); break;
    case 1003: sh.st++; sh.fr = mkRect(52, 46, 54, 48); sh.r = mkRect(sh.r.l + 2, sh.r.t + 1, sh.r.r - 1, sh.r.b - 1); break;
    case 1004: gone = done = true; return;
    }
    rockHits(L, s, sh, gone);
}
// (Sammy keeps 5 rock slots: one off the screen leaves its slot empty, and the next throw fills the first empty slot)
void rocksMove(const Level& L, Sammy& s) {
    for (size_t i = 0; i < s.shots.size();) {
        if (!s.shots[i].on) { i++; continue; }
        bool gone, done; rockStep2(L, s, s.shots[i], gone, done);
        if (done) {
            s.shots.erase(s.shots.begin() + i);
            if (i < s.shots.size() && s.shots[i].on) { bool g2 = false; rockHits(L, s, s.shots[i], g2); if (g2) s.shots[i].on = false; }
            if (i < s.shots.size()) i++;
            continue;
        }
        if (gone) {
            const Shot& g = s.shots[i];
            if (g.st < 1000 && (g.r.l > gPlayR || g.r.r < gPlayL) && g.r.b >= 0 && g.r.t <= kLevelH) s.ghostRocks.push_back({g.r, g.dx, g.dy, g.age});
            s.shots[i].on = false;
        }
        i++;
    }
    while (!s.shots.empty() && !s.shots.back().on) s.shots.pop_back();
    for (size_t i = 0; i < s.ghostRocks.size();) {                   // (the rocks gone off the side, flying on as Sammy's do)
        auto& g = s.ghostRocks[i]; g.age++; int dy = g.dy + (2 * g.age + 5) / 10;
        g.r.l += g.dx; g.r.r += g.dx; g.r.t += dy; g.r.b += dy;
        if (g.r.r < gPlayL - 200 || g.r.l > gPlayR + 200 || g.r.t > kLevelH || g.age > 400) s.ghostRocks.erase(s.ghostRocks.begin() + i); else i++;
    }
}

// a life is lost (CODE 2 $5288): one fewer left (none left: game over); he is back at the start with 10 rocks
// (Quagmire 3) a locked wall opens when Sammy, with a key, rolls into it (the key is used up); the target gates open
// once every target in the level has been struck
// (Quagmire 3) the enemies an enemy gate waits for: those a rock (or the ninja) can put down for good (and, below, the
// red twins and blue hunters: they can be killed too)
static bool countsForFoeGate(int t) { return t == 1 || t == 5 || t == 7 || t == 14 || t == 16 || t == 20 || t == 23 || t == 25 || t == 26 || t == 33; }
static void locksTick(Sammy& s) {
    if (!s.foeGateOpen && !s.isTwin) {
        bool gate = false; for (size_t i = 0; i < s.walls.size() && i < (size_t)kMaxWalls; i++) if (s.walls[i].on && s.walls[i].lock == 3) gate = true;
        bool left = false; for (const Foe& f : s.foes) if (countsForFoeGate(f.type) && !f.gone) left = true;
        for (const Sammy& t : s.twins) if ((t.twinKind == 0 || t.twinKind == 1 || t.twinKind == 3) && !t.twinZap) left = true;   // a red twin (zapped,
                                                                    //  poisoned, a mine) or a blue hunter (a mine) is down once killed
        if (gate && !left) {
            s.foeGateOpen = true; s.sounds.push_back(gLockFx ? 485 : 431);
            for (size_t i = 0; i < s.walls.size() && i < (size_t)kMaxWalls; i++) if (s.walls[i].lock == 3) s.walls[i].on = false;
        }
    }
    if (s.keys > 0 && !s.isTwin) for (size_t i = 0; i < s.walls.size() && i < (size_t)kMaxWalls; i++) {
        WallRT& w = s.walls[i];
        if (!w.on || w.lock != 1) continue;
        if (sectT(mkRect(s.r.l - 3, s.r.t, s.r.r + 3, s.r.b), mkRect(w.x, w.top, w.x + 8, w.bot))) { w.on = false; s.keys--; s.sounds.push_back(gLockFx ? 487 : 431); }
    }
    if (!s.gateOpen) {
        int targets = 0, lit = 0;                                   // (the targets, and any gold ninja: he counts as one, down)
        for (const Foe& f : s.foes) {
            if (f.type == kTargetType) { targets++; if (f.st >= 100) lit++; }
            else if (f.type == kGoldNinjaType) { targets++; if (!f.on || f.st >= 500) lit++; }
        }
        if (targets > 0 && lit == targets) {
            s.gateOpen = true;
            if (gLockFx) s.sounds.erase(std::remove(s.sounds.begin(), s.sounds.end(), 422), s.sounds.end());   // (Quagmire 3: the last
            s.sounds.push_back(gLockFx ? 485 : 431);                    //  target's ding would sound over the door: just the door)
            for (size_t i = 0; i < s.walls.size() && i < (size_t)kMaxWalls; i++) if (s.walls[i].lock == 2) s.walls[i].on = false;
        }
    }
}
static void loseLife(const Level& L, Sammy& s) {
    s.lives--; s.events |= EV_LIFE_LOST;
    if (s.lives < 0) { s.lives = 0; s.dead = true; s.sounds.push_back(452); return; }   // game over (Sammy waits for quiet, then plays it)
    int gas = s.gas;
    rotorOff(s); s.runfold = false; s.rsub = 0; s.rst = 0;
    QR fr = s.fr; int face = s.face;
    // Quagmire 3: a lost life always puts him back at the level's start teleporter. (Sammy put him under the
    // teleporter he last came in by (-$8C6), so a teleporter that drops him into trouble would trap him there.)
    placeSammy(L, s, L.start);
    s.fr = fr;                                                         // (his picture stays as it was until he is drawn again:
    if (s.face != face) { s.fr.l = (short)(397 - fr.r); s.fr.r = (short)(397 - fr.l); }   //  turned round, it is the other sheet's)
    s.ammo = kAmmoStart; s.aim = 2; s.health = kHealthMax; s.dieFlag = false; s.gas = gas;
    s.mult = 1; s.fracX = 0; s.boost = 0;
    s.armUp = false; s.onBar = false; s.invinc = false; s.invT = 0;   // (CODE 2 $5322-$5386)
    s.quizHold = 0; s.quizFor = -1; s.quizPick = 0;
    s.ninjaT = 0; s.nStrike = 0;                                        // (Quagmire 3) the ninja scroll comes back (no other item does)
    for (size_t i = 0; i < L.items.size() && i < s.itemsLeft.size(); i++) if (L.items[i].type == ITEM_SCROLL) s.itemsLeft[i] = true;
    if (L.acid.on && s.acidY < L.acid.start) { s.acidFrom = s.acidY; s.acidDrain = kAcidDrain; s.sounds.push_back(500); }   // (the acid sinks back while he beams in,
    else { s.acidY = L.acid.on ? L.acid.start : 9999; s.acidDrain = 0; }                         //  then waits again)
    s.acidT = 0; s.acidIn = 0;
    // the red twins start again too, zapped ones included (so the puzzle has to be solved in one life)
    for (auto& f : s.foes) if (f.type == kTwinType || f.type == kHunterType) f.killed = false;
    for (auto& f : s.foes) if (f.on && f.type == kGoldNinjaType && f.st < 500) {   // (the gold ninja goes back to his place, so he isn't
        f.w30 = f.wA; f.q = QR(); f.w36 = 0; f.st = 10; f.w2E = 0; }            //  waiting where Sammy comes back in)
    makeTwins(L, s);
}

// the red twins' and blue hunters' tick, after Sammy's own keys and moves (the lifts haven't moved yet: each one
// rides its own copy of them)
// a trapdoor a twin opened (rolling onto it, or with a rock) opens in the level for everyone, with its sound
static void twinTraps(Sammy& s, const Sammy& t) {
    for (size_t f = 0; f < t.trapOpen.size() && f < s.trapOpen.size(); f++)
        for (size_t k = 0; k < t.trapOpen[f].size() && k < s.trapOpen[f].size(); k++)
            if (t.trapOpen[f][k] && !s.trapOpen[f][k]) { s.trapOpen[f][k] = true; s.sounds.push_back(408); }
}
// the key a thief lets fall: on the floor under him (over a gap, on the one below; over nothing, back where he
// started, so it can always be had)
static void thiefDrop(const Level& L, Sammy& s, Sammy& t) {
    if (t.keys <= 0) return;
    t.keys = 0;
    float x = (float)cxOf(t.r), best = 1e9f;
    for (const Floor& F : L.floors) { float y; if (floorYAt(F, x, y) && y >= t.r.b - 6 && y < best) best = y; }
    float kx = x - 6, ky = best;
    if (best > kLevelH) { kx = t.twinAt.x - 6; ky = t.twinAt.y; }
    kx = std::max((float)gPlayL + 1, std::min((float)gPlayR - 14, kx));
    s.drops.push_back({kDropKey, kx, ky, true});
    s.sounds.push_back(gLockFx ? 486 : 431);
}
static void twinsTick(const Level& L, Sammy& s, const Params& P, const Input& in) {
    for (size_t k = 0; k < s.twins.size();) {
        Sammy& t = s.twins[k];
        const bool blue = t.twinKind == 1, thief = t.twinKind == 3;
        if (thief) {
            if (t.twinZap) { thiefDrop(L, s, t); t.thiefDieT++; }     // struck down: the key falls
            if (t.thiefInvT > 0) t.thiefInvT--;
            if (t.thiefSnatchT > 0) t.thiefSnatchT--;
        }
        t.lifts = s.lifts; t.walls = s.walls; t.bars = s.bars; t.trapOpen = s.trapOpen; t.trapX = s.trapX; t.trapY = s.trapY;
        t.plats = s.plats; t.teleporters.clear(); t.signs.clear();    // (no teleporters, exit or signs for them)
        t.pickable.clear(); t.lockOn = false;
        const bool ghost = t.twinKind == 2;
        if (!blue && !ghost && !thief) {
            // the level's items and dropped items, as they are now (after Sammy's own pick-up this tick): Q picks one up
            for (size_t i = 0; i < L.items.size(); i++) t.pickable.push_back(i < s.itemsLeft.size() && s.itemsLeft[i] ? levelItemBox(L.items[i]) : mkRect(0, 0, 0, 0));
            for (auto& d : s.drops) t.pickable.push_back(d.on ? dropBox(d.type, d.x, d.y) : mkRect(0, 0, 0, 0));
            // the code lock, as it is now: Q at a button presses it (not while a press, his or Sammy's, is still going in)
            t.lockOn = s.lockOn; t.lockFloor = s.lockFloor; t.lockBtns = s.lockBtns; t.lockT = s.lockT; t.lockBtn = s.lockBtn;
        }
        t.t++; t.sounds.clear(); t.ammo = ghost && t.quizShoot == 0 && t.st != 12 && t.st != 13 && t.st != 14 ? 0 : 99;   // (the white twin: no rocks, so his arm stays down, until he shoots)
        if (t.flashT > 0) t.flashT--;
        Input m;
        if (ghost) {                                                // the white twin: stands, turned to Sammy; answered, he dies or shoots
            m.aim = t.quizShoot > 0 ? kAimLevel : t.aim;                // (his arm stays down until he shoots)
            if (s.quizFor == t.twinIdx && s.quizPick > 0 && t.twinIdx >= 0 && t.twinIdx < (int)L.enemies.size()) {
                const Enemy& e = L.enemies[t.twinIdx]; int n = (int)quizParts(e).size() - 1;
                int right = std::max(1, std::min(std::max(1, n), e.w6));
                if (s.quizPick == right) { t.twinZap = true; t.health = 0; t.stunT = 0; }   // right: he dies, for the rest of the level
                else { t.quizShoot = 8; s.quizHold = 45; }          // wrong: he shoots (Sammy stands, waiting for it)
                s.quizFor = -1; s.quizPick = 0;
            }
            if (t.st == 0 && !t.twinZap && t.quizShoot == 0) {
                int want = cxOf(s.r) > cxOf(t.r) ? 1 : 0;
                if (t.face != want) { QR fr = t.fr; t.face = want; t.fr.l = (short)(397 - fr.r); t.fr.r = (short)(397 - fr.l); }
            }
            if (t.quizShoot > 0) { m.aim = kAimLevel; m.fireHeld = true; m.firePressed = t.quizShoot == 8; t.quizShoot--; }
        }
        else if (thief) { if (t.stunT == 0 && !t.twinZap) m = thiefInput(L, P, s, t); }   // the key thief (thief.inc)
        else if (!blue) { m = in; std::swap(m.left, m.right); }           // the red twin: the mirror (left for right, the rest as they are)
        else if (t.huntDelay > 0) { t.huntDelay--; m.aim = t.aim; }  // the blue hunter: still coming to
        else if (t.stunT == 0 && !t.twinZap) m = huntInput(L, P, s, t, k);   // hunting (hunter.inc)
        if (t.stunT > 0 || t.twinZap) { int aim = m.aim; m = Input(); m.aim = aim; if (t.stunT > 0) t.stunT--; }
        if (t.twinZap) t.qJump = t.qFire = t.qRotor = t.qHat = false;
        else { if (m.jumpPressed) t.qJump = true; if (m.firePressed) t.qFire = true; if (m.rotorPressed) t.qRotor = true; if (m.hatPressed) t.qHat = true; }
        {   int cnt = 1; for (size_t i = 0; i < t.shots.size() && i < 5; i++) if (t.shots[i].on) cnt++;
            if (cnt == 1) cnt = 2;
            size_t q = (size_t)(cnt - 2); int age = q < t.shots.size() ? t.shots[q].age : t.rockAge[q];
            t.fireOK = !(t.shots.size() > 0 && t.shots[0].on) || age > 6; }
        const QR sBefore = s.pr, tBefore = t.r;
        sammyTick(L, t, P, m);
        twinTraps(s, t);
        if (t.throwNow) {
            if (!blue) { t.thrown.dx = (int)std::lround(t.thrown.dx * 1.25f); t.thrown.dy = (int)std::lround(t.thrown.dy * 1.25f); }   // (the red twin's fly a quarter faster)
            throwRock(t);
        }
        for (int id : t.sounds) if (thief) continue; else if (id == 410) s.sounds.push_back(id);   // (only its dying sound is heard...
                                   else if (t.twinKind == 1 && (id & 0xFFFF) < 470) s.sounds.push_back(id | kSndHunter);   // ...but a blue hunter is heard
                                   //  doing everything, a little quieter, on voices of its own: it moves by itself, and its sounds warn you
        if (!blue && !ghost && !thief && s.lockOn && s.lockT == 0 && t.lockT == 1 && t.lockBtn > 0) { s.lockT = 1; s.lockBtn = t.lockBtn; }   // he pressed a lock button
        if (thief && t.keys <= 0 && !t.twinZap && t.stunT == 0 && t.st != 30) {   // the thief takes a key he touches
            QR me = mkRect(t.r.l - 4, t.r.t, t.r.r + 4, t.r.b); bool took = false;
            for (size_t q = 0; q < L.items.size() && !took; q++)
                if (q < s.itemsLeft.size() && s.itemsLeft[q] && L.items[q].type == ITEM_KEY && sectT(me, itemBox(L.items[q]))) { s.itemsLeft[q] = false; took = true; }
            for (auto& d : s.drops) if (!took && d.on && d.type == kDropKey && sectT(me, dropBox(d.type, d.x, d.y))) { d.on = false; took = true; }
            if (took) { t.keys = 1; t.thiefSnatchT = 10; t.thiefChase = -1; t.thiefGoal = -1; s.sounds.push_back(gLockFx ? 486 : 431); }
        }
        if (!blue && !ghost && !thief && t.pickNow && t.pickItem >= 0 && !t.twinZap) {  // bent down: the item is used up, on him
            size_t q = (size_t)t.pickItem; int type = 0;
            if (q < L.items.size()) { if (q < s.itemsLeft.size() && s.itemsLeft[q] && L.items[q].type != ITEM_BOOST && L.items[q].type != ITEM_SCROLL && L.items[q].type != ITEM_KEY && L.items[q].type != ITEM_SNIPER && L.items[q].type != ITEM_SCOPE && L.items[q].type != ITEM_AMMO10) { s.itemsLeft[q] = false; type = sammyItemNo(L.items[q].type); } }
            else if (q - L.items.size() < s.drops.size()) { auto& d = s.drops[q - L.items.size()]; if (d.on && d.type != kDropKey) { d.on = false; type = d.type; } }
            if (type == 2 || type == 9) { t.twinZap = true; t.health = 0; t.stunT = 0; s.sounds.push_back(409); }   // poison / the deadly bottle: he dies
            else if (type) s.sounds.push_back(412);                 // anything else does nothing for him: it's just gone
        }
        if (t.lifeLost) {
            if (t.twinZap) {                                        // killed: gone until Sammy loses a life
                if (t.twinIdx >= 0 && t.twinIdx < (int)s.foes.size()) s.foes[t.twinIdx].killed = true;
                s.twins.erase(s.twins.begin() + k); continue;
            }
            placeTwin(L, t);                                        // fallen off: back where it started
        }
        // the robots can't pass through each other: each one's move across this tick is undone, then the twin is
        // pushed clear. Touching the red twin hurts; touching the blue hunter kills (not while Sammy beams in or
        // out, or is invincible)
        const bool here = !t.twinZap && t.st != 30 && t.st != 1 && t.st != 32;
        const bool solid = here && s.st != 1 && s.st != 55 && s.st != 30;
        if (solid && ghost && sectT(s.r, t.r)) {                    // the white twin doesn't budge: Sammy is pushed back out
            t.r = tBefore;
            if (sectT(s.r, t.r)) { int d = cxOf(t.r) > cxOf(s.r) ? s.r.r - t.r.l : -(t.r.r - s.r.l); s.r.l -= d; s.r.r -= d; }
        }
        else if (solid && sectT(s.r, t.r)) {
            int dS = cxOf(s.r) - cxOf(sBefore), dT = cxOf(t.r) - cxOf(tBefore);
            if (!sectT(sBefore, tBefore)) { s.r.l -= dS; s.r.r -= dS; t.r.l -= dT; t.r.r -= dT; }
            if (sectT(s.r, t.r)) {
                bool right = cxOf(t.r) > cxOf(s.r) || (cxOf(t.r) == cxOf(s.r) && t.face == 0);
                int d = right ? s.r.r - t.r.l : t.r.r - s.r.l; if (right) { t.r.l += d; t.r.r += d; } else { t.r.l -= d; t.r.r -= d; }
            }
        }
        if (solid && thief && t.keys <= 0 && s.keys > 0 && t.stunT == 0 && s.health > 0 && sectT(mkRect(s.r.l - 4, s.r.t, s.r.r + 4, s.r.b), t.r)) {
            s.keys--; t.keys = 1; t.thiefSnatchT = 10; t.thiefChase = -1; t.thiefGoal = -1;   // he robs Sammy of a key
            s.sounds.push_back(gLockFx ? 486 : 431);
        }
        else if (solid && !ghost && !thief && !s.invinc && s.health > 0 && sectT(mkRect(s.r.l - 4, s.r.t, s.r.r + 4, s.r.b), t.r)) {
            if (!blue) s.health -= 2;
            else { s.health = 0; s.sounds.push_back(406); t.flashT = 14; }   // the blue hunter: a zap, and he flashes yellow
        }
        for (size_t j = 0; j < k; j++) {                            // and the robots keep each other apart
            Sammy& o = s.twins[j];
            if (!here || ghost || o.twinKind == 2 || o.twinZap || o.st == 30 || o.st == 1 || o.st == 32 || !sectT(o.r, t.r)) continue;   // (the white twin: they pass through him)
            bool right = cxOf(t.r) >= cxOf(o.r);
            int d = right ? o.r.r - t.r.l : t.r.r - o.r.l; if (right) { t.r.l += d; t.r.r += d; } else { t.r.l -= d; t.r.r -= d; }
        }
        liftTick(t);
        sammyAfter(t, m);
        t.hurtT = t.stunT > 0 ? 1 : 0;                              // (stunned: it flickers)
        if ((blue || ghost || thief) && t.health > 0 && t.st != 10 && t.st != 30 && !t.twinZap) t.health = kHealthMax;   // (a hard landing doesn't wear the hunter down)
        k++;
    }
}
// the twins' and hunters' rocks: they hit the enemies as Sammy's do (the points going to Sammy), move as his do (not
// harming the one that threw them), and kill Sammy. The blue hunter's kill a red twin; a red twin's stun a blue
// hunter; Sammy's stun either
static void twinRocks(const Level& L, Sammy& s) {
    auto breakUp = [&](Shot& sh) { sh.st = 1000; s.sounds.push_back(405); sh.fr = mkRect(38, 46, 45, 51); sh.r = mkRect(sh.r.l - 2, sh.r.t - 1, sh.r.r + 1, sh.r.b); };
    auto targetable = [](const Sammy& o) { return !o.twinZap && o.st != 30 && o.st != 1 && o.st != 32 && o.twinKind != 2; };   // (rocks pass through the white twin)
    for (size_t ti = 0; ti < s.twins.size(); ti++) {
        Sammy& t = s.twins[ti];
        {   std::vector<RockView> none;                             // (CODE 3 $1B88's way)
            FoeWorld w; w.score = &s.score; w.health = &s.health; w.samInvinc = s.invAtTick; w.rocks = &none; w.rng = s.rng;
            for (size_t i = 0; i < t.shots.size() && t.twinKind != 2; i++) {   // (the white twin's rock is for Sammy alone)
                if (t.shots[i].st >= 1000 || !t.shots[i].on) continue;
                for (auto& f : s.foes) {
                    if (i >= t.shots.size()) break;
                    if (rockHitsFoe(f, t.shots[i].r, w)) { s.events |= EV_SHOT_HIT; t.shots.erase(t.shots.begin() + i); }
                }
            }
            for (int id : w.sounds) s.sounds.push_back(id);
        }
        t.trapOpen = s.trapOpen; int hp = t.health; rocksMove(L, t); t.health = hp; twinTraps(s, t);
        for (size_t i = 0; i < t.shots.size() && i < 5; i++) t.rockAge[i] = t.shots[i].age;
        for (auto& sh : t.shots) {
            if (!sh.on || sh.st >= 1000) continue;
            QR hit = t.twinKind == 2 ? s.r : mkRect(s.r.l + 4, s.r.t, s.r.r - 4, s.r.b);   // (the white twin's, from point blank, can't miss)
            if (sectT(hit, sh.r) && s.st != 1 && s.st != 55 && !s.invinc) { s.health = 0; breakUp(sh); continue; }   // (one hit kills)
            if (t.twinKind == 2) continue;
            for (size_t oj = 0; oj < s.twins.size(); oj++) {
                Sammy& o = s.twins[oj];
                if (oj == ti || o.twinKind == t.twinKind || !targetable(o)) continue;
                if (!sectT(mkRect(o.r.l + 2, o.r.t, o.r.r - 2, o.r.b), sh.r)) continue;
                if (t.twinKind == 1) { o.twinZap = true; o.health = 0; o.stunT = 0; s.sounds.push_back(406); }   // blue on red: one hit kills
                else o.stunT = 45;                                  // red on blue: stunned
                breakUp(sh); break;
            }
        }
    }
    for (auto& t : s.twins)
        for (auto& sh : s.shots) {
            if (!sh.on || sh.st >= 1000 || !targetable(t)) continue;
            QR swept = sh.r;                                         // (the key thief: the rock's whole last move, so one thrown
            if (t.twinKind == 3) { int d = 2 * std::abs(sh.dx); if (sh.dx > 0) swept.l -= d; else swept.r += d; }   //  point blank can't skip him)
            if (!sectT(mkRect(t.r.l + 2, t.r.t, t.r.r - 2, t.r.b), t.twinKind == 3 ? swept : sh.r)) continue;
            breakUp(sh); s.events |= EV_SHOT_HIT;
            if (t.twinKind != 3) { t.stunT = 45; continue; }
            if (t.thiefInvT > 0) continue;                           // the key thief: knocked back a moment, flickering;
            if (++t.thiefHits >= t.thiefHitsMax) { t.twinZap = true; t.health = 0; t.stunT = 0; s.sounds.push_back(442); s.score += 500; }   //  the last hit downs him
            else { t.stunT = 12; t.thiefInvT = 30; t.flashT = 12; s.sounds.push_back(440); s.score += 100; }
        }
}


// ---------- (Quagmire 3) the ninja scroll: Sammy as the ninja for 30 seconds ----------
// He runs faster than Sammy, crouches and springs into a long leap (about 50 px up, up to 160 px across), and kicks
// and chops with the throw buttons: each blow is a rock's hit to whatever it reaches. Anything that hurts him costs
// the life. He can't climb, hang from bars, fly, teleport, read or pick things up; X under the exit dome leaves.
enum { kNinjaTicks = 900 };
static void ninjaStart(Sammy& s) {
    rotorOff(s); s.runfold = false; s.rsub = 0; s.rst = 0;
    s.armUp = false; s.onBar = false; s.armT = 0;
    s.ninjaT = kNinjaTicks; s.nx = (s.r.l + s.r.r) / 2.0f; s.ny = s.r.b; s.nvx = s.nvy = 0; s.nGround = s.onPlat; s.nFloor = s.onPlat ? s.plat : -1;
    s.nState = s.nGround ? 0 : 2; s.nT = 0; s.nStrike = 0; s.nLift = -1; s.nHealth = s.health; s.st = 0; s.sub = 1;
    s.sounds.push_back(398); s.nPuffT = 18; s.nPuffX = (int)s.nx; s.nPuffY = (int)s.ny - 20;
}
static void ninjaEnd(const Level& L, Sammy& s) {                           // a puff of smoke: Sammy again, standing where he was
    s.ninjaT = 0; s.sounds.push_back(398); s.nPuffT = 18; s.nPuffX = (int)s.nx; s.nPuffY = (int)s.ny - 20;
    placeSammy(L, s, Vec2{s.nx, s.ny});
    if (s.onPlat) { s.st = 0; s.sub = 1; s.r.t = (short)(s.r.b - 44); s.fr = mkRect(78, 49, 90, 93); }
    s.face = s.nvx < -0.1f ? 0 : s.nvx > 0.1f ? 1 : s.face; s.pr = s.r;
}
static void ninjaTick(const Level& L, Sammy& s, const Input& in) {
    const bool jump = s.qJump, fire = s.qFire, act = s.qRotor; s.qJump = s.qFire = s.qRotor = s.qHat = false;
    if (s.health < s.nHealth && s.safeT > 0) s.health = s.nHealth;          // (Ninja El: just back, he can't be hurt)
    if (s.health < s.nHealth && L.survival) {                                // (Ninja El: a hit, and that life is gone)
        s.lifeLost = true; s.ninjaT = 0; s.sounds.push_back(410); s.puffs.push_back({(int)s.nx, (int)s.ny - 20, 18}); return;
    }
    if (s.health < s.nHealth) {                                              // hurt: he loses health as Sammy would
        if (s.health > 0) s.sounds.push_back(415);
        else {                                                               // and with none left, the life is lost
            if (s.ny > 470) { s.lifeLost = true; s.ninjaT = 0; return; }
            ninjaEnd(L, s); s.health = 0; return;                            // (Sammy, at 0 health, falls down dead)
        }
    }
    if (s.nGround && s.nLift >= 0 && s.nLift < (int)s.lifts.size()) {     // riding a lift: carried with it
        const QR& r = s.lifts[s.nLift].r; s.nx += r.l - s.nLiftR.l; s.ny = r.t; s.nLiftR = r;
    }
    if (--s.ninjaT <= 0) {                                                   // the 30 seconds are up (on his feet, on a floor)
        if (s.nGround && s.nLift < 0 && s.nStrike == 0) { ninjaEnd(L, s); return; }
        s.ninjaT = 1;
    }
    if (s.ninjaT <= 90 && s.ninjaT % 30 == 0) s.sounds.push_back(434);    // (the last three seconds tick away)
    const int want = (in.right ? 1 : 0) - (in.left ? 1 : 0);
    auto box = [&](float x, float y) { return mkRect((int)std::lround(x) - 8, (int)std::lround(y) - 40, (int)std::lround(x) + 8, (int)std::lround(y)); };
    auto blocked = [&](float x, float y) {
        QR b = box(x, y); b.b -= 2;
        for (auto& wl : s.walls) if (wl.on && sectT(b, mkRect(wl.x, wl.top, wl.x + 8, wl.bot))) return true;
        return x < 8 || x > 632;
    };
    // the keys
    if (s.nStrike == 0 && fire) { s.nStrike = 1; s.nBlows++; s.nHit.assign(s.foes.size(), 0); }
    if (s.nGround && s.nStrike == 0) {
        if (s.nState == 0 && jump) { s.nState = 1; s.nT = 0; s.sounds.push_back(472); }
        else if (s.nState == 0 && act && L.hasExit() && sectT(mkRect((int)s.nx - 3, (int)s.ny - 60, (int)s.nx + 3, (int)s.ny), teleporterBox(L, L.exit))) {   // leaves by the exit, as Sammy
            ninjaEnd(L, s); s.st = 50; s.sub = 1; s.termIdx = 0; s.jt = 2; return;
        }
        else if (s.nState == 0 && act && !L.survival) { ninjaEnd(L, s); return; }   // (Quagmire 3) X, on his feet: Sammy again
        else if (s.nState == 0 && in.up && !s.nUpWas) { s.nState = 5; s.nT = 0; s.sounds.push_back(475); }
    }
    s.nUpWas = in.up;
    s.nT++;
    // moving
    float tx = 0;
    if (s.nGround) {
        if (s.nState == 1) {                                                 // the spring
            if (s.nT >= 3) { s.nvy = -7.6f; s.nvx = want ? want * 6.0f : s.nvx * 0.5f; s.nGround = false; s.nLift = -1; s.nFloor = -1; s.nState = 2; s.sounds.push_back(476); }
        } else if (s.nState == 4) { if (s.nT >= 4) s.nState = 0; }
        else if (s.nState == 5) { if (s.nT >= 12) s.nState = 0; }
        if (s.nState == 0 && s.nStrike == 0) tx = want * 5.0f;
        s.nvx += std::max(-1.5f, std::min(1.5f, tx - s.nvx));
        float x = s.nx + s.nvx; if (blocked(x, s.ny)) { x = s.nx; s.nvx = 0; }
        // still on something?
        bool on = false; float y = s.ny;
        if (s.nLift >= 0) { const QR& r = s.lifts[s.nLift].r; on = x >= r.l - 2 && x <= r.r + 2; y = r.t; }
        else for (auto& p : s.plats) if (p.on && p.floor >= 0 && x >= p.x1 && x <= p.x2 && std::fabs(p.yAt(x) - s.ny) <= 6) { on = true; y = p.yAt(x); s.nFloor = p.floor; break; }
        s.nx = x;
        if (on) s.ny = y; else { s.nGround = false; s.nvy = 0; s.nState = 2; s.nLift = -1; s.nFloor = -1; }
        if (s.nGround && s.nState == 0 && std::fabs(s.nvx) > 0.5f && ++s.nStep % 8 == 4) s.sounds.push_back(470 + (s.nStep / 8) % 4);
    } else {
        { tx = want * 6.0f; s.nvx += std::max(-0.5f, std::min(0.5f, tx - s.nvx)); }
        s.nvy = std::min(9.0f, s.nvy + 0.55f);
        float x = s.nx + s.nvx, y = s.ny + s.nvy;
        if (blocked(x, y)) { x = s.nx; s.nvx = 0; }
        if (s.nvy >= 0) {                                                    // lands on the first floor or lift he comes down on
            float best = 1e9f; int bf = -1, bl = -1;
            for (auto& p : s.plats) if (p.on && p.floor >= 0 && x >= p.x1 && x <= p.x2) { float py = p.yAt(x); if (s.ny <= py + 0.5f && y >= py && py < best) { best = py; bf = p.floor; bl = -1; } }
            for (size_t i = 0; i < s.lifts.size(); i++) { const QR& r = s.lifts[i].r; if (s.lifts[i].on && x >= r.l && x <= r.r && s.ny <= r.t + 0.5f && y >= r.t && r.t < best) { best = r.t; bl = (int)i; bf = -1; } }
            for (auto& wl : s.walls) if (wl.on && x >= wl.x - 2 && x <= wl.x + 10 && s.ny <= wl.top + 0.5f && y >= wl.top && wl.top < best) { best = wl.top; bf = -1; bl = -1; }
            if (best < 1e8f) { y = best; s.nGround = true; s.nvy = 0; s.nState = 4; s.nT = 0; s.nFloor = bf; s.nLift = bl; if (bl >= 0) s.nLiftR = s.lifts[bl].r; s.nvx *= 0.4f; s.sounds.push_back(474); }
        }
        s.nx = x; s.ny = y;
        if (s.ny > 520) { s.lifeLost = true; s.ninjaT = 0; return; }       // off the bottom of the screen
    }
    if (want) s.face = want > 0 ? 1 : 0;
    // the blow: winds up (2 ticks), reaches (4), recovers (3)
    if (s.nStrike > 0) {
        if (s.nStrike == 3) s.sounds.push_back((s.nBlows & 1) ? 477 : 478);
        if (s.nStrike >= 3 && s.nStrike <= 6) {
            int cx = (int)std::lround(s.nx), b = (int)std::lround(s.ny);
            QR hit = s.face ? mkRect(cx - 6, b - 36, cx + 26, b - 4) : mkRect(cx - 26, b - 36, cx + 6, b - 4);   // (from his own middle out)
            std::vector<RockView> none;
            FoeWorld w; w.score = &s.score; w.health = &s.health; w.samInvinc = s.invAtTick; w.rocks = &none; w.rng = s.rng;
            for (size_t i = 0; i < s.foes.size(); i++) if (i < s.nHit.size() && !s.nHit[i] && rockHitsFoe(s.foes[i], hit, w)) { s.nHit[i] = 1; s.events |= EV_SHOT_HIT; }
            for (int id : w.sounds) s.sounds.push_back(id);
            s.rng = w.rng;
        }
        if (++s.nStrike > 9) s.nStrike = 0;
    }
    // his picture: 0 stand, 1 crouch, 2 stride, 3 leap, 4 land, 5 kick, 6 palm
    if (s.nStrike > 0) s.nFrame = s.nStrike <= 2 ? (s.nGround ? 1 : 3) : s.nStrike <= 6 ? ((s.nBlows & 1) ? 5 : 6) : (s.nGround ? 0 : 3);
    else if (!s.nGround) s.nFrame = 3;
    else if (s.nState == 1 || s.nState == 4) s.nFrame = s.nState == 1 ? 1 : 4;
    else if (s.nState == 5) s.nFrame = 6;
    else s.nFrame = std::fabs(s.nvx) > 0.5f ? ((s.nStep / 4) % 2 ? 2 : 0) : 0;
    // what the rest of the game sees: his box, his floor, standing
    s.r = box(s.nx, s.ny); s.onPlat = s.nGround && s.nLift < 0; s.plat = s.nFloor; s.onLift = false; s.st = 0;
    s.nHealth = s.health;
}

// ---------- (Ninja El) the survival arena: he is the ninja throughout; enemies come in waves, more each time ----------
static void survivalSpawn(const Level& L, Sammy& s) {
    FoeWorld w; w.rng = s.rng;
    bool bat = s.wave >= 2 && w.random(100) < 30;
    std::vector<const Plat*> fl;
    for (auto& p : s.plats) if (p.on && p.floor >= 0 && p.x2 - p.x1 >= 40 && (!bat || p.yAt(p.x1) < 360)) fl.push_back(&p);
    if (fl.empty()) { s.rng = w.rng; return; }
    float x = 0, y = 0;
    // a ninja comes in on his floor (it fights only there), as far from him as it can; a bat under any floor above the ground
    const Plat* mine = nullptr; for (auto* p : fl) if (p->floor == s.nFloor) mine = p;
    for (int tries = 0; tries < 16; tries++) {
        const Plat* p = (!bat && mine) ? mine : fl[w.random((int)fl.size()) - 1]; x = p->x1 + 13 + w.random(std::max(1, (int)(p->x2 - p->x1) - 28)); y = p->yAt(x);
        if (std::fabs(x - s.nx) > (p == mine ? 50 : 120) || tries == 15) break;
    }
    Enemy e; e.type = bat ? 7 : 26; e.face = x < s.nx ? 1 : 0;
    if (bat) { e.x = x - 7; e.y = y + 6; e.w6 = 1; e.wA = 1; } else { e.x = x - 10; e.y = y - 40; e.w6 = std::max(0, 9 - s.wave); e.wA = 0; }
    std::vector<Plat> bars = barPlats(L); std::vector<QR> walls = wallBoxes(s);
    s.foes.push_back(makeFoe(e, (int)(s.foes.size() % 7) + 1, s.plats, &bars, &walls));
    s.foeBorn.resize(s.foes.size(), 0); s.foeBorn.back() = s.t;
    s.puffs.push_back({(int)x, (int)(bat ? y + 14 : y - 20), 18}); s.sounds.push_back(398);
    s.rng = w.rng;
}
static void survivalTick(const Level& L, Sammy& s) {
    if (s.dead || s.won) return;
    s.lifeLost = false;                                                       // (handled last tick: Sammy's own tick clears it, and his doesn't run here)
    if (s.safeT > 0) s.safeT--;
    if (s.ninjaT <= 0 && s.health > 0 && !s.lifeLost) {                       // (in, or back): the ninja, where the level starts
        float x = L.start.x, y = L.start.y;
        s.r = mkRect((int)x - 8, (int)y - 40, (int)x + 8, (int)y); s.onPlat = true; s.plat = -1;
        for (auto& p : s.plats) if (p.on && p.floor >= 0 && x >= p.x1 && x <= p.x2 && std::fabs(p.yAt(x) - y) < 3) s.plat = p.floor;
        ninjaStart(s); s.safeT = 60;
        if (s.wave > 0) {                                                     // (the wave he died in starts again, cleared away)
            for (auto& f : s.foes) if (f.on && f.visible() && f.st < 500) { s.puffs.push_back({(f.r.l + f.r.r) / 2, (f.r.t + f.r.b) / 2, 18}); f.on = false; f.r = f.p = mkRect(0, 0, 0, 0); }
            s.spawnLeft = std::min(4 + s.wave * 2, 24); s.waveT = 60; }
    }
    s.ninjaT = 1 << 29;                                                       // (no time limit here)
    // one left waiting where he isn't (a ninja fights only on his floor), or a bat that never found him: it goes, in a
    // puff, and comes again near him
    s.foeBorn.resize(s.foes.size(), s.t);
    for (size_t i = 0; i < s.foes.size(); i++) { Foe& f = s.foes[i];
        if (!f.on || !f.visible() || f.st >= 500) continue;
        bool idle = f.type == 26 && f.st == 10 && f.w2E > 150 && s.nGround, old = f.type == 7 && s.t - s.foeBorn[i] > 600;
        if (idle || old) { s.puffs.push_back({(f.r.l + f.r.r) / 2, (f.r.t + f.r.b) / 2, 18}); f.on = false; f.r = f.p = mkRect(0, 0, 0, 0); s.spawnLeft++; }
    }
    int alive = 0; for (auto& f : s.foes) if (f.on && f.visible() && f.st < 500) alive++;
    if (s.waveT > 0) { s.waveT--; return; }
    if (s.spawnLeft == 0 && alive == 0) {                                      // the wave is beaten: a bonus, and the next
        if (s.wave > 0) { s.score += 500L * s.wave; s.sounds.push_back(431); }
        s.wave++; s.spawnLeft = std::min(4 + s.wave * 2, 24); s.waveT = 75; s.spawnT = 0;
        return;
    }
    if (s.spawnLeft > 0 && --s.spawnT <= 0 && alive < std::min(3 + s.wave, 8)) { survivalSpawn(L, s); s.spawnLeft--; s.spawnT = std::max(12, 45 - s.wave * 3); }
}
void stepSammy(const Level& L, Sammy& s, const Params& P, const Input& in0) {
    gAmmoMax = P.ammoMax;
    s.events = 0;
    if (s.won || s.dead) return;
    Input inHeld; inHeld.aim = in0.aim;                                 // (a white twin is shooting him: his keys do nothing)
    if (s.quizHold > 0 && s.health > 0) s.qJump = s.qFire = s.qRotor = s.qHat = false;
    const Input& in = s.quizHold > 0 && s.health > 0 ? inHeld : in0;
    s.t++;
    s.sounds.clear();
    const bool tick = s.t % 2 == 0;                                     // Sammy's game runs 30 ticks a second
    const int healthBefore = s.health;
    s.invAtTick = s.invinc;
    if (in.jumpPressed) s.qJump = true;                                // presses between ticks still count
    if (in.firePressed) s.qFire = true;
    if (in.rotorPressed) s.qRotor = true;
    if (in.hatPressed) s.qHat = true;
    if (tick) {
        // the order of one of Sammy's ticks (CODE 5 $6B96): keys and Sammy's state machine, the enemies, the rotor,
        // rocks hit enemies, rocks hit Sammy and move, the aim
        s.pickable.clear();
        for (size_t i = 0; i < L.items.size(); i++) s.pickable.push_back(i < s.itemsLeft.size() && s.itemsLeft[i] ? levelItemBox(L.items[i]) : mkRect(0, 0, 0, 0));
        for (auto& d : s.drops) s.pickable.push_back(d.on ? dropBox(d.type, d.x, d.y) : mkRect(0, 0, 0, 0));
        s.teleporters.clear();                                          // the exit's dome first, then the pads'
        if (L.hasExit()) s.teleporters.push_back(teleporterBox(L, L.exit));
        for (auto& pd : L.pads) s.teleporters.push_back(teleporterBox(L, pd.p));
        if (s.backOK) s.teleporters.push_back(teleporterBox(L, L.start));   // (Quagmire 3, as in Sammy: the start's dome, last)
        {   // may the mouse button throw now (CODE 5 $665E)? Not while rock 1 is in the air and the rock in the slot
            // numbered by how many are in the air has made 6 moves or fewer
            int cnt = 1; for (size_t i = 0; i < s.shots.size() && i < 5; i++) if (s.shots[i].on) cnt++;
            if (cnt == 1) cnt = 2;
            size_t k = (size_t)(cnt - 2); int age = k < s.shots.size() ? s.shots[k].age : s.rockAge[k];
            s.fireOK = !(s.shots.size() > 0 && s.shots[0].on) || age > 6;
        }
        s.ghosts.clear(); s.ghostIdx.clear(); s.ghostFloor.clear();     // (Quagmire 3) the white twins he can talk to
        for (auto& t : s.twins) if (t.twinKind == 2 && !t.twinZap && t.st == 0 && t.onPlat && t.quizShoot == 0) {
            s.ghosts.push_back(t.r); s.ghostIdx.push_back(t.twinIdx); s.ghostFloor.push_back(t.plat); }
        if (s.quizHold > 0) s.quizHold--;
        if (L.survival) survivalTick(L, s);                              // (Ninja El)
        if (s.ninjaT > 0) ninjaTick(L, s, in);                           // (Quagmire 3: the ninja scroll)
        else sammyTick(L, s, P, in);                                    // Sammy moves 30 times a second (sammy.cpp)
        if (s.slowT > 0) {                                              // (Quagmire 3) a zombie's touch: he goes about half as far
            s.slowT--;
            int dx = s.r.l - s.pr.l;
            if (s.ninjaT <= 0 && !s.onLift && dx != 0 && std::abs(dx) <= 10) {
                float want = dx * 0.5f + s.slowCarry; int k = (int)want; s.slowCarry = want - k;
                s.r.l += k - dx; s.r.r += k - dx; s.x = (s.r.l + s.r.r) / 2.0f;
            }
        } else s.slowCarry = 0;
        if (s.signNow >= 0 && s.signNow < (int)L.signs.size() && L.signs[s.signNow].isReset()) {
            // (Quagmire 3) the item reset button: read like a sign, but no message: every item of the level is back where
            // it was, each in a puff (for levels that can't be finished once their items are gone)
            for (size_t i = 0; i < L.items.size() && i < s.itemsLeft.size(); i++)
                if (!s.itemsLeft[i]) { s.itemsLeft[i] = true; QR b = levelItemBox(L.items[i]); s.puffs.push_back({(b.l + b.r) / 2, (b.t + b.b) / 2, 18}); }
            s.sounds.push_back(398); s.signNow = -1;
        }
        if (s.teleportNow) {                                            // beamed away (CODE 2 $4FAA)
            int k = s.termIdx - (L.hasExit() ? 1 : 0);
            if (k < 0) { s.won = true; s.events |= EV_GOAL; return; } // the exit: on to the next level
            if (s.backOK && k == (int)L.pads.size()) { s.won = s.wentBack = true; return; }   // the start: back a level
            if (k < (int)L.pads.size()) {
                // a teleporter in the level: he appears under the other teleporter of the pair. Quagmire 3 moves only
                // him: the lifts, trapdoors, lock, enemies, red twins and dropped items carry on as they were. (Sammy
                // loaded the level again, so everything around him jumped back to its start.)
                int j = -1; for (size_t q = 0; q < L.pads.size(); q++) if ((int)q != k && L.pads[q].pair == L.pads[k].pair) j = (int)q;
                Vec2 to = j >= 0 ? L.pads[j].p : L.pads[k].p;
                rotorOff(s); s.runfold = false; s.rsub = 0; s.rst = 0;
                placeSammy(L, s, to); s.held = false;                     // (a buffered jump is kept)
                s.mult = 1; s.fracX = 0;
                s.arriveAt = to; s.hasArrive = true; s.arriveNo = (L.hasExit() ? 3 : 2) + (j >= 0 ? j : k);
                s.events |= EV_TELEPORT;
            }
        }
        if (s.throwNow) throwRock(s);                                   // the throw's last picture: the rock leaves his hand
        if (s.pickNow && s.pickItem >= 0) {                             // bent down: the item is his
            size_t k = (size_t)s.pickItem;
            if (k < L.items.size()) {
                if (k < s.itemsLeft.size() && s.itemsLeft[k]) {
                    s.itemsLeft[k] = false; s.events |= EV_PICKUP;
                    if (L.items[k].type == ITEM_BOOST) s.boost = (int)std::lround(P.boostSec * 60);
                    else if (L.items[k].type == ITEM_SCROLL) ninjaStart(s);        // (Quagmire 3: the ninja scroll)
                    else if (L.items[k].type == ITEM_KEY) { s.keys++; s.sounds.push_back(gLockFx ? 486 : 431); }   // (Quagmire 3: a key)
                    else if (L.items[k].type == ITEM_SNIPER) { s.sniper = true; s.sounds.push_back(486); }      // (Quagmire 3: the sniper rifle)
                    else if (L.items[k].type == ITEM_SCOPE) { s.scope = true; s.sounds.push_back(486); }        // (and the scope)
                    else if (L.items[k].type == ITEM_AMMO10) { s.ammo = std::min(gAmmoMax, s.ammo + 10); s.sounds.push_back(412); }   // (10 rocks, as ammo 5 gives 5)
                    else pickUp(s, sammyItemNo(L.items[k].type));            // (Sammy's own items, as he has them)
                }
            } else if (k - L.items.size() < s.drops.size()) {
                auto& d = s.drops[k - L.items.size()];
                if (d.on) { d.on = false; pickUp(s, d.type); s.events |= EV_PICKUP; }
            }
        }
        if (s.lifeLost) loseLife(L, s);
        if (s.dead) return;
        twinsTick(L, s, P, in);                                         // (Quagmire 3's red twins)
        liftTick(s);                                                    // the lifts move, and carry him (CODE 3 $19BC)
        enemyTick(s, true, P);
        sammyAfter(s, in);
        for (auto& d : s.lifts) if (d.on) d.p = d.r;                    // the lifts are drawn (CODE 3 $195C), then the enemies
        enemiesDrawn(s); rocksHitEnemies(s);                           // (extra lives: at the start of the next tick, sammy.cpp)
        locksTick(s);                                                   // (Quagmire 3: keys and target gates)
        // rocks (CODE 3 $1EF2): one coming down (after 10 moves) on Sammy kills him; then each moves; off the screen it's gone
        rocksMove(L, s);
        for (size_t i = 0; i < s.shots.size() && i < 5; i++) s.rockAge[i] = s.shots[i].age;
        if (!s.twins.empty()) twinRocks(L, s);
        lockTick(s);
        if (L.acid.on) {                                                // (Quagmire 3) the rising acid
            if (s.acidDrain > 0) {                                      // (sinking back to the start after a life lost, smoothly)
                s.acidDrain--; const float k = 1.0f - s.acidDrain / (float)kAcidDrain, e = k * k * (3 - 2 * k);
                s.acidY = s.acidFrom + (L.acid.start - s.acidFrom) * e; s.acidT = 0;
            } else s.acidT++;
            if (s.acidDrain == 0 && s.acidT > L.acid.delay * 30 && s.acidY > L.acid.stop) s.acidY = std::max(L.acid.stop, s.acidY - L.acid.speed / 30.0f);
            if (s.health > 0 && s.st != 1 && s.r.b - 4 > s.acidY && !s.invinc) {   // in it: it eats him away, full health to none in
                if (s.acidIn == 0) s.sounds.push_back(479);                       //  about 3 s (1.5 a tick), sizzling; invincible, it can't touch him
                s.health -= (s.acidIn % 2) ? 2 : 1; if (s.health < 0) s.health = 0; s.acidIn++;
            } else { if (s.acidIn > 0) s.sounds.push_back(479 | kSndStop); s.acidIn = 0; }   // (out of it, or gone: the sizzle fades)
            for (auto& t : s.twins)                                     // it kills the red twin and the blue hunter (not the white twin)
                if (t.twinKind != 2 && !t.twinZap && t.st != 30 && t.st != 1 && t.st != 32 && t.r.b - 4 > s.acidY) { t.twinZap = true; t.health = 0; t.stunT = 0; }
        }                                                    // the code lock (CODE 3 $0286)
    }
    s.rotorT2 = s.rotor ? s.rotorT2 + 1 : 0;
    if (s.nPuffT > 0) s.nPuffT--;
    for (auto& q : s.puffs) q.t--; s.puffs.erase(std::remove_if(s.puffs.begin(), s.puffs.end(), [](const Sammy::Puff& q) { return q.t <= 0; }), s.puffs.end());

    if (!s.won) { if (s.health < healthBefore) { s.hurtT = 8; s.events |= EV_HURT; } else if (s.hurtT > 0) s.hurtT--; }
    s.trail.push_back({s.x, s.y});
    if (s.trail.size() > 900) s.trail.erase(s.trail.begin());
}
