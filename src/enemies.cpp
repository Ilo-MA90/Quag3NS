// Quagmire 3 - Sammy's enemies, translated from the original game's 68k code.
//
// Sammy runs every enemy 30 times a second through a per-type routine (CODE 3 $506E dispatches on the type).
// Each routine below is a line-by-line translation of the original; the comment above it gives where it lives
// in Sammy. They use Sammy's own enemy record (struct Foe): st is the record's state word (+8), w6/wA/wC the
// other settings words, r the box, p the box when last drawn, f the frame in the sprite sheet, q a second box.
// FR() is Sammy's frame helper (CODE 7 $36AC): set the frame, move the box's edges, go to the next state.
// Sammy's Random(n) gives 1..n. Sammy's 0.2 gravity is applied as round(0.2 * n) in single precision.
//
// Things Sammy has that Quagmire 3 does not (moving platforms, ladders, the last level's boss stages) are
// left out where the original code looks at them; everything else is as in the original.
#include "enemies.h"
#include "world.h"
#include <algorithm>
#include <cstdlib>

const EnemyInfo kEnemyTypes[] = {
 // type name               sheet    palette frame    w6   wA  first setting      second setting       placement     floor  face1R  about
    { 3, "Red bird",        "pic144",  0,   0, 31, 27,   1,  45, "",                "walk length (8 px steps)", -27, 31, 27, true,  true,  "walks to and fro; a rock stuns it"},
    { 7, "Bat",             "pic154", 26,   5,  7,  9,   1,   1, "",                "",                   6,  7,  9, true,  true,  "hangs under a floor, wakes and flutters towards Sammy"},
    { 8, "Spikes",          "pic158",  0,  68, 25, 11,  10,  25, "start of timer",  "spring at",         -3, 25,  3, true,  true,  "springs up on a timer; touching them is deadly"},
    {15, "Hopper",          "pic193", 282,  0, 17, 32,   6,  -6, "damage",          "jump (negative)",  -32, 17, 32, true,  true,  "jumps at Sammy when he is on its floor"},
    {20, "Gun turret",      "pic203",  0,  63, 20,  9,   5,   0, "hits to destroy", "",                   0, 20,  9, false, false, "aims and fires at Sammy"},
    { 2, "Cannon",          "pic139",  0,   0, 50, 24,   1,  50, "",                "delay",            -23, 50, 24, true,  false, "fires bouncing cannonballs (deadly)"},
    {21, "Icicle",          "pic205",  0,   0,  9, 14,   1,   4, "",                "shake speed",        0,  9, 14, false, true,  "shakes and falls from the top of the screen"},
    { 5, "Wizard",          "pic148",  0,   0, 33, 37,   2,   5, "hits to destroy", "speed",              0, 33, 37, false, false, "flies across, dodges rocks; deadly to touch"},
    {17, "Gas thief",       "pic197",  0,   0, 34, 14,   1,   1, "",                "",                   0, 16,  7, false, false, "steals Sammy's gas and takes it to its nest"},
    {12, "Spear man",       "pic168", 57,   0, 18, 32,   3,   3, "",                "",                 -32, 18, 32, true,  true,  "walks its floor, throws itself like a spear"},
    {23, "Shadow",          "pic209",  0,  25, 31, 24,   2,  12, "hits to destroy", "item it drops",    -30, 31, 24, true,  true,  "dashes along its floor; drops an item"},
    {22, "Dog",             "pic207",  0,   0, 27, 15,   1,   2, "",                "speed",            -15, 27, 15, true,  false, "patrols and charges when Sammy is on its floor"},
    { 1, "Somersaulter",    "pic135",  0,   0, 19, 10,   1,  20, "",                "flips each way",   -10, 19, 10, true,  false, "flips along its floor"},
    {11, "Launcher",        "pic166",  0,   0, 24, 32,   1,   1, "blocks right",    "blocks left",      -32, 24, 32, true,  true,  "fires balls at Sammy; each hit removes a block"},
    { 9, "Mine",            "pic160", 79,   6, 18,  5,   2,   0, "1 = small",       "",                  -5, 18,  5, true,  true,  "explodes when touched or hit"},
    {13, "Pad creature",    "pad",     0,   0, 42, 12,   2,   2, "",                "top speed",        -12, 42, 12, true,  true,  "rises from its pad and homes in on Sammy"},
    {14, "Lancer",          "pic178", 48,   0, 13, 43,   5,   5, "hits to destroy", "",                 -43, 13, 43, true,  false, "thrusts its lance to the left"},
    {18, "Snake",           "pic199",  0,  56, 21,  6,   1,   1, "",                "colour (1 or 2)",   -6, 21,  6, true,  false, "slithers along and trips Sammy up"},
    {19, "Knight",          "pic201", 46,  39, 20, 38,   1,   1, "",                "",                 -38, 20, 38, true,  false, "patrols and throws axes"},
    {24, "Bomber",          "pic211",  0,   0, 40,  8,   1,   0, "",                "",                   0, 40,  8, false, false, "flies over and drops bombs"},
    {16, "Red demon",       "pic195", 30,   0, 29, 47,   2,  10, "hits to destroy", "fireball speed",     0, 29, 47, false, true,  "appears near Sammy and throws homing fire"},
    { 6, "Nest flyers",     "pic152", 17,   0, 13,  9,  30,   2, "range",           "nest picture (1-3)", -9, 13,  9, true,  true,  "little flyers come out of a nest"},
    {30, "Red twin",        "robot", 187, 49, 17, 44,   0,   0, "",                "",                 -44, 12, 44, true,  true,  "Quagmire 3's own: a red Sammy that moves as your mirror image; only a zapper beam beats it"},
    {32, "White twin",      "robot", 187, 49, 17, 44,   1,   0, "right answer (1-4)", "",              -44, 12, 44, true,  true,  "Quagmire 3's own: bars the way. Q facing him asks his question; right, he dies; wrong, he shoots (one hit kills)"},
    {35, "Key thief",       "thief",   0,   0, 38, 42,   0,   0, "notices keys within (x10 px; 0: 160)", "hits to down him (0: 2)", -44, 12, 44, true,  true,  "Quagmire 3's own: goes for a key he sees (lying about, or yours: he robs you by touching you), then runs from you with it. Corner him and hit him to get it back; he keeps it if you lose a life"},
    {31, "Blue hunter",     "robot", 187, 49, 17, 44,   0,   0, "hesitation (0.1 s)", "aim wobble (0-10)", -44, 12, 44, true,  true,  "Quagmire 3's own: a blue Sammy that hunts you down; only zappers and mines stop it"},
    {26, "Ninja",           "ninja",   0,   0, 20, 40,   0,   0, "wait before leaping (0.1 s)", "",                 -40, 20, 40, true,  true,  "Quagmire 3's own: leaps in, poses, then kicks and chops (half your health a hit); one rock kills it"},
    {33, "Gold ninja",      "ninjag",  0,   0, 20, 40,   0,   0, "wait before leaping (0.1 s)", "",                 -40, 20, 40, true,  true,  "Quagmire 3's own boss: the ninja in gold. Ten rocks put him down; every second one he leaps away, leaving three rocks where he stood, and comes again. His blows take half your health"},
    {34, "Target",          "target",  0,   0, 14, 14,   0,   0, "", "",                                             0, 14, 14, false, false, "Quagmire 3's own: hit it with a rock and it lights up; when every target in the level is lit, the target gates (walls) open"},
    {28, "Angel",           "angel",   0,   0, 24, 40,   0,   0, "", "",                                             0, 24, 40, false, false, "Quagmire 3's own: drifts about the sky; within half a level of you she floats toward you, singing; near her you weaken, against her you drain away; a rock makes her fade and come back at the far side: she can't be killed, only driven off"},
    {27, "Zombie",          "zombie",144,   0, 20, 20,   0,   0, "wakes within (x10 px; 0: 120)", "",               -20, 20, 20, true,  true,  "Quagmire 3's own: rises from its grave as you come near and shuffles after you; its touch slows you and drains you; only a headshot puts it down, and it rises again"},
    {10, "Crusher",         "crusher", 0,   3, 17,  6,   3,   0, "hums before striking", "",            6, 17,  6, true,  true,  "from the first Quagmire: hangs under a floor, hums, then drives down to the floor below and back"},
    { 4, "Electric beam",   "pic146",  0,   0, 69, 46, 150,   3, "beam length",     "pylon style (1-3)", -47, 11, 46, true,  true,  "a beam between two posts switches on and off"},
};
const int kEnemyTypeCount = sizeof(kEnemyTypes) / sizeof(kEnemyTypes[0]);

const EnemyInfo* enemyInfo(int type) {
    for (int i = 0; i < kEnemyTypeCount; i++) if (kEnemyTypes[i].type == type) return &kEnemyTypes[i];
    return nullptr;
}

// Sammy's Random(n) (CODE 1 $5F5A): the Mac's own Random() (seed * 16807 mod 2^31 - 1, low 16 bits as a signed
// number), made positive, scaled to 1..n
int FoeWorld::random(int n) {
    if (rng == 0) rng = 1;
    rng = (uint32_t)(((uint64_t)rng * 16807u) % 2147483647u);
    int r = (int16_t)(rng & 0xFFFF); if (r == -32768) r = 0;
    long v = r < 0 ? -r : r;
    return (int)(v * n / 32768) + 1;
}

// ---------- Sammy's little helpers ----------
static inline void addR(QR& r, int dl, int dt, int dr, int db) { r.l += dl; r.t += dt; r.r += dr; r.b += db; }
static inline void setR(QR& r, int l, int t, int rr, int b) { r = mkRect(l, t, rr, b); }
static bool sect(const QR& a, const QR& b) {   // QuickDraw SectRect: do they overlap?
    return std::max(a.l, b.l) < std::min(a.r, b.r) && std::max(a.t, b.t) < std::min(a.b, b.b);
}
static void FR(Foe& f, int next, int l, int t, int r, int b, int dl, int dt, int dr, int db) {
    setR(f.f, l, t, r, b); addR(f.r, dl, dt, dr, db); f.st = (short)next;
}
static void FR(Foe& f, int next, int l, int t, int r, int b) { FR(f, next, l, t, r, b, 0, 0, 0, 0); }
static bool samOK(const FoeWorld& w) { return w.sState != 0x37 && w.sState != 1 && w.sState != 0x32; }
static QR samInset(const FoeWorld& w) { return mkRect(w.sam.l + 4, w.sam.t, w.sam.r - 4, w.sam.b); }
// Sammy's box narrowed as CODE 2 $5B80 does (while he rolls, jumps, aims or throws), which most enemies test against
static QR samN(const FoeWorld& w) { return mkRect(w.sam.l + w.nL, w.sam.t, w.sam.r + w.nR, w.sam.b); }
static QR samInsetN(const FoeWorld& w) { return mkRect(w.sam.l + 4 + w.nL, w.sam.t, w.sam.r - 4 + w.nR, w.sam.b); }
static int g02(int n) {                        // Sammy: round(0.2 * n) through SANE, single precision
    float x = (float)((double)0.2f * (double)n);
    int t = (int)x;
    if (x - (float)t >= 0.5f) t++;
    return t;
}
static void sound(FoeWorld& w, int id) { w.sounds.push_back(id); }
static void killForGood(Foe& f) { f.on = false; f.gone = true; }
static void killedForGood(Foe& f) { killForGood(f); f.killed = true; }   // (those that also clear the level's "still there" flag)
// (nothing an enemy does hurts Sammy while he is invincible: the original kept his health as it was)
static void hurt(FoeWorld& w, int n) { if (w.health && !w.samInvinc) *w.health -= n; }
static void kill(FoeWorld& w) { if (w.health && !w.samInvinc) *w.health = 0; }
static void score(FoeWorld& w, long n) { if (w.score) *w.score += n; }
static void stamp(Foe& f, const QR& src, const QR& dst) { f.stamps.push_back({src, dst}); }
static void unstamp(Foe& f, const QR& dst) {
    for (size_t i = 0; i < f.stamps.size(); i++)
        if (f.stamps[i].dst.l == dst.l && f.stamps[i].dst.t == dst.t) { f.stamps.erase(f.stamps.begin() + i); return; }
}

bool Foe::visible() const {                    // CODE 3 $1892: which records get drawn
    if (!on) return false;
    if (type == 4) return false;
    if (type == 2 && st <= 100) return false;
    if (type == 11 && st != 5) return false;
    if (type == 13 && wC < 5) return false;
    if (type == 16 && st == 1) return false;
    if ((type == 26 || type == 33) && st == 510 && (w2E / 2) % 2) return false;   // (a struck ninja flickers)
    if (type == 33 && st == 50 && (w2E / 2) % 2) return false;        // (and the gold one, hit)
    if (type == 27 && (st == 10 || st == 40 || r.r <= r.l || r.b <= r.t)) return false;   // (a zombie still in its grave)
    if (type == 28 && alpha == 0) return false;                       // (an angel faded away)
    return true;
}

// ---------- 3: red bird (CODE 3 $305A) ----------
static void bird(Foe& f, FoeWorld& w) {
    if (f.w6 >= 500) {                         // stunned by a rock
        if (f.w6 == 500) score(w, 100);
        if (++f.w6 > 570) f.w6 = 1;
        return;
    }
    if (sect(samInset(w), f.r) && samOK(w)) hurt(w, 2);
    int d = f.face ? 1 : -1;
    switch (f.st) {
    case -16: case -8: FR(f, f.st + 1, 0, 0, 31, 27); break;
    case -14: case -6: FR(f, f.st + 1, 0, 27, 31, 54); break;
    case 0: FR(f, 1, 0, 0, 31, 27); f.face = f.face ? 0 : 1; break;
    case 1: FR(f, 2, 0, 27, 31, 54, d, 0, d, 0); break;
    case 2: FR(f, 3, 0, 54, 31, 81, d, 0, d, 0); break;
    case 3: FR(f, 4, 0, 81, 31, 108, d, 0, d, 0); break;
    case 4: FR(f, 5, 0, 108, 31, 135, d, 0, d, 0); break;
    case 5: FR(f, 6, 0, 135, 31, 162, d, 0, d, 0); break;
    case 6: FR(f, 7, 0, 108, 31, 135, d, 0, d, 0); break;
    case 7: FR(f, 8, 0, 81, 31, 108, d, 0, d, 0); break;
    case 8: FR(f, 9, 0, 54, 31, 81, d, 0, d, 0); break;
    case 9:
        FR(f, 10, 0, 27, 31, 54, d, 0, d, 0);
        if (++f.wC != f.wA) f.st = 2; else { f.st = -16; f.wC = 1; }
        break;
    default: f.st++; f.f.l = 0; f.f.r = 31; break;
    }
    if (f.face != 1) addR(f.f, 32, 0, 32, 0);
}

// ---------- 7: bat (CODE 3 $3E78) ----------
extern int gBatHurt;                                               // (sammy.cpp: Params::batHurt)
static void bat(Foe& f, FoeWorld& w) {
    if (w.random(200) == 25) sound(w, 411);
    if (f.st == 500) { score(w, 1500); f.st = f.w6; f.w6 = 500; }
    if (f.st == 1) { setR(f.f, 26, 5, 33, 14); f.q = QR(); f.st = 2; }
    if (f.st == 2 && w.random(130) == 50) f.st = 10;
    if (f.st == 2 && f.w6 == 500) { f.st = 10; f.w6 = 0; }
    if (f.w6 == 500) {                         // hit while flying: tumbles down
        switch (f.st) {
        case 25: FR(f, 26, 16, 0, 29, 5, 1, 0, -1, 1); break;
        case 26: FR(f, 27, 16, 6, 25, 11, 2, 0, -2, 0); break;
        case 27: FR(f, 28, 16, 11, 25, 17, 0, 0, 0, 1); break;
        }
        addR(f.r, 0, 6, 0, 6);
        if (480 + 10 < f.r.t) { killedForGood(f); return; }        // (CODE 3 $4016)
    }
    switch (f.st) {
    case 10: FR(f, 11, 16, 11, 25, 17, -1, 4, 1, 1); break;
    case 11: FR(f, 12, 16, 6, 25, 11, 0, 2, 0, 1); break;
    case 12: FR(f, 13, 16, 0, 29, 5, -2, 2, 2, 2); break;
    case 13: FR(f, 20, 0, 0, 15, 4, -1, 3, 1, 2); break;
    case 20: FR(f, 21, 0, 5, 15, 9); break;
    case 21: FR(f, 22, 0, 10, 15, 14); break;
    case 22: FR(f, 23, 0, 15, 15, 19); break;
    case 23: FR(f, 24, 0, 10, 15, 14); break;
    case 24: FR(f, 25, 0, 5, 15, 9); break;
    case 25: FR(f, 20, 0, 0, 15, 4); break;
    }
    if (f.w6 < 500) f.w6 = f.st;
    if (f.st == 20 && f.w6 < 500) {           // every 6th tick: a new direction, biased towards Sammy
        f.wA = (short)w.random(8);
        if (w.sam.t + 20 >= f.r.t) { if (f.wA <= 4) addR(f.r, 0, 1, 0, 1); else if (f.wA <= 6) addR(f.r, 0, -1, 0, -1); }
        if (w.sam.t + 20 <= f.r.t) { if (f.wA <= 4) addR(f.r, 0, -1, 0, -1); else if (f.wA <= 6) addR(f.r, 0, 1, 0, 1); }
        f.wA = (short)w.random(8);
        if (w.sam.l + 5 >= f.r.l + 7) { if (f.wA <= 4) addR(f.r, 1, 0, 1, 0); else if (f.wA <= 6) addR(f.r, -1, 0, -1, 0); }
        if (w.sam.l + 5 <= f.r.l + 7) { if (f.wA <= 4) addR(f.r, -1, 0, -1, 0); else if (f.wA <= 6) addR(f.r, 1, 0, 1, 0); }
        f.q.l = f.r.l - f.p.l; f.q.t = f.r.t - f.p.t;
    }
    if (f.w6 < 500 && f.st != 20) addR(f.r, f.q.l, f.q.t, f.q.l, f.q.t);
    if (sect(w.sam, f.r) && samOK(w)) { static unsigned odd = 0; hurt(w, 1 + (gBatHurt > 1 && (++odd & 1))); }   // (Sammy: 1 a tick, 30 a
                                                                    //  second; Quagmire 3, Params::batHurt 2: 45 a second)
}

// ---------- 8: spikes (CODE 3 $2456) ----------
static void spikes(Foe& f, FoeWorld& w) {
    if (f.st == 500) f.st = 1;
    if (f.st >= 300) {
        QR in = mkRect(f.r.l + 4, f.r.t + 1, f.r.r - 4, f.r.b - 4);
        if (sect(samInsetN(w), in) && samOK(w)) kill(w);
    }
    if (f.st == 1) {
        setR(f.f, 0, 104, 25, 107);
        setR(f.r, f.r.l, f.r.b - 3, f.r.l + 25, f.r.b); f.p = f.r;
        f.st = f.w6;
    }
    if (f.st < 300) f.st++;
    if (f.st == f.wA) f.st = 300;
    if (f.st < 300) return;
    static const short up[8][2] = {{98, 103}, {90, 97}, {80, 89}, {68, 79}, {54, 67}, {38, 53}, {20, 37}, {0, 19}};
    if (f.st >= 300 && f.st <= 307) { int i = f.st - 300; FR(f, f.st + 1, 0, up[i][0], 25, up[i][1], 0, -2, 0, 0); }
    else if (f.st >= 330 && f.st <= 336) { int i = 336 - f.st; FR(f, f.st + 1, 0, up[i][0], 25, up[i][1], 0, 2, 0, 0); }
    else if (f.st == 337) FR(f, f.w6, 0, 104, 25, 107, 0, 2, 0, 0);
    else f.st++;
}

// ---------- 2: thrower, and its rock (CODE 3 $2E84, $2ABA) ----------
static void throwerRock(Foe& f, FoeWorld& w) {
    int dy = g02(f.w6) + f.wC;
    addR(f.r, f.wA, dy, f.wA, dy);
    if (sect(samInset(w), f.r) && samOK(w)) kill(w);
    f.w6++;
    auto slopedFloor = [&](const Plat& q) {                     // (Quagmire 3) a floor with a real slope anywhere in it
        if (q.sloped()) return true;
        if (q.floor >= 0 && w.plats) for (const Plat& o : *w.plats) if (o.floor == q.floor && o.sloped()) return true;
        return false;
    };
    if (w.plats) for (const Plat& pl : *w.plats) {             // (Quagmire 3) on a sloping floor: it bounces off the floor itself
        if (!pl.on || !slopedFloor(pl)) continue;
        float ax = pl.x1, ay = pl.y1, bx = pl.x2, by = pl.y2;
        float x1 = (f.r.l + f.r.r) / 2.0f, y1 = (float)f.r.b, x0 = x1 - f.wA, y0 = y1 - dy;   // its foot, now and a tick ago
        auto side = [&](float x, float y) { return (bx - ax) * (y - ay) - (by - ay) * (x - ax); };   // < 0: above the slope
        float s0 = side(x0, y0), s1 = side(x1, y1);
        if (!(s0 <= 0 && s1 > 0)) continue;
        float k = s0 / (s0 - s1), hx = x0 + (x1 - x0) * k;
        if (hx < ax || hx > bx) continue;
        float len = std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay)), nx = (by - ay) / len, ny = -(bx - ax) / len;   // its normal, up
        float vx = (float)f.wA, vy = (float)dy, vn = vx * nx + vy * ny;
        if (vn >= 0) continue;
        vx -= 2 * vn * nx; vy -= 2 * vn * ny;                    // bounced off the slope, losing a little each time (as on flat floors)
        float sp = std::sqrt(vx * vx + vy * vy), keep = sp > 1 ? (sp - 1) / sp : 0;
        vx *= keep; vy *= keep;
        int nwA = (int)std::lround(vx), nwC = (int)std::lround(vy);
        if (nwA == 0) nwA = pl.sloped() ? (by > ay ? 1 : -1) : (f.wA < 0 ? -1 : 1);   // (too slow: it rolls on, downhill)
        if (nwC > -1) nwC = -1;
        f.wA = (short)std::max(-8, std::min(8, nwA)); f.wC = (short)std::max(-14, nwC); f.w6 = 0;
        int foot = (int)std::floor(pl.yAt(std::max(ax, std::min(bx, x1)))) - 1;
        setR(f.r, f.r.l, foot - 8, f.r.r, foot);
        break;
    }
    if (w.plats) for (const Plat& pl : *w.plats) {
        if (!pl.on || slopedFloor(pl)) continue;               // (Sammy's own way, on flat floors)
        QR band = mkRect(pl.l, pl.y, pl.r, pl.y + 3);
        if (sect(f.r, band) && f.r.b > f.p.b && (pl.y + 3 > f.r.b || f.r.b - f.p.b - 1 > 0)) {
            f.wC = (short)-(f.r.b - f.p.b - 1);
            setR(f.r, f.r.l, pl.y - 8, f.r.r, pl.y);
            if (std::abs(f.wC) - 1 < 0) f.wC = -1;
            f.w6 = 0;
        }
    }
    if (w.liftsRT) for (const LiftRT& d : *w.liftsRT) {         // a lift: it bounces up off it
        if (!d.on) continue;
        if (!(sect(f.r, d.r) && f.r.b > f.p.b)) continue;
        int moved = d.r.b - d.p.b;
        if (!d.horiz && d.speed <= 0) f.wC = (short)-(moved - d.speed);
        else if (!d.horiz && d.speed > 0) f.wC = (short)-(moved + d.speed);
        else f.wC = (short)-(moved - 1);
        setR(f.r, f.r.l, d.r.t - 8, f.r.r, d.r.t);
        if (std::abs(f.wC) - 2 < 0) f.wC = -2;
        f.w6 = 0;
    }
    if (w.walls) for (const QR& wl : *w.walls) if (sect(f.r, wl)) f.wA = (short)-f.wA;   // a wall: it bounces back
    if (f.r.t > 500 || f.r.r < playL(-12) || f.r.l > playR(650)) { f.st = 1; f.r = f.q; }
}
static void thrower(Foe& f, FoeWorld& w) {
    if (f.st < 100) f.st++;
    switch (f.st) {
    case 100:
        f.q = f.r; f.p = f.r;
        if (f.face) FR(f, 1010, 51, 0, 77, 28); else FR(f, 1010, 51, 29, 77, 57);
        sound(w, 400); break;
    case 1010: f.st = 101; break;
    case 101: if (f.face) FR(f, 102, 78, 0, 103, 28, 1, 0, 0, 0); else FR(f, 102, 78, 29, 103, 57, 1, 0, 0, 0); break;
    case 102:
        f.st = 1;
        if (f.face) FR(f, 103, 104, 0, 112, 8, -10, 5, -27, -15); else FR(f, 103, 104, 0, 112, 8, 27, 5, 10, -15);
        break;
    case 103: f.wA = f.face ? -2 : 2; f.wC = -2; f.w6 = 0; throwerRock(f, w); f.st = 104; break;
    case 104: throwerRock(f, w); break;
    }
}

// ---------- 1: somersaulter (CODE 3 $487E) ----------
static void eyes(Foe& f, FoeWorld& w) {
    if (sect(samInset(w), f.r) && samOK(w)) hurt(w, 4);
    switch (f.st) {
    case 500:
        sound(w, 402); score(w, 1150);
        FR(f, 501, 0, 224, 21, 240);
        setR(f.r, f.r.l - 2, f.r.t - 2, f.r.l + 19, f.r.t + 14);
        break;
    case 501: case 502: case 503: case 504: case 505: case 506: case 507: case 508: f.st++; break;
    case 509: killedForGood(f); break;                          // (CODE 3 $4994)
    case 1: FR(f, 50, 0, 0, 19, 10); break;
    case 50: FR(f, 51, 0, 0, 19, 10); break;
    case 51: FR(f, 2, 0, 0, 19, 10); break;
    case 2: FR(f, 3, 0, 180, 19, 190); break;
    case 3: FR(f, 4, 0, 191, 19, 201); break;
    case 4: FR(f, 5, 0, 202, 19, 212); break;
    case 5: FR(f, 6, 0, 213, 19, 223); if (w.sState != 1) sound(w, 401); break;
    case 6: FR(f, 7, 0, 202, 19, 212); break;
    case 7: FR(f, 8, 0, 191, 19, 201); break;
    case 8: FR(f, 9, 0, 180, 19, 190); break;
    case 9: FR(f, 10, 0, 0, 19, 10); break;
    case 10:
        if (f.wC == 1) { f.wC++; FR(f, 1, 0, 0, 19, 10); }
        else if (f.face == 1) FR(f, 40, 0, 167, 19, 179, 0, -2, 0, 0);
        else FR(f, 20, 0, 11, 19, 23, 0, -2, 0, 0);
        break;
    case 20: FR(f, 21, 0, 24, 18, 38, 1, -2, 0, 0); break;
    case 21: FR(f, 22, 0, 39, 16, 56, 2, -3, 0, 0); break;
    case 22: FR(f, 23, 0, 57, 14, 75, 2, -1, 0, 0); break;
    case 23: FR(f, 24, 0, 76, 12, 95, 2, -1, 0, 0); break;
    case 24: FR(f, 25, 0, 96, 11, 115, 1, 0, 0, 0); break;
    case 25: FR(f, 26, 0, 116, 14, 134, 0, 1, 3, 0); break;
    case 26: FR(f, 27, 0, 135, 17, 151, 0, 2, 3, 0); break;
    case 27: FR(f, 28, 0, 152, 18, 166, 0, 2, 1, 0); break;
    case 28: FR(f, 29, 0, 167, 19, 179, 0, 2, 1, 0); break;
    case 29:
        if (f.wC == f.wA) { FR(f, 1, 0, 0, 19, 10, 0, 2, 0, 0); f.wC = 1; f.face = 1; }
        else { FR(f, 10, 0, 0, 19, 10, 0, 2, 0, 0); f.wC++; }
        break;
    case 40: FR(f, 41, 0, 152, 18, 166, 0, -2, -1, 0); break;
    case 41: FR(f, 42, 0, 135, 17, 151, 0, -2, -1, 0); break;
    case 42: FR(f, 43, 0, 116, 14, 134, 0, -2, -3, 0); break;
    case 43: FR(f, 44, 0, 96, 11, 115, 0, -1, -3, 0); break;
    case 44: FR(f, 45, 0, 76, 12, 95, -1, 0, 0, 0); break;
    case 45: FR(f, 46, 0, 57, 14, 75, -2, 1, 0, 0); break;
    case 46: FR(f, 47, 0, 39, 16, 56, -2, 1, 0, 0); break;
    case 47: FR(f, 48, 0, 24, 18, 38, -2, 3, 0, 0); break;
    case 48: FR(f, 49, 0, 11, 19, 23, -1, 2, 0, 0); break;
    case 49:
        if (f.wC == f.wA) { FR(f, 1, 0, 0, 19, 10, 0, 2, 0, 0); f.wC = 1; f.face = 0; }
        else { FR(f, 10, 0, 0, 19, 10, 0, 2, 0, 0); f.wC++; }
        break;
    }
}

// ---------- 5: wizard (CODE 3 $3B4C, rock check $3A32) ----------
static bool wizardSeesRock(Foe& f, FoeWorld& w) {
    // Sammy starts this flag from a register holding the enemy's slot number: in slot 1 it already reads "seen"
    // (and that wizard turns round every tick); in the others a rock in slot 1 that isn't seen leaves the slot
    // number there, which isn't "seen" but still makes the sound
    int d7 = f.slot;
    if (w.rocks) for (int i = 0; i < 5; i++) {
        if (d7 == 1) continue;
        if (i >= (int)w.rocks->size() || !(*w.rocks)[i].on) { d7 = 0; continue; }
        const RockView& rk = (*w.rocks)[i];
        if (rk.age <= 8) continue;
        bool face = f.face != 0;
        if ((rk.dx > 0 && rk.r.l < f.r.l && face) || (rk.dx < 0 && rk.r.l > f.r.l && !face)) d7 = 1;
        else if (rk.dx == 0 && ((rk.r.l < f.r.l && face) || (rk.r.l > f.r.l && !face))) d7 = 1;
    }
    if (d7 != 0 && f.st > 5) sound(w, 403 | kSndIfQuiet);       // (only when no sound is playing: CODE 1 $5382)
    return d7 == 1;
}
static void wizard(Foe& f, FoeWorld& w) {
    if (f.st == 450) f.st = 50;
    if (sect(samInset(w), f.r) && samOK(w)) kill(w);
    if (f.st == 500) {
        if (--f.w6 > 0) { sound(w, 405); f.st = 5; score(w, 500); }
        else {
            score(w, 2000); sound(w, 407);
            setR(f.f, 0, 80, 36, 108);
            setR(f.r, f.r.l - 2, f.r.t + 4, f.r.r + 1, f.r.b - 5);
        }
    }
    if (f.st == 510) {
        if (f.face) setR(f.f, 33, 74, 66, 80); else setR(f.f, 0, 74, 33, 80);
        f.r.t += 21; f.r.b = f.r.t + 6;
    }
    if (f.st < 500) {
        if (f.st % 2 == 0) setR(f.f, 0, 0, 33, 37); else setR(f.f, 33, 0, 66, 37);
        if (f.face != 1) addR(f.f, 0, 37, 0, 37);
    }
    if (!wizardSeesRock(f, w)) {
        if (f.st > 0) { if (f.face) addR(f.r, -f.wA, 0, -f.wA, 0); else addR(f.r, f.wA, 0, f.wA, 0); }
    } else if (f.st < 500) f.face = f.face ? 0 : 1;
    if (f.r.r < playL(-15) && f.face) {
        if (f.st > 500) killedForGood(f);                         // (CODE 3 $3D9C)
        f.face = 0; f.st = -30;
    } else if (f.face != 1 && f.r.l > playR(650)) {
        if (f.st > 500) killedForGood(f);                         // (CODE 3 $3DD8)
        f.face = 1; f.st = -30;
    }
    f.st++;
}

// ---------- 6: nest flyers (CODE 3 $4424) ----------
static void nestFlyer(Foe& f, FoeWorld& w) {
    if (sect(samInsetN(w), f.r) && samOK(w)) hurt(w, 4);
    if (f.st == 500) {
        score(w, 50); f.f.b--; f.r.t++;
        if (f.r.t > f.r.b) f.st = 10;
    }
    if (f.st == 1) {
        QR src;
        if (f.wA == 1) src = mkRect(0, 10, 8, 14); else if (f.wA == 2) src = mkRect(17, 0, 30, 9); else src = mkRect(31, 3, 37, 9);
        QR dst = mkRect(f.r.l, f.r.t, f.r.l + (src.r - src.l), f.r.t + (src.b - src.t));
        stamp(f, src, dst); f.q = dst;
        setR(f.r, 0, 0, 0, 0); f.p = f.r; f.st = 10;
    }
    if (f.st == 10 && w.random(50) == 5) {
        f.face = w.random(2) == 1 ? 1 : 0;
        setR(f.r, f.q.l + 2, f.q.b - 4, f.q.l + 10, f.q.b); f.p = f.r;
        f.st = 20; f.wA = f.w6 / 2; f.wC = 1;
    }
    if (f.st == 20 || f.st == 21 || f.st == 22) {
        int y0 = f.face == 1 ? 15 : 10;
        if (f.st == 20) setR(f.f, 0, y0, 8, y0 + 4);
        if (f.st == 21) setR(f.f, 9, y0, 17, y0 + 4);
        if (f.st == 22) setR(f.f, 18, y0, 26, y0 + 4);
        if (f.face) addR(f.r, 2, 0, 2, 0); else addR(f.r, -2, 0, -2, 0);
        f.wA = (short)(f.r.l - f.p.l + f.wA);
        if (f.st == 20) { f.wC = 1; f.st = 21; } else if (f.st == 22) { f.wC = 2; f.st = 21; }
        if (f.st == 21) f.st = f.wC == 1 ? 22 : 20;
        { bool c = f.wA > f.w6 && f.face; bool r = w.random(50) == 25; if (c || r) f.face = f.face ? 0 : 1; }   // (both parts always worked out, as in Sammy)
        { bool c = f.wA < 0 && f.face != 1; bool r = w.random(50) == 25; if (c || r) f.face = f.face ? 0 : 1; }
        QR a = mkRect(f.r.l + 3, f.r.t, f.r.l + 5, f.r.b);
        int mid = (f.q.r - f.q.l) / 2 + f.q.l;
        QR b = mkRect(mid - 1, f.q.t, mid + 1, f.q.b);
        if (sect(a, b) && w.random(6) == 5) { f.st = 10; setR(f.r, f.r.l, f.r.t, f.r.l, f.r.t); }
    }
}

// ---------- 9: mine (CODE 3 $286A) ----------
extern bool gMineKills;                                              // (sammy.cpp: Params::mineKills)
static void mine(Foe& f, FoeWorld& w) {
    if (f.st < 500) {
        if (f.w6 == 1) setR(f.f, 79, 0, 91, 5); else setR(f.f, 79, 6, 97, 11);
        f.p = f.r;
    }
    if (sect(samInsetN(w), f.r) && f.st < 500) f.st = 500;
    if (w.hunters && f.st < 500) for (const QR& h : *w.hunters) if (h.r > h.l && sect(h, f.r)) f.st = 500;   // (Quagmire 3) the blue hunter sets it off
    if (f.st == 500) {
        f.face = 1; setR(f.f, 0, 0, 79, 47); sound(w, 400);
        if (f.w6 == 1) setR(f.r, f.r.l - 33, f.r.t - 21, f.r.r + 34, f.r.b + 21);
        else setR(f.r, f.r.l - 30, f.r.t - 21, f.r.r + 31, f.r.b + 21);
        f.st = 501;
    }
    if (f.st > 500) {
        QR in = mkRect(f.r.l + 4, f.r.t + 1, f.r.r - 4, f.r.b - 4);
        if (sect(samInsetN(w), in) && samOK(w)) {
            if (f.w6 != 1 || gMineKills) kill(w);                   // (Quagmire 3: every mine kills)
            else if (f.face) { if (w.health && !w.samInvinc) *w.health /= 2; f.face = 0; }
        }
        if (w.hunters) for (size_t i = 0; i < w.hunters->size(); i++) {   // (Quagmire 3) and it kills him
            const QR& h = (*w.hunters)[i]; if (h.r > h.l && sect(h, in) && w.hunterHit) (*w.hunterHit)[i] = true; }
        if (f.st == 511) { setR(f.f, 0, 0, 0, 0); setR(f.r, f.r.l, f.r.t, f.r.l, f.r.t); }
        if (f.st == 512) killedForGood(f);                         // (CODE 3 $2A98; the count still goes on)
        f.st++;
    }
}

// ---------- 11: launcher (CODE 7 $32CE) ----------
static QR blockR(const Foe& f, int i) { return mkRect(f.q.r + 7 * i, f.q.b - 7, f.q.r + 7 + 7 * i, f.q.b); }
static QR blockL(const Foe& f, int i) { return mkRect(f.q.l - 7 - 7 * i, f.q.b - 7, f.q.l - 7 * i, f.q.b); }
static void launcher(Foe& f, FoeWorld& w) {
    switch (f.st) {
    case 500: {
        sound(w, 423); score(w, 900);
        QR b;
        if (f.w6 > f.wA) { b = blockR(f, f.w6); f.w6--; } else { b = blockL(f, f.wA); f.wA--; }
        if (f.q.l - 8 > b.l || f.q.r + 8 < b.r) unstamp(f, b);
        f.st = 2; break;
    }
    case 1:
        stamp(f, mkRect(0, 0, 24, 32), f.q); f.st = 2;
        for (int i = 1; i <= f.w6; i++) stamp(f, mkRect(24, 0, 31, 7), blockR(f, i));
        for (int i = 1; i <= f.wA; i++) stamp(f, mkRect(24, 0, 31, 7), blockL(f, i));
        break;
    case 2: if (w.random(20) == 10 && f.wA >= 0 && f.w6 >= 0) f.st = 4; break;
    case 4:
        sound(w, 424); setR(f.f, 24, 0, 31, 7); sound(w, 400);
        setR(f.r, f.q.l + 9, f.q.t - 10, f.q.l + 16, f.q.t - 3);
        f.st = 5; f.p = f.r; f.wC = 1; break;
    case 5: {
        if (sect(samInset(w), f.r) && samOK(w)) hurt(w, 4);
        int d = w.sam.l + 3 - f.r.l;
        d = std::max(-3, std::min(3, d));
        int dy = g02(f.wC) - 5;
        addR(f.r, d, dy, d, dy);
        f.wC++;
        if (f.r.t > 490) f.st = 2;
        break;
    }
    }
}

// (Quagmire 3) sloping floors: whether a floor has a real slope anywhere (Sammy's are all flat), and its surface
static bool floorHasSlope(const FoeWorld& w, int floor) {
    if (floor < 0 || !w.plats) return false;
    for (const Plat& o : *w.plats) if (o.floor == floor && o.on && o.sloped()) return true;
    return false;
}
static bool floorSurface(const FoeWorld& w, int floor, float x, float& y) {   // its height at x (false: not over it)
    if (!w.plats) return false;
    for (const Plat& o : *w.plats) if (o.floor == floor && o.on && x >= o.x1 && x <= o.x2) { y = o.yAt(x); return true; }
    return false;
}
static void floorSpan(const FoeWorld& w, int floor, short& l, short& r) {   // its whole width, end to end
    if (!w.plats) return;
    bool any = false;
    for (const Plat& o : *w.plats) if (o.floor == floor && o.on) {
        if (!any) { l = o.l; r = o.r; any = true; } else { l = std::min(l, o.l); r = std::max(r, o.r); } }
}

// ---------- 12: spear man (CODE 7 $2BB8) ----------
static void spearMan(Foe& f, FoeWorld& w) {
    if (f.st == 31 || f.st == 21) {
        QR s = mkRect(w.sam.l + 4, w.sam.t + 4, w.sam.r - 4, w.sam.b);
        if (sect(s, f.r) && samOK(w)) kill(w);
    }
    if (f.st == 581) f.st = f.wC;
    Plat pl = f.plat;
    const bool slope = floorHasSlope(w, pl.floor);             // (Quagmire 3) on a sloping floor he walks all of it, up and down
    if (slope) floorSpan(w, pl.floor, pl.l, pl.r);
    switch (f.st) {
    case 500: sound(w, 419); FR(f, 501, 76, 12, 94, 44); f.wC = f.w6; score(w, 275); break;
    case 1: FR(f, 2, 57, 0, 75, 32, -2, 0, -2, 0); break;
    case 2: FR(f, 3, 38, 0, 56, 32, -2, 0, -2, 0); break;
    case 3: FR(f, 4, 19, 0, 37, 32, -2, 0, -2, 0); break;
    case 4: FR(f, 5, 0, 0, 18, 32, -2, 0, -2, 0); break;
    case 5:
        if (f.r.l - pl.l - 8 > 0) {
            FR(f, 2, 57, 0, 75, 32, -2, 0, -2, 0);
            if (std::abs(f.r.t - w.sam.t) < f.r.l - w.sam.l && w.sState != 1 && w.random(10) == 5) f.st = 20;
        } else FR(f, 6, 57, 33, 75, 65);
        break;
    case 6: FR(f, 7, 0, 33, 18, 65, 2, 0, 2, 0); break;
    case 7: FR(f, 8, 19, 33, 37, 65, 2, 0, 2, 0); break;
    case 8: FR(f, 9, 38, 33, 56, 65, 2, 0, 2, 0); break;
    case 9:
        if (pl.r - f.r.r - 8 > 0) {
            FR(f, 6, 57, 33, 75, 65, 2, 0, 2, 0);
            if (std::abs(f.r.t - w.sam.t) < w.sam.l - f.r.l && w.sState != 1 && w.random(10) == 5) f.st = 30;
        } else FR(f, 2, 57, 0, 75, 32);
        break;
    case 20: case 30: {
        bool left = f.st == 20;
        sound(w, 421);
        stamp(f, f.f, f.r); f.q = f.r;
        if (left) FR(f, 21, 76, 0, 92, 5, -16, 10, -18, -18); else FR(f, 31, 76, 6, 92, 11, 18, 10, 16, -18);
        int d = (left ? f.r.l - w.sam.l : w.sam.l - f.r.l) / 5;
        f.wC = d ? (short)((w.sam.t + 14 - f.r.t) / d) : 0;   // (Sammy would divide by zero here)
        if (std::abs(f.wC) - 5 > 0) f.wC = f.wC > 0 ? 5 : -5;
        break;
    }
    case 21:
        FR(f, 21, 76, 0, 92, 5, -5, f.wC, -5, f.wC);
        if (f.r.r < gPlayL) { f.r = f.q; setR(f.f, 57, 0, 75, 32); f.stamps.clear(); f.st = 2; }
        break;
    case 31:
        FR(f, 31, 76, 6, 92, 11, 5, f.wC, 5, f.wC);
        if (f.r.l > gPlayR) { f.r = f.q; setR(f.f, 57, 0, 75, 32); f.stamps.clear(); f.st = 6; }
        break;
    default: FR(f, f.st + 1, 76, 12, 94, 44); break;   // dazed after a hit
    }
    if (slope && f.st != 21 && f.st != 31) {                    // his feet on the floor where he now stands
        float y; if (floorSurface(w, pl.floor, (f.r.l + f.r.r) / 2.0f, y)) { int b = (int)std::lround(y), d = b - f.r.b; f.r.t += d; f.r.b += d; }
    }
    f.w6 = f.st;
}

// ---------- 13: pad creature (CODE 7 $26BE, movement $24A2, bounce $23F0) ----------
static void padMove(Foe& f, FoeWorld& w, int dir, bool& bounced) {
    if (dir == 2) f.w2E++; else if (dir == 1) f.w2E--; else if (dir == 3) f.w30--; else if (dir == 4) f.w30++;
    if (std::abs(f.w2E) > f.wA) f.w2E = f.w2E > 0 ? f.wA : -f.wA;
    if (std::abs(f.w30) > f.wA) f.w30 = f.w30 > 0 ? f.wA : -f.wA;
    if (dir == 1 || dir == 2) addR(f.r, f.w2E, 0, f.w2E, 0); else addR(f.r, 0, f.w30, 0, f.w30);
    if ((dir == 3 || dir == 4) && !bounced && w.plats) for (const Plat& pl : *w.plats) {
        if (!pl.on) continue;
        if (sect(mkRect(pl.l, pl.y, pl.r, pl.y + 8), f.r)) {
            if (w.random(3) == 2) sound(w, 422);
            if (dir == 3) f.w30 = f.wA; else f.w30 = -f.wA;
            bounced = true; dir = dir == 3 ? 4 : 3;
        }
    }
    if ((dir == 1 || dir == 2) && !bounced && w.walls) for (const QR& wl : *w.walls) {   // CODE 7 $2658: walls turn it round
        if (sect(wl, f.r)) {
            if (w.random(3) == 2) sound(w, 422);
            if (dir == 1) f.w2E = f.wA; else f.w2E = -f.wA;
            bounced = true; dir = dir == 1 ? 2 : 1;
        }
    }
}
static void padCreature(Foe& f, FoeWorld& w) {
    bool bounced = false;
    if (f.wC > 6) {
        QR s = mkRect(w.sam.l + 4, w.sam.t + 4, w.sam.r - 4, w.sam.b);
        if (sect(s, f.r) && samOK(w)) { kill(w); f.st = 501; }
    }
    if (f.st >= 500) {
        if (w.health && *w.health != 0) { sound(w, 400); score(w, 750); }
        f.st = 1; f.wC = 2; return;
    }
    switch (f.wC) {
    case 1: stamp(f, mkRect(0, 0, 42, 12), f.q); f.wC = 2; f.r = f.q; break;
    case 2: if (w.random(30) == 10 && f.wA >= 0 && f.w6 >= 0) f.wC = 4; break;
    case 4:
        setR(f.r, f.q.l + 14, f.q.t, f.q.r - 15, f.q.t); setR(f.f, 43, 0, 56, 0);
        f.wC = 5; f.face = 0; sound(w, 420); break;
    case 5: addR(f.r, 0, -1, 0, 0); addR(f.f, 0, 0, 0, 1); if (f.f.b == 16) f.wC = 6; break;
    case 6: addR(f.r, 0, -1, 0, -1); if (f.q.t - f.r.b - 5 == 0) f.wC = 7; f.w2E = 0; f.w30 = 0; break;
    case 7:
        if (f.face != 1 && f.r.l > w.sam.l) f.wC = 8;
        if (w.sam.l > f.r.l && f.face) f.wC = 9;
        if (w.sam.l > f.r.l) padMove(f, w, 2, bounced);
        if (w.sam.l < f.r.l) padMove(f, w, 1, bounced);
        if (w.sam.t > f.r.t) padMove(f, w, 4, bounced);
        if (w.sam.t < f.r.t) padMove(f, w, 3, bounced);
        f.st = 1; break;
    case 8:
        switch (f.st) {
        case 1: FR(f, 2, 56, 0, 65, 16, 0, 0, -4, 0); break;
        case 2: FR(f, 3, 65, 0, 71, 16, 0, 0, -3, 0); break;
        case 3: FR(f, 4, 71, 0, 73, 16, 0, 0, -4, 0); break;
        case 4: FR(f, 5, 73, 0, 79, 16, -4, 0, 0, 0); break;
        case 5: FR(f, 6, 79, 0, 88, 16, -3, 0, 0, 0); break;
        case 6: FR(f, 7, 88, 0, 101, 16, -4, 0, 0, 0); f.wC = 7; f.face = 1; break;
        }
        break;
    case 9:
        switch (f.st) {
        case 1: FR(f, 2, 79, 0, 88, 16, 4, 0, 0, 0); break;
        case 2: FR(f, 3, 73, 0, 79, 16, 3, 0, 0, 0); break;
        case 3: FR(f, 4, 71, 0, 73, 16, 4, 0, 0, 0); break;
        case 4: FR(f, 5, 65, 0, 71, 16, 0, 0, 4, 0); break;
        case 5: FR(f, 6, 56, 0, 65, 16, 0, 0, 3, 0); break;
        case 6: FR(f, 7, 43, 0, 56, 16, 0, 0, 4, 0); f.wC = 7; f.face = 0; break;
        }
        break;
    }
}

// ---------- 14: lancer (CODE 7 $2180) ----------
static void lancer(Foe& f, FoeWorld& w) {
    if (sect(w.sam, f.r) && samOK(w)) kill(w);
    switch (f.st) {
    case 1: {
        setR(f.f, 48, 0, 61, 43); f.p = f.r;
        QR reach = f.r; reach.l -= 34;
        if (sect(reach, w.sam)) f.st = 2;
        break;
    }
    case 2: FR(f, 3, 0, 0, 47, 43, -34, 0, 0, 0); break;
    case 45: FR(f, 1, 48, 0, 61, 43, 34, 0, 0, 0); break;
    case 500: FR(f, 501, 62, 0, 75, 48, 0, -5, 0, 0); sound(w, 402); break;
    case 502: FR(f, 503, 76, 0, 89, 53, 0, -5, 0, 0); break;
    case 504: FR(f, 505, 62, 0, 75, 48, 0, 5, 0, 0); break;
    case 506: FR(f, 507, 48, 0, 61, 43, 0, 5, 0, 0); break;
    case 508:
        score(w, 50);
        if (--f.w6 == 0) { f.st = 509; sound(w, 419); } else f.st = 1;
        f.wA = 1; break;
    case 509:
        FR(f, 509, 48, f.wA, 61, 43, 0, 1, 0, 0);
        if (++f.wA == 45) killForGood(f);
        break;
    default: f.st++; break;
    }
}

// ---------- 15: hopper (CODE 6 $331A) ----------
static void hopper(Foe& f, FoeWorld& w) {
    QR body = mkRect(f.r.l + 2, f.r.t + 2, f.r.r - 2, f.r.b);
    if (sect(samN(w), body) && samOK(w) && f.q.l == 5) hurt(w, f.w32);
    switch (f.st) {
    case 1: FR(f, 2, 282, 0, 299, 32); f.q.l = 1; f.w32 = f.w6; break;
    case 2: case 4: case 6: case 8: case 10: case 12: case 14:
    case 52: case 54: case 58: case 60: case 62: case 64: f.st++; break;
    case 3: FR(f, 4, 300, 0, 317, 34, 0, -2, 0, 0); break;
    case 5: FR(f, 56, 318, 0, 335, 36, 0, -2, 0, 0); break;
    case 53: FR(f, 54, 126, 0, 143, 34, 0, -2, 0, 0); break;
    case 55: FR(f, 56, 108, 0, 125, 36, 0, -2, 0, 0); break;
    case 56: f.st = 7; break;
    case 7:
        if (w.samGround && w.samFloor == f.plat.floor && f.plat.floor >= 0 && !w.samRotor) {
            f.w2E = 0; f.q.l = 5; f.st = 20; sound(w, 433);
            if (f.face != 1) f.st = 70;
            f.q.t = 0;
            f.q.r = (short)(std::abs(5 * f.wA) * 2);       // time in the air: 1 / 0.2 * |jump| * 2
            if (f.q.r) f.w6 = (short)((w.sam.l - f.r.l) / f.q.r);
            f.q.b = 1;
            if (f.q.r) f.q.b = (short)((w.sam.l - f.r.l) % f.q.r);
        } else if (f.face) FR(f, 8, 300, 0, 317, 34, 0, 2, 0, 0);
        else FR(f, 58, 126, 0, 143, 34, 0, 2, 0, 0);
        break;
    case 9: FR(f, 10, 282, 0, 299, 32, 0, 2, 0, 0); break;
    case 11: FR(f, 12, 264, 0, 281, 30, 0, 2, 0, 0); break;
    case 13: FR(f, 2, 282, 0, 299, 32, 0, -2, 0, 0); break;
    case 59: FR(f, 60, 144, 0, 161, 32, 0, 2, 0, 0); break;
    case 61: FR(f, 62, 162, 0, 179, 30, 0, 2, 0, 0); break;
    case 63: FR(f, 52, 144, 0, 161, 32, 0, -2, 0, 0); break;
    case 70: if (std::abs(f.r.t - f.p.t) - 5 < 0 && f.w6 < 0) FR(f, 71, 90, 0, 107, 36); break;
    case 71: FR(f, 72, 72, 0, 89, 36); break;
    case 72: FR(f, 73, 54, 0, 71, 36); break;
    case 73: FR(f, 74, 36, 0, 53, 36); break;
    case 74: FR(f, 75, 18, 0, 35, 34, 0, 2, 0, 0); break;
    case 75: FR(f, 200, 234, 0, 251, 32, 0, 2, 0, 0); w.random(12); break;   // (CODE 6 $3256: its eyes flicker, at random)
    case 20: if (std::abs(f.r.t - f.p.t) - 5 < 0 && f.w6 > 0) FR(f, 21, 180, 0, 197, 36); break;
    case 21: FR(f, 22, 198, 0, 215, 36); break;
    case 22: FR(f, 23, 216, 0, 233, 36); break;
    case 23: FR(f, 24, 36, 0, 53, 36); break;
    case 24: FR(f, 25, 18, 0, 35, 34, 0, 2, 0, 0); break;
    case 25: FR(f, 100, 234, 0, 251, 32, 0, 2, 0, 0); w.random(12); break;
    case 100: if (std::abs(f.wA) * 6 < f.w2E) f.st = 26; break;
    case 200: if (std::abs(f.wA) * 6 < f.w2E) f.st = 76; break;
    case 26: FR(f, 27, 18, 0, 35, 34, 0, -2, 0, 0); break;
    case 27: FR(f, 28, 36, 0, 53, 36, 0, -2, 0, 0); break;
    case 28: FR(f, 29, 54, 0, 71, 36); break;
    case 29: FR(f, 30, 72, 0, 89, 36); break;
    case 30: FR(f, 31, 90, 0, 107, 36); break;
    case 31: FR(f, 32, 108, 0, 125, 36); f.face = 0; break;
    case 76: FR(f, 77, 18, 0, 35, 34, 0, -2, 0, 0); break;
    case 77: FR(f, 78, 36, 0, 53, 36, 0, -2, 0, 0); break;
    case 78: FR(f, 79, 216, 0, 233, 36); break;
    case 79: FR(f, 80, 198, 0, 215, 36); break;
    case 80: FR(f, 81, 180, 0, 197, 36); break;
    case 81: FR(f, 82, 318, 0, 335, 36); f.face = 1; break;
    }
    if (f.q.l == 5) {                              // in the air
        int dy = g02(f.w2E) + f.wA;
        addR(f.r, f.w6, dy, f.w6, dy);
        f.w2E++;
        if (f.q.t > 0) f.q.t++;
        const Plat& pl = f.plat;
        bool stop = (f.r.l < pl.l && (f.w6 < 0 || f.q.b < 0)) || (f.r.r > pl.r && (f.w6 > 0 || f.q.b > 0)) || (f.q.t % 2 == 1);
        if (stop) addR(f.r, -f.w6, 0, -f.w6, 0);
        else if (f.q.r + 2 != 0 && f.q.b != 0) {
            int d = (f.q.r + 2) / f.q.b;
            if (d != 0 && f.w2E % d == 0) { int s = f.q.b < 0 ? -1 : 1; addR(f.r, s, 0, s, 0); }
        }
        if (f.q.r + 2 == f.w2E) {                  // lands
            if (f.face) FR(f, 9, 300, 0, 317, 34, 0, 2, 0, 0); else FR(f, 59, 126, 0, 143, 34, 0, 2, 0, 0);
            f.q.l = 1;
            f.r.b = pl.y; f.r.t = f.r.b - 34;
        }
    }
}

// ---------- 16/25: red demon (CODE 6 $2670) ----------
static void demon(Foe& f, FoeWorld& w) {
    QR body = mkRect(f.r.l + 2, f.r.t + 2, f.r.r - 2, f.r.b);
    if (sect(samN(w), body) && f.st == 35 && samOK(w)) kill(w);
    if (f.st == 500) {
        if (f.w32 > 1 && f.w32 < 30) {
            if (w.boss != 5) f.w6--;
            if (f.w6 == 0) { f.st = 100; sound(w, 430); score(w, 2500); }
            else { score(w, 500); f.st = 150; sound(w, 448); }
        } else if (f.w32 == 35 && !w.samLift && w.boss != 5) {
            f.st = 35; f.w30 = -f.w30; f.w2E = -f.w2E; f.q.l = 5;
        } else f.st = f.w32;
    }
    switch (f.st) {
    case 100: FR(f, 101, 372, 0, 399, 45); f.r.r = f.r.l + 27; f.r.b = f.r.t + 45; f.w32 = 0; break;
    case 101: f.w32++; addR(f.r, 0, 6, 0, 6); if (f.r.t > 500) { f.st = 1; killForGood(f); } break;
    case 150: FR(f, 151, 210, 0, 241, 47); f.r.r = f.r.l + 31; break;
    case 151: FR(f, 152, 180, 0, 209, 47, 1, 0, -1, 0); break;
    case 152: FR(f, 153, 150, 0, 179, 47); break;
    case 153: FR(f, 154, 120, 0, 149, 47); break;
    case 154: FR(f, 155, 90, 0, 119, 47); break;
    case 155: FR(f, 156, 60, 0, 89, 47); break;
    case 156: FR(f, 157, 30, 0, 59, 47); break;
    case 157: FR(f, 158, 30, 0, 30, 0, 15, 25, -14, -22); break;
    case 158: f.st = 1; break;
    case 1:
        if (w.random(15) == 5) {
            if (w.samLiftH) {                          // Sammy on a lift going across: it comes from the right, above him
                f.r = mkRect(playR(600), w.sam.t - 80, playR(629), w.sam.t - 33);
                FR(f, 2, 30, 0, 59, 47); f.face = 0; f.w2E = 1;
                break;
            }
            w.boss = 1; sound(w, 444);
            f.r.t = (short)w.random(346); f.r.b = f.r.t + 47;
            if (w.sam.t - 5 < f.r.t && w.sam.b + 7 > f.r.b) addR(f.r, 0, 80, 0, 80);
            if (w.sam.l < 150) f.r.l = (short)(w.random(300) + 300);
            else if (w.sam.r > 490) f.r.l = (short)w.random(300);
            else if (!w.samLeft) f.r.l = (short)(w.random(640 - w.sam.r) + w.sam.r);
            else f.r.l = (short)w.random(w.sam.l);
            f.r.r = f.r.l + 29;
            if (w.sam.l - 5 < f.r.l && w.sam.r + 7 > f.r.r) addR(f.r, 80, 0, 80, 0);
            FR(f, 2, 30, 0, 59, 47); f.face = 0; f.w2E = 1;
        }
        break;
    case 2: FR(f, 3, 60, 0, 89, 47); break;
    case 3: FR(f, 4, 90, 0, 119, 47); break;
    case 4: FR(f, 5, 120, 0, 149, 47); break;
    case 5:
        if (w.random(3) == 1 && f.w2E > 7 && (w.boss < 10 || w.boss == 15)) {
            FR(f, 20, 0, 0, 29, 47);
            if (w.boss != 15) sound(w, 446);
        } else FR(f, 6, 90, 0, 119, 47);
        f.face = 1; f.w2E++;
        break;
    case 6: FR(f, 7, 60, 0, 89, 47); break;
    case 7: FR(f, 2, 30, 0, 59, 47); break;
    case 20: FR(f, 21, 150, 0, 179, 47); break;
    case 21: FR(f, 22, 180, 0, 209, 47); break;
    case 22: FR(f, 23, 210, 0, 241, 47, -1, 0, 1, 0); break;
    case 23: FR(f, 24, 242, 0, 277, 47, -2, 0, 2, 0); break;
    case 24: f.st++; break;
    case 25: case 26: case 27: case 28: case 29: f.st++; break;
    case 30: FR(f, 31, 278, 0, 307, 38, 3, 4, -3, -5); break;
    case 31: FR(f, 32, 308, 0, 333, 29, 2, 4, -2, -5); break;
    case 32: FR(f, 33, 334, 0, 355, 21, 2, 4, -2, -4); break;
    case 33: FR(f, 34, 356, 0, 371, 15, 3, 3, -3, -3); break;
    case 34: f.st = 35; f.w2E = 0; f.w30 = 0; f.q = w.sam; f.wC = 0; break;
    case 35: {                                     // the fireball homes in on where Sammy was
        if (w.samLiftH) { int h = f.q.b - f.q.t; f.q.b = (short)w.samLiftFix; f.q.t = (short)(f.q.b - h); }   // (on his lift's level)
        int sp = f.wA - 2 * f.w6;
        if (f.r.l > f.q.r && f.w2E == 0 && f.wC != 5) f.w2E = (short)-sp;
        if (f.r.r < f.q.l && f.w2E == 0 && f.wC != 5) f.w2E = (short)sp;
        if (f.r.t > f.q.b && f.w30 == 0 && f.wC != 5) f.w30 = (short)-sp;
        if (f.r.b < f.q.t && f.w30 == 0 && f.wC != 5) f.w30 = (short)sp;
        if (f.q.b - 5 > f.r.b && f.q.b - 40 < f.r.t && f.w2E != 0) { f.w30 = 0; f.wC = 5; }
        if (f.q.r + 4 > f.r.r && f.q.l - 4 < f.r.l && f.w30 != 0) { f.w2E = 0; f.wC = 5; }
        int x = f.w2E, y = f.w30;
        if (x < 0 && y == 0) setR(f.f, 0, 48, 15, 63);
        else if (x == 0 && y < 0) setR(f.f, 16, 48, 31, 63);
        else if (x > 0 && y == 0) setR(f.f, 32, 48, 47, 63);
        else if (x == 0 && y > 0) setR(f.f, 48, 48, 63, 63);
        else if (x < 0 && y > 0) setR(f.f, 64, 48, 79, 63);
        else if (x < 0 && y < 0) setR(f.f, 80, 48, 95, 63);
        else if (x > 0 && y < 0) setR(f.f, 96, 48, 111, 63);
        else if (x > 0 && y > 0) setR(f.f, 112, 48, 127, 63);
        addR(f.r, f.w2E, f.w30, f.w2E, f.w30);
        if (f.r.t > 500 || f.r.b < -20 || f.r.l > playR(660) || f.r.r < playL(-20)) f.st = 1;
        break;
    }
    }
    f.w32 = f.st;
}

// ---------- 17: gas thief (CODE 6 $18FA, nest picture helper $1860) ----------
static void nestPic(Foe& f, int next, int l, int t, int r, int b, int dx, int dy) {
    f.xf = mkRect(l, t, r, b);
    f.xr = mkRect(f.q.l + dx, f.q.t + dy + 1, f.q.l + dx + (r - l), f.q.t + 1);
    f.xOn = true; f.wA = (short)next;
}
static void gasThief(Foe& f, FoeWorld& w) {
    QR body = mkRect(f.r.l + 2, f.r.t + 2, f.r.r - 2, f.r.b);
    if (sect(samN(w), body) && samOK(w)) {
        if (f.w6 == -100 && w.gas && *w.gas == 0 && f.q.b != 5) { kill(w); f.w6 = -200; }
        if (w.gas) *w.gas = 0;
        f.q.b = 5;
    }
    if (f.st == 500) { f.st = f.w6; sound(w, 438); f.w6 = -100; score(w, 2000); }
    if (f.q.b == 5 || f.q.b == 10 || f.q.b == 15) {
        switch (f.wA) {
        case 1: nestPic(f, 2, 0, 89, 9, 90, 4, -1); break;
        case 2: nestPic(f, 3, 0, 89, 9, 91, 4, -2); break;
        case 3: nestPic(f, 4, 0, 89, 9, 92, 4, -3); break;
        case 4: nestPic(f, 5, 0, 89, 9, 93, 4, -4); break;
        case 5: nestPic(f, 6, 0, 89, 9, 94, 4, -5); break;
        case 6: nestPic(f, 10, 0, 89, 9, 95, 4, -5); break;
        case 10: nestPic(f, 11, 0, 83, 10, 88, 4, -5); break;
        case 11: nestPic(f, 12, 0, 77, 10, 82, 4, -5); break;
        case 12: nestPic(f, 13, 0, 71, 11, 76, 3, -5); if (f.q.b == 10) f.wA--; break;
        case 13: nestPic(f, 14, 0, 77, 10, 82, 4, -5); break;
        case 14: nestPic(f, 15, 0, 83, 10, 88, 4, -5); break;
        case 15: sound(w, 443); nestPic(f, 10, 0, 89, 9, 95, 4, -6); if (f.q.b == 15) f.wA = 25; break;
        case 25: nestPic(f, 26, 0, 89, 9, 94, 4, -5); break;
        case 26: nestPic(f, 27, 0, 89, 9, 93, 4, -4); break;
        case 27: nestPic(f, 28, 0, 89, 9, 92, 4, -3); break;
        case 28: nestPic(f, 29, 0, 89, 9, 91, 4, -2); break;
        case 29: nestPic(f, 2, 0, 89, 9, 90, 4, 0); if (f.w6 == -200) f.w6 = 0; f.q.b = 1; f.wA = 1; break;
        }
    }
    if (f.w2E == 1 && std::abs(w.sam.l - f.r.l) < 100) { f.r.b++; f.st += 10; f.w2E = 2; }
    if (f.w2E == 2 && std::abs(w.sam.l - f.r.l) > 100) { f.r.b--; f.st -= 10; f.w2E = 1; }
    if (f.w2E == 3 || f.w2E == 4) {                // flying home to the nest
        if (f.face != 1) addR(f.r, 2, 0, 2, 0); else addR(f.r, -2, 0, -2, 0);
        int h = f.f.b - f.f.t;
        if (f.r.l - f.q.l < 9 && f.face) {
            f.st += 30; setR(f.r, f.q.l + 5, f.q.t - 23, f.q.l + 45, f.q.t - 23 + h + 10); f.w2E = 5; f.q.b = 10;
        }
        if (f.face != 1 && f.q.l - f.r.r + 3 < 0) {
            f.st += 30; setR(f.r, f.q.l - 28, f.q.t - 23, f.q.l + 12, f.q.t - 23 + h + 10); f.w2E = 5; f.q.b = 10;
        }
    }
    if (f.w2E > 4 && ++f.w2E == 50) {             // leaves the nest
        f.w2E = 1; f.r.b -= 10;
        if (f.face) f.r.l = f.r.r - 34; else f.r.r = f.r.l + 34;
        f.st -= 30; f.wA = 11; f.q.b = 15;
    }
    switch (f.st) {
    case 1: {
        f.w6 = 0;
        QR wl; if (w.wallsNo && f.wC >= 1 && f.wC <= (int)w.wallsNo->size()) wl = (*w.wallsNo)[f.wC - 1];
        setR(f.q, wl.l - 4, wl.t - 7, wl.l + 12, wl.t);                               // its nest, on top of its wall (wC)
        stamp(f, mkRect(0, 63, 16, 70), mkRect(f.q.l, f.q.t, f.q.l + 16, f.q.t + 7));   // the nest
        f.wA = 1; f.q.b = 0; f.q.r = 0; f.st = 2; f.face = 1; f.w2E = 0;               // (Sammy reuses the nest box's bottom as a flag)
        break; }
    case 2:
        if (!samOK(w)) break;
        if ((w.gas && *w.gas > 0) || f.w6 == -100 || f.w6 == -200) {
            if (f.face) setR(f.r, playR(650), w.sam.t + 15, playR(684), w.sam.t + 29); else setR(f.r, playL(-50), w.sam.t + 15, playL(-16), w.sam.t + 29);
            setR(f.f, 0, 0, 34, 14);
            f.st = 5; f.w2E = 1;
        }
        {
            bool hitNow = f.q.b == 5; bool rnd = w.random(800) == 5;   // (both always worked out, as in Sammy)
            if (hitNow || rnd) {
                f.w2E = 3;
                if (f.q.b != 5) f.wA = 1;
                f.q.b = 5;
                if (f.face) setR(f.r, playR(650), f.q.t - 25, playR(684), f.q.t - 11); else setR(f.r, playL(-50), f.q.t - 25, playL(-16), f.q.t - 11);
                setR(f.f, 0, 0, 34, 14);
                f.st = 5;
            }
        }
        break;
    case 5: FR(f, 6, 0, 15, 34, 26, 0, 3, 0, 0); break;
    case 6: FR(f, 7, 0, 27, 34, 38); break;
    case 7: FR(f, 8, 0, 39, 34, 50); break;
    case 8: FR(f, 9, 0, 51, 34, 62); break;
    case 9: FR(f, 10, 0, 39, 34, 50); break;
    case 10: FR(f, 11, 0, 27, 34, 38); break;
    case 11: FR(f, 12, 0, 15, 34, 26); break;
    case 12: FR(f, 5, 0, 0, 34, 14, 0, -3, 0, 0); break;
    case 15: FR(f, 16, 35, 16, 69, 28, 0, 3, 0, 0); break;
    case 16: FR(f, 17, 35, 29, 69, 41); break;
    case 17: FR(f, 18, 35, 42, 69, 54); break;
    case 18: FR(f, 19, 35, 55, 69, 67); break;
    case 19: FR(f, 20, 35, 42, 69, 54); break;
    case 20: FR(f, 21, 35, 29, 69, 41); break;
    case 21: FR(f, 22, 35, 16, 69, 28); break;
    case 22: FR(f, 15, 35, 0, 69, 15, 0, -3, 0, 0); break;
    case 35: FR(f, 36, 70, 25, 110, 46, 0, 3, 0, 0); break;
    case 36: FR(f, 37, 70, 47, 110, 68); break;
    case 37: FR(f, 38, 70, 69, 110, 90); break;
    case 38: FR(f, 39, 70, 91, 110, 112); break;
    case 39: FR(f, 40, 70, 69, 110, 90); break;
    case 40: FR(f, 41, 70, 47, 110, 68); break;
    case 41: FR(f, 42, 70, 25, 110, 46); break;
    case 42: FR(f, 35, 70, 0, 110, 24, 0, -3, 0, 0); break;
    }
    if (f.st >= 35 && f.w6 == -200) addR(f.f, 41, 0, 41, 0);
    if (f.w2E == 1 || f.w2E == 2) {                // flying at Sammy, following his height
        f.w32 = w.sam.b - 10;
        if (f.w32 > f.w30) addR(f.r, 0, 2, 0, 2);
        else if (f.w32 < f.w30) { if (w.samRotor) addR(f.r, 0, -1, 0, -1); else addR(f.r, 0, -2, 0, -2); }   // (slower up while his rotor is out)
        f.w30 = f.w32;
        if (f.face != 1) addR(f.r, 5, 0, 5, 0); else addR(f.r, -5, 0, -5, 0);
        if (f.r.r + 5 < playL(-10) && f.face) { f.face = 0; f.st = 2; f.w2E = 0; }
        else if (f.face != 1 && f.r.l > playR(655)) { f.face = 1; f.st = 2; f.w2E = 0; }
    }
    if (f.face != 1 && f.w2E != 0) addR(f.f, 152, 0, 152, 0);
    if (f.w6 != -100 && f.w6 != -200) f.w6 = f.st;
}

// ---------- 18: snake (CODE 6 $103C) ----------
static void snake(Foe& f, FoeWorld& w) {
    QR s = samN(w); s.t -= 17;
    if (sect(s, f.r) && samOK(w) && w.health && *w.health > 0 && w.samTrack) {   // knocks him off his bar
        w.knock = true; w.samTrack = false;
        if (w.knockFn) w.knockFn(w.knockArg, w);
    }
    if (f.st == 500) { f.st = f.w6; f.q.b = 5; score(w, 50); }
    const Plat& pl = f.plat;
    switch (f.st) {
    case 1:
        f.q.b = 1;
        if (f.face) setR(f.f, 0, 56, 21, 62); else setR(f.f, 0, 0, 21, 6);
        setR(f.r, f.r.l, pl.y - 5, f.r.l + 21, pl.y + 1); f.p = f.r;
        f.st = f.face ? 10 : 60; break;
    case 10: {
        bool endNear = f.r.l - 10 < pl.l; bool rnd = w.random(15) == 5;   // (every part always worked out, as in Sammy)
        if (endNear || rnd || f.q.b == 5) { FR(f, 21, 0, 49, 19, 55, 2, 0, 0, 0); f.q.b = 1; sound(w, 453); }
        else FR(f, 11, 22, 28, 42, 34, 0, 0, -1, 0);
        break;
    }
    case 11: FR(f, 12, 22, 35, 40, 41, 0, 0, -2, 0); break;
    case 12: FR(f, 13, 22, 42, 38, 48, 0, 0, -2, 0); break;
    case 13: FR(f, 14, 22, 49, 36, 55, 0, 0, -2, 0); break;
    case 14: FR(f, 15, 22, 49, 36, 55); break;
    case 15: FR(f, 16, 22, 42, 38, 48, -2, 0, 0, 0); break;
    case 16: FR(f, 17, 22, 35, 40, 41, -2, 0, 0, 0); break;
    case 17: FR(f, 18, 22, 28, 42, 34, -2, 0, 0, 0); break;
    case 18: FR(f, 10, 0, 56, 21, 62, -1, 0, 0, 0); break;
    case 21: FR(f, 22, 0, 42, 19, 48); break;
    case 22: FR(f, 23, 0, 35, 19, 41); break;
    case 23: FR(f, 24, 0, 28, 19, 34); break;
    case 24: FR(f, 25, 0, 21, 19, 27); break;
    case 25: FR(f, 26, 0, 14, 19, 20); break;
    case 26: FR(f, 27, 0, 7, 19, 13); break;
    case 27: FR(f, 60, 0, 0, 21, 6, 0, 0, 2, 0); f.face = 0; break;
    case 60: {
        bool endNear = f.r.r + 10 > pl.r; bool rnd = w.random(15) == 5;
        if (endNear || rnd || f.q.b == 5) { FR(f, 71, 0, 7, 19, 13, 0, 0, -2, 0); f.q.b = 1; sound(w, 453); }
        else FR(f, 61, 22, 0, 42, 6, 1, 0, 0, 0);
        break;
    }
    case 61: FR(f, 62, 22, 7, 40, 13, 2, 0, 0, 0); break;
    case 62: FR(f, 63, 22, 14, 38, 20, 2, 0, 0, 0); break;
    case 63: FR(f, 64, 22, 21, 36, 27, 2, 0, 0, 0); break;
    case 64: FR(f, 65, 22, 21, 36, 27); break;
    case 65: FR(f, 66, 22, 14, 38, 20, 0, 0, 2, 0); break;
    case 66: FR(f, 67, 22, 7, 40, 13, 0, 0, 2, 0); break;
    case 67: FR(f, 68, 22, 0, 42, 6, 0, 0, 2, 0); break;
    case 68: FR(f, 60, 0, 0, 21, 6, 0, 0, 1, 0); break;
    case 71: FR(f, 72, 0, 14, 19, 20); break;
    case 72: FR(f, 73, 0, 21, 19, 27); break;
    case 73: FR(f, 74, 0, 28, 19, 34); break;
    case 74: FR(f, 75, 0, 35, 19, 41); break;
    case 75: FR(f, 76, 0, 42, 19, 48); break;
    case 76: FR(f, 77, 0, 49, 19, 55); break;
    case 77: FR(f, 10, 0, 56, 21, 62, -2, 0, 0, 0); f.face = 1; break;
    }
    if (f.wA != 1) addR(f.f, 0, 63, 0, 63);
    f.w6 = f.st;
}

// ---------- 19: knight (CODE 6 $0066, axe helper $0004) ----------
static void axe(Foe& f, int next, int l, int t, int r, int b, int dl, int dt, int dr, int db) {
    f.xf = mkRect(l, t, r, b); addR(f.q, dl, dt, dr, db); f.w2E = (short)next;
}
static void knight(Foe& f, FoeWorld& w) {
    if (f.w2E != 0) {                              // the axe in flight
        switch (f.w2E) {
        case 10: setR(f.q, f.r.l, f.r.t + 10, f.r.l + 16, f.r.t + 19); axe(f, 11, 203, 43, 219, 52, 0, 0, 0, 0); break;
        case 11: case 12: case 13: axe(f, f.w2E + 1, 203, 43, 219, 52, -5, -2, -5, -2); break;
        case 14: axe(f, 15, 202, 53, 219, 61, -6, -1, -5, -2); break;
        case 15: case 16: case 17: axe(f, f.w2E + 1, 202, 53, 219, 61, -5, -1, -5, -1); break;
        case 18: axe(f, 19, 201, 62, 219, 67, -6, 3, -5, 0); break;
        case 19: case 20: case 21: axe(f, f.w2E + 1, 201, 62, 219, 67, -5, 0, -5, 0); break;
        case 22: axe(f, 23, 201, 39, 219, 42, -5, 2, -5, 0); break;
        case 23:
            axe(f, f.w2E, 201, 39, 219, 42, -5, 0, -5, 0);
            if (f.w6 > 0) { addR(f.q, 3, 0, 3, 0); f.w30 = 5; f.w2E = 27; }
            else { int dy = std::abs(f.q.t - f.w32); if (dy && std::abs(f.q.r - f.w30) / dy - 5 <= 0) f.w2E = 24; }
            if (f.q.r < playL(-10)) { f.w2E = 0; f.wA = 0; }
            break;
        case 24:
            axe(f, f.w2E, 201, 39, 219, 42, -5, 1, -5, 1);
            if (f.w6 > 0) addR(f.q, 3, 0, 3, 0);
            if (f.q.r < playL(-10)) { f.w2E = 0; f.wA = 0; }
            break;
        case 27: { f.w30++; int dy = g02(f.w30); axe(f, f.w2E, 201, 39, 219, 42, -2, dy, -2, dy); if (f.q.t > 500) { f.w2E = 0; f.wA = 0; } break; }
        case 30: setR(f.q, f.r.r - 16, f.r.t + 10, f.r.r, f.r.t + 19); axe(f, 31, 182, 43, 198, 52, 0, 0, 0, 0); break;
        case 31: case 32: case 33: axe(f, f.w2E + 1, 182, 43, 198, 52, 5, -2, 5, -2); break;
        case 34: axe(f, 35, 182, 53, 199, 61, 5, -1, 6, -2); break;
        case 35: case 36: case 37: axe(f, f.w2E + 1, 182, 53, 199, 61, 5, -1, 5, -1); break;
        case 38: axe(f, 39, 182, 62, 200, 67, 5, 3, 6, 0); break;
        case 39: case 40: case 41: axe(f, f.w2E + 1, 182, 62, 200, 67, 5, 0, 5, 0); break;
        case 42: axe(f, 43, 182, 39, 200, 42, 5, 2, 5, 0); break;
        case 43:
            axe(f, f.w2E, 182, 39, 200, 42, 5, 0, 5, 0);
            if (f.w6 > 0) { addR(f.q, -3, 0, -3, 0); f.w30 = 5; f.w2E = 47; }
            else { int dy = std::abs(f.q.t - f.w32); if (dy && std::abs(f.q.r - f.w30) / dy - 5 <= 0) f.w2E = 44; }
            if (f.q.l > playR(650)) { f.w2E = 0; f.wA = 0; }
            break;
        case 44:
            axe(f, f.w2E, 182, 39, 200, 42, 5, 1, 5, 1);
            if (f.q.l > playR(650)) { f.w2E = 0; f.wA = 0; }
            break;
        case 47: { f.w30++; int dy = g02(f.w30); axe(f, f.w2E, 182, 39, 200, 42, 2, dy, 2, dy); if (f.q.t > 500) { f.w2E = 0; f.wA = 0; } break; }
        }
        f.xOn = f.w2E != 0; f.xr = f.q;
        if (sect(samN(w), f.q) && samOK(w) && w.health && *w.health > 0) kill(w);
        if (f.w2E == 0) { if (f.w6 > 0) f.w6--; if (f.w6 > 2) f.w6 = 2; }
    }
    const Plat& pl = f.plat;
    switch (f.st) {
    case 1: {
        if (f.f.l == 91) f.r.l += 2; else if (f.f.l == 114) f.r.r -= 2; else if (f.f.l == 145) f.r.r += 2; else if (f.f.l == 21) f.r.l -= 2;
        f.wA++;
        bool want = f.wA >= 20 && f.w2E == 0 && std::abs(w.sam.t - f.r.t) < 80;
        bool rnd = w.random(8) == 5;                               // (always drawn, as in Sammy)
        if (want && rnd) {
            if (f.b2) FR(f, 70, 164, 0, 184, 38); else FR(f, 80, 0, 0, 20, 38);
            sound(w, 429); break;
        }
        if (f.face && f.b2) FR(f, 10, 164, 0, 184, 38);
        else if (f.b2 != 1 && f.face) FR(f, 15, 0, 0, 20, 38);
        else if (f.face != 1 && f.b2 != 1) FR(f, 20, 0, 0, 20, 38);
        else if (f.face != 1 && f.b2) FR(f, 25, 164, 0, 184, 38);
        if (f.b2 != 1 && w.sam.r < f.r.l) { f.st = 30; f.b2 = 1; sound(w, 451); }
        else if (w.sam.l > f.r.r && f.b2) { f.st = 40; f.b2 = 0; sound(w, 451); }
        else if (f.r.l - 10 < pl.l && f.face) { f.st = 20; f.face = 0; if (f.b2) f.st = 25; }
        else if (f.face != 1 && f.r.r + 10 > pl.r) { f.st = 10; f.face = 1; if (f.b2 != 1) f.st = 15; }
        break;
    }
    case 70: FR(f, 71, 185, 0, 230, 38, -25, 0, 0, 0); f.w2E = 10; f.w32 = w.sam.t + 10; f.w30 = w.sam.l + 6; break;
    case 80: FR(f, 81, 0, 39, 45, 77, 0, 0, 25, 0); f.w2E = 30; f.w32 = w.sam.t + 10; f.w30 = w.sam.l + 6; break;
    case 71: case 72: case 73: case 74: case 81: case 82: case 83: case 84: f.st++; break;
    case 75: FR(f, 1, 164, 0, 184, 38, 25, 0, 0, 0); break;
    case 85: FR(f, 1, 0, 0, 20, 38, 0, 0, -25, 0); break;
    case 30: FR(f, 31, 21, 0, 39, 38, 2, 0, 0, 0); break;
    case 31: FR(f, 32, 40, 0, 57, 38, 2, 0, 1, 0); break;
    case 32: FR(f, 33, 58, 0, 75, 38, 1, 0, 1, 0); break;
    case 33: FR(f, 34, 76, 0, 93, 38, 2, 0, 2, 0); break;
    case 34: FR(f, 35, 94, 0, 109, 38, 3, 0, 1, 0); break;
    case 35: FR(f, 36, 110, 0, 126, 38, 2, 0, 3, 0); break;
    case 36: FR(f, 37, 127, 0, 144, 38, 2, 0, 3, 0); break;
    case 37: FR(f, 1, 145, 0, 163, 38, 0, 0, 1, 0); break;
    case 40: FR(f, 41, 145, 0, 163, 38, 2, 0, 0, 0); break;
    case 41: FR(f, 42, 127, 0, 144, 38, 2, 0, 1, 0); break;
    case 42: FR(f, 43, 110, 0, 126, 38, 1, 0, 0, 0); break;
    case 43: FR(f, 44, 94, 0, 109, 38, 1, 0, 0, 0); break;
    case 44: FR(f, 45, 76, 0, 93, 38, 1, 0, 3, 0); break;
    case 45: FR(f, 46, 58, 0, 75, 38); break;
    case 46: FR(f, 47, 40, 0, 57, 38); break;
    case 47: FR(f, 1, 21, 0, 39, 38, 0, 0, 1, 0); break;
    case 10: FR(f, 11, 161, 39, 181, 77, -1, 0, -1, 0); break;
    case 11: FR(f, 12, 137, 39, 160, 77, -4, 0, -1, 0); break;
    case 12: FR(f, 1, 114, 39, 136, 77, -1, 0, -2, 0); break;
    case 15: FR(f, 16, 91, 39, 113, 77, -3, 0, -1, 0); break;
    case 16: FR(f, 17, 67, 39, 90, 77, -2, 0, -1, 0); break;
    case 17: FR(f, 1, 46, 39, 66, 77, -1, 0, -4, 0); break;
    case 20: FR(f, 21, 46, 39, 66, 77, 1, 0, 1, 0); break;
    case 21: FR(f, 22, 67, 39, 90, 77, 1, 0, 4, 0); break;
    case 22: FR(f, 1, 91, 39, 113, 77, 2, 0, 1, 0); break;
    case 25: FR(f, 26, 114, 39, 136, 77, 1, 0, 3, 0); break;
    case 26: FR(f, 27, 137, 39, 160, 77, 1, 0, 2, 0); break;
    case 27: FR(f, 1, 161, 39, 181, 77, 4, 0, 1, 0); break;
    }
}

// ---------- 20: gun turret (CODE 7 $149E) ----------
static void turret(Foe& f, FoeWorld& w) {
    if (f.st == 1) {                                     // hung on the side of its wall (wC), at the height wA
        FR(f, 5, 0, 63, 20, 72);
        int wx = 0; if (w.wallsNo && f.wC >= 1 && f.wC <= (int)w.wallsNo->size()) wx = (*w.wallsNo)[f.wC - 1].l;
        if (f.face) setR(f.r, wx - 20, f.wA, wx, f.wA + 9); else setR(f.r, wx + 8, f.wA, wx + 28, f.wA + 9);
        f.wC = 0;
    }
    if (f.st == 500 || (f.w2E > 0 && f.w2E != 100 && f.w2E != 200)) {   // hit: show the damage for a moment
        switch (f.f.t) {
        case 0: f.st = 2; break; case 24: f.st = 3; break; case 46: f.st = 4; break; case 58: f.st = 8; break;
        case 63: f.st = 5; break; case 73: f.st = 6; break; case 90: f.st = 7; break; case 112: f.st = 8; break;
        }
        QR dmg;
        if (f.w6 > 4) dmg = mkRect(21, 58, 31, 77); else if (f.w6 > 3) dmg = mkRect(21, 78, 31, 97);
        else if (f.w6 > 2) dmg = mkRect(21, 98, 31, 117); else if (f.w6 > 1) dmg = mkRect(21, 118, 31, 137);
        else if (f.w6 > 0) dmg = QR(); else dmg = mkRect(21, 58, 31, 77);
        int d7 = 0, d5 = 0;
        switch (f.st) { case 2: d7 = 14; break; case 3: d7 = 12; break; case 4: d7 = 7; break; case 6: d5 = 7; break; case 7: d5 = 12; break; case 8: d5 = 14; break; }
        QR base = mkRect(21, 58, 31, 77);
        if (f.face) { addR(dmg, 46, 0, 46, 0); addR(base, 46, 0, 46, 0); }
        QR at = f.face ? mkRect(f.r.r - 10, f.r.t + d7 - 5, f.r.r, f.r.b - d5 + 5) : mkRect(f.r.l, f.r.t + d7 - 5, f.r.l + 10, f.r.b - d5 + 5);
        if (dmg.t == 0) at = mkRect(f.r.r, f.r.t, f.r.r, f.r.t);
        if (f.w2E == 12) { f.yOn = false; } else { f.yOn = true; f.yf = dmg; f.yr = at; }
        if (f.w2E == 0) { score(w, 150); f.w2E = 10; f.w6--; sound(w, 445); } else f.w2E++;
        if (f.w2E > 12) { f.w2E = 0; if (f.w6 == 0) { f.w2E = 100; sound(w, 448); } }
    }
    if (f.w2E == 100 || (f.st != 1 && f.w2E != 200)) {   // aim at Sammy, one step at a time
        int d7;
        switch (f.st) { case 2: d7 = f.r.t + 14; break; case 3: d7 = f.r.t + 12; break; case 4: d7 = f.r.t + 7; break; default: d7 = f.r.t; }
        d7 -= w.sam.t + 15;
        int d5 = f.face == 1 ? f.r.r - w.sam.r : f.r.l - w.sam.l;   // (CODE 7 $18B2)
        int want = f.st;
        if (d7 == 0) d7 = 1;
        if (d5 == 0) d5 = 1;
        if (std::abs(d7 / d5) - 2 >= 0) want = d7 > 0 ? 2 : 8;
        else if (std::abs(d5 / d7) - 4 >= 0) want = 5;
        else if (std::abs(d5 / d7) - 2 >= 0) want = d7 > 0 ? 4 : 6;
        else if (std::abs(d7 / d5) - 1 >= 0 || std::abs(d5 / d7) - 1 >= 0) want = d7 > 0 ? 3 : 7;
        if (f.w2E == 100) want = 8;
        QR before = f.r;
        if (want > f.st) {
            switch (f.st) {
            case 2: FR(f, 3, 0, 24, 18, 45, 0, 2, 5, 0); break;
            case 3: FR(f, 4, 0, 46, 20, 62, 0, 5, 2, 0); break;
            case 4: FR(f, 5, 0, 63, 20, 72, 0, 7, 0, 0); break;
            case 5: FR(f, 6, 0, 73, 20, 89, 0, 0, 0, 7); break;
            case 6: FR(f, 7, 0, 90, 18, 111, 0, 0, -2, 5); break;
            case 7: FR(f, 8, 0, 112, 13, 135, 0, 0, -5, 2); break;
            }
        } else if (want < f.st) {
            switch (f.st) {
            case 3: FR(f, 2, 0, 0, 13, 23, 0, -2, -5, 0); break;
            case 4: FR(f, 3, 0, 24, 18, 45, 0, -5, -2, 0); break;
            case 5: FR(f, 4, 0, 46, 20, 62, 0, -7, 0, 0); break;
            case 6: FR(f, 5, 0, 63, 20, 72, 0, 0, 0, -7); break;
            case 7: FR(f, 6, 0, 73, 20, 89, 0, 0, 2, -5); break;
            case 8: FR(f, 7, 0, 90, 18, 111, 0, 0, 5, -2); break;
            }
        }
        if (f.face) { int d = f.r.r - before.r; f.r.r -= d; f.r.l -= d; }   // turned left: keep the right edge
    }
    bool facing = (w.sam.l < f.r.l && f.face) || (f.face == 0 && w.sam.l > f.r.l);
    bool fire = f.wC > 15 && (f.w30 != 0 || (facing && f.w2E != 100 && f.w2E != 200));
    if (fire) {
        if (f.w30 == 0) {                          // a new shot leaves the barrel
            f.w30 = f.st; sound(w, 441);
            QR& q = f.q; QR& r = f.r;
            switch (f.w30) {
            case 2: setR(q, r.r - 3, r.t - 15, r.r + 2, r.t); break;
            case 3: setR(q, r.r, r.t - 13, r.r + 13, r.t); break;
            case 4: setR(q, r.r, r.t - 5, r.r + 15, r.t); break;
            case 5: setR(q, r.r, r.t + 3, r.r + 16, r.t + 4); break;
            case 6: setR(q, r.r, r.b - 3, r.r + 15, r.b + 2); break;
            case 7: setR(q, r.r, r.b, r.r + 13, r.b + 13); break;
            case 8: setR(q, r.r - 3, r.b, r.r + 2, r.b + 15); break;
            }
            f.w32 = 5;
            if (f.face) { int wd = q.r - q.l; q.l = r.l - wd; q.r = q.l + wd; }
        }
        QR shotF;
        switch (f.w30) {
        case 2: shotF = mkRect(21, 14, 26, 29); break; case 3: shotF = mkRect(21, 44, 34, 57); break;
        case 4: shotF = mkRect(21, 0, 36, 5); break; case 5: shotF = mkRect(21, 6, 37, 7); break;
        case 6: shotF = mkRect(21, 8, 36, 13); break; case 7: shotF = mkRect(21, 30, 34, 43); break;
        case 8: shotF = mkRect(27, 14, 32, 29); break;
        }
        if (f.face) addR(shotF, 46, 0, 46, 0);
        static const short vel[9][2] = {{0, 0}, {0, 0}, {3, -7}, {5, -5}, {7, -3}, {8, 0}, {7, 3}, {5, 5}, {3, 7}};
        int vx = f.w30 >= 2 && f.w30 <= 8 ? vel[f.w30][0] : 0, vy = f.w30 >= 2 && f.w30 <= 8 ? vel[f.w30][1] : 0;
        QR old = f.q;
        if (f.face == 1) addR(f.q, -vx, vy, -vx, vy); else addR(f.q, vx, vy, vx, vy);
        if (f.w2E == 200) f.q = old;
        f.xOn = f.w2E != 200; f.xf = shotF; f.xr = f.q;
        f.w32++;
        if (f.q.b < 0 || f.q.r < playL(-10) || f.q.t > 500 || f.q.l > playR(650)) { f.w32 = 0; f.w30 = 0; f.wC = 0; f.xOn = false; }
        if (sect(samN(w), f.q) && samOK(w)) kill(w);
    }
    if (f.w2E == 100 && f.st == 8) f.w2E = 200;
    else if (f.w2E == 200) {                       // destroyed: the wreck stays in the background
        QR wreck = mkRect(32, 58, 45, 81);
        if (f.face) addR(wreck, 46, 0, 46, 0);
        stamp(f, wreck, mkRect(f.r.l, f.r.t, f.r.l + 13, f.r.t + 23));
        f.xOn = false; f.yOn = false; f.on = false; f.gone = true;
        return;
    }
    f.wC++;
    if (f.f.r < 46 && f.face) addR(f.f, 46, 0, 46, 0);
}

// ---------- 21: icicle (CODE 7 $116E) ----------
static void icicle(Foe& f, FoeWorld& w) {
    if (f.st >= 500) { f.r.l = f.wC; f.r.r = f.r.l + 9; f.w30 = 6; f.st = 30; }
    if (f.st == 10 && ++f.w2E == f.wA) {
        f.w2E = 0; f.w30 = 1; addR(f.r, 0, 1, 0, 1);
        if (f.r.t >= 0) f.st = 20;
    }
    if (f.st == 20 && ++f.w2E == f.wA) {
        f.w2E = 0;
        addR(f.r, f.w30, 0, f.w30, 0);
        switch (f.w30) { case 1: f.w30 = -2; break; case 2: f.w30 = -1; break; case -2: f.w30 = 2; break; case -1: f.w30 = 1; break; }
        if (w.random(7) == 2) { sound(w, 457); f.r.l = f.wC; f.r.r = f.r.l + 9; f.w30 = 6; f.st = 30; }
    }
    if (f.st >= 30) {
        if (sect(w.sam, f.r) && samOK(w) && f.q.l == 5) { hurt(w, f.w32 * 30); f.q.l = 1; }
        if (f.r.t <= 540) { int dy = g02(f.w30); addR(f.r, 0, dy, 0, dy); }
        f.w30++;
        if (f.r.t > 540 && ++f.st == f.wA * 14 + 30) f.st = 1;
    }
    if (f.st == 1) {
        f.q.l = 5;
        f.w32 = (short)w.random(3);
        f.wC = f.r.l;
        setR(f.r, f.r.l, -14, f.r.l + 9, 0);
        switch (f.w32) {
        case 1: FR(f, 10, 0, 0, 9, 14); break;
        case 2: FR(f, 10, 0, 15, 9, 34, 0, -5, 0, 0); break;
        case 3: FR(f, 10, 0, 35, 9, 59, 0, -10, 0, 0); break;
        }
        f.w2E = 0;
        if (f.face != 1) addR(f.f, 10, 0, 10, 0);
    }
}

// ---------- 22: dog (CODE 7 $0B3A) ----------
static void dog(Foe& f, FoeWorld& w) {
    QR body = f.r; body.t += 4;
    if (sect(w.sam, body) && samOK(w) && f.st == 50) hurt(w, 10);
    if (f.st == 500) { sound(w, 456); f.st = f.w6; score(w, -500); }
    switch (f.st) {
    case 20: FR(f, 21, 0, 128, 25, 143, 2, 0, 0, 0); break;
    case 21: f.face = 0; f.b2 = 1; FR(f, 22, 0, 238, 22, 253, 3, 0, 0, 0); break;
    case 22: FR(f, 23, 0, 222, 17, 237, 5, 0, 0, 0); break;
    case 23: FR(f, 24, 0, 206, 11, 221, 6, 0, 0, 0); break;
    case 24: FR(f, 25, 0, 190, 17, 205, 0, 0, 6, 0); break;
    case 25: FR(f, 26, 0, 174, 22, 189, 0, 0, 5, 0); break;
    case 26: FR(f, 27, 0, 128, 25, 143, 0, 0, 3, 0); break;
    case 27: FR(f, 11, 0, 0, 27, 15, 0, 0, 2, 0); break;
    case 30: FR(f, 31, 0, 128, 25, 143, 0, 0, -2, 0); break;
    case 31: FR(f, 32, 0, 174, 22, 189, 0, 0, -3, 0); break;
    case 32: FR(f, 33, 0, 190, 17, 205, 0, 0, -5, 0); break;
    case 33: FR(f, 34, 0, 206, 11, 221, 0, 0, -6, 0); break;
    case 34: FR(f, 35, 0, 222, 17, 237, -6, 0, 0, 0); break;
    case 35: FR(f, 36, 0, 238, 22, 253, -5, 0, 0, 0); break;
    case 36: f.face = 1; f.b2 = 1; FR(f, 37, 0, 128, 25, 143, -3, 0, 0, 0); break;
    case 37: FR(f, 11, 0, 0, 27, 15, -2, 0, 0, 0); break;
    }
    const Plat& pl = f.plat;
    if (f.st == 50) {                              // charging
        setR(f.f, 0, 144, 28, 158);
        if (std::abs(f.r.l - w.sam.l) < 70) setR(f.f, 0, 159, 28, 173);
        if (f.face) addR(f.r, -2 * f.wA, 0, -2 * f.wA, 0); else addR(f.r, 2 * f.wA, 0, 2 * f.wA, 0);
        f.r.r = f.r.l + 28; f.r.t = f.r.b - 14;
        if ((w.sam.r - 40 > f.r.l && f.face) || (f.face != 1 && w.sam.l + 40 < f.r.r)) { f.r.r = f.r.l + 27; f.r.t = f.r.b - 15; f.st = 10; }
        if (f.r.l - 20 < pl.l && f.face) { f.st = 10; f.r.r = f.r.l + 27; f.r.t = f.r.b - 15; f.b2 = 0; }
        else if (f.face != 1 && f.r.r + 20 > pl.r) { f.b2 = 0; f.r.r = f.r.l + 27; f.r.t = f.r.b - 15; f.st = 10; }
    }
    if (f.st == 10) {                              // trotting
        addR(f.f, 0, 16, 0, 16);
        if (f.f.t > 112) setR(f.f, 0, 0, 27, 15);
        if (f.face) addR(f.r, -f.wA, 0, -f.wA, 0); else addR(f.r, f.wA, 0, f.wA, 0);
        if (f.r.l - 5 < pl.l && f.face) f.st = 20;
        else if (f.face != 1 && f.r.r + 5 > pl.r) f.st = 30;
        if (w.samFloor == pl.floor && pl.floor >= 0 && w.samGround) {
            if (((w.sam.r < f.r.l && f.face) || (f.face != 1 && w.sam.l > f.r.r)) && f.b2) { f.st = 50; sound(w, 454); }
        }
    }
    if (f.st == 11) f.st = 10;
    if (f.st == 1) FR(f, 10, 0, 0, 27, 15);
    if (f.f.r < 29 && f.face) addR(f.f, 29, 0, 29, 0);
    f.w6 = f.st;
}

// ---------- 23: shadow (CODE 7 $0534) ----------
static void shadow(Foe& f, FoeWorld& w) {
    if (f.st == 15 && sect(samN(w), f.r) && samOK(w)) hurt(w, 2);
    if (f.st == 500) {
        if (f.w2E < 10) { if (--f.w6 > 0) sound(w, 440); else sound(w, 442); score(w, 100); }
        f.st = f.w2E;
        if (f.w6 == 0) {
            score(w, 400); f.st = 20;
            w.drops.push_back(f.wA); w.drops.push_back(f.r.l + 10); w.drops.push_back(f.plat.y);
        }
    }
    const Plat& pl = f.plat;
    switch (f.st) {
    case 1: FR(f, 2, 0, 50, 31, 74); break;
    case 2: FR(f, 3, 0, 75, 31, 99); break;
    case 3: FR(f, 4, 0, 100, 31, 124); break;
    case 4: FR(f, 5, 0, 75, 31, 99); break;
    case 5: FR(f, 6, 0, 50, 31, 74); if (w.random(2) == 1) f.st = 10; break;
    case 6: FR(f, 7, 0, 25, 31, 49); break;
    case 7: FR(f, 8, 0, 0, 31, 24); break;
    case 8: FR(f, 1, 0, 25, 31, 49); break;
    case 10: {
        sound(w, 435);
        int left = std::abs(f.r.l - pl.l), right = std::abs(pl.r - f.r.r);
        f.w30 = (short)left; f.w32 = (short)right;
        f.w32 = f.w32 > f.w30 ? 6 : -6;
        FR(f, 15, 0, 125, 31, 149, f.w32, 0, f.w32, 0);
        break;
    }
    case 15:
        FR(f, 15, 0, 125, 31, 149, f.w32, 0, f.w32, 0);
        f.face = 0;
        if (w.random(27) == 5) f.face = 1;
        if (f.w32 > 0 && f.r.r + 10 > pl.r) f.face = 1;
        else if (f.w32 < 0 && f.r.l - 10 < pl.l) f.face = 1;
        if (f.face) f.st = 1;
        break;
    case 20:
        FR(f, 20, 0, 125, 31, 149, 6, 0, 6, 0);
        if (f.r.l > playR(650)) killedForGood(f);                  // (CODE 7 $0AE0)
        break;
    }
    f.w2E = f.st;
}

// ---------- 24: bomber (CODE 7 $0004) ----------
static void bomber(Foe& f, FoeWorld& w) {
    if (f.w2E > 199 && sect(samN(w), f.q) && samOK(w)) kill(w);
    if (f.st == 500) { f.st = f.w6; sound(w, 449); score(w, 100); }
    if (f.st == 1 && f.w2E == 0 && w.random(25) == 5) {
        setR(f.r, 0, 0, 0, 0);
        if (f.face) FR(f, 2, 0, 0, 40, 8, playR(650), f.wA, playR(690), f.wA + 8); else FR(f, 2, 41, 0, 81, 8, playL(-50), f.wA, playL(-10), f.wA + 8);
        f.wC = 0;
    }
    if (f.st == 2) {
        if (f.face) addR(f.r, -8, 0, -8, 0); else addR(f.r, 8, 0, 8, 0);
        if (++f.wC == 26) { addR(f.f, 0, -9, 0, -9); f.wC = 0; }
        if (f.wC == 6) { addR(f.f, 0, 9, 0, 9); f.wC = 20; }
        if (f.w2E == 0) {
            int d7 = w.sam.r + (f.face ? 50 : -50);
            d7 = std::abs(f.r.l + 20 - d7);
            int d5 = std::abs(f.r.b - w.sam.b);
            if (d7 == 0) d7 = 1;
            if (d5 == 0) d5 = 1;
            if (d5 / d7 - 1 > 0) {                 // nearly above Sammy: drop a bomb
                f.w2E = 8; f.w30 = f.face ? -4 : 4;
                setR(f.q, f.r.l + 15, f.r.t + 5, f.r.l + 21, f.r.t + 8);
                sound(w, 437);
            }
        }
        if ((f.r.r < playL(-5) && f.face) || (f.face != 1 && f.r.l > playR(645))) { f.face = f.face ? 0 : 1; f.st = 1; }
    }
    if (f.w2E > 199) {                             // the explosion
        if (f.w2E == 200) sound(w, 400);
        f.xf = mkRect(82, 0, 124, 27);
        f.w2E++;
        if (f.w32 > f.q.b) f.w32 = 0;                // (Sammy: how far down to repaint behind the explosion)
        if (f.w2E == 206) { setR(f.q, f.q.l, f.q.t, f.q.l, f.q.t); f.xf = QR(); f.w2E = 0; }
        f.xOn = f.w2E != 0; f.xr = f.q;
    } else if (f.w2E > 0) {                        // the bomb falling
        f.w2E++;
        QR before = f.q;
        int dy = g02(f.w2E);
        addR(f.q, f.w30, dy, f.w30, dy);
        f.xOn = true; f.xf = mkRect(0, 18, 6, 21); f.xr = f.q;
        if (f.q.t > 510) { f.w2E = 0; f.xOn = false; }
        if (w.plats) for (const Plat& pl : *w.plats) {
            if (!pl.on) continue;
            if (before.t <= pl.y && f.q.b >= pl.y && f.q.l > pl.l && f.q.r < pl.r) {
                f.w2E = 200; f.w32 = f.q.b;
                setR(f.q, f.q.l - 18, pl.y - 27, f.q.r + 18, pl.y);
                f.xf = mkRect(82, 0, 124, 27); f.xr = f.q;
            }
        }
        if (f.w2E != 200 && w.lifts) for (const QR& d : *w.lifts) {   // a lift stops it too
            if (before.t <= d.t && f.q.b >= d.t && f.q.l > d.l && f.q.r < d.r) {
                f.w2E = 200; f.w32 = f.q.b;
                setR(f.q, f.q.l - 18, d.t - 27, f.q.r + 18, d.t);
                f.xf = mkRect(82, 0, 124, 27); f.xr = f.q;
            }
        }
    }
    f.w6 = f.st;
}

// ---------- 4: electric beam (CODE 3 $33A0) ----------
static QR emitterAt(const Foe& f, const QR& r) {
    if (f.face) return mkRect(r.l, r.t + 2, r.r, r.t + 11);
    if (f.wA != 3) return mkRect(r.l, r.t + 33, r.r, r.t + 42);
    return mkRect(r.l, r.t + 35, r.r, r.t + 44);
}
static void beam(Foe& f, FoeWorld& w) {
    switch (f.st) {
    case 1: {
        f.r.b = f.wA == 3 ? f.r.t + 46 : f.r.t + 44;
        if (f.wA == 2) addR(f.r, 0, 2, 0, 2);
        QR a, b;                                   // the two posts
        if (f.wA == 1) { a = mkRect(13, 0, 24, 44); b = mkRect(47, 0, 58, 44); }
        else if (f.wA == 2) { a = mkRect(24, 2, 35, 46); b = mkRect(36, 2, 47, 46); }
        else { a = mkRect(2, 0, 13, 46); b = mkRect(58, 0, 69, 46); }
        f.stamps.clear();
        stamp(f, b, f.r);
        QR r2 = f.r; addR(r2, f.w6, 0, f.w6, 0);
        stamp(f, a, r2);
        setR(f.q, f.r.l + f.w6 + 2, f.r.t, f.r.l + f.w6 + 4, f.r.b);
        setR(f.r, f.r.l + 7, f.r.t, f.r.l + 9, f.r.b);
        f.st = 2; break;
    }
    case 25: if (w.random(2) == 1) f.st++; else f.st = 1000; break;
    case 50: if (w.random(2) == 1) f.st = 1000; else f.st++; break;
    case 75: f.st = 1000; break;
    case 1000: {
        if (f.wA == 3) f.face = w.random(2) == 1 ? 1 : 0;
        QR e1 = emitterAt(f, f.r);
        f.q.t = e1.t; f.q.b = e1.b;                      // Sammy moves the far post's box to the emitter's height
        if (f.stamps.size() > 2) f.stamps.resize(2);
        stamp(f, mkRect(0, 0, 2, 9), e1); stamp(f, mkRect(0, 10, 2, 19), f.q);
        f.st = 1001;
        if (f.face != 1) f.st += 6;
        break;
    }
    case 1020: {
        sound(w, 406);
        f.st = 1021;
        int y = f.face ? f.r.t + 5 : f.r.t + 39;
        f.beam = true; f.beamR = mkRect(f.r.l + 2, y, f.r.l + f.w6 - 9 + 3, y + 3);
        QR hit = mkRect(f.r.l + 2, y - 1, f.r.l + f.w6 - 9, y + 1);
        if (sect(samInsetN(w), hit) && samOK(w)) kill(w);
        if (w.twins) for (size_t i = 0; i < w.twins->size(); i++) {   // (Quagmire 3) a red twin in the beam is zapped
            const QR& t = (*w.twins)[i];
            if (t.r > t.l && sect(mkRect(t.l + 4, t.t, t.r - 4, t.b), hit) && w.twinZap) (*w.twinZap)[i] = true;
        }
        if (w.foes) for (Foe& b : *w.foes) {      // bats flying through the beam fall
            if (!b.on || b.type != 7 || b.w6 == 500) continue;
            QR u = mkRect(std::min(b.r.l, b.p.l), std::min(b.r.t, b.p.t), std::max(b.r.r, b.p.r), std::max(b.r.b, b.p.b));
            if (sect(hit, u)) b.st = 500;
        }
        break;
    }
    case 1022: {
        f.beam = false;
        QR e1 = emitterAt(f, f.r);
        if (f.stamps.size() > 2) f.stamps.resize(2);
        stamp(f, mkRect(0, 20, 2, 29), e1); stamp(f, mkRect(0, 30, 2, 39), f.q);
        f.st = 2; break;
    }
    default: f.st++; break;
    }
}

// ---------- the crusher: Quagmire's enemy 10 (not in Sammy). Quagmire's CODE 5 $4C2C sets it up, CODE 1 $6C18 runs it.
// Its head (17 x 6) hangs under a floor and hums (four pictures, round and round); after its first setting's number
// of hums it drives down 3 px a tick, a shaft growing behind it, until it is 4 px above the floor below; it waits
// five ticks and goes back up the same way. Touching the head is deadly; rocks pass through it.
// (w30: the floor it drives down to; w2E: hums so far; w32: shaft pieces)
static void crusher(Foe& f, FoeWorld& w) {
    if (sect(samInsetN(w), f.r) && samOK(w)) kill(w);
    const int hums = std::max(1, (int)f.w6);
    switch (f.st) {
    case 1: setR(f.f, 0, 3, 17, 9); f.st = 2;
            if (f.w2E >= hums) { f.w2E = 1; f.st = 10; f.w32 = 1; } break;
    case 2: setR(f.f, 0, 9, 17, 15); f.st = 3; break;
    case 3: setR(f.f, 0, 15, 17, 21); f.st = 4; break;
    case 4: setR(f.f, 0, 21, 17, 27); f.st = 1; f.w2E++; break;
    case 10:                                                    // down: a piece of shaft where the head was
        stamp(f, mkRect(0, 0, 11, 3), mkRect(f.r.l + 3, f.r.t, f.r.r - 3, f.r.t + 3));
        addR(f.r, 0, 3, 0, 3); f.w32++;
        if (f.w30 - 4 <= f.r.b || f.r.b > 480) f.st = 15;
        break;
    case 20:                                                    // up: the shaft taken back a piece at a time
        unstamp(f, mkRect(f.r.l + 3, f.r.t - 3, f.r.r - 3, f.r.t));
        addR(f.r, 0, -3, 0, -3); f.w32--;
        if (f.w32 <= 1) { f.st = 1; f.w2E = 1; }
        break;
    default: if (f.st >= 15 && f.st < 20) f.st++; else if (f.st < 1 || f.st > 20) f.st = 1; break;
    }
}

// ---------- the ninja: Quagmire 3's own (not in Sammy or Quagmire). Its sheet has 8 frames facing right (cells 20 x 40,
// drawn by the artist at that size; its middle at x 10, its feet on the cell's bottom), the same 8 facing left below: 0 stance, 1 ready, 2 step, 3 leap,
// 4 low crouch, 5 kick, 6 palm strike, 7 stance. It waits in its stance on its floor; when Sammy is on that floor it
// crouches and leaps at him in a high arc, lands low, rises with its palm out (a taunt), then shuffles in and kicks or
// chops - each landing blow takes half of Sammy's health. Touching it does nothing. A rock kills it.
// (w30: where its head is, x; q.l: its leap's speed across, x10 (q.b: what is left over); q.t: its height above the
// floor, x10; q.r: its speed up, x100; w2E: ticks in this state; w32: blows so far, whether this blow has landed (bit 8))
// Its sounds are its own (sound.cpp): 470-473 footsteps, 474 landing, 475 the taunt's call, 476 the leap's, 477 the
// kick's, 478 the chop's. Struck, it makes Sammy's own sound for a foe hit (402).
enum { kNinStep = 470, kNinLand = 474, kNinTaunt = 475, kNinLeap = 476, kNinKick = 477, kNinChop = 478 };
static const int kNinjaW = 20, kNinjaH = 40, kNinjaReach = 18, kNinjaBlow = 66;
// (the gold ninja, type 33, is the ninja with more to him: ten rocks put him down (wC: how many have hit). Hit, he
// flinches (state 50, when another rock can't hit him); every second hit he leaps away from Sammy instead (60, w36 = 1
// while away), leaving three rocks where he stood, waits there watching (25), then comes at him again)
static const int kGoldHits = 10;
static void target(Foe& f, FoeWorld& w) {                    // (Quagmire 3's target: still; lit once a rock hits it)
    (void)w;
    if (f.st == 1) { f.f = mkRect(0, 0, 14, 14); f.st = 10; }
    else if (f.st >= 100) f.f = mkRect(14, 0, 28, 14);
}
static void zombie(Foe& f, FoeWorld& w);                  // (below)
static void angel(Foe& f, FoeWorld& w);
static void ninjaFrame(Foe& f, int n) { int row = f.face ? 0 : 1; f.f = mkRect(n * kNinjaW, row * kNinjaH, n * kNinjaW + kNinjaW, row * kNinjaH + kNinjaH); }
static void ninja(Foe& f, FoeWorld& w) {
    const Plat& pl = f.plat;
    auto footAt = [&](float x) { float y; if (floorSurface(w, pl.floor, x, y)) return (int)std::lround(y); return (int)pl.y; };
    short fl = pl.l, fr = pl.r; if (pl.floor >= 0) floorSpan(w, pl.floor, fl, fr);
    const int samX = (w.sam.l + w.sam.r) / 2;
    const bool samHere = samOK(w) && w.samGround && pl.floor >= 0 && w.samFloor == pl.floor;
    auto place = [&]() { int foot = footAt(f.w30) - f.q.t / 10; f.r = mkRect(f.w30 - kNinjaW / 2, foot - kNinjaH, f.w30 + kNinjaW / 2, foot); };
    auto faceSammy = [&]() { if (samX > f.w30 + 2) f.face = 1; else if (samX < f.w30 - 2) f.face = 0; };
    auto go = [&](int st) { f.st = (short)st; f.w2E = 0; };
    f.w2E++;
    const bool gold = f.type == 33;
    if (f.st == 500) { sound(w, 402); score(w, gold ? 10000 : 1000); go(510); }
    switch (f.st) {
    case 1: f.w30 = (short)((f.r.l + f.r.r) / 2); f.q = mkRect(0, 0, 0, 0); f.wC = 0; f.w36 = 0; if (gold) f.wA = f.w30; go(10); ninjaFrame(f, 0); break;   // (wA: the gold one's own place)
    case 10:                                                    // waiting, watching
        if (samOK(w) && std::abs(samX - f.w30) < 320) faceSammy();
        ninjaFrame(f, (f.w2E / 24) % 2 ? 7 : 0);
        if (samHere) go(19);
        break;
    case 19: faceSammy(); ninjaFrame(f, 0); if (f.w2E >= 1 + f.w6 * 3) go(20); break;   // (its first setting: a wait, so a pack comes by turns)
    case 20:                                                    // crouches to spring
        faceSammy(); ninjaFrame(f, 1);
        if (f.w2E == 1) sound(w, kNinStep + 2);                 // (a soft step as it drops into the crouch)
        if (f.w2E >= 8) {
            int side = f.face ? -1 : 1, target = samX + side * (gold ? 56 : kNinjaReach + 6);   // (the gold one lands further off: a moment to throw)
            if (w.foes) for (int pass = 0; pass < 4; pass++)    // (not on top of another ninja: further out)
                for (const Foe& o : *w.foes) if (&o != &f && o.on && o.type == 26 && o.st < 500 && std::abs(o.w30 - target) < 18) target += side * 20;
            target = std::max(fl + 12, std::min(fr - 12, target));
            target = std::max(f.w30 - 240, std::min(f.w30 + 240, target));   // (a leap of 240 px at most)
            if (std::abs(target - f.w30) < (gold ? 40 : 24)) go(23);   // (close already: no need to leap)
            else { const int T = 24; f.q.l = (short)((target - f.w30) * 10 / T); f.q.r = 660; f.q.t = 0; f.q.b = 0; sound(w, kNinLeap); go(21); }
        }
        break;
    case 21:                                                    // the leap: a high arc (gravity 0.55 a tick)
        ninjaFrame(f, 3);
        { int acc = f.q.b + f.q.l; int mv = acc / 10; f.q.b = (short)(acc - mv * 10); f.w30 = (short)std::max(fl + 8, std::min(fr - 8, f.w30 + mv)); }
        f.q.t += f.q.r / 10; f.q.r -= 55;
        if (f.q.t <= 0 && f.w2E > 2) { f.q.t = 0; f.q.r = 0; sound(w, kNinLand); go(22); }
        break;
    case 22: ninjaFrame(f, 4); if (f.w2E >= 9) go(f.w36 ? 25 : 23); break; // lands low
    case 25:                                                    // (the gold one, leapt away: he waits, watching, then comes again)
        faceSammy(); ninjaFrame(f, (f.w2E / 24) % 2 ? 7 : 0);
        if (f.w2E == 6) sound(w, kNinTaunt);
        if (f.w2E >= 50) { f.w36 = 0; go(samHere ? 19 : 10); }
        break;
    case 50:                                                    // (the gold one, hit: he flinches)
        ninjaFrame(f, 4); f.q.t = 0;
        if (f.w2E >= 8) {
            if (f.wC % 2 == 0) {                                // every second hit: away he leaps, and leaves three rocks
                if (w.drops.size() < 30) { w.drops.push_back(4); w.drops.push_back(f.w30 - 5); w.drops.push_back(pl.y); }
                int away = samX > f.w30 ? -1 : 1, target = f.w30 + away * 220;
                target = std::max(fl + 12, std::min(fr - 12, target));
                if (std::abs(target - f.w30) < 60) target = std::max(fl + 12, std::min(fr - 12, f.w30 - away * 220));   // (a wall behind him: the other way, over Sammy)
                const int T = 24; f.q.l = (short)((target - f.w30) * 10 / T); f.q.r = 660; f.q.t = 0; f.q.b = 0; f.w36 = 1;
                sound(w, kNinLeap); go(21);
            } else go(samHere ? 30 : 10);
        }
        break;
    case 23: faceSammy(); ninjaFrame(f, 6); if (f.w2E == 1) sound(w, kNinTaunt); if (f.w2E >= 14) go(24); break;   // rises, palm out: a taunt
    case 24: faceSammy(); ninjaFrame(f, 0); if (f.w2E >= 6) go(30); break;
    case 30: {                                                  // shuffles in
        if (!samHere) { go(10); break; }
        faceSammy();
        int dx = samX - f.w30;
        if (std::abs(dx) <= kNinjaReach) { go(40); break; }
        int step = gold || f.w2E % 2 ? 3 : 2;                   // (the gold one is a little quicker)
        int nx = f.w30 + (dx > 0 ? step : -step);
        bool blocked = false;                                   // (another ninja just ahead of it, between it and Sammy: it waits its turn)
        if (w.foes) for (const Foe& o : *w.foes) if (&o != &f && o.on && o.type == 26 && o.st < 500 && o.plat.floor == pl.floor
                && (dx > 0 ? (o.w30 > f.w30 && o.w30 - nx < 18) : (o.w30 < f.w30 && nx - o.w30 < 18))) blocked = true;
        if (!blocked && nx > fl + 8 && nx < fr - 8) f.w30 = (short)nx;
        ninjaFrame(f, (f.w2E / 4) % 2 ? 2 : 0);
        if (f.w2E % 8 == 4) sound(w, kNinStep + (f.w2E / 8) % 4);   // (a footstep as each stride lands, the four by turns)
        break; }
    case 40: ninjaFrame(f, 1); if (f.w2E >= 5) { f.w32 = (short)((f.w32 & 0xFF) + 1); sound(w, (f.w32 & 1) ? kNinKick : kNinChop); go(41); } break;   // winds up
    case 41: {                                                  // the blow: a kick or a palm strike, by turns
        ninjaFrame(f, (f.w32 & 1) ? 5 : 6);
        QR hit = f.face ? mkRect(f.w30 + 2, f.r.b - 34, f.w30 + 22, f.r.b - 8) : mkRect(f.w30 - 22, f.r.b - 34, f.w30 - 2, f.r.b - 8);
        if (f.w2E <= 4 && !(f.w32 & 0x100) && samOK(w) && sect(samN(w), hit)) { hurt(w, kNinjaBlow); sound(w, 400); f.w32 |= 0x100; }
        if (f.w2E >= 7) go(42);
        break; }
    case 42: ninjaFrame(f, 0); if (f.w2E >= 10) go(samHere ? 30 : 10); break;   // recovers
    case 510:                                                   // struck: crumples and flickers away
        ninjaFrame(f, 4); f.q.t = 0;
        if (f.w2E >= (gold ? 40 : 22)) killForGood(f);
        break;
    default: if (f.st < 1 || f.st > 510) go(10); break;
    }
    if (f.on) place();
}

std::vector<std::string> quizParts(const Enemy& e) {
    std::vector<std::string> v; std::string cur;
    for (char c : e.text) { if (c == '|') { v.push_back(cur); cur.clear(); } else cur += c; }
    v.push_back(cur);
    while (v.size() > 1 && v.back().empty()) v.pop_back();
    if (v.size() > 5) v.resize(5);
    return v;
}

// ---------- the dispatcher (CODE 3 $506E) ----------
void stepFoe(Foe& f, FoeWorld& w) {
    if (!f.on) return;
    switch (f.type) {
    case 1: eyes(f, w); break;
    case 2: thrower(f, w); break;
    case 3: bird(f, w); break;
    case 4: beam(f, w); break;
    case 5: wizard(f, w); break;
    case 6: nestFlyer(f, w); break;
    case 7: bat(f, w); break;
    case 8: spikes(f, w); break;
    case 9: mine(f, w); break;
    case 10: crusher(f, w); break;
    case 26: case 33: ninja(f, w); break;
    case 34: target(f, w); break;
    case 27: zombie(f, w); break;
    case 28: angel(f, w); break;
    case 11: launcher(f, w); break;
    case 12: spearMan(f, w); break;
    case 13: padCreature(f, w); break;
    case 14: lancer(f, w); break;
    case 15: hopper(f, w); break;
    case 16: case 25: demon(f, w); break;
    case 17: gasThief(f, w); break;
    case 18: snake(f, w); break;
    case 19: knight(f, w); break;
    case 20: turret(f, w); break;
    case 21: icicle(f, w); break;
    case 22: dog(f, w); break;
    case 23: shadow(f, w); break;
    case 24: bomber(f, w); break;
    }
}

// CODE 3 $1B8C: a rock against an enemy

// ---------- the zombie: Quagmire 3's own (not in Sammy or Quagmire). It is placed as its gravestone (20 x 20, on a floor;
// the stone is drawn into the background and never goes). When Sammy comes near (on about its level) the zombie rises out
// of the ground in front of it and shuffles after him, slowly, along its floor. Touching him, it slows him (his steps and
// jumps go about half as far, while it touches and 1.5 s after) and drains him (1 health every 4 ticks), with a
// moan as it grabs. Rocks to the body only stagger it; a rock to the head (its top 13 px) puts it down: it sinks back,
// and 5 s later it can rise again. Its sounds are its own (sound.cpp): 480 rising, 481/482 moans, 483 the grab, 484 its
// end. Sheet "zombie": 6 frames of 24 x 36 facing right, the same facing left below them, the stone at (144, 0).
// q: the stone's box; w30: its middle; w2E: ticks in this state; w32: ticks to its next moan; wC: ticks to the next grab moan
static const int kZomW = 24, kZomH = 36;
static void zombie(Foe& f, FoeWorld& w) {
    const Plat& pl = f.plat;
    short fl = pl.l, fr = pl.r; if (pl.floor >= 0) floorSpan(w, pl.floor, fl, fr);
    auto footAt = [&](float x) { float y; if (floorSurface(w, pl.floor, x, y)) return (int)std::lround(y); return (int)f.q.b; };
    auto frame = [&](int n, int hv) {                           // n: 0-5; hv: how much of him is out of the ground
        hv = std::max(0, std::min(kZomH, hv)); int row = f.face ? 0 : 1, foot = footAt(f.w30);
        f.f = mkRect(n * kZomW, row * kZomH, n * kZomW + kZomW, row * kZomH + hv);
        f.r = mkRect(f.w30 - kZomW / 2, foot - hv, f.w30 + kZomW / 2, foot);
    };
    const int samX = (w.sam.l + w.sam.r) / 2, reach = f.w6 > 0 ? f.w6 * 10 : 120;
    auto faceSammy = [&]() { if (samX > f.w30 + 2) f.face = 1; else if (samX < f.w30 - 2) f.face = 0; };
    auto go = [&](int st) { f.st = (short)st; f.w2E = 0; };
    f.w2E++;
    switch (f.st) {
    case 1:
        f.q = f.r; f.w30 = (short)((f.q.l + f.q.r) / 2);
        f.stamps.clear(); f.stamps.push_back(Stamp{mkRect(144, 0, 164, 20), f.q});
        f.r = f.f = mkRect(0, 0, 0, 0); go(10); break;
    case 10:                                                    // in the grave: waiting for him to come near
        if (samOK(w) && std::abs(samX - f.w30) < reach && std::abs(w.sam.b - f.q.b) < 50) {
            faceSammy(); f.w30 = (short)(f.w30 + (f.face ? 14 : -14)); f.w30 = (short)std::max(fl + 12, std::min(fr - 12, (int)f.w30));
            sound(w, 480); go(20);
        }
        break;
    case 20: frame(0, f.w2E * kZomH / 24); if (f.w2E >= 24) { f.w32 = (short)(60 + w.random(90)); f.wC = 0; go(30); } break;   // rising (0.8 s)
    case 30: {                                                  // shuffling after him
        faceSammy();
        if (f.w2E % 3 != 0 && std::abs(samX - f.w30) > 4) {      // (2 px every 3 ticks: 20 px a second)
            int nx = f.w30 + (f.face ? 1 : -1);
            if (nx >= fl + 12 && nx <= fr - 12) f.w30 = (short)nx;
        }
        frame((f.w2E / 5) % 6, kZomH);
        if (--f.w32 <= 0) { sound(w, (f.w2E / 7) % 2 ? 481 : 482); f.w32 = (short)(120 + w.random(100)); }
        if (f.wC > 0) f.wC--;
        QR body = mkRect(f.w30 - 8, f.r.b - 34, f.w30 + 8, f.r.b);
        if (samOK(w) && sect(body, w.sam)) {                    // his touch: slowed, drained
            if (w.samSlow) *w.samSlow = 45;
            if (f.w2E % 2 == 0) hurt(w, 1);                     // (15 a second)
            if (f.wC <= 0) { sound(w, 483); f.wC = 60; f.w32 = (short)std::max((int)f.w32, 40); }
        }
        break; }
    case 31:                                                    // a rock in the body: it staggers, and comes on again
        if (f.w2E <= 3) { int nx = f.w30 + (f.face ? -1 : 1); if (nx >= fl + 12 && nx <= fr - 12) f.w30 = (short)nx; }
        frame(0, kZomH); if (f.w2E >= 8) go(30); break;
    case 500: sound(w, 484); score(w, 500); go(510); break;     // a headshot
    case 510: frame(0, kZomH - f.w2E * 2); if (f.w2E >= 18) { f.r = f.f = mkRect(0, 0, 0, 0); go(40); } break;   // sinking back
    case 40: if (f.w2E >= 150) { f.w30 = (short)((f.q.l + f.q.r) / 2); go(10); } break;   // 5 s in the grave, then it can rise again
    default: go(10); break;
    }
}

// ---------- the angel: Quagmire 3's own (not in Sammy or Quagmire). She flies anywhere (floors don't stop her), drifting
// about the level at her ease, bobbing as her wings beat. When Sammy is within half a level (320 px) she turns to him
// and floats after him (45 px a second: slower than he runs), singing phrase after phrase (sounds 490-499: louder
// and with more echo the nearer she is). Within 70 px of her he weakens (60 health a second); touching her he drains
// (150 a second). A rock makes her fade
// out (0.6 s) and come back at the far side of the level from him (fading in), and she drifts a while before she sings
// again: she can't be killed, only driven off. Sheet "angel": 6 frames of 24 x 40 facing left, the same facing right
// below them. w30, w32: her middle; q.l, q.t: where she's drifting to; w2E: ticks in this state; wC: ticks of her
// phrase left; w6, wA: unused.
static const int kAngW = 24, kAngH = 40;
static const short kAngelPhrase[10] = {48, 23, 20, 68, 33, 26, 22, 77, 60, 95};   // (ticks each phrase lasts)
static void angel(Foe& f, FoeWorld& w) {
    const int samX = (w.sam.l + w.sam.r) / 2, samY = (w.sam.t + w.sam.b) / 2;
    auto go = [&](int st) { f.st = (short)st; f.w2E = 0; };
    auto place = [&]() {                                       // her picture: the wing-beat, the bob
        int bob = (int)std::lround(3 * std::sin(f.w36 * 0.08)), n = (f.w36 / 6) % 6, row = f.face ? 1 : 0;
        f.f = mkRect(n * kAngW, row * kAngH, n * kAngW + kAngW, row * kAngH + kAngH);
        f.r = mkRect(f.w30 - kAngW / 2, f.w32 - kAngH / 2 + bob, f.w30 + kAngW / 2, f.w32 + kAngH / 2 + bob);
    };
    auto toward = [&](int tx, int ty, int every) {             // a step toward a point (1 px, every `every` ticks)
        if (f.w36 % every) return;
        if (tx > f.w30) { f.w30++; f.face = 1; } else if (tx < f.w30) { f.w30--; f.face = 0; }
        if (ty > f.w32) f.w32++; else if (ty < f.w32) f.w32--;
    };
    auto newDrift = [&]() { f.q.l = (short)(40 + w.random(560)); f.q.t = (short)(50 + w.random(250)); };
    f.w2E++; f.w36++;
    const int dx = samX - f.w30, dy = samY - f.w32; const float d = std::sqrt((float)(dx * dx + dy * dy));
    switch (f.st) {
    case 1: f.w30 = (short)((f.r.l + f.r.r) / 2); f.w32 = (short)((f.r.t + f.r.b) / 2); f.alpha = 255; newDrift(); go(10); place(); break;
    case 10:                                                    // drifting at her ease
        toward(f.q.l, f.q.t, 2); if (f.w36 % 4 == 0) toward(f.q.l, f.q.t, 1);   // (about 22 px a second)
        if (std::abs(f.q.l - f.w30) < 3 && std::abs(f.q.t - f.w32) < 3) newDrift();
        place();
        if (samOK(w) && d < 320 && f.w2E > 90) { f.wC = 0; go(20); }   // (back from being driven off, she drifts 3 s first)
        break;
    case 20:                                                    // to him, singing
        toward(samX, samY - 6, 1); if (f.w36 % 2 == 0) toward(samX, samY - 6, 1);   // (45 px a second)
        place();
        if (--f.wC <= 0) { int k = w.random(10) - 1; sound(w, 490 + k); f.wC = (short)(kAngelPhrase[k] + 6 + w.random(10)); }
        if (samOK(w)) {
            if (sect(f.r, w.sam)) hurt(w, 5);                                 // against her: he drains away (150 a second; Sammy's own foes take 120)
            else if (d < 70) hurt(w, 2);                                      // near her: he weakens (60 a second)
        }
        if (!samOK(w) || d > 380) { newDrift(); go(10); f.w2E = 91; }          // (he's gone: she drifts again)
        break;
    case 500: go(510); [[fallthrough]];
    case 510:                                                   // struck: she fades away (0.6 s)
        f.alpha = (unsigned char)std::max(0, 255 - f.w2E * 255 / 18); place();
        if (f.w2E >= 18) {                                      // and comes again at the far side from him
            f.alpha = 0; f.w30 = (short)(samX < 320 ? playR(600) : playL(40)); f.w32 = (short)(60 + w.random(200)); newDrift(); go(520);
        }
        break;
    case 520: f.alpha = (unsigned char)std::min(255, f.w2E * 255 / 24); toward(f.q.l, f.q.t, 2); place(); if (f.w2E >= 24) { f.alpha = 255; go(10); } break;   // fading in
    default: go(10); break;
    }
}
bool rockHitsFoe(Foe& f, const QR& rock, FoeWorld& w) {
    if (!f.on) return false;
    const int t = f.type, st = f.st;
    if (t == 2 || t == 4 || t == 8 || t == 10) return false;
    if (t == 5 && st >= 500) return false;
    if (t == 7 && f.w6 == 500) return false;
    if (t == 23 && st >= 10) return false;
    if (t == 11 && st != 5) return false;
    if (t == 12 && (st == 20 || st == 21 || st == 30 || st == 31 || st >= 500)) return false;
    if (t == 13 && f.wC <= 5) return false;
    if (t == 14 && st != 1) return false;
    if (t == 17 && f.w6 == -100) return false;
    if (t == 9 && st >= 500) return false;
    if (t == 28) {                                                       // (the angel: struck, she fades and comes back far off)
        if (f.st >= 500 || f.alpha < 200 || !sect(f.r, rock)) return false;
        f.st = 500; sound(w, 489); return true;   // (her cry; 398 was the teleporter beam, played here by mistake)
    }
    if (t == 27) {                                                       // (the zombie: only its head puts it down)
        if (st != 20 && st != 30 && st != 31) return false;
        if (!sect(f.r, rock)) return false;
        if (sect(mkRect(f.r.l + 3, f.r.t, f.r.r - 3, f.r.t + 13), rock)) { f.st = 500; return true; }
        f.st = 31; f.w2E = 0; sound(w, 402); return true;            // (the body: it staggers)
    }
    if (t == 26 || t == 33) {                                            // (the ninja: its body, not its whole picture)
        if (st >= 500 || (t == 33 && st == 50)) return false;           // (the gold one, just hit, can't be hit again at once)
        QR body = mkRect(f.w30 - 8, f.r.b - 40, f.w30 + 8, f.r.b);
        if (!sect(body, rock)) return false;
        if (t == 33 && ++f.wC < kGoldHits) { f.st = 50; f.w2E = 0; sound(w, 402); score(w, 500); return true; }   // (struck, not down yet)
        f.st = 500; return true;
    }
    if (t == 34) {                                                       // (a target: lights up)
        if (f.st >= 100 || !sect(f.r, rock)) return false;               // (lit, it lets rocks by)
        f.st = 100; f.f = mkRect(14, 0, 28, 14); sound(w, 422); score(w, 250);
        return true;
    }
    QR rr = rock;
    if (t == 7) addR(rr, -4, -4, 4, 4);
    bool hit = sect(f.r, rr);
    if (t == 17 && sect(rr, mkRect(f.q.l, f.q.t, f.q.l + 16, f.q.t + 7))) hit = true;
    if (!hit) return false;
    if (t == 19) f.w6++;
    else if (t == 3) f.w6 = 500;
    else if (t != 15) f.st = 500;
    if (t == 15) { score(w, 250); if (f.w32 > 1) f.w32--; }
    return true;
}

bool enemyFacesRight(const Enemy& e) { const EnemyInfo* in = enemyInfo(e.type); return (e.face == 1) == (in ? in->face1Right : true); }
void setEnemyFacing(Enemy& e, bool right) { const EnemyInfo* in = enemyInfo(e.type); e.face = (right == (in ? in->face1Right : true)) ? 1 : 0; }

QR placedBox(const Enemy& e) {
    const EnemyInfo* in = enemyInfo(e.type);
    int w = in ? in->placeW : 16, h = in ? in->placeH : 16;
    if (e.type == 9) w = e.w6 == 1 ? 12 : 18;
    if (e.type == 4) w = e.w6 + 11;
    if (e.type == 21) return mkRect((int)e.x, 0, (int)e.x + 9, 14);
    return mkRect((int)e.x, (int)e.y, (int)e.x + w, (int)e.y + h);
}

// Sammy's enemy builder (CODE 5 $2D80, its table at $305C): an enemy is placed by an x and a platform number; the
// top of its box is that platform's height plus an amount for its type (types 11 and 13 place a second box). The
// 'raw' types take a height in the platform number's place. Quagmire 3 numbers its floors as Sammy's platforms
// (floor 1 is platform 1), so an enemy placed at its floor's height gets that floor's number.
static bool rawPlace(int t) { return t == 5 || t == 16 || t == 17 || t == 20 || t == 24 || t == 25 || t == 28 || t == 34; }   // (28: Quagmire 3's angel, anywhere in the air)
bool enemyPlaceTable(int t, int w6, int& a, int& b, int& c) {
    switch (t) {
    case 1: a = -10; b = 19; c = 10; return true;  case 2: a = -23; b = 50; c = 24; return true;
    case 3: a = -27; b = 31; c = 27; return true;  case 4: a = -47; b = 11; c = 0; return true;
    case 6: a = -9; b = 0; c = 0; return true;     case 7: a = 6; b = 7; c = 9; return true;
    case 8: a = -3; b = 25; c = 3; return true;    case 9: a = -5; b = w6 == 1 ? 12 : 18; c = 5; return true;
    case 10: a = 6; b = 17; c = 6; return true;    case 11: a = -32; b = 24; c = 32; return true;
    case 12: a = -32; b = 18; c = 32; return true; case 13: a = -12; b = 42; c = 12; return true;
    case 14: a = -43; b = 13; c = 43; return true; case 15: a = -32; b = 17; c = 32; return true;
    case 18: a = -6; b = 21; c = 6; return true;   case 19: a = -38; b = 20; c = 38; return true;
    case 22: a = -15; b = 27; c = 15; return true; case 23: a = -30; b = 31; c = 24; return true;
    case 30: case 31: case 32: a = -44; b = 12; c = 44; return true;
    case 26: a = -40; b = 20; c = 40; return true;
    case 27: a = -20; b = 20; c = 20; return true;                      // (Quagmire 3's zombie: its gravestone)
    case 28: a = 0; b = 24; c = 40; return true;                        // (Quagmire 3's angel: anywhere in the air)
    case 33: a = -40; b = 20; c = 40; return true;                      // (the gold ninja, as the ninja)
    case 34: a = 0; b = 14; c = 14; return true;                        // (a target: anywhere)                      // (Quagmire 3's ninja)    // (Quagmire 3's red twin and blue hunter: Sammy's own box, standing)
    }
    return false;
}
static Plat platformNo(const std::vector<Plat>& plats, int k) {      // Sammy's platform k (Quagmire 3's floor k - 1)
    Plat out; bool first = true;
    for (const Plat& p : plats) if (p.on && p.floor == k - 1) {
        if (first) { out = p; first = false; } else { out.l = std::min(out.l, p.l); out.r = std::max(out.r, p.r); }
    }
    return out;
}
// (Quagmire 3) a sloping floor's height at x, from its pieces (false: none of it there, or the floor is flat)
static bool slopeSurface(const std::vector<Plat>& plats, int floor, float x, float& y) {
    bool sl = false; for (const Plat& p : plats) if (p.on && p.floor == floor && p.sloped()) sl = true;
    if (!sl) return false;
    for (const Plat& p : plats) if (p.on && p.floor == floor && x >= p.x1 && x <= p.x2) { y = p.yAt(x); return true; }
    return false;
}
int enemyPlatArg(const Enemy& e, const std::vector<Plat>& plats, const std::vector<Plat>* bars, const std::vector<QR>* walls) {
    int y = (int)std::lround(e.y), x = (int)std::lround(e.x);
    if ((e.type == 17 || e.type == 20) && walls) {                       // a gas thief's nest sits on a wall; a turret hangs on one
        int best = -1, bd = 99999;
        for (size_t i = 0; i < walls->size() && i < 8; i++) { const QR& wl = (*walls)[i]; if (wl.r <= wl.l) continue;
            int d;
            if (e.type == 17) d = std::abs(wl.l - (x + 4)) + std::abs(wl.t - (y + 7));
            else { int want = e.face ? x + 20 : x - 8; d = std::abs(wl.l - want); if (y < wl.t - 9 || y > wl.b) d += 1000; }
            if (d < bd) { bd = d; best = (int)i + 1; } }
        return bd <= (e.type == 17 ? 24 : 12) ? best : -1;
    }
    if (rawPlace(e.type)) return y;
    if (e.type == 21) return 0;
    if (e.type == 18 && bars) {                                          // a snake: the number of the bar it is on
        int best = -1, bd = 99999, cx = (int)std::lround(e.x) + 10;
        for (size_t i = 0; i < bars->size(); i++) { const Plat& b = (*bars)[i]; if (cx < b.l - 4 || cx > b.r + 4) continue;
            int d = std::abs(b.y - (y + 6)); if (d < bd) { bd = d; best = (int)i + 1; } }
        return best;
    }
    int a, b, c; if (!enemyPlaceTable(e.type, e.w6, a, b, c)) return -1;
    int first = -1, cx = (int)std::lround(e.x) + b / 2;                 // (of floors at that height, the one under it)
    for (int k = 1; k <= 64; k++) { Plat p = platformNo(plats, k); if (!p.on || p.y + a != y) continue;
        if (cx >= p.l && cx <= p.r) return k; if (first < 0) first = k; }
    for (int k = 1; k <= 64; k++) { float sy;                            // (Quagmire 3) standing on a sloping floor, where it is
        if (slopeSurface(plats, k - 1, (float)cx, sy) && std::abs((int)std::lround(sy) + a - y) <= 3) return k; }
    return first;
}

Foe makeFoe(const Enemy& e, int slot, const std::vector<Plat>& plats, const std::vector<Plat>* bars, const std::vector<QR>* walls) {   // CODE 5 $2D80
    Foe f;
    const int t = e.type, x = (int)std::lround(e.x);
    int arg = enemyPlatArg(e, plats, bars, walls);
    int a = 0, b = 0, c = 0; bool table = enemyPlaceTable(t, e.w6, a, b, c);
    int py;                                                              // the height the builder adds to
    if (arg >= 1 && !rawPlace(t)) { Plat p = platformNo(plats, arg); py = p.on ? p.y : 0;
        float sy; if (table && slopeSurface(plats, arg - 1, x + b / 2.0f, sy)) py = (int)std::lround(sy); }   // (on a slope: where it stands)
    else py = (int)std::lround(e.y) - a;                                 // (not at a floor's height: Quagmire 3 only)
    if (arg < 0) arg = (int)std::lround(e.y);
    f.type = (short)t; f.slot = slot; f.on = true; f.b2 = 1; f.st = 1;
    f.face = (uint8_t)(e.face ? 1 : 0);
    f.w6 = (short)e.w6; f.wA = (short)e.wA; f.wC = 1;
    f.r.t = (short)arg; f.r.l = (short)x; f.r.b = 0; f.r.r = 0;        // SetRect(x, its platform number, 0, 0)
    if (t == 5) { f.r.r = (short)(x + 33); f.r.b = (short)(f.r.t + 37); }
    else if (t == 21) f.r = mkRect(x, 0, x, 0);
    else if (table && t != 18) {
        QR box = mkRect(x, py + a, x + b, py + a + c);
        if (t == 11 || t == 13) f.q = box; else f.r = box;
    } else if (t == 18) {
        Plat p = arg >= 1 ? platformNo(plats, arg) : Plat();             // (a snake's number is its bar's, used as a platform's here)
        f.r = mkRect(x, (p.on ? p.y : 0) + a, x + b, (p.on ? p.y : 0) + a + c);
    }
    f.p = f.r;
    if (t == 2) {                                                        // CODE 2 $412C, once the level is built: the thrower's
        QR box = f.r;                                                    // pipe is drawn there, and it waits hidden at its mouth
        f.stamps.push_back({f.face ? mkRect(0, 0, 50, 24) : mkRect(0, 29, 50, 53), box});
        if (f.face) f.r = mkRect(box.l - 23, box.t - 15, box.l + 3, box.b - 11); else f.r = mkRect(box.r - 3, box.t - 15, box.r + 23, box.b - 11);
        f.p = f.r;
    }
    if (t == 20) f.wA = (short)std::lround(e.y);                         // (a turret's height on its wall)
    if (t == 12) f.wA = (short)arg;                                      // (a spear man walks the platform its second setting names: its own)
    if (t == 15 || t == 23 || t == 17 || t == 18 || t == 19 || t == 20 || t == 22) f.wC = (short)arg;
    if (t == 19) f.b2 = f.face;
    if (t == 2) f.st = f.wA;
    if (t == 10) {                                                       // the crusher: the floor below it, which it drives down to
        int cx = (f.r.l + f.r.r) / 2, best = 396;                         // (none: the bottom of the play area)
        for (const Plat& p : plats) if (p.on && cx >= p.l && cx <= p.r && p.y >= f.r.b + 4 && p.y < best) best = p.y;
        f.w30 = (short)best; f.w2E = 1; f.w32 = 0; f.f = mkRect(0, 3, 17, 9);
    }
    // the floor (or bar) its routine works with
    if (t == 18) { if (bars && arg >= 1 && arg <= (int)bars->size()) { f.plat = (*bars)[arg - 1]; f.plat.on = true; f.plat.floor = -1; } }
    else if (t == 15 || t == 23 || t == 19 || t == 22) f.plat = platformNo(plats, f.wC);
    else if (t == 12) f.plat = platformNo(plats, f.wA);
    else {
        const EnemyInfo* in = enemyInfo(t);
        if (in && in->onFloor && arg >= 1 && !rawPlace(t)) f.plat = platformNo(plats, arg);
    }
    if (!f.plat.on) { f.plat.on = true; f.plat.l = (short)gPlayL; f.plat.r = (short)gPlayR; f.plat.y = (short)(py); f.plat.floor = -1; }
    return f;
}

// ---------- for the editor: where an enemy goes when left to itself ----------
// Sammy's enemies don't know where their floor ends: the red bird walks a set number of steps and the somersaulter a
// set number of flips each way (the level says how many), so in Sammy's own levels those numbers fit the floor. This
// plays the enemy on its own (Sammy far away) and gives the left and right edges it reaches, and its floor's ends.
bool enemyPatrol(const Enemy& e, const std::vector<Plat>& plats, const std::vector<Plat>* bars, const std::vector<QR>* walls,
                 int& l, int& r, int& floorL, int& floorR, int ticks) {
    int arg = enemyPlatArg(e, plats, bars, walls);
    floorL = floorR = 0;
    if (arg >= 1 && !rawPlace(e.type) && e.type != 18 && e.type != 17 && e.type != 20) { Plat p = platformNo(plats, arg); if (p.on) { floorL = p.l; floorR = p.r; } }
    std::vector<Foe> one{makeFoe(e, 2, plats, bars, walls)};
    std::vector<QR> none; std::vector<RockView> rocks; std::vector<LiftRT> lrt;
    int health = 131, gas = 0, lives = 3, ammo = 0; long score = 0;
    FoeWorld w; w.sam = mkRect(-2000, -2000, -1990, -1990); w.health = &health; w.score = &score; w.gas = &gas; w.lives = &lives; w.ammo = &ammo;
    w.sState = 1; w.lifts = &none; w.liftsRT = &lrt; w.walls = &none; w.wallsNo = walls ? walls : &none; w.plats = &plats; w.rocks = &rocks; w.foes = &one;
    l = 99999; r = -99999;
    for (int t = 0; t < ticks; t++) {
        Foe& f = one[0]; if (!f.on) break;
        stepFoe(f, w); w.sounds.clear(); w.drops.clear();
        if (f.on && f.r.r > f.r.l && f.r.b > f.r.t) { l = std::min(l, (int)f.r.l); r = std::max(r, (int)f.r.r); }
    }
    return l <= r;
}
// the red bird's walk length / the somersaulter's flips each way that take it along its whole floor without going
// past an end (its middle stays over the floor); -1 if it has no such setting or no floor
int enemyFitWalk(const Enemy& e0, const std::vector<Plat>& plats, const std::vector<Plat>* bars, const std::vector<QR>* walls) {
    if (e0.type != 3 && e0.type != 1) return -1;
    int best = -1;
    for (int n = 2; n <= 80; n++) {
        Enemy e = e0; e.wA = n; int l, r, fl, fr;
        if (!enemyPatrol(e, plats, bars, walls, l, r, fl, fr, 1600) || fr <= fl) return best;
        int half = (int)(placedBox(e).r - placedBox(e).l) / 2;
        if (l + half < fl || r - half > fr) break;                     // (it only goes further with a bigger number)
        best = n;
    }
    return best;
}
