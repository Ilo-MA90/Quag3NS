#include "original.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

// Sammy's level-building routines, by their A5 jump-table entries (CODE 5)
enum { J_PLAT = 0x62, J_CODE = 0x6A, J_LOCK = 0x72, J_LIFT = 0x7A, J_WALL = 0x82, J_ITEM = 0x8A, J_LADDER = 0x92,
       J_ENEMY = 0x9A, J_TELE = 0xA2, J_BAR = 0xAA, J_SIGN = 0xB2 };   // (CODE 5 $2CDC ladders: -$110A; $31AE bars: -$1680)

struct Emit {
    std::vector<uint8_t>& c;
    void w(int v) { c.push_back((uint8_t)((v >> 8) & 255)); c.push_back((uint8_t)(v & 255)); }
    void word(int v) { w(0x3F3C); w(v); }                 // move.w #v,-(A7)
    void byte(int v) { w(0x1F3C); w(v & 255); }           // move.b #v,-(A7)
    void call(int j) { w(0x4EAD); w(j); }                 // jsr j(A5)
};

static int R(float v) { return (int)std::lround(v); }

// how Sammy's enemy builder (CODE 5 $2D80, table at $305C) places each type: top of its box = platform y + dy;
// 'raw' types take the y itself in the platform's place
static bool rawY(int t) { return t == 5 || t == 16 || t == 17 || t == 20 || t == 24 || t == 25; }
static int enemyDy(int t, bool& ok) {
    ok = true;
    switch (t) {
    case 1: return -10; case 2: return -23; case 3: return -27; case 4: return -47; case 6: return -9; case 7: return 6;
    case 8: return -3; case 9: return -5; case 10: return 6; case 11: return -32; case 12: return -32; case 13: return -12;
    case 14: return -43; case 15: return -32; case 18: return -6; case 19: return -38; case 22: return -15; case 23: return -30;
    }
    ok = false; return 0;
}

OrigLevel buildOrig(const Level& L, int lvl) {
    OrigLevel o; Emit e{o.code};
    auto problem = [&](const std::string& s) { o.problems.push_back(s); };
    // floors -> platforms: floor i is platform i+1 (9 and 10 are Sammy's own: under and over the screen)
    std::vector<int> py(65, -99999), px1(65, 0), px2(65, -1);
    o.platOf.assign(L.floors.size(), -1);
    for (size_t i = 0; i < L.floors.size(); i++) {
        const Floor& f = L.floors[i]; int np = (int)i + 1;
        float y0 = f.pts[0].y; bool flat = true; float l = 1e9f, r = -1e9f;
        for (auto& p : f.pts) { if (std::fabs(p.y - y0) > 0.01f) flat = false; l = std::min(l, p.x); r = std::max(r, p.x); }
        if (!flat) { problem("floor " + std::to_string(np) + " slopes (Sammy's floors are flat)"); continue; }
        if (np > 8) { problem("more than 8 floors (Sammy has room for 8)"); continue; }
        o.platOf[i] = np; py[np] = R(y0); px1[np] = R(l); px2[np] = R(r);
        if (f.traps.size() > 3) problem("floor with more than 3 trapdoors");
        e.word(np); e.word(R(l)); e.word(R(r)); e.word(R(y0)); e.byte(f.style);
        for (int k = 0; k < 3; k++) e.word(k < (int)f.traps.size() ? R(f.traps[k]) : 0);
        e.call(J_PLAT);
    }
    auto platAt = [&](float x, float y, float reach) {        // the platform under a point (as Sammy would stand there)
        int best = -1, by = 0;
        for (size_t i = 0; i < L.floors.size(); i++) { if (o.platOf[i] < 0) continue; int y2 = py[o.platOf[i]];
            float l = 1e9f, r = -1e9f; for (auto& p : L.floors[i].pts) { l = std::min(l, p.x); r = std::max(r, p.x); }
            if (x < l || x > r) continue;
            if (y2 >= y - 6 && y2 - y <= reach && (best < 0 || y2 < by)) { best = o.platOf[i]; by = y2; } }
        return best;
    };
    // teleporters: 1 = where Sammy starts (no entry), 2 = the exit (to the next level), then the pads
    int nt = 0;
    auto tele = [&](Vec2 at, int dest, int destTele, bool noEntry, const char* what) {
        int p = platAt(at.x, at.y, 400);
        if (p < 0) { problem(std::string(what) + " is not over a floor"); return; }
        if (nt >= 5) { problem("more than 5 teleporters"); return; }
        nt++; e.word(nt); e.word(R(at.x - 13.5f)); e.word(p); e.word(dest); e.word(destTele); e.word(1); e.byte(noEntry ? 1 : 0); e.call(J_TELE);
    };
    tele(L.start, lvl, 1, true, "the start");
    if (L.hasExit()) tele(L.exit, lvl + 1, 1, false, "the exit"); else problem("there is no exit");
    int padBase = nt + 1;
    for (size_t i = 0; i < L.pads.size(); i++) {
        int j = -1; for (size_t q = 0; q < L.pads.size(); q++) if (q != i && L.pads[q].pair == L.pads[i].pair) j = (int)q;
        tele(L.pads[i].p, lvl, j >= 0 ? padBase + j : padBase + (int)i, false, "a teleporter pad");
    }
    // ladders
    for (size_t i = 0; i < L.ladders.size(); i++) {
        const Ladder& d = L.ladders[i];
        if (i >= 10) { problem("more than 10 ladders"); break; }
        int t = d.top >= 0 ? o.platOf[d.top] : -1, b = d.bot >= 0 ? o.platOf[d.bot] : -1;
        if (t < 0 || b < 0) { problem("a ladder doesn't join two floors"); continue; }
        e.word((int)i + 1); e.word(t); e.word(b); e.word(R(d.x)); e.call(J_LADDER);
    }
    // lifts
    for (size_t i = 0; i < L.lifts.size(); i++) {
        const Lift& d = L.lifts[i];
        if (i >= (size_t)kMaxLifts) { problem("more than 5 lifts"); break; }
        int l = R(d.x), t = R(d.y);
        e.word((int)i + 1); e.word(d.horiz ? l : t); e.word(d.lo); e.word(d.hi); e.word(d.horiz ? t : l); e.word(d.speed); e.byte(d.horiz ? 1 : 0); e.byte(d.wide ? 1 : 0);
        e.call(J_LIFT);
    }
    // the code lock, then its code (drawn at random: Random(kinds) for each press)
    if (L.lock.on) {
        const Lock& k = L.lock;
        int p = platAt(k.x + 5, k.y, 8);
        if (p < 0) problem("the code lock is not on a floor");
        if (k.colours.size() > 5) problem("more than 5 lock buttons");
        if (k.len > 8) problem("a lock code longer than 8");
        int target = k.liftT >= 0 ? k.liftT + 1 : k.wallT >= 0 ? k.wallT + 1 : 0;
        e.word(std::max(p, 0)); e.word(R(k.x)); e.word(target); e.word(k.len); e.byte(k.liftT >= 0 ? 1 : 0);
        for (int i = 0; i < 5; i++) e.word(i < (int)k.colours.size() ? k.colours[i] : 0);
        e.call(J_LOCK);
        e.word(std::min(8, k.len)); e.word(std::max(1, std::min((int)k.colours.size(), k.kinds))); e.call(J_CODE);
    }
    // walls (after the lock: a wall the lock opens is left out once it has been opened)
    for (size_t i = 0; i < L.walls.size(); i++) {
        const Wall& w = L.walls[i];
        if (i >= (size_t)kMaxWalls) { problem("more than 8 walls"); break; }
        if (w.lock) problem(w.lock == 1 ? "a locked wall (Quagmire 3's own)" : w.lock == 2 ? "a target gate (Quagmire 3's own)" : "an enemy gate (Quagmire 3's own)");
        e.word((int)i + 1); e.word(R(w.top)); e.word(R(w.bot)); e.word(R(w.x)); e.byte(w.style ? 1 : 0); e.call(J_WALL);
    }
    for (size_t i = 0; i < L.bars.size(); i++) {
        const Bar& b = L.bars[i];
        if (i >= (size_t)kMaxBars) { problem("more than 6 bars"); break; }
        e.word((int)i + 1); e.word(R(b.y)); e.word(R(b.l)); e.word(R(b.r)); e.call(J_BAR);
    }
    for (size_t i = 0; i < L.signs.size(); i++) {
        const Sign& g = L.signs[i];
        if (i >= (size_t)kMaxSigns) { problem("more than 5 signs"); break; }
        if (g.isReset()) problem("an item reset button (Quagmire 3's own)");
        if (g.isMessage()) problem("a message sign (Quagmire 3's own)");
        int p = platAt(g.x + 4, g.y, 8);
        if (p < 0) { problem("a sign is not over a floor"); continue; }
        e.word((int)i + 1); e.word((int)i + 1); e.word(g.type); e.word(p); e.word(R(g.x)); e.call(J_SIGN);
    }
    // items: Sammy's own (his item type, its left edge, the platform it sits on: CODE 5 $2BD2)
    int ni = 0;
    for (size_t i = 0; i < L.items.size(); i++) {
        const Item& it = L.items[i]; int n = sammyItemNo(it.type);
        if (!n) { problem(it.type == ITEM_SCROLL ? "a ninja scroll (Quagmire 3's own)" : it.type == ITEM_KEY ? "a key (Quagmire 3's own)" : it.type == ITEM_SNIPER ? "a sniper rifle (Quagmire 3's own)" : it.type == ITEM_SCOPE ? "a scope (Quagmire 3's own)" : it.type == ITEM_AMMO10 ? "10 rocks (Quagmire 3's own)" : "a boost item (Sammy has none)"); continue; }
        QR b = itemBox(it);
        int p = -1; for (int q = 1; q <= 8 && p < 0; q++) if (py[q] == b.b && px1[q] <= b.l + (b.r - b.l) / 2 && b.l + (b.r - b.l) / 2 <= px2[q]) p = q;
        if (p < 0) { problem(std::string(itemLabel(it.type)) + " not sitting on a floor"); continue; }
        if (++ni > 12) { problem("more than 12 items"); break; }
        e.word(ni); e.word(n); e.word(b.l); e.word(p); e.call(J_ITEM);
    }
    // enemies: slots 2..7, or 1..7 for seven (Quagmire 3 numbers them so), each present (chance 100)
    o.foeSlot.assign(L.enemies.size(), -1);
    std::vector<Plat> plats = levelPlats(L), bars = barPlats(L);
    std::vector<QR> wallsNo; for (size_t i = 0; i < 8; i++) { if (i < L.walls.size()) { const Wall& w = L.walls[i]; wallsNo.push_back(mkRect(R(w.x), R(w.top), R(w.x) + 8, R(w.bot))); } else wallsNo.push_back(QR()); }
    for (size_t i = 0; i < L.enemies.size(); i++) {
        const Enemy& n = L.enemies[i];
        int slot = enemySlot(i, L.enemies.size());
        if (slot < 0) { problem("more than 7 enemies"); break; }
        int a, b, c;
        const EnemyInfo* inf = enemyInfo(n.type);
        std::string who = "enemy " + std::to_string(i + 1) + " (" + (inf ? inf->name : "type " + std::to_string(n.type)) + ")";
        if (robotType(n.type)) { problem(who + ": Quagmire 3's own, not in Sammy"); continue; }
        if (n.type == 10) { problem(who + ": from the first Quagmire, not in Sammy"); continue; }
        if (n.type == 26) { problem(who + ": Quagmire 3's own ninja, not in Sammy"); continue; }
        if (n.type == 27) { problem(who + ": Quagmire 3's own zombie, not in Sammy"); continue; }
        if (n.type == 28) { problem(who + ": Quagmire 3's own angel, not in Sammy"); continue; }
        if (n.type == kGoldNinjaType || n.type == kTargetType) { problem(who + ": Quagmire 3's own, not in Sammy"); continue; }
        if (!enemyPlaceTable(n.type, n.w6, a, b, c) && !rawY(n.type) && n.type != 21) { problem(who + ": Sammy's levels can't place this kind"); continue; }
        int arg = enemyPlatArg(n, plats, &bars, &wallsNo);
        if (arg < 0) { problem(who + (n.type == 18 ? " is not on a bar" : n.type == 17 ? " has no wall for its nest" : n.type == 20 ? " is not on the side of a wall" : " is not standing on a floor")); continue; }
        if (!rawY(n.type) && n.type != 21 && n.type != 18 && o.platOf.size() >= (size_t)arg && o.platOf[arg - 1] < 0) { problem(who + " stands on a floor Sammy can't have"); continue; }
        o.foeSlot[i] = slot;
        e.word(slot); e.word(n.type); e.word(n.w6); e.word(n.type == 12 ? arg : n.type == 20 ? R(n.y) : n.wA); e.word(R(n.x)); e.word(arg); e.byte(n.face ? 1 : 0); e.word(100); e.call(J_ENEMY);
    }
    return o;
}

std::vector<uint8_t> stubFile(const Level& L, const OrigLevel& o) {
    std::vector<uint8_t> out(16, 0);
    std::string nm = L.name.substr(0, 15); out[0] = (uint8_t)nm.size();
    for (size_t i = 0; i < nm.size(); i++) out[1 + i] = (uint8_t)nm[i];
    out.insert(out.end(), o.code.begin(), o.code.end());
    return out;
}

std::vector<std::string> notLikeSammy(const Level& L, const Params& P) {
    std::vector<std::string> v = buildOrig(L, 3).problems;
    if (P.coyote > 0) v.push_back("jump grace is on in the settings (Sammy has none)");
    if (P.momentum) v.push_back("momentum is on in the settings (Sammy has none)");
    if (L.acid.on) v.push_back("rising acid (Quagmire 3's own, not in Sammy)");
    if (!L.wheels.empty()) v.push_back("a carousel (Quagmire 3's own, not in Sammy)");
    if (L.tiles > 5) v.push_back("Quagmire 3's own platform look (Sammy has five)");
    { bool any = false; for (auto& f : L.floors) for (size_t k = 0; k < f.traps.size(); k++) any |= f.seen(k);
      if (any) v.push_back("trapdoors that show (Quagmire 3's own: Sammy's are always hidden)"); }
    std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
