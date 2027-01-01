// Quagmire 3 - Sammy's own movement, translated from the original game's code.
//
// Sammy is a box (r) with a picture (fr, a frame of the robot sheet) and a state machine (st, sub) that runs
// 30 times a second (CODE 6 $41FC). Every picture change moves the box's edges by set amounts (CODE 6 $7280,
// here SFR), given for facing right and mirrored for facing left. Keys only switch states (CODE 2 $6CEE-$7126,
// polled by CODE 5 $665E); the states do the moving. Platforms are flat and one-way: Sammy lands on them from
// above and rolls off their ends (CODE 2 $624C edge check, $6480 landing).
//
// Quagmire 3's additions, which do nothing on flat ground without the boost (so there Sammy plays exactly as
// in the original): floors may slope or curve (Sammy's feet follow the surface), downhill builds speed and uphill
// costs it, the boost item gives top speed, a fast Sammy flies off the end of a floor instead of stopping at the
// edge, and a jump pressed just after rolling off an edge still counts.
#include "world.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <ctime>

static const QR kStand = mkRect(78, 49, 90, 93);

// CODE 6 $7280: set the picture, move the box's edges (deltas for facing right, mirrored for left), next sub-state
static void SFR(Sammy& s, int next, int l, int t, int r, int b, int dl, int dt, int dr, int db) {
    if (s.face == 0) { int a = dl; dl = -dr; dr = -a; }
    s.fr = mkRect(l, t, r, b);
    s.r.l += dl; s.r.t += dt; s.r.r += dr; s.r.b += db;
    s.sub = next;
}
static void SFR(Sammy& s, int next, const QR& f, int dl, int dt, int dr, int db) { SFR(s, next, f.l, f.t, f.r, f.b, dl, dt, dr, db); }
static bool sect(const QR& a, const QR& b) { return std::max(a.l, b.l) < std::min(a.r, b.r) && std::max(a.t, b.t) < std::min(a.b, b.b); }
static int roundHalfUp(float x) { int t = (int)x; if (x - (float)t >= 0.5f) t++; return t; }
static int arcDy(int t) {                                        // Sammy: round(0.2 * 4 * t) - 6 px per tick
    if (t < 1) return (int)std::floor(0.8 * t + 0.5) - 6;          // (Quagmire 3: faster launches off steep ramps)
    return roundHalfUp((float)((double)0.2f * 4 * t)) - 6;
}

// ---------- floors as Sammy's platforms ----------
static bool floorSpan(const Floor& F, int& l, int& r) {
    if (F.pts.size() < 2) return false;
    float a = F.pts[0].x, b = a;
    for (auto& p : F.pts) { a = std::min(a, p.x); b = std::max(b, p.x); }
    l = (int)std::lround(a); r = (int)std::lround(b);
    return true;
}
static bool floorY(const Floor& F, float x, int& y) {          // the floor's top surface at x (the highest if it folds back)
    bool got = false; float best = 0;
    for (auto& g : F.segs) {
        float x1 = std::min(g.x1, g.x2), x2 = std::max(g.x1, g.x2);
        if (x < x1 - 0.01f || x > x2 + 0.01f) continue;
        float yy = std::fabs(g.x2 - g.x1) < 1e-3f ? std::min(g.y1, g.y2) : g.y1 + (x - g.x1) / (g.x2 - g.x1) * (g.y2 - g.y1);
        if (!got || yy < best) { best = yy; got = true; }
    }
    if (got) y = (int)std::lround(best);
    return got;
}
static int cxOf(const QR& r) { return (r.l + r.r) / 2; }
static bool floorOK(const Level& L, const Sammy& s) { return s.onPlat && s.pk == PK_FLOOR && s.plat >= 0 && s.plat < (int)L.floors.size(); }
static const LiftRT* liftOf(const Sammy& s) { return s.plat >= 0 && s.plat < (int)s.lifts.size() && s.lifts[s.plat].on ? &s.lifts[s.plat] : nullptr; }
// CODE 1 $659E: the flags for what he stands on follow 'kind' (1 a platform, 4 a lift)
static void applyKind(Sammy& s) { s.onPlat = s.kind == 1; s.onLift = s.kind == 4; }
static bool platY(const Level& L, int f, int x, int& y) {     // surface of floor f under x, x kept on the floor
    if (f < 0 || f >= (int)L.floors.size()) return false;
    int l, r; if (!floorSpan(L.floors[f], l, r)) return false;
    return floorY(L.floors[f], (float)std::max(l, std::min(r, x)), y);
}

// CODE 2 $5B80: aiming or throwing, his box is narrower in front (by the arm's height); rolling (from the 3rd
// picture) or jumping, 6 px narrower at the back
static QR narrowed(const Sammy& s, QR q) {
    if (s.st == 13 || s.st == 14) {
        int b = s.aim, d = (b >= 4 && b <= 7) || (b >= 12 && b <= 14) ? 4 : (b >= 8 && b <= 11) ? 6 : 0;
        if (s.face == 0) q.l += d; else q.r -= d;
    }
    if ((s.st == 5 && s.sub >= 3) || s.st == 11) { if (s.face == 0) q.r -= 6; else q.l += 6; }
    return q;
}

void sammyNarrowing(const Sammy& s, int& dl, int& dr) { QR z = mkRect(0, 0, 0, 0), n = narrowed(s, z); dl = n.l; dr = n.r; }

// CODE 2 $5C70: a trapdoor in floor f under this box? Anything touching one opens it (for good); then it is a hole
static bool trapCheck(Sammy& s, int f, QR rr) {
    if (f < 0 || f >= (int)s.trapX.size()) return false;
    QR a = rr.b - rr.t - 6 > 0 ? mkRect(rr.l + 2, rr.b - 8, rr.r - 2, rr.b + 2) : rr;
    bool found = false;
    for (size_t k = 0; k < s.trapX[f].size() && !found; k++) {
        int x = (int)std::lround(s.trapX[f][k]); if (x == 0) continue;
        int y = (int)std::lround(s.trapY[f][k]);
        if (!sect(mkRect(x, y, x + 18, y + 11), a)) continue;
        if (!s.trapOpen[f][k]) { s.trapOpen[f][k] = true; s.sounds.push_back(408); }
        found = true;
    }
    return found;
}
static bool gLockRandom = false;                                  // (Params::lockRandom, set each tick)
bool gNoFlyer = false;                                            // (Params::noFlyer, set each tick; world.cpp reads it)
static int gJumpHold = 0;                                         // (Params::jumpHold, set each tick)
static bool gTrapFix = false;                                    // (Params::trapFix, set each tick)
static int gBarHold = 0;                                         // (Params::barHold, set each tick)
int gBatHurt = 1;                                                 // (Params::batHurt, set each tick; enemies.cpp reads it)
bool gMineKills = false;                                          // (Params::mineKills, set each tick; enemies.cpp reads it)
static int gArmStep = 1;                                          // (Params::armStep, set each tick)
static bool gBarFall = false, gDuckFire = false;                  // (Params::barFall, duckFire, set each tick)
static bool gLandClunk = false;                                   // (Params::landClunk, set each tick)
bool gLockFx = false;                                             // (Params::lockFx, set each tick; world.cpp reads it too)
// (Quagmire 3) hanging from a bar he caught a moment ago, or with the key that caught it still down: he holds on
static bool barHeld(const Sammy& s) { return s.onBar && gBarHold > 0 && (s.barLock > 0 || !s.barFresh); }
bool sammyTrap(Sammy& s, int f, QR r) { return trapCheck(s, f, r); }

// CODE 2 $624C: has Sammy rolled off the end of what he stands on? (never while the rotor is up). Hanging from a
// bar, he lets go of it when his hand passes its end (and the original then answers with whatever was left on the
// stack: 0, "not off", from the call just before)
static bool offEdge(const Level& L, Sammy& s) {
    if (s.rotor) return false;
    if (s.onBar) {
        QR n = narrowed(s, s.r);
        QR hand = s.face == 0 ? mkRect(n.l + 3, n.t - 11, n.l + 9, n.t) : mkRect(n.r - 9, n.t - 11, n.r - 3, n.t);
        if (s.plat >= 0 && s.plat < (int)s.bars.size()) {
            const Bar& b = s.bars[s.plat];
            const int br = (int)std::lround(b.r), bl = (int)std::lround(b.l);
            if (hand.l > br || hand.r < bl) {
                if (s.barLock > 0 && gBarHold > 0) { int d = hand.l > br ? br - hand.l : bl - hand.r; s.r.l += d; s.r.r += d; }   // (Quagmire 3: not yet)
                else s.onBar = false;
            }
        }
        if (s.barLock > 0 && gBarHold > 0) { s.stackJunk = false; return false; }
        bool junk = s.stackJunk; s.stackJunk = false;              // (just after the jump routine was called from the roll,
        return junk;                                               //  that stack byte is part of an address: "off")
    }
    QR feet = mkRect(s.r.l + 2, s.r.b - 8, s.r.r - 2, s.r.b + 2);
    bool off;
    if (s.onPlat && !s.onWall) {
        if (!floorOK(L, s)) off = true;
        else {
            int l, r, y; if (!floorSpan(L.floors[s.plat], l, r) || !platY(L, s.plat, cxOf(s.r), y)) off = true;
            else {
                QR band = mkRect(l, y, r, y + 5);
                if (sect(band, feet)) off = false;
                else {
                    // Quagmire 3: on a slope the floor under his wheel may sit a little lower or higher; he follows it unless it
                    // falls away faster than he can (steeper than about 55 degrees for his speed). Flat floors never get here.
                    int cx = cxOf(s.r); off = true;
                    if (cx >= l && cx <= r) { int drop = y - s.r.b, can = (int)std::ceil(4 * s.mult * 1.5f) + 2; if (drop >= -8 && drop <= can) off = false; }
                }
                if (!off) { QR f1 = s.r; int d = s.face == 0 ? -1 : 1; f1.l += d; f1.r += d; off = trapCheck(s, s.plat, f1) && s.onPlat; }
            }
        }
    } else if (s.onWall) {
        if (s.plat < 0 || s.plat >= (int)s.walls.size()) off = true;
        else { const WallRT& w = s.walls[s.plat]; off = !sect(mkRect(w.x, w.top, w.x + 10, w.top + 5), feet);
               if (!off) { QR f1 = s.r; int d = s.face == 0 ? -1 : 1; f1.l += d; f1.r += d; off = trapCheck(s, s.plat, f1) && s.onPlat; } }
    } else if (s.onLift) {
        const LiftRT* d = liftOf(s); if (!d) return true;
        off = !sect(mkRect(d->r.l, d->r.t, d->r.r, d->r.t + 4), feet);
    } else off = true;
    if (off) s.onWall = false;
    return off;
}

// CODE 2 $6480: has Sammy, coming down, landed on something? With his arm up, his hand catches a bar first; then the
// platforms (the last one crossed wins, unless it is a trapdoor there), the tops of walls, and lifts
static bool landed(const Level& L, Sammy& s) {
    bool got = false, grab = false;
    if (s.armT > 5 && s.armUp && !s.onBar && s.armT < 20) {
        for (size_t i = 0; i < s.bars.size(); i++) {
            const Bar& b = s.bars[i]; int bl = (int)std::lround(b.l), br = (int)std::lround(b.r), by = (int)std::lround(b.y);
            int hand = s.r.t - s.armT + 4, was = s.pr.t - s.armT + 4;
            if (s.r.l > bl && s.r.r < br && was <= by && hand >= by) {
                grab = true; s.onBar = true; s.sounds.push_back(455); s.barLock = gBarHold; s.barFresh = false;
                int h = s.r.b - s.r.t; s.r.t = (short)(by + 6); s.r.b = (short)(s.r.t + h);
                s.armT = 11; s.plat = (int)i; s.pk = PK_BAR; got = true;
            }
        }
    }
    if (!got) {
        QR feet = narrowed(s, mkRect(s.r.l + 2, s.r.b - 8, s.r.r - 2, s.r.b));
        for (size_t i = 0; i < L.floors.size(); i++) {               // every platform in turn: the last one crossed wins
            int l, r, y; if (!floorSpan(L.floors[i], l, r)) continue;
            if (!(feet.r > l && feet.l < r)) continue;
            if (!floorY(L.floors[i], (float)std::max(l, std::min(r, cxOf(s.r))), y)) continue;
            if (!(s.pr.b < y && s.r.b >= y)) continue;
            if (trapCheck(s, (int)i, s.r)) continue;                 // a trapdoor there: it opens under him
            s.onPlat = true; s.onWall = false; got = true; s.plat = (int)i; s.pk = PK_FLOOR;
            s.r.b = (short)y; s.r.t = (short)(y - 44);
        }
    }
    if (!got) {                                                    // the top of a wall
        for (size_t i = 0; i < s.walls.size(); i++) {
            const WallRT& w = s.walls[i]; if (!w.on) continue;
            QR feet = narrowed(s, mkRect(s.r.l + 2, s.r.b - 8, s.r.r - 2, s.r.b));
            if (!(feet.r > w.x && feet.l < w.x + 10 && s.pr.b < w.top && s.r.b >= w.top)) continue;
            if (trapCheck(s, (int)i, s.r)) continue;                 // (the original looks for a trapdoor in the platform with the wall's number)
            s.onWall = true; got = true; s.plat = (int)i; s.pk = PK_WALL;
            s.r.b = w.top; s.r.t = (short)(w.top - 44);
            for (auto& f : s.foes) if (f.on && f.type == 17 && f.wC == (int)i + 1) f.st = 500;   // a gas thief's nest is there
        }
    }
    if (!got) {
        // no platform: a lift? (its top where it will be after this tick's move, for one going across; his feet unnarrowed)
        for (size_t i = 0; i < s.lifts.size(); i++) {
            const LiftRT& d = s.lifts[i]; if (!d.on) continue;
            QR t4 = mkRect(d.r.l, d.r.t, d.r.r, d.r.t + 4);
            if (d.horiz) {
                t4.l += d.speed; t4.r += d.speed;
                if (d.speed > 0) { t4.l += 1; t4.r -= d.speed; } else { t4.l -= d.speed; t4.r -= 1; }
            }
            QR f = mkRect(s.r.l + 2, s.r.b - 8, s.r.r - 2, s.r.b);
            if (f.r > t4.l && f.l < t4.r && s.pr.b - 1 < t4.t && s.r.b + 1 >= t4.t) {
                got = true; s.plat = (int)i; s.pk = PK_LIFT;
                s.r.b = d.r.t; s.r.t = (short)(s.r.b - 44);
                s.onLift = true; applyKind(s);                           // (the flags then follow 'kind', as in Sammy)
                if (d.wheel >= 0) { s.r.l += d.cdx; s.r.r += d.cdx; s.r.t += d.cdy; s.r.b += d.cdy; }
                else if (d.horiz) { s.r.l += d.speed; s.r.r += d.speed; } else { s.r.t += d.speed; s.r.b += d.speed; }
            }
        }
    }
    if (!grab && got && s.armT < 20) s.armT += 20;                  // landed: the arm comes down
    return got;
}

// CODE 2 $6018: flying up with the rotor, his head can't pass up through a platform (12 px thick, unless there is an
// open trapdoor), the bottom of a wall, or a lift (5 px under it counts)
static void rotorCeiling(const Level& L, Sammy& s) {
    for (size_t i = 0; i < L.floors.size(); i++) {
        int l, r, y; if (!floorSpan(L.floors[i], l, r) || !floorY(L.floors[i], (float)std::max(l, std::min(r, cxOf(s.r))), y)) continue;
        QR h = narrowed(s, mkRect(s.r.l, s.r.t, s.r.r, s.r.t + 8));
        if (h.r > l && h.l < r && s.pr.t > y + 12 && s.r.t <= y + 12) {
            if (trapCheck(s, (int)i, mkRect(h.l, h.t - 7, h.r, h.b - 7))) continue;
            s.r.t += 1; s.r.b += 1;
        }
    }
    for (auto& w : s.walls) {
        if (!w.on) continue;
        QR h = narrowed(s, mkRect(s.r.l, s.r.t, s.r.r, s.r.t + 8)); int lb = w.bot + 2;
        if (h.r > w.x && h.l < w.x + 10 && s.pr.t > lb && s.r.t <= lb) { s.r.t += 1; s.r.b += 1; }
    }
    for (auto& d : s.lifts) {
        if (!d.on) continue;
        QR h = narrowed(s, mkRect(s.r.l, s.r.t, s.r.r, s.r.t + 8)); int lb = d.r.b + 5;
        if (h.r >= d.r.l && h.l <= d.r.r && s.pr.t >= lb && s.r.t <= lb) { int ht = s.r.b - s.r.t; s.r.t = (short)(lb + 1); s.r.b = (short)(s.r.t + ht); }
    }
}
// CODE 2 $5E9C: sinking with the rotor, he stops on top of a platform (not over an open trapdoor) or a wall
static void rotorFloor(const Level& L, Sammy& s) {
    for (size_t i = 0; i < L.floors.size(); i++) {
        int l, r, y; if (!floorSpan(L.floors[i], l, r) || !floorY(L.floors[i], (float)std::max(l, std::min(r, cxOf(s.r))), y)) continue;
        QR f = narrowed(s, mkRect(s.r.l, s.r.b - 8, s.r.r, s.r.b));
        if (f.r > l && f.l < r && s.pr.b < y + 1 && s.r.b >= y + 1) {
            if (trapCheck(s, (int)i, f)) continue;
            int h = s.r.b - s.r.t; s.r.b = (short)y; s.r.t = (short)(y - h);
        }
    }
    for (auto& w : s.walls) {
        if (!w.on) continue;
        QR f = narrowed(s, mkRect(s.r.l, s.r.b - 8, s.r.r, s.r.b));
        if (f.r > w.x && f.l < w.x + 10 && s.pr.b < w.top + 1 && s.r.b >= w.top + 1) { int h = s.r.b - s.r.t; s.r.b = w.top; s.r.t = (short)(w.top - h); }
    }
}

// Quagmire 3: on a sloping floor Sammy's wheel follows the surface. A step up of more than 8 px (or, when he
// moves faster, steeper than about 45 degrees) is a wall.
static bool followFloor(const Level& L, Sammy& s, int moved = 0) {
    if (!floorOK(L, s) || s.rotor) return true;
    {   bool flat = true; const auto& pts = L.floors[s.plat].pts;       // a flat floor is Sammy's own platform: his own
        for (auto& p : pts) if (std::fabs(p.y - pts[0].y) > 0.01f) flat = false;   // code alone keeps him on it
        if (flat) return true; }
    int l, r, y; if (!floorSpan(L.floors[s.plat], l, r)) return true;
    int cx = cxOf(s.r);
    if (cx < l || cx > r || !floorY(L.floors[s.plat], (float)cx, y)) return true;
    if (y < s.r.b - std::max(8, std::abs(moved) + 2)) return false;
    if (y - s.r.b > (int)std::ceil(4 * s.mult * 1.5f) + 2) return true;   // (the floor falls away: the edge check drops him)
    int h = s.r.b - s.r.t; s.r.b = (short)y; s.r.t = (short)(y - h);
    return true;
}
static float slopeAt(const Level& L, const Sammy& s);
// Quagmire 3: landing on a floor that slopes down the way he faces turns the fall into speed (and doesn't hurt)
static bool rampLanding(const Level& L, Sammy& s, const Params& P) {
    if (!P.momentum) return false;                               // (momentum off: landings are Sammy's own)
    float uy = slopeAt(L, s);
    if (uy < 0.15f) return false;
    float m = 1 + std::max(0, s.lastDy) * uy * 0.08f;
    s.mult = std::min(P.maxMult, std::max(s.mult, m));
    return true;
}
static float slopeAt(const Level& L, const Sammy& s) {         // downhill amount in the direction Sammy faces (+ down, - up)
    if (!floorOK(L, s)) return 0;
    float x = (float)cxOf(s.r);
    { int l, r; if (floorSpan(L.floors[s.plat], l, r)) x = std::max((float)l + 0.5f, std::min((float)r - 0.5f, x)); }   // past an end: the end's slope
    for (auto& g : L.floors[s.plat].segs) {
        float x1 = std::min(g.x1, g.x2), x2 = std::max(g.x1, g.x2);
        if (x < x1 || x > x2 || g.len < 1e-3f) continue;
        float ty = (g.x2 >= g.x1 ? g.ty : -g.ty);               // y change per unit length going right
        return ty * (s.face ? 1.0f : -1.0f);
    }
    return 0;
}

// ---------- Quagmire 3's speed: a multiple of Sammy's 4 px a tick, built on hills and by the boost ----------
static void updateSpeed(const Level& L, Sammy& s, const Params& P) {
    if (!P.momentum) { s.mult = 1; s.boost = 0; return; }       // momentum off: always Sammy's own 4 px a tick
    float sp = kBase * s.mult;                                   // px a frame, as in the Physics Lab
    const float M = kBase * P.maxMult, taper = (M - kBase) / std::max(1.0f, P.taperSec * 60);
    float uy = slopeAt(L, s), steep = std::min(1.0f, std::fabs(uy) / 0.7071f);
    for (int k = 0; k < 2; k++) {                                // two frames a tick
        if (s.boost > 0) { sp = M; continue; }
        if (uy > 0.02f) sp = std::max(sp, kBase) + P.gain * steep;
        else if (uy < -0.02f) { float slow = kBase * (1 - (P.uphillSlow / 100) * steep); sp = sp > slow ? std::max(slow, sp - P.climbDrain * steep - taper) : slow; }
        else sp = sp > kBase ? std::max(kBase, sp - taper) : kBase;
        sp = std::min(sp, M);
    }
    s.mult = sp / kBase;
}
static int rollStep(Sammy& s) {                                  // Sammy's 4 px, scaled by the speed (exactly 4 at base speed)
    const float m = s.mult * s.speedK;                            // (speedK: a red twin rolls a little faster)
    if (std::fabs(m - 1.0f) < 1e-4f) { s.fracX = 0; return 4; }
    s.fracX += 4 * m; int d = (int)std::floor(s.fracX); s.fracX -= d; return d;
}

// Quagmire 3: the point in Sammy's arc that matches leaving the floor at its angle and speed (7 = level: dy 0)
static bool gMomentum = false;                                   // (set each tick from the settings)
static int gPickReach = 2;                                        // (Params::pickReach, for keyExtra)
static int launchJt(const Level& L, const Sammy& s) {
    if (!gMomentum) return 7;                                    // momentum off: every jump starts as in Sammy
    float uy = slopeAt(L, s), tn = uy / std::sqrt(std::max(0.05f, 1 - uy * uy));
    float dy0 = tn * 4 * s.mult; int jt = 7;
    for (int k = -12; k <= 7; k++) if (std::fabs(arcDy(k) - dy0) < std::fabs(arcDy(jt) - dy0)) jt = k;
    return jt;
}

// ---------- the keys (CODE 2 $6CEE-$7126), polled once a tick ----------
// A jump starts 6 steps earlier in the arc than rolling off level would (jt 1, as in Sammy); off a rising ramp, earlier still
static void startJump(const Level& L, Sammy& s) { s.st = 11; s.sub = 1; s.jumped = true; s.jumpJt = std::min(1, launchJt(L, s) - 6); }
static void keyJump(const Level& L, Sammy& s, const Params& P) {                // CODE 2 $7034
    if (s.rotor) return;
    if (s.st == 0 && barHeld(s)) return;                         // (Quagmire 3: just caught, he holds on)
    if (s.st == 0) { s.st = 7; s.sub = 1; s.onBar = false; return; }   // (jumping from a bar lets go of it)
    bool off = offEdge(L, s);                                     // (Sammy always does the edge check here, whatever the state:
    if (s.st == 5 && !off) {                                      //  it is how he notices he has left a wall's top in the air)
        if (barHeld(s)) return;
        if (s.sub > 4 && s.onBar) s.onBar = false;
        if (s.sub > 4) startJump(L, s); else s.jumpBuf = true;
        return;
    }
    // Quagmire 3: a jump just after rolling off an edge (or flying off a fast floor's end) still counts
    int grace = (int)std::ceil(P.coyote / 2);                    // 0 in the physics settings: none, exactly as Sammy
    if (grace > 0 && s.edgeT <= grace && (s.st == 6 || (s.st == 11 && s.launched))) { s.launched = false; startJump(L, s); }
}
static void keyLeftRight(Sammy& s, int want) {                    // CODE 2 $6E58 (left) / $6EEA (right)
    if (!s.onPlat && !s.onLift && !s.rotor) return;              // Sammy needs to be standing (or flying with the rotor)
    if (s.st == 21) {                                             // on a ladder: he lets go that way (and drops)
        s.st = 24; s.dieFlag = true;
        if (want < 0 && s.face != 0) s.face = 0; else if (want > 0 && s.face != 1) s.face = 1;
        return;
    }
    if (s.st != 0) return;
    if ((want < 0 && s.face == 1) || (want > 0 && s.face == 0)) { s.held = true; s.st = want < 0 ? 3 : 4; s.sub = 1; }
    else { s.st = 5; s.sub = 1; s.held = true; }
}

// ---------- ladders ----------
// CODE 2 $692A: can Sammy climb up a ladder here? Standing (or aiming) close by, he is first lined up on it (kept only
// with 'snap'); then the middle of him must be over the ladder's middle, with his feet below its top floor
static bool climbUpCheck(const Level& L, Sammy& s, bool snap) {
    bool found = false;
    for (size_t i = 0; i < L.ladders.size() && !found; i++) {
        const Ladder& d = L.ladders[i]; if (d.top < 0 || d.bot < 0) continue;
        int x = (int)std::lround(d.x), ty = ladderTopY(L, d), by = ladderBotY(L, d);
        short l0 = s.r.l, r0 = s.r.r;
        QR me = s.r;
        if (s.st == 0) {                                          // (his arm's reach counts, by the aim)
            int b = s.aim, w = (b >= 4 && b <= 7) || (b >= 12 && b <= 14) ? 3 : (b >= 8 && b <= 11) ? 5 : 0;
            if (s.face == 0) me.l -= w; else me.r += w;
        }
        if (sect(mkRect(x, ty, x + 18, by), me) && (s.st == 0 || s.st == 13)) { int w = s.r.r - s.r.l; s.r.l = x + 3; s.r.r = s.r.l + w; }
        QR mid = mkRect(s.r.l + 2, s.r.t, s.r.r - 2, s.r.b); if (s.st != 0) { mid.l -= 2; mid.r += 2; }
        if (sect(mid, mkRect(x + 9, ty, x + 10, by)) && s.r.b > ty) { s.jt = (int)i + 1; found = true; }   // (Sammy's ladder number, 1 up)
        if (!snap) { s.r.l = l0; s.r.r = r0; }
    }
    return found;
}
// CODE 2 $6B36: can Sammy climb down a ladder here? Standing at its top he is lined up on it; then the middle of him
// must be over its middle, with his feet above its bottom floor
static bool climbDownCheck(const Level& L, Sammy& s) {
    bool found = false;
    for (size_t i = 0; i < L.ladders.size() && !found; i++) {
        const Ladder& d = L.ladders[i]; if (d.top < 0 || d.bot < 0) continue;
        int x = (int)std::lround(d.x), ty = ladderTopY(L, d), by = ladderBotY(L, d);
        if (sect(mkRect(x, ty - 10, x + 18, ty), s.r) && s.st == 0) { int w = s.r.r - s.r.l; s.r.l = x + 3; s.r.r = s.r.l + w; }
        QR mid = mkRect(s.r.l + 3, s.r.t, s.r.r - 3, s.r.b); if (s.st != 0) { mid.l -= 2; mid.r += 2; }
        if (sect(mid, mkRect(x + 9, ty - 2, x + 10, by)) && s.r.b < by) { s.jt = (int)i + 1; found = true; }   // (its middle, top to bottom)
    }
    return found;
}
static const Ladder* ladderOf(const Level& L, int i) { return i >= 0 && i < (int)L.ladders.size() ? &L.ladders[i] : nullptr; }
// CODE 6 $3FF8: off the end of the ladder, onto its floor
static void ladderOff(const Level& L, Sammy& s) {
    int h = s.r.b - s.r.t; const Ladder* d = ladderOf(L, s.plat);
    if (d) {
        int ty = ladderTopY(L, *d), by = ladderBotY(L, *d);
        if (s.r.b < ty) { s.r.b = (short)ty; s.r.t = (short)(ty - h); }
        else if (s.r.b > by) { s.r.b = (short)by; s.r.t = (short)(by - h); }
        if (s.st == 22) { s.plat = d->top; s.pk = PK_FLOOR; }
        if (s.st == 23) { s.plat = d->bot; s.pk = PK_FLOOR; }
    }
    SFR(s, 1, 207, 4, 218, 48, 0, 0, 0, 0);
    s.st = 26; s.held = true; s.onPlat = true;
}
static void keyRelease(Sammy& s) {                                // CODE 2 $6CEE / $6D1C
    s.held = false;
    if (!s.jumpBuf && s.st == 5) s.st = 6;
}

// ---------- the aim (CODE 5 $633A): while aiming, the arm follows the pointer one step a tick ----------
static int aimGroup(int band) { return band <= 3 ? 1 : band <= 7 ? 2 : band <= 11 ? 3 : band <= 14 ? 4 : 5; }

// ---------- the state machine (CODE 6 $41FC) ----------
static void states(const Level& L, Sammy& s, const Params& P) {
    if ((s.st == 1 || s.st == 55) && s.sub == 2) s.sounds.push_back(398);   // the teleporter's beam (CODE 6 $41F8 -> CODE 3 $D0E)
    if (s.onLift) if (const LiftRT* d = liftOf(s)) {             // riding a lift: across, he moves with it; up and down,
        if (d->wheel >= 0) { s.r.l += d->cdx; s.r.r += d->cdx;     // (a carousel's: carried across with it, and up and down)
            if (!s.rotor) { int h = s.r.b - s.r.t; s.r.b = (short)(d->r.t + 1); s.r.t = (short)(s.r.b - h); } }
        else if (d->horiz) { s.r.l += d->speed; s.r.r += d->speed; }  // his feet go 1 px into its top (not with the rotor up)
        else if (!s.rotor) { int h = s.r.b - s.r.t; s.r.b = (short)(d->r.t + 1); s.r.t = (short)(s.r.b - h); }
    }
    if (s.st == 0 && s.ammo > 0) { s.st = 12; s.sub = 1; }       // CODE 2 $7A28: standing with rocks, Sammy raises his arm
    static const short throwX[5][7] = {{151, 163, 175, 163, 151, 139, 11}, {339, 355, 371, 355, 339, 323, 15},
                                       {205, 223, 241, 223, 205, 187, 17}, {275, 291, 307, 291, 275, 259, 15}, {103, 115, 127, 115, 103, 91, 11}};
    static const short aimX[5] = {139, 323, 187, 259, 91}, aimW[5] = {11, 15, 17, 15, 11};
    const int g = aimGroup(s.aim) - 1;
    switch (s.st) {
    case 0:                                                       // standing (no rocks): looks round now and then
        s.jumpBuf = false;                                        // (CODE 6 $4F68)
        switch (s.sub) {
        case 1: SFR(s, 2, kStand, 0, 0, 0, 0); break;
        case 2: SFR(s, 3, 0, 49, 12, 93, 0, 0, 0, 0); break;
        case 3: SFR(s, 4, 13, 49, 25, 93, 0, 0, 0, 0); break;
        case 4: SFR(s, 5, 26, 49, 38, 93, 0, 0, 0, 0); break;
        case 5: SFR(s, 6, 39, 49, 51, 93, 0, 0, 0, 0); break;
        case 6: SFR(s, 7, 52, 49, 64, 93, 0, 0, 0, 0); break;
        case 7: SFR(s, 8, 65, 49, 77, 93, 0, 0, 0, 0); break;
        case 8: SFR(s, 9, kStand, 0, 0, 0, 0); break;
        case 36: SFR(s, 1, kStand, 0, 0, 0, 0); break;
        default: if (s.sub >= 9 && s.sub <= 35) SFR(s, s.sub + 1, kStand, 0, 0, 0, 0); else { SFR(s, 1, kStand, 0, 0, 0, 0); } break;
        }
        if (s.dieFlag) { s.st = 30; s.sub = 1; }                  // standing at last: now he dies
        break;
    case 1: {                                                     // appearing (CODE 6 $56D0): one more line of him a tick
        int k = s.sub;
        SFR(s, k + 1, 78, 93 - k, 90, 93, 0, -1, 0, 0);
        if (s.sub > 43) { s.fr.t = s.fr.b - 44; s.r.t = s.r.b - 44; }
        if (s.sub == 44) { s.st = 0; s.sub = 1; }
        break;
    }
    case 20: case 25:                                             // turning to get on a ladder (CODE 6 $54AE)
        switch (s.sub) {
        case 1: {
            s.plat = s.jt - 1; s.pk = PK_LADDER; int w = s.r.r - s.r.l; s.jt = w;
            if (const Ladder* d = ladderOf(L, s.plat)) { s.r.l = (short)(std::lround(d->x) + 3); s.r.r = (short)(s.r.l + w); }
            SFR(s, 2, 0, 4, 11, 48, 0, 0, -1, 0); break;
        }
        case 2: SFR(s, 3, 12, 4, 22, 48, 0, 0, -1, 0); break;
        case 3: SFR(s, 4, 23, 4, 34, 48, 0, 0, 1, 0); break;
        case 4: SFR(s, 1, 207, 4, 218, 48, 0, 0, 0, 0); s.st = !s.held ? 24 : s.st == 20 ? 22 : 23; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        break;
    case 21:                                                      // on a ladder, still (CODE 6 $5178)
        SFR(s, 1, 207, 4, 218, 48, 0, 0, 0, 0);
        if (s.dieFlag) s.st = 24;
        break;
    case 26:                                                      // at the end of the ladder (CODE 6 $51AA)
        SFR(s, 1, 207, 4, 218, 48, 0, 0, 0, 0); s.st = 24;
        break;
    case 22: case 23: {                                           // climbing up / down: 16 px a climb (CODE 6 $51D4)
        const int dir = s.st == 22 ? -1 : 1;
        switch (s.sub) {
        case 1: SFR(s, 2, 219, 4, 230, 47, 0, 1, 0, 0); if (!s.held) s.st = 21; break;
        case 2: SFR(s, 3, 231, 4, 242, 46, 0, 1, 0, 0); break;
        case 3: SFR(s, 4, 243, 4, 254, 44, 0, 2, 0, 0); break;
        case 4: SFR(s, 5, 231, 4, 242, 46, 0, -2, 0, 0); break;
        case 5: SFR(s, 6, 219, 4, 230, 47, 0, -1, 0, 0); break;
        case 6: SFR(s, 7, 207, 4, 218, 48, 0, -1, 0, 0); s.r.t += 4 * dir; s.r.b += 4 * dir; break;
        case 7: case 8: case 9: case 10: case 11: case 12:
            SFR(s, s.sub + 1, 207, 4, 218, 48, 0, 0, 0, 0); s.r.t += 2 * dir; s.r.b += 2 * dir; break;
        case 13: {
            bool up = climbUpCheck(L, s, true), down = climbDownCheck(L, s);   // (both always worked out)
            if ((s.st == 22 && up) || (s.st == 23 && down && !s.dieFlag)) SFR(s, 1, 207, 4, 218, 48, 0, 0, 0, 0);
            else ladderOff(L, s);
            if (s.dieFlag) { SFR(s, 1, 207, 4, 218, 48, 0, 0, 0, 0); s.st = 26; }
            break;
        }
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        if (s.st == 22 || s.st == 23) {                           // past either end: off the ladder
            if (const Ladder* d = ladderOf(L, s.plat)) {
                if (s.r.b < ladderTopY(L, *d)) ladderOff(L, s);
                else if (s.r.b > ladderBotY(L, *d)) ladderOff(L, s);
            }
        }
        break;
    }
    case 24:                                                      // turning away from the ladder (CODE 6 $55E4)
        switch (s.sub) {
        case 1: SFR(s, 2, 23, 4, 34, 48, 0, 0, 0, 0); break;
        case 2: SFR(s, 3, 12, 4, 22, 48, 0, 0, -1, 0); break;
        case 3: SFR(s, 4, 0, 4, 11, 48, 0, 0, 1, 0); break;
        case 4: SFR(s, 1, kStand, 0, 0, 1, 0); s.st = s.dieFlag ? 10 : 0; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        break;
    case 80:                                                      // reading a sign: turns to face it (CODE 6 $429C)
        switch (s.sub) {
        case 1: SFR(s, 2, 0, 4, 11, 48, 0, 0, -1, 0); break;
        case 2: SFR(s, 3, 12, 4, 22, 48, 0, 0, -1, 0); break;
        case 3: SFR(s, 4, 23, 4, 34, 48, 0, 0, 1, 0); break;
        case 4: SFR(s, 5, 23, 4, 34, 48, 0, 0, 0, 0); s.signNow = s.signIdx; break;   // (CODE 7 $3784: the message, after his move; the game waits)
        case 5: SFR(s, 6, 12, 4, 22, 48, 0, 0, -1, 0); break;
        case 6: SFR(s, 7, 0, 4, 11, 48, 0, 0, 1, 0); break;
        case 7: SFR(s, 1, 78, 49, 90, 93, 0, 0, 1, 0); s.st = 0; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        break;
    case 50: case 60:                                             // reaching up to the teleporter (CODE 6 $43D4)
        switch (s.sub) {
        case 1: SFR(s, 2, 139, 49, 150, 93, 0, 0, -1, 0); break;
        case 2: SFR(s, 3, 345, 0, 356, 44, 0, 0, 0, 0); break;
        case 3: SFR(s, 4, 356, 0, 367, 45, 0, -1, 0, 0); break;
        case 4: SFR(s, 5, 367, 0, 378, 48, 0, -3, 0, 0); break;
        case 5: SFR(s, 6, 386, 0, 397, 51, 0, -3, 0, 0); break;
        case 6: SFR(s, 7, 386, 52, 397, 106, 0, -3, 0, 0); break;
        case 7: SFR(s, 8, 386, 52, 397, 106, 0, 0, 0, 0); break;
        case 8: SFR(s, 9, 386, 52, 397, 106, 0, 0, 0, 0); break;
        case 9: SFR(s, 10, 386, 0, 397, 51, 0, 3, 0, 0); break;
        case 10: SFR(s, 11, 367, 0, 378, 48, 0, 3, 0, 0); break;
        case 11: SFR(s, 12, 356, 0, 367, 45, 0, 3, 0, 0); break;
        case 12: SFR(s, 13, 345, 0, 356, 44, 0, 1, 0, 0); break;
        case 13: SFR(s, 14, 139, 49, 150, 93, 0, 0, 0, 0); break;
        case 14: SFR(s, 1, kStand, 0, 0, 1, 0); s.st = s.st == 50 ? 55 : 0; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        break;
    case 55:                                                      // beaming away, head first (CODE 6 $5760)
        // which teleporter is jt's: the down key here can find a ladder and put its number there instead (Sammy
        // does that too). Number 1 is the start, where there's no way in: he just stands, then gives up
        if (s.jt == 1) { SFR(s, s.sub + 1, kStand, 0, 0, 0, 0); if (s.sub == 45) s.st = 0; break; }
        if (s.jt >= 2 && s.jt - 2 < (int)s.teleporters.size()) s.termIdx = s.jt - 2;
        if (s.sub < 44) SFR(s, s.sub + 1, 78, s.sub + 49, 90, 93, 0, 1, 0, 0);
        else {
            if (s.sub != 50 && s.sub != 51) s.sub++;
            s.fr = mkRect(0, 0, 0, 0); s.r = mkRect(s.r.l, s.r.t, s.r.l, s.r.t);
        }
        if (s.sub == 50) {                                        // gone: off to where it leads
            s.teleportNow = true;
            // (Sammy says "All right!" (450) here, as each teleporter took him to a new screen. Quagmire 3 leaves it
            // out: its teleporters in a level are quiet, and so is the exit)
        }
        break;
    case 32: {                                                    // (Quagmire 3) the blue hunter pulls itself together:
        // Sammy's dying backwards - in pieces for 12 ticks, then his pictures 9 to 1, each undoing its move, then standing
        static const short F[10][4] = {{0}, {255, 0, 267, 46}, {268, 0, 280, 48}, {255, 0, 267, 46}, {281, 0, 295, 45}, {296, 0, 311, 39},
                                       {312, 0, 328, 28}, {329, 0, 345, 21}, {329, 22, 345, 39}, {312, 29, 328, 46}};
        static const short D[10][4] = {{0}, {0, -2, 0, 0}, {0, -2, 0, 0}, {0, 2, 0, 0}, {0, 1, 2, 0}, {0, 6, 1, 0},
                                       {0, 11, 1, 0}, {0, 7, 0, 0}, {0, 4, 0, 0}, {0, 0, 0, 0}};
        auto undo = [&](int k) { s.r.l -= D[k][0]; s.r.t -= D[k][1]; s.r.r -= D[k][2]; s.r.b -= D[k][3]; };
        if (s.sub <= 12) { s.fr = mkRect(F[9][0], F[9][1], F[9][2], F[9][3]); s.sub++; }
        else if (s.sub <= 20) { int k = 8 - (s.sub - 13); undo(k + 1); s.fr = mkRect(F[k][0], F[k][1], F[k][2], F[k][3]); s.sub++; }
        else { undo(1); s.fr = kStand; s.st = 0; s.sub = 1; }
        break;
    }
    case 30:                                                      // dying (CODE 6 $4D5E): falls apart, then a life is lost
        switch (s.sub) {
        case 1: SFR(s, 2, 255, 0, 267, 46, 0, -2, 0, 0); break;
        case 2: SFR(s, 3, 268, 0, 280, 48, 0, -2, 0, 0); break;
        case 3: SFR(s, 4, 255, 0, 267, 46, 0, 2, 0, 0); break;
        case 4: SFR(s, 5, 281, 0, 295, 45, 0, 1, 2, 0); break;
        case 5: SFR(s, 6, 296, 0, 311, 39, 0, 6, 1, 0); break;
        case 6: SFR(s, 7, 312, 0, 328, 28, 0, 11, 1, 0); break;
        case 7: SFR(s, 8, 329, 0, 345, 21, 0, 7, 0, 0); break;
        case 8: SFR(s, 9, 329, 22, 345, 39, 0, 4, 0, 0); break;
        case 9: SFR(s, 10, 312, 29, 328, 46, 0, 0, 0, 0); break;
        case 21: s.lifeLost = true; break;
        default:
            if (s.sub >= 10 && s.sub <= 20) SFR(s, s.sub + 1, 312, 29, 328, 46, 0, 0, 0, 0);
            else { SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; }
            break;
        }
        break;
    case 45: {                                                    // bending down to pick something up (CODE 6 $4644)
        static const short px[] = {0, 0, 11, 22, 33, 44, 55, 66, 77, 88};      // pictures for subs 2..10 (x of a 11 px frame)
        int k = s.sub;
        if (k == 1) SFR(s, 2, 91, 49, 102, 93, 0, 0, -1, 0);
        else if (k >= 2 && k <= 10) SFR(s, k + 1, px[k - 1], 94, px[k - 1] + 11, 138, 0, 0, 0, 0);
        else if (k == 11) { SFR(s, 12, 77, 94, 88, 138, 0, 0, 0, 0); s.pickNow = true; }   // the item is taken now
        else if (k >= 12 && k <= 18) { int x = 66 - (k - 12) * 11; SFR(s, k + 1, x, 94, x + 11, 138, 0, 0, 0, 0); }
        else if (k == 19) SFR(s, 20, 91, 49, 102, 93, 0, 0, 0, 0);
        else if (k == 20) { SFR(s, 1, kStand, 0, 0, 1, 0); s.st = 0; }
        else { SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; }
        break;
    }
    case 3: case 4:                                               // turning round
        switch (s.sub) {
        case 1: SFR(s, 2, 0, 4, 11, 48, 0, 0, -1, 0); break;
        case 2: SFR(s, 3, 12, 4, 22, 48, 0, 0, -1, 0); break;
        case 3: SFR(s, 4, 23, 4, 34, 48, -1, 0, 0, 0); break;
        case 4: SFR(s, 5, 12, 4, 22, 48, 1, 0, 0, 0); s.face = s.face ? 0 : 1; break;
        case 5: SFR(s, 6, 0, 4, 11, 48, 0, 0, 1, 0); break;
        case 6: SFR(s, 1, kStand, 0, 0, 1, 0); s.st = s.held ? 5 : 0; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        break;
    case 5: {                                                     // rolling
        int d;
        switch (s.sub) {
        case 1: s.sounds.push_back(428 | kSndIfNoPri3); SFR(s, 2, 35, 4, 46, 48, 0, 0, -1, 0); break;   // (the rolling sound,
        case 2: SFR(s, 3, 47, 4, 59, 48, -1, 0, 0, 0); break;                                            //  unless a priority-3
        case 3: SFR(s, 4, 96, 4, 113, 48, -4, 0, 1, 0); break;                                           //  sound is playing)
        case 4: s.sounds.push_back(428 | kSndIfNoPri3); SFR(s, 5, 78, 4, 95, 48, 2, 0, 2, 0); break;
        case 5: updateSpeed(L, s, P); d = rollStep(s); SFR(s, 6, 60, 4, 77, 48, d, 0, d, 0);
                if (s.jumpBuf) { s.jumpBuf = false; if (s.kJump || s.jumpQ > 0) keyJump(L, s, P); s.jumpQ = 0; s.stackJunk = true; }   // (only if the key
                                                                    //  is still down; Quagmire 3: or a tap waits, jumpHold)
                break;
        case 6: updateSpeed(L, s, P); d = rollStep(s); s.sounds.push_back(428 | kSndIfNoPri3); SFR(s, 7, 60, 4, 77, 48, d, 0, d, 0); break;
        case 7: updateSpeed(L, s, P); d = rollStep(s); s.sounds.push_back(428 | kSndIfNoPri3); SFR(s, 8, 78, 4, 95, 48, d, 0, d, 0); break;
        case 8: updateSpeed(L, s, P); d = rollStep(s); s.sounds.push_back(428 | kSndIfNoPri3); SFR(s, 6, 96, 4, 113, 48, d, 0, d, 0); break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        if (s.st == 11) {                                         // a buffered jump took off: the end of the roll still
            if (offEdge(L, s) || s.dieFlag) s.st = 6;             // runs, as in Sammy (about to die: he stops instead)
            s.stackJunk = false;
            if (!s.kLeft && !s.kRight) keyRelease(s);
            break;
        }
        {
            bool edge = offEdge(L, s); s.stackJunk = false;
            if (edge) s.edgeT = 0;
            if (edge && s.st == 5 && s.mult > 1.05f) {           // Quagmire 3: fast enough to fly off the end
                // leaves the floor at its angle: a ramp's lip throws him up, a level end sends him straight on
                s.st = 11; s.sub = 10; s.jt = launchJt(L, s); s.launched = true; s.jumped = false;
                break;
            }
            if (edge || s.dieFlag) s.st = 6;                      // Sammy: stops at the edge (or to die), then drops
            if (!s.kLeft && !s.kRight) keyRelease(s);             // neither way held: he stops (CODE 6 $5BEE)
        }
        break;
    }
    case 6:                                                       // stopping
        if (s.sub > 6) s.sub = 6;
        switch (s.sub) {
        case 6: SFR(s, 5, 78, 4, 95, 48, 2, 0, 2, 0); break;
        case 5: SFR(s, 4, 96, 4, 113, 48, 1, 0, 1, 0); break;
        case 4: SFR(s, 3, 47, 4, 59, 48, 4, 0, -1, 0); break;
        case 3: SFR(s, 2, 35, 4, 46, 48, 1, 0, 0, 0); break;
        case 2: SFR(s, 1, kStand, 0, 0, 1, 0); s.st = 0; if (offEdge(L, s)) s.st = 10; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        s.mult = 1; s.fracX = 0;
        break;
    case 7:                                                       // jumping straight up
        if (s.sub == 1) { s.sub = 10; s.jt = 1; s.sounds.push_back(426); }
        if (s.sub == 10) {
            int dy = arcDy(s.jt);
            SFR(s, 10, kStand, 0, dy, 0, dy);
            s.jt++; s.lastDy = s.r.b - s.pr.b;
            if (landed(L, s)) { s.sub = 11; s.jt = rampLanding(L, s, P) ? 0 : s.lastDy; }
            if (s.r.t > kLevelH) { s.sub = 3; s.st = 10; s.sounds.push_back(413); }
        } else if (s.sub == 11) {
            if (s.jt > 12 && !s.onBar) s.health -= 6 * s.jt;      // (no harm catching a bar)
            else if (gLandClunk && s.jt > 6 && !s.onBar) s.sounds.push_back(415 | kSndSoft);   // (Quagmire 3: the weight of him landing)
            SFR(s, 16, 114, 4, 126, 47, 0, 1, 0, 0);
        } else if (s.sub == 16) { s.st = 0; SFR(s, 1, kStand, 0, -1, 0, 0); s.held = false; }
        else { SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; }
        break;
    case 10:                                                      // falling (rolled off an edge)
        if (s.sub == 1) { if (s.health > -1) s.dieFlag = false; s.jt = 10; SFR(s, 2, kStand, 0, 0, 0, 0); }
        else if (s.sub == 2) {
            int dy = arcDy(s.jt);
            SFR(s, 2, kStand, 0, dy, 0, dy);
            s.jt++; s.lastDy = s.r.b - s.pr.b;
            if (landed(L, s)) {
                bool ramp = rampLanding(L, s, P);
                s.held = false; s.st = 7; s.sub = 11; s.jt = ramp ? 0 : s.lastDy;
            }
            else if (s.r.t > kLevelH) { s.sub = 3; s.sounds.push_back(413); }
        } else if (s.sub == 3) {                                  // fallen off the screen: health drains away
            s.dieFlag = true; s.health -= 7; SFR(s, 3, kStand, 0, 0, 0, 0);
            if (s.health <= 0) s.sub = 11;
        } else if (s.sub == 11) s.lifeLost = true;                // then a life is lost
        else { SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; }
        break;
    case 11:                                                      // jumping from a roll
        if (s.sub == 1) { s.sub = 10; s.jt = s.jumpJt; s.sounds.push_back(426); }
        if (s.sub == 10) {
            int d = rollStep(s), dy = arcDy(s.jt);
            SFR(s, 10, 60, 4, 77, 48, d, dy, d, dy);
            s.jt++; s.lastDy = s.r.b - s.pr.b;
            if (landed(L, s)) {
                s.sub = 11; s.launched = false;
                const bool ramp = rampLanding(L, s, P);
                if (!ramp && s.jt - 6 > 21 && !s.onBar) s.health -= (s.jt - 6) * 3;
                else if (gLandClunk && !ramp && s.lastDy > 6 && !s.onBar) s.sounds.push_back(415 | kSndSoft);   // (Quagmire 3: the weight of him landing)
            }
            if (s.r.t > kLevelH) { s.sub = 3; s.st = 10; s.sounds.push_back(413); }
        } else if (s.sub == 11) SFR(s, 16, 153, 4, 170, 47, 3, 1, 3, 0);
        else if (s.sub == 16) {
            if (s.held) { SFR(s, 10, 60, 4, 77, 48, 4, -1, 4, 0); s.sub = 6; s.st = 5; s.jumpBuf = false; }
            else { SFR(s, 16, 60, 4, 77, 48, 4, -1, 4, 0); s.st = 6; }
        } else { SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; }
        if (s.sub > 10 && s.onLift && s.sub <= 16) SFR(s, s.sub, s.fr, -2, 0, -2, 0);   // landing on a lift: 2 px less slide
        s.sounds.push_back(428 | kSndIfNoPri3);                   // (the wheel keeps its rolling sound going, CODE 6 $6C06)
        break;
    case 12: {                                                    // raising the arm to aim
        static const short dr[5] = {-1, 3, 5, 3, -1};
        SFR(s, 1, aimX[g], 49, aimX[g] + aimW[g], 93, 0, 0, dr[g], 0); s.st = 13; s.prevAimGroup = g;
        break;
    }
    case 13: SFR(s, 1, aimX[g], 49, aimX[g] + aimW[g], 93, 0, 0, 0, 0); break;   // aiming
    case 14: {                                                    // throwing
        int k = std::max(1, std::min(6, (int)s.sub));
        SFR(s, k + 1, throwX[g][k - 1], 49, throwX[g][k - 1] + throwX[g][6], 93, 0, 0, 0, 0);
        if (s.sub == 4) s.sounds.push_back(427);
        if (s.sub == 7) {
            s.sub = 1; s.st = 13;
            s.throwNow = true; s.thrown = aimedRock(s);          // CODE 2 $755E: the rock leaves his hand (Quagmire 3: with shot
                                                                 //  power, as in the Quagmire ports, and the sniper's)
            if (s.ammo <= 1) s.st = 15;                          // (the rock is counted off when it is thrown)
        }
        break;
    }
    case 15: {                                                    // lowering the arm
        static const short dr[5] = {1, -3, -5, -3, 1};
        SFR(s, 1, kStand, 0, 0, dr[g], 0); s.st = 0;
        break;
    }
    case 16: case 17: {                                           // the arm moves to the next aim
        static const short up[5] = {-4, -2, 2, 4, 0}, down[5] = {0, 4, 2, -2, -4};
        SFR(s, 1, aimX[g], 49, aimX[g] + aimW[g], 93, 0, 0, s.st == 16 ? up[g] : down[g], 0); s.st = 13;
        break;
    }
    case 40:                                                      // ducking
        switch (s.sub) {
        case 1: SFR(s, 2, 99, 94, 111, 136, 0, 2, 0, 0); break;
        case 2: SFR(s, 3, 111, 94, 123, 133, 0, 3, 0, 0); break;
        case 3: SFR(s, 4, 123, 94, 135, 129, 0, 4, 0, 0); break;
        case 4: SFR(s, 5, 135, 94, 147, 124, 0, 5, 0, 0); break;
        case 5: SFR(s, 6, 147, 94, 159, 120, 0, 4, 0, 0); break;
        case 6: SFR(s, 7, 159, 94, 171, 117, 0, 3, 0, 0); break;
        case 7: SFR(s, 7, 159, 94, 171, 117, 0, 0, 0, 0); if (s.health <= 0) s.st = 41; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        break;
    case 41:                                                      // standing up again
      for (int rep = (s.isTwin || (gBarFall && s.onBar && s.dieFlag)) ? 6 : 1; rep > 0 && s.st == 41; rep--) {   // (a red twin stands up all at once;
                                                                    //  so does he, struck down ducked on a bar: he lets go at once)
        switch (s.sub) {
        case 2: SFR(s, 1, kStand, 0, -2, 0, 0); s.st = 0; break;
        case 3: SFR(s, 2, 99, 94, 111, 136, 0, -3, 0, 0); break;
        case 4: SFR(s, 3, 111, 94, 123, 133, 0, -4, 0, 0); break;
        case 5: SFR(s, 4, 123, 94, 135, 129, 0, -5, 0, 0); break;
        case 6: SFR(s, 5, 135, 94, 147, 124, 0, -4, 0, 0); break;
        case 7: SFR(s, 6, 147, 94, 159, 120, 0, -3, 0, 0); break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
      }
        break;
    case 46:                                                      // no gas for the rotor: a shrug
        switch (s.sub) {
        case 1: SFR(s, 2, 255, 0, 267, 46, 0, -2, 0, 0); break;
        case 2: SFR(s, 3, 268, 0, 280, 48, 0, -2, 0, 0); break;
        case 3: SFR(s, 4, 255, 0, 267, 46, 0, 2, 0, 0); break;
        case 4: SFR(s, 1, kStand, 0, 2, 0, 0); s.st = 0; break;
        default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
        }
        break;
    default: SFR(s, 1, kStand, 0, 0, 0, 0); s.st = 0; break;
    }
}

// ---------- the rotor (CODE 3 $1136 and the keys): unfolds from standing, flies Sammy, uses gas ----------
static void rotorTick(Sammy& s) {
    if (s.invinc) {                                               // invincible: counts down (not while he uses a teleporter)
        if (s.st != 50 && s.st != 60 && s.st != 55) s.invT--;
        if (s.invT < 50 && (s.invT + 5) % 16 == 0) s.sounds.push_back(434);
        if (s.invT >= 1000) s.invT -= 1000;
        if (s.invT <= 0) { s.invinc = false; s.invT = -5; }
    } else if (s.invT == -5) s.invT = 0;                          // (the next tick the count is back at 0)
    if (s.rotor) {
        s.rsub = s.rsub >= 29 ? 20 : s.rsub + 1;                 // the blades: pictures 20..29 round and round
        if (s.rsub == 25) { s.gas -= 2; s.sounds.push_back(460); }
        if (s.gas <= 0) s.rst = 10;
        if ((s.rsub == 21 && s.rst == 10) || s.st == 30) {       // folds away (or he died): Sammy falls
            s.rotor = false; s.rsub = 17; s.events |= EV_ROTOR_OFF;
            if (s.face == 0) s.r.l = s.r.r - 12; else s.r.r = s.r.l + 12;
            s.r.t -= 1; s.r.b -= 1;
            s.st = 10; s.sub = 1;
        }
    } else if (s.runfold) {                                      // unfolding (1..7) or folding (17..10)
        if (s.rsub == 1) s.sounds.push_back(447);                // (their sounds, CODE 3 $180C)
        if (s.rsub == 16) s.sounds.push_back(439);
        if (s.rsub < 10) s.rsub++; else s.rsub--;
        if (s.rsub == 7) { s.rotor = true; s.rsub = 20; s.events |= EV_ROTOR_ON; }
        else if (s.rsub == 10) { s.runfold = false; s.rsub = 0; }
    }
}
// (Quagmire 3) mode 0: Sammy's Q, all of it; 1: the Switch's X, all but the rotor; 2: the Switch's L3, only the rotor
static void keyExtra(Sammy& s, int mode = 0) {                    // CODE 2 $7126 (the "extra" key, Q)
    bool done = false;
    if (mode == 2) goto rotorKey;                                // (the rotor's own button: straight to the rotor)
    {
    QR zone = mkRect(s.r.l + 5, s.r.b - 60, s.r.r - 5, s.r.b);      // (over his head)
    // the code lock: standing in front of one of its buttons, he presses it
    if (s.lockOn && !s.rotor && s.health > 0 && s.st == 0 && s.plat == s.lockFloor && s.onPlat && s.lockT == 0) {
        for (size_t k = 0; k < s.lockBtns.size() && !done; k++) {
            if (!sect(zone, s.lockBtns[k])) continue;
            s.st = 60; s.sub = 1; int w = s.r.r - s.r.l; s.lockBtn = (int)k + 1; s.lockT = 1;
            if (s.face == 1) { s.r.l = s.lockBtns[k].l; s.r.r = (short)(s.r.l + w); } else { s.r.r = s.lockBtns[k].r; s.r.l = (short)(s.r.r - w); }
            done = true;
        }
    }
    // under a teleporter's dome (not with the rotor out): use it
    if (!s.rotor && s.health > 0 && s.st == 0) {
        for (size_t i = 0; i < s.teleporters.size(); i++)
            if (!done && s.teleporters[i].r > s.teleporters[i].l && sect(s.teleporters[i], zone)) { s.st = 50; s.sub = 1; s.termIdx = (int)i; s.jt = (int)i + 2; done = true; }   // (jt: Sammy's teleporter number; 1 is the start)
    }
    // next to a sign: read it
    if (!done && !s.rotor && s.health > 0 && s.st == 0) {
        for (size_t i = 0; i < s.signs.size() && !done; i++) {
            if (s.plat != s.signFloor[i]) continue;
            if (!sect(narrowed(s, s.r), s.signs[i])) continue;
            s.st = 80; s.sub = 1; s.signIdx = (int)i; done = true;
        }
    }
    // (Quagmire 3) facing a white twin, close by on his floor: he asks his question (as a sign, read the same way)
    if (!done && !s.rotor && s.health > 0 && s.st == 0 && s.onPlat) {
        for (size_t i = 0; i < s.ghosts.size() && !done; i++) {
            const QR& g = s.ghosts[i]; if (s.plat != s.ghostFloor[i] || g.b <= s.r.t || g.t >= s.r.b) continue;
            int gap = s.face == 1 ? g.l - s.r.r : s.r.l - g.r;
            if (gap < -3 || gap > 10) continue;
            s.signIdx = s.signNow = kQuizBase + s.ghostIdx[i]; done = true;   // (he stays as he is, facing him: no turning to read)
        }
    }
    // in the air (falling, or jumping): the arm goes up, to catch a bar
    if (!done && s.health > 0 && ((s.sub == 2 && s.st == 10) || (s.sub == 10 && s.st == 11) || (s.sub == 10 && s.st == 7)) && !s.armUp && !s.onBar) {
        s.armT = 1; s.armR = mkRect(s.r.l, s.r.t - 5, s.r.r, s.r.t); done = true; s.armUp = true;
    }
    // hanging from a bar: let go (he drops)
    if (!done && s.health > 0 && s.st == 0 && s.onBar && barHeld(s)) done = true;   // (Quagmire 3: just caught, he holds on)
    if (!done && s.health > 0 && s.st == 0 && s.onBar) {
        s.onBar = false; if (s.armT < 20) s.armT += 20;
        s.st = 7; s.sub = 10; s.jt = 9; done = true; s.sounds.push_back(455);
    }
    // standing over an item: bend down and pick it up
    if (!done && s.st == 0) {
        QR pz = mkRect(s.r.l - gPickReach, s.r.b - 60, s.r.r + gPickReach, s.r.b);   // (Quagmire 3: a little wider than Sammy's own)
        for (size_t i = 0; i < s.pickable.size() && !done; i++)
            if (s.pickable[i].r > s.pickable[i].l && sect(s.pickable[i], pz)) { s.st = 45; s.sub = 1; s.pickItem = (int)i; done = true; }
    }
    }
rotorKey:
    // the rotor: unfold it (with more than 6 gas), or fold it away
    if (!done && s.st == 0 && mode != 1) {
        if (!s.runfold && s.gas > 6) { s.runfold = true; s.rotor = false; s.rsub = 1; s.rst = 2; done = true; }
        else if (s.runfold && s.rotor) { s.rst = 10; done = true; }
    }
    if (!done && !s.onBar && !s.runfold && s.st == 0) { s.st = 46; s.sub = 1; }   // nothing to do: a shrug
}

// CODE 6 $4102, after the state machine: the arm (up for 11 ticks at most; once he has landed it comes down over 11
// ticks), and hanging from a bar his head stays 5 px under it
static void armAndBar(Sammy& s) {
    if (s.lifeLost) return;                                       // (Sammy loses the life inside his state machine, which puts the arm down first)
    if (!s.onBar && s.armUp) {
        if (s.armT >= 20) { s.armT--; if (s.armT == 20) { s.armUp = false; s.pr.t -= 1; } }
        else { s.armT += gArmStep; if (s.armT > 11) s.armT = 11; }   // (Quagmire 3: faster, gArmStep 3)
    } else if (s.onBar && s.plat >= 0 && s.plat < (int)s.bars.size()) {
        int h = s.r.b - s.r.t; s.r.t = (short)(std::lround(s.bars[s.plat].y) + 5); s.r.b = (short)(s.r.t + h);
    }
}

// CODE 6 $6FA6 (with $6EEE): he can't pass through a wall (pushed out to the nearer side; not while setting off on a
// roll); flying with the rotor, nor through the ends of platforms, the edges of trapdoors, or the ends of lifts
static void pushOut(Sammy& s, QR box) {
    QR n = narrowed(s, s.r);
    if (!sect(n, box)) return;
    int sh = n.r > box.r ? box.r - n.l : n.l < box.l ? box.l - n.r : 0;
    s.r.l += sh; s.r.r += sh;
}
static void sidePush(const Level& L, Sammy& s) {
    for (auto& w : s.walls) {
        if (!w.on) continue;
        QR n = narrowed(s, s.r), box = mkRect(w.x, w.top, w.x + 8, w.bot);
        if (!sect(n, box) || !(s.st != 5 || s.sub > 5)) continue;
        int sh = n.r > box.r ? box.r - n.l : n.l < box.l ? box.l - n.r : 0;
        s.r.l += sh; s.r.r += sh;
    }
    if (!s.rotor) return;
    for (size_t i = 0; i < L.floors.size(); i++) {
        int l, r, yl, yr; if (!floorSpan(L.floors[i], l, r)) continue;
        if (!floorY(L.floors[i], (float)l, yl) || !floorY(L.floors[i], (float)r, yr)) continue;
        auto box = [&](int x, int y1) { return mkRect(x + 1, y1, x + 7, y1 + 10 + 3); };
        pushOut(s, box(l, yl)); pushOut(s, box(r - 10, yr));
        for (size_t k = 0; k < 3; k++) {                              // (each trapdoor slot, used or not)
            if (gTrapFix && !(i < s.trapX.size() && k < s.trapX[i].size())) continue;   // (Quagmire 3: an unused slot sits at x 0, so it
                                                                                          //  stopped him flying across x -12 and 26: not there)
            float tx = i < s.trapX.size() && k < s.trapX[i].size() ? s.trapX[i][k] : 0;
            int x = (int)std::lround(tx), y = 0; if (!floorY(L.floors[i], (float)std::max(l, std::min(r, x)), y)) y = yl;
            pushOut(s, box(x - 13, y)); pushOut(s, box(x + 30 - 5, y));
        }
    }
    for (auto& d : s.lifts) {
        if (!d.on) continue;
        int y1 = d.r.t + (d.horiz ? 0 : 1), y2 = d.r.b, dx = d.horiz ? d.speed : 0;
        for (int x : {d.r.l + dx, d.r.r - 8 + dx}) pushOut(s, mkRect(x + 1, y1, x + 7, y2 + 3));
    }
}

// CODE 6 $4196: out of health, he dies as soon as he is standing (or straight away if he is)
static void deathCheck(Sammy& s) {
    if (s.health <= 0 && !s.dieFlag) {
        s.dieFlag = true;
        if (s.st == 0 && !(gBarFall && s.onBar)) { s.st = 30; s.sub = 1; s.sounds.push_back(410); }
        if (s.st == 40) s.st = 41;
    }
    if (s.st == 0 && s.dieFlag && gBarFall && s.onBar) {        // (Quagmire 3) on a bar: he lets go, and dies where he lands
        s.onBar = false; if (s.armT < 20) s.armT += 20; s.st = 7; s.sub = 10; s.jt = 9;
    }
    if (s.st == 0 && s.dieFlag) { s.st = 30; s.sounds.push_back(410); }
}

// CODE 2 $53B6, after the keys each tick: the status bar keeps health between 0 and 131 and gas between 0 and 655,
// and when the score shown changes, passing 10,000 or 20,000 gives an extra life
static void statusBar(Sammy& s) {
    if (s.health > kHealthMax) s.health = kHealthMax;
    if (s.health < 0 && s.health != -100) s.health = 0;
    if (s.gas > kGasMax) s.gas = kGasMax;
    if (s.gas < 0 && s.gas != -100) s.gas = 0;
    s.shownHealth = s.health;                                     // (CODE 2 $57F8)
    if (s.shownScore != s.score) {
        if ((s.score >= 10000 && s.shownScore < 10000) || (s.score >= 20000 && s.shownScore < 20000 && s.shownScore != -1)) { s.lives++; s.sounds.push_back(412); }
        s.shownScore = s.score;
    }
}

static void syncOld(Sammy& s);
// one of Sammy's ticks (30 a second), in the original's order (CODE 5 $6B96)
void sammyTick(const Level& L, Sammy& s, const Params& P, const Input& in) {
    gMomentum = P.momentum; gPickReach = P.pickReach; gBarHold = P.barHold; gLockFx = P.lockFx; gLandClunk = P.landClunk; gBarFall = P.barFall; gArmStep = P.armStep; gDuckFire = P.duckFire; gMineKills = P.mineKills; gBatHurt = P.batHurt; gTrapFix = P.trapFix; gJumpHold = P.jumpHold; gNoFlyer = P.noFlyer; gLockRandom = P.lockRandom;
    s.shotPower = in.power;
    if (s.sniper && in.snAim) {                                    // (Quagmire 3) the sniper's aim, any angle: aiming behind him, he turns
        s.snAng = in.snAng; s.snSet = true;
        const float c = std::cos(in.snAng);
        if ((s.st == 12 || s.st == 13) && std::fabs(c) > 0.05f) s.face = c > 0 ? 1 : 0;
    }
    s.pr = s.r;                                                   // where he was last drawn
    s.throwNow = false; s.lifeLost = false; s.pickNow = false; s.teleportNow = false; s.stackJunk = false;
    if (s.boost > 0) s.boost = std::max(0, s.boost - 2);
    if (s.edgeT < 99) s.edgeT++;
    if (gLockRandom && s.lockOn && !s.lockFresh && !s.lockOpened) {   // (Quagmire 3) a new code, each go at the level
        static std::mt19937 rnd((unsigned)std::random_device{}() ^ (unsigned)std::time(nullptr));
        const int n = (int)s.lockCode.size(), kinds = std::max(1, std::min((int)s.lockBtns.size(), L.lock.kinds));
        s.lockCode.clear(); for (int k = 0; k < n; k++) s.lockCode.push_back(1 + (int)(rnd() % (unsigned)kinds));
        s.lockIn.clear(); s.lockFresh = true;
    }
    const bool tapped = s.qJump || in.jumpPressed;                // (Quagmire 3: a fresh press, for jumpHold)
    const bool jump = in.jumpHeld || s.qJump, fire = in.fireHeld || s.qFire, extra = in.rotorHeld || s.qRotor, hat = in.hatHeld || s.qHat;
    if (!s.onBar) { s.barLock = 0; s.barFresh = true; }           // (Quagmire 3: the bar hold, counted down once a tick)
    else { if (s.barLock > 0) s.barLock--; if (!jump && !extra && !hat) s.barFresh = true; }
    s.qJump = s.qFire = s.qRotor = s.qHat = false;
    // the mouse button (CODE 5 $665E -> CODE 2 $7A28): raise the arm, or throw while aiming
    if (fire && s.fireOK && s.ammo > 0) {
        if (s.st == 0) { s.st = 12; s.sub = 1; }
        else if (s.st == 13) {
            s.st = 14; s.sub = 1;
            // all 5 rock slots in use: the oldest rock (slot 1) breaks up, to make room (CODE 2 $7A60)
            if (s.shots.size() >= 5 && s.shots[4].on && s.shots[0].st < 1000) {
                Shot& o = s.shots[0]; o.st = 1000; s.sounds.push_back(405);
                o.fr = mkRect(38, 46, 45, 51); o.r = mkRect(o.r.l - 2, o.r.t - 1, o.r.r + 1, o.r.b);
            }
        }
        else if (gDuckFire && s.st == 40 && s.sub == 7 && s.health > 0 && s.duckFireT == 0) {   // (Quagmire 3) ducked: a rock straight
            Sammy a = s; a.aim = kAimLevel; a.snSet = false; a.shotPower = 0;                  //  ahead from his gun, whatever the aim
            Shot t = aimedRock(a);
            const int l = s.face == 1 ? s.r.r + 1 : s.r.l - 5, tp = s.r.t + 9;               // (his gun, low in the ducked picture)
            t.r = mkRect(l, tp, l + 4, tp + 4); t.x = l + 2.0f; t.y = tp + 2.0f; if (t.precise) { t.fx = l + 2.0f; t.fy = tp + 2.0f; }
            if (s.shots.size() >= 5 && s.shots[4].on && s.shots[0].st < 1000) {               // (all 5 slots in use: the oldest breaks up)
                Shot& o = s.shots[0]; o.st = 1000; s.sounds.push_back(405);
                o.fr = mkRect(38, 46, 45, 51); o.r = mkRect(o.r.l - 2, o.r.t - 1, o.r.r + 1, o.r.b);
            }
            s.thrown = t; s.throwNow = true; s.sounds.push_back(427); s.duckFireT = 7;        // (as often as a throw from standing)
        }
    }
    if (s.duckFireT > 0) s.duckFireT--;
    // keys let go since the last tick (CODE 5 $689E), in key-code order (A, S, D, W)
    // the warp (CODE 5 $66DE): once a game, three rocks in the air thrown straight up or down, each at a different
    // place, send him to another teleporter (from the start, to the exit), 1 px over its floor
    if (!s.warpUsed && s.shots.size() >= 3) {
        const Shot &a = s.shots[0], &b = s.shots[1], &c = s.shots[2];
        if (a.on && b.on && c.on && a.dx == 0 && b.dx == 0 && c.dx == 0 && a.r.l != b.r.l && a.r.l != c.r.l && c.r.l != b.r.l) {
            s.warpUsed = true; s.sounds.push_back(414);
            int to = s.arriveNo == 2 ? 1 : 2;                         // (1 -> 2, 2 -> 1, 3 -> 2)
            Vec2 at;
            if (teleporterNo(L, to, at)) {
                int h = s.r.b - s.r.t, w = s.r.r - s.r.l;
                s.r.b = (short)(std::lround(floorUnder(L, at)) - 1); s.r.t = (short)(s.r.b - h);
                s.r.l = (short)(std::lround(at.x - 13.5f) + 5); s.r.r = (short)(s.r.l + w);
                s.arriveNo = to; s.arriveAt = at; s.hasArrive = true;
            }
        }
    }
    if (s.kLeft && !in.left) keyRelease(s);
    if (s.kDown && !in.down) {                                    // CODE 2 $6D4A
        if (s.st == 23 || s.st == 21 || s.st == 25) s.held = false;
        else if (s.st == 40) s.st = 41;
        if (s.st == 25) if (const Ladder* d = ladderOf(L, s.plat)) { s.plat = d->top; s.pk = PK_FLOOR; }
    }
    if (s.kRight && !in.right) keyRelease(s);
    if (s.kUp && !in.up) {                                        // CODE 2 $6C9E
        if (s.st == 20 || s.st == 21 || s.st == 22) s.held = false;
        if (s.st == 20) if (const Ladder* d = ladderOf(L, s.plat)) { s.plat = d->bot; s.pk = PK_FLOOR; }
    }
    // keys held (CODE 5 $6918), in the order of their key codes (A, S, D, Q, W, Space). While he aims, a key's own
    // routine doesn't run; instead it lowers his arm (up and down don't, while the rotor flies him)
    s.kJumpPrev = s.kJump; s.kJump = jump;
    auto key = [&](int k) {
        if (s.st != 13 || s.rotor) {
            if (s.health > 0) switch (k) {
                case 0: keyLeftRight(s, -1); break;
                case 1:                                           // CODE 2 $6F7C
                    if (s.rotor) { s.r.t += 2; s.r.b += 2; rotorFloor(L, s); }
                    else if (s.st != 10 && s.st != 7 && s.st != 11) {
                        if (climbDownCheck(L, s)) {
                            if (s.st == 0) { s.st = 25; s.held = true; s.sub = 1; }
                            else if (s.st == 21) { s.st = 23; s.held = true; s.sub = 1; }
                        } else if (s.st == 0) { s.st = 40; s.sub = 1; }
                    }
                    break;
                case 2: keyLeftRight(s, 1); break;
                case 3: keyExtra(s, in.qNoRotor ? 1 : 0); break;
                case 6: keyExtra(s, 2); break;
                case 4:                                           // CODE 2 $6DAA
                    if (s.rotor) { s.r.t -= 1; s.r.b -= 1; s.gas -= 1; rotorCeiling(L, s); }
                    else if (s.st != 10 && s.st != 7 && s.st != 11 && climbUpCheck(L, s, true)) {
                        if (s.st == 0) { s.st = 20; s.held = true; s.sub = 1; }
                        else if (s.st == 21) { s.st = 22; s.held = true; s.sub = 1; }
                    }
                    break;
                case 5: keyJump(L, s, P); break;
            }
        }
        if (s.st == 13 && s.health > 0) {
            bool ladder = climbUpCheck(L, s, false);              // (worked out for every key, as in Sammy)
            bool lowers = k == 0 || k == 2 || k == 3 || k == 5 || k == 6 || (k == 1 && !s.rotor) || (k == 4 && ladder && !s.rotor);
            if (lowers) s.st = 15;
        }
    };
    if (in.left) key(0);
    if (in.down) key(1);
    if (in.right) key(2);
    if (extra) key(3);
    if (hat) key(6);                                              // (Quagmire 3: the Switch's rotor button)
    if (in.up) key(4);
    if (jump) key(5);
    if (gJumpHold > 0 && s.health > 0 && !s.rotor) {               // (Quagmire 3) a tap while braking, turning round or setting off
        const bool waits = s.st == 3 || s.st == 4 || (s.st == 6 && s.edgeT > 8) || (s.st == 5 && s.sub <= 4);
        if (tapped && waits) s.jumpQ = gJumpHold;
        else if (s.jumpQ > 0) {
            if (s.st == 0) { if (!jump) keyJump(L, s, P); s.jumpQ = 0; }  // (stopped: up he goes)
            else if (s.st == 5 && s.sub <= 5) s.jumpBuf = true;     // (setting off: the roll's 5th step takes it, below)
            else if (s.st == 3 || s.st == 4) {}                        // (it waits out the turn: 6 steps)
            else if (s.st == 6) s.jumpQ--;                              // (and braking, for a moment)
            else s.jumpQ = 0;
        }
    }
    s.kLeft = in.left; s.kRight = in.right; s.kDown = in.down; s.kUp = in.up;
    statusBar(s);
    if (s.st == 13 && s.dieFlag) s.st = 15;
    deathCheck(s);
    const QR before = s.r;
    states(L, s, P);
    sidePush(L, s);
    armAndBar(s);
    if (s.health < s.shownHealth && s.st != 45 && !(s.st == 10 && s.sub == 3) && s.acidIn == 0) s.sounds.push_back(415);   // hurt (CODE 6 $7224)
    if (s.st == 0) s.r.r = s.r.l + 12;                            // standing, his box is always 12 wide (CODE 6 $7264)
    // Quagmire 3: on a sloping floor the wheel follows it; a steep step up stops Sammy like a wall
    const bool moving = s.st == 0 || s.st == 3 || s.st == 4 || s.st == 5 || s.st == 6;   // (only states that move him along)
    if (s.onPlat && !s.rotor && moving && !followFloor(L, s, cxOf(s.r) - cxOf(before))) {
        int dx = cxOf(s.r) - cxOf(before); s.r.l -= dx; s.r.r -= dx; followFloor(L, s);
        if (s.st == 5) s.st = 6;
        s.mult = 1;
    }
    syncOld(s);
}

// the rest of Sammy's tick, after the enemies have moved (CODE 5 $6C12 on): the rotor, then the aim
void sammyAfter(Sammy& s, const Input& in) {
    rotorTick(s);
    // the aim follows the pointer one band a tick while aiming (CODE 5 $633A); a new arm picture shows next tick
    if (s.st == 13) {
        int want = std::max(1, std::min(kAimBands, in.aim));
        int before = aimGroup(s.aim);
        if (want > s.aim) s.aim++; else if (want < s.aim) s.aim--;
        int now = aimGroup(s.aim);
        if (now != before) s.st = now > before ? 17 : 16;
    }
    syncOld(s);
}

// keep the old position fields in step for the rest of the game
static void syncOld(Sammy& s) {
    s.x = (s.r.l + s.r.r) / 2.0f; s.y = s.r.b;
    s.facing = s.face ? 1 : -1;
    s.mode = (s.onPlat && !s.rotor && s.st != 7 && s.st != 10 && s.st != 11 && s.st != 30 && s.st != 1) ? Sammy::GROUND : Sammy::AIR;
    s.g = s.onPlat ? s.plat : -1;
    s.ducking = s.st == 40 || s.st == 41;
    s.sp = s.st == 5 ? kBase * s.mult : 0;
}

// CODE 3 $19BC: each lift moves (turning round at its limits); Sammy, with his feet on one, rides it: he is put on
// its top (unless he flies up past one going across with the rotor); once off the one he was on, he is on a platform again
void liftTick(Sammy& s) {
    for (size_t i = 0; i < s.lifts.size(); i++) {
        LiftRT& d = s.lifts[i]; if (!d.on) continue;
        int reach = d.speed;                                       // (how far above his feet it can be, and still take him)
        if (d.wheel >= 0) {                                        // (Quagmire 3) a carousel's platform: round its wheel, level
            d.wAng += d.wStep; if (d.wAng > 6.2831853f) d.wAng -= 6.2831853f; else if (d.wAng < 0) d.wAng += 6.2831853f;
            int w = d.r.r - d.r.l, cx = (int)std::lround(d.wCx + d.wR * std::cos(d.wAng)), cy = (int)std::lround(d.wCy + d.wR * std::sin(d.wAng));
            QR n = mkRect(cx - w / 2, cy - 3, cx - w / 2 + w, cy + 3);
            d.cdx = (short)(n.l - d.r.l); d.cdy = (short)(n.t - d.r.t); d.r = n; reach = std::abs(d.cdy);
        }
        else if (d.horiz) { d.r.l += d.speed; d.r.r += d.speed; } else { d.r.t += d.speed; d.r.b += d.speed; }
        if (d.wheel < 0 && (d.horiz ? (d.r.r >= d.hi || d.r.l <= d.lo) : (d.r.b >= d.hi || d.r.t <= d.lo))) d.speed = -d.speed;
        if (sect(mkRect(s.r.l + 3, s.r.b - reach - 2, s.r.r - 3, s.r.b + 2), d.r)) {
            s.kind = 4; applyKind(s); s.plat = (int)i; s.pk = PK_LIFT;
            if (!(s.rotor && d.horiz && s.kUp)) { int h = s.r.b - s.r.t; s.r.b = d.r.t; s.r.t = (short)(s.r.b - h); }
        }
        if (s.plat == (int)i && s.onLift) {
            if (!sect(mkRect(s.r.l + 2, s.r.b - 5, s.r.r - 2, s.r.b + 2), d.r)) { s.kind = 1; s.pk = PK_FLOOR; }   // (the lift's number is
                                                                   //  then read as a platform's: lift 1 -> platform 1, as in Sammy)
            applyKind(s);
        }
    }
}

// CODE 3 $0286, each tick: a button being pressed goes down (tick 9, when it counts), comes up (14); after 18 ticks,
// once the whole code is in, it is checked: right - all the buttons light up and the lock opens its target; wrong -
// they show red, and the code starts again
void lockTick(Sammy& s) {
    if (!s.lockOn || s.lockT == 0) return;
    s.lockT++;
    if (s.lockT == 9) {
        s.sounds.push_back(422);
        if (s.lockBtn >= 1 && s.lockBtn <= (int)s.lockLook.size()) s.lockLook[s.lockBtn - 1] = 1;
        if (s.lockIn.size() < 8) s.lockIn.push_back(s.lockBtn);
    }
    if (s.lockT == 14 && s.lockBtn >= 1 && s.lockBtn <= (int)s.lockLook.size()) s.lockLook[s.lockBtn - 1] = 0;
    if (s.lockT == 22) { for (auto& v : s.lockLook) v = 0; s.lockT = 0; }
    if (s.lockT == 18) {
        s.lockT = 0;
        if (s.lockIn.size() != s.lockCode.size()) return;
        bool right = s.lockIn == s.lockCode;
        s.lockIn.clear();
        if (right) {
            for (auto& v : s.lockLook) v = 2;
            s.sounds.push_back(gLockFx ? 485 : 431); s.lockOn = false; s.lockOpened = true;
            if (s.lockLift >= 0 && s.lockLift < (int)s.lifts.size()) { LiftRT& d = s.lifts[s.lockLift]; d.on = true; d.r = d.p = d.home; }   // a lift appears
            if (s.lockWall >= 0 && s.lockWall < (int)s.walls.size()) s.walls[s.lockWall].on = false;                                     // a wall goes
        } else { for (auto& v : s.lockLook) v = 3; s.lockT = 20; }
    }
}

void placeSammy(const Level& L, Sammy& s, Vec2 at) {
    s.kind = 1; applyKind(s); s.pk = PK_FLOOR;                // (CODE 1 $6204: on a platform)
    int cx = (int)std::lround(at.x), tl = (int)std::lround(at.x - 13.5f);
    s.r = mkRect(tl + 6, 0, tl + 18, 44);                        // under the dome: 6 px in from its left (CODE 1 $617C) s.fr = kStand; s.st = 0; s.sub = 1;
    // stands on the floor under the start (Sammy appears standing on his platform)
    int best = -1, by = 0;
    for (size_t i = 0; i < L.floors.size(); i++) {
        int y; if (!floorY(L.floors[i], (float)cx, y)) continue;
        if (y >= at.y - 4 && y - at.y < 400 && (best < 0 || y < by)) { best = (int)i; by = y; }
    }
    if (best >= 0) {                                             // Sammy beams in from his feet up (state 1)
        s.onPlat = true; s.plat = best; s.r.b = (short)by; s.r.t = (short)by;
        s.fr = mkRect(78, 93, 90, 93); s.st = 1; s.sub = 1;
    }
    else { s.onPlat = false; s.r.b = (short)std::lround(at.y); s.r.t = s.r.b - 44; s.st = 10; s.sub = 1; }
    s.face = s.r.r < 250 ? 1 : 0;                               // Sammy: faces right in the left part of the screen
    s.pr = s.r;
    s.x = (s.r.l + s.r.r) / 2.0f; s.y = s.r.b; s.facing = s.face ? 1 : -1;
    s.mode = s.onPlat ? Sammy::GROUND : Sammy::AIR; s.g = s.onPlat ? s.plat : -1;
}
