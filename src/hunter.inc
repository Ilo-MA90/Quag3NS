// ---------- Quagmire 3's blue hunter: its brain (included in world.cpp) ----------
// The hunter is a twin - Sammy's own body and movement - driven by keys, as a player drives Sammy.
// When the level starts it makes a map: the places it can stand (every 8 px along every floor, and each lift),
// joined by the moves between them - rolling along a floor, rolling off its end, a running jump, a ladder, stepping
// onto a lift or off one. Every move but rolling along is tried out first with Sammy's real movement, so the map
// holds only moves that work. While it hunts, it takes the quickest way on the map to where Sammy is. Just before
// a move it tries it again from exactly where it is (and only makes it if it still works). It stops and throws
// when a rock from where it stands would hit Sammy - or the red twin, when that is in its way. When a zapper's
// emitter lights up it picks keys that keep it out of the beam (tried out the same way). It never uses teleporters.

struct HuntNode { int floor = -1, lift = -1, x = 0, y = 0; };
enum { HE_WALK, HE_JUMP, HE_DROP, HE_UP, HE_DOWN, HE_BOARD, HE_LEAVE, HE_BOARDJ, HE_LEAVEJ };   // (..J: jumping on or off a lift)
struct HuntEdge { int to = 0, cost = 0, kind = 0, dir = 0; };
struct HuntMap {
    std::vector<HuntNode> nodes;
    std::vector<std::vector<HuntEdge>> out;
    std::vector<std::vector<int>> onFloor;                 // each floor's nodes, left to right
    std::vector<int> liftNode;                             // each lift's node
};
struct HuntBrain {
    std::vector<Input> macro; size_t pos = 0;              // a move it has committed to, tick by tick
    int lineFrom = -1, lineTo = -1, tryT = 0;              // the move it is lining up for, and for how long
    std::vector<std::pair<long long, int>> penalty;        // moves that didn't work from there: (from, to) -> until tick
    bool throwing = false; int throwBand = 9, throwWait = 0, throwCheckT = 0;
};

static bool hSect(const QR& a, const QR& b) { return std::max(a.l, b.l) < std::min(a.r, b.r) && std::max(a.t, b.t) < std::min(a.b, b.b); }
static int hCx(const QR& r) { return (r.l + r.r) / 2; }
static bool hAirborne(const Sammy& c) { return c.st == 7 || c.st == 10 || c.st == 11; }
static bool hOnLadder(const Sammy& c) { return c.st >= 20 && c.st <= 25; }
static bool hOnFloor(const Sammy& c) { return c.onPlat && c.pk == PK_FLOOR && !hAirborne(c) && !hOnLadder(c); }
// really standing on floor f (just off a lift, Sammy's platform number is the lift's for a moment, as in Sammy)
static bool hFloorUnder(const Level& L, const Sammy& c) {
    if (!hOnFloor(c) || c.plat < 0 || c.plat >= (int)L.floors.size()) return false;
    float y; return floorYAt(L.floors[c.plat], (float)hCx(c.r), y) && std::abs(y - c.r.b) <= 3;
}
static bool hOnLift(const Sammy& c) { return c.onLift && c.pk == PK_LIFT && !hAirborne(c); }

// one tick of the hunter's own movement, as twinsTick moves it (without the others round it): to try moves out
static void huntStep(const Level& L, const Params& P, Sammy& c, const Input& m) {
    sammyTick(L, c, P, m);
    if (c.throwNow) throwRock(c);
    liftTick(c);
    sammyAfter(c, m);
}
static Input hKeys(int dir, int aim) { Input i; i.left = dir < 0; i.right = dir > 0; i.aim = aim; return i; }

// trying a move out: from c, the keys for the move until it is done. ok: it ended standing on 'floor' (or 'lift')
struct HuntTry { bool ok = false; int floor = -1, lift = -1, x = 0, health = 0; std::vector<Input> keys; };
static HuntTry huntTry(const Level& L, const Params& P, Sammy c, int kind, int dir, int maxT) {
    HuntTry r; const int startFloor = hOnFloor(c) ? c.plat : -1, startLift = hOnLift(c) ? c.plat : -1;
    bool air = false, climbed = false, boarded = false; int after = 0;
    c.brain.reset(); c.sounds.clear();
    for (int i = 0; i < maxT; i++) {
        Input in = hKeys(0, c.aim);
        switch (kind) {
        case HE_JUMP: in = hKeys(dir, c.aim); in.jumpHeld = !air && i < 24; break;
        case HE_DROP: if (!air) in = hKeys(dir, c.aim); break;
        case HE_UP: in.up = true; break;
        case HE_DOWN: in.down = true; break;
        case HE_BOARD: if (!boarded) in = hKeys(dir, c.aim); break;
        case HE_LEAVE: if (!air) in = hKeys(dir, c.aim); break;
        }
        r.keys.push_back(in);
        huntStep(L, P, c, in);
        if (c.lifeLost || c.health <= 0 || c.dieFlag || c.r.t > kLevelH || c.st == 30) return r;   // (a move that kills: no)
        if (hAirborne(c) || (!c.onPlat && !c.onLift && !hOnLadder(c))) air = true;
        if (hOnLadder(c)) climbed = true;
        switch (kind) {
        case HE_JUMP: case HE_DROP: case HE_LEAVE:
            if (air && (hFloorUnder(L, c) || hOnLift(c))) {
                r.ok = true; r.floor = hOnLift(c) ? -1 : c.plat; r.lift = hOnLift(c) ? c.plat : -1; r.x = hCx(c.r); r.health = c.health; return r;
            }
            if (kind == HE_LEAVE && !air && hFloorUnder(L, c)) { r.ok = true; r.floor = c.plat; r.x = hCx(c.r); r.health = c.health; return r; }   // (stepped straight off)
            break;
        case HE_UP: case HE_DOWN:
            if (!climbed && i > 8) return r;                      // no ladder here
            if (climbed && hFloorUnder(L, c) && c.plat != startFloor) { r.ok = true; r.floor = c.plat; r.x = hCx(c.r); r.health = c.health; return r; }
            break;
        case HE_BOARD:
            if (!boarded && hOnLift(c) && c.plat != startLift) boarded = true;
            if (boarded) {                                        // (still on it a few ticks later: it holds him)
                if (!hOnLift(c)) return r;
                if (++after >= 6) { r.ok = true; r.lift = c.plat; r.x = hCx(c.r); r.health = c.health; return r; }
            }
            if (air && hFloorUnder(L, c)) return r;
            break;
        }
    }
    return r;
}

// standing (arm down) on floor f at x: a copy of the hunter to try moves out from, for the map
static Sammy huntStandAt(const Sammy& base, int f, int x, int y) {
    Sammy c = base;
    c.r = mkRect(x - 6, y - 44, x + 6, y); c.pr = c.r; c.fr = mkRect(78, 49, 90, 93);
    c.st = 0; c.sub = 1; c.aim = 9; c.kind = 1; c.onPlat = true; c.onLift = false; c.pk = PK_FLOOR; c.plat = f;
    c.rotor = false; c.runfold = false; c.held = false; c.jumpBuf = false; c.health = kHealthMax; c.dieFlag = false;
    c.kLeft = c.kRight = c.kUp = c.kDown = false; c.qJump = c.qFire = c.qRotor = c.qHat = false; c.onBar = false; c.armUp = false;
    c.shots.clear(); c.lifeLost = false; c.huntDelay = 0;
    return c;
}
static bool hWallBlocks(const Sammy& s, int x0, int x1, int top, int bot) {
    for (auto& w : s.walls) if (w.on && std::max(x0, (int)w.x) < std::min(x1, (int)w.x + 8) && std::max(top, (int)w.top) < std::min(bot, (int)w.bot)) return true;
    return false;
}
static int hNearest(const HuntMap& M, int f, int x, int within) {
    if (f < 0 || f >= (int)M.onFloor.size()) return -1;
    int best = -1, bd = within + 1;
    for (int n : M.onFloor[f]) { int d = std::abs(M.nodes[n].x - x); if (d < bd) { bd = d; best = n; } }
    return best;
}

static std::shared_ptr<HuntMap> buildHuntMap(const Level& L, const Sammy& hunter) {
    auto M = std::make_shared<HuntMap>(); Params P;
    Sammy base = hunter; base.brain.reset(); base.hmap.reset(); base.trail.clear(); base.shots.clear();
    std::vector<LiftRT> lifts = base.lifts; base.lifts.clear();   // (the map's own moves are tried without the lifts)
    M->onFloor.resize(L.floors.size());
    for (size_t i = 0; i < L.floors.size(); i++) {                // places to stand: every 8 px of every floor
        const Floor& F = L.floors[i]; if (F.pts.size() < 2) continue;
        float l = F.pts[0].x, r = l; for (auto& p : F.pts) { l = std::min(l, p.x); r = std::max(r, p.x); }
        for (int x = (int)std::ceil(l) + 6; x <= (int)std::floor(r) - 6; x += 8) {
            float yy; if (!floorYAt(F, (float)x, yy)) continue;
            int y = (int)std::lround(yy);
            if (hWallBlocks(base, x - 6, x + 6, y - 44, y)) continue;
            HuntNode n; n.floor = (int)i; n.x = x; n.y = y;
            M->onFloor[i].push_back((int)M->nodes.size()); M->nodes.push_back(n);
        }
    }
    for (size_t k = 0; k < lifts.size(); k++) {                  // and each lift
        HuntNode n; n.lift = (int)k; n.x = hCx(lifts[k].r); n.y = lifts[k].r.t;
        M->liftNode.push_back((int)M->nodes.size()); M->nodes.push_back(n);
    }
    M->out.resize(M->nodes.size());
    for (auto& fl : M->onFloor)                                  // rolling along: to the next place either way
        for (size_t j = 0; j + 1 < fl.size(); j++) {
            const HuntNode &a = M->nodes[fl[j]], &b = M->nodes[fl[j + 1]];
            if (b.x - a.x > 8 || std::abs(b.y - a.y) > 10) continue;      // (a slope he can roll)
            if (hWallBlocks(base, a.x, b.x, std::min(a.y, b.y) - 44, std::max(a.y, b.y))) continue;
            M->out[fl[j]].push_back({fl[j + 1], 2, HE_WALK, 1});
            M->out[fl[j + 1]].push_back({fl[j], 2, HE_WALK, -1});
        }
    auto addTried = [&](int from, const HuntTry& t, int kind, int dir) {
        if (!t.ok || t.floor < 0) return;
        if (t.floor == M->nodes[from].floor && kind != HE_UP && kind != HE_DOWN) return;   // (back on the same floor: no use)
        int to = hNearest(*M, t.floor, t.x, 12); if (to < 0) return;
        M->out[from].push_back({to, (int)t.keys.size() + 2, kind, dir});
    };
    for (size_t n = 0; n < M->nodes.size(); n++) {               // the moves, each tried out from standing there
        const HuntNode& a = M->nodes[n]; if (a.floor < 0) continue;
        Sammy c0 = huntStandAt(base, a.floor, a.x, a.y);
        const auto& fl = M->onFloor[a.floor];
        for (int dir = -1; dir <= 1; dir += 2) {
            addTried((int)n, huntTry(L, P, c0, HE_JUMP, dir, 140), HE_JUMP, dir);
            bool end = dir < 0 ? (int)n == fl.front() : (int)n == fl.back();
            if (!end) {                                           // (or a gap in the floor's places: a wall, a step)
                auto it = std::find(fl.begin(), fl.end(), (int)n);
                int nb = dir < 0 ? (it == fl.begin() ? -1 : *(it - 1)) : (it + 1 == fl.end() ? -1 : *(it + 1));
                bool linked = false; for (auto& e : M->out[n]) if (e.kind == HE_WALK && e.to == nb) linked = true;
                end = !linked;
            }
            if (end) addTried((int)n, huntTry(L, P, c0, HE_DROP, dir, 140), HE_DROP, dir);
        }
        for (auto& d : L.ladders) {
            if (d.top < 0 || d.bot < 0 || std::abs(a.x - ((int)std::lround(d.x) + 9)) > 14) continue;
            addTried((int)n, huntTry(L, P, c0, HE_UP, 0, 600), HE_UP, 0);
            addTried((int)n, huntTry(L, P, c0, HE_DOWN, 0, 600), HE_DOWN, 0);
            break;
        }
    }
    // lifts: stepping or jumping onto one, and off it - tried out at points all round its cycle (it may only work
    // when the lift is in the right place: the hunter then waits for that, trying again each tick)
    auto liftAt = [&](size_t k, int ticks) {                     // lift k after 'ticks' ticks (as liftTick moves it)
        LiftRT d = lifts[k];
        for (int i = 0; i < ticks; i++) {
            if (d.horiz) { d.r.l += d.speed; d.r.r += d.speed; } else { d.r.t += d.speed; d.r.b += d.speed; }
            if (d.horiz ? (d.r.r >= d.hi || d.r.l <= d.lo) : (d.r.b >= d.hi || d.r.t <= d.lo)) d.speed = -d.speed;
        }
        return d; };
    for (size_t k = 0; k < lifts.size(); k++) {
        const LiftRT& d0 = lifts[k]; if (!d0.on && !lifts[k].fixed) { /* (a lift the lock brings: it may come) */ }
        int h = d0.r.b - d0.r.t, w = d0.r.r - d0.r.l, travel = std::max(1, (d0.hi - d0.lo) - (d0.horiz ? w : h));
        int period = std::max(2, 2 * travel / std::max(1, std::abs(d0.speed)));
        int ln = M->liftNode[k];
        QR area = d0.horiz ? mkRect(d0.lo, d0.r.t, d0.hi, d0.r.b) : mkRect(d0.r.l, d0.lo, d0.r.r, d0.hi);
        std::vector<char> board(M->nodes.size(), 0), leave(M->nodes.size(), 0);   // (1 walking, 2 jumping)
        std::vector<int> bcost(M->nodes.size(), 0), lcost(M->nodes.size(), 0);
        int step = std::max(3, period / 90);
        for (int ph = 0; ph < period; ph += step) {
            LiftRT d = liftAt(k, ph); d.on = true;
            auto withLift = [&](Sammy& c) { c.lifts = lifts; for (auto& o : c.lifts) o.on = false; c.lifts[k] = d; };
            for (size_t n = 0; n < M->nodes.size(); n++) {      // on: from places near the lift's path
                const HuntNode& a = M->nodes[n]; if (a.floor < 0) continue;
                if (a.x < area.l - 90 || a.x > area.r + 90 || a.y < area.t - 70 || a.y > area.b + 90) continue;
                int dir = a.x < hCx(d.r) ? 1 : -1;
                Sammy c = huntStandAt(base, a.floor, a.x, a.y); withLift(c);
                if (board[n] != 1) {
                    HuntTry t1 = huntTry(L, P, c, HE_BOARD, dir, 60);
                    if (t1.ok && t1.lift == (int)k) { board[n] = 1; bcost[n] = (int)t1.keys.size(); continue; }
                }
                if (!board[n]) {
                    HuntTry t2 = huntTry(L, P, c, HE_JUMP, dir, 80);
                    if (t2.ok && t2.lift == (int)k) { board[n] = 2; bcost[n] = (int)t2.keys.size(); }
                }
            }
            for (int dir = -1; dir <= 1; dir += 2)               // off: walking or jumping, either way
                for (int how = 0; how < 2; how++) {
                    Sammy c = huntStandAt(base, -1, hCx(d.r), d.r.t); withLift(c);
                    c.kind = 4; c.onPlat = false; c.onLift = true; c.pk = PK_LIFT; c.plat = (int)k;
                    HuntTry t = huntTry(L, P, c, how ? HE_JUMP : HE_LEAVE, dir, 120);
                    if (!t.ok || t.floor < 0) continue;
                    int to = hNearest(*M, t.floor, t.x, 12); if (to < 0) continue;
                    if (!leave[to] || (how == 0 && leave[to] == 2)) { leave[to] = how ? 2 : 1; lcost[to] = (int)t.keys.size(); }
                }
        }
        for (size_t n = 0; n < M->nodes.size(); n++) {
            const HuntNode& a = M->nodes[n];
            int dirOn = a.x < (d0.horiz ? (d0.lo + d0.hi) / 2 : hCx(d0.r)) ? 1 : -1;
            if (board[n]) M->out[n].push_back({ln, period / 2 + bcost[n], board[n] == 1 ? HE_BOARD : HE_BOARDJ, dirOn});
            if (leave[n]) M->out[ln].push_back({(int)n, period / 2 + lcost[n], leave[n] == 1 ? HE_LEAVE : HE_LEAVEJ, a.x >= (d0.horiz ? (d0.lo + d0.hi) / 2 : hCx(d0.r)) ? 1 : -1});
        }
    }
    return M;
}

// where someone stands on the map (or, in the air or on a ladder, the place below him)
static int huntNodeOf(const HuntMap& M, const Sammy& c) {
    if (hOnLift(c) && c.plat >= 0 && c.plat < (int)M.liftNode.size()) return M.liftNode[c.plat];
    if (hOnFloor(c)) return hNearest(M, c.plat, hCx(c.r), 12);
    return -1;
}
static int huntNodeBelow(const HuntMap& M, const Sammy& c) {
    int n = huntNodeOf(M, c); if (n >= 0) return n;
    int best = -1, by = 1 << 30, x = hCx(c.r);
    for (size_t i = 0; i < M.nodes.size(); i++) {
        const HuntNode& a = M.nodes[i];
        if (a.floor < 0 || std::abs(a.x - x) > 6 || a.y < c.r.b - 6) continue;
        if (a.y < by) { by = a.y; best = (int)i; }
    }
    return best;
}

// the quickest way from 'from' to 'to' (Dijkstra): the nodes in order, from the one after 'from'; empty: no way
static std::vector<int> huntRoute(const HuntMap& M, const HuntBrain& B, int tick, int from, int to, std::vector<int>* kinds) {
    std::vector<int> out; if (from < 0 || to < 0) return out;
    size_t N = M.nodes.size(); std::vector<int> dist(N, 1 << 29), prev(N, -1), pkind(N, -1);
    using QI = std::pair<int, int>; std::priority_queue<QI, std::vector<QI>, std::greater<QI>> q;
    dist[from] = 0; q.push({0, from});
    while (!q.empty()) {
        auto [d, u] = q.top(); q.pop();
        if (d > dist[u]) continue;
        if (u == to) break;
        for (auto& e : M.out[u]) {
            int c = e.cost;
            for (auto& p : B.penalty) if (p.first == (long long)u * 65536 + e.to && p.second > tick) c += 2000;
            if (d + c < dist[e.to]) { dist[e.to] = d + c; prev[e.to] = u; pkind[e.to] = e.kind; q.push({d + c, e.to}); }
        }
    }
    if (dist[to] >= (1 << 29)) return out;
    for (int v = to; v != from; v = prev[v]) { out.push_back(v); if (kinds) kinds->push_back(pkind[v]); }
    std::reverse(out.begin(), out.end()); if (kinds) std::reverse(kinds->begin(), kinds->end());
    return out;
}
static const HuntEdge* huntEdge(const HuntMap& M, int from, int to) {
    for (auto& e : M.out[from]) if (e.to == to) return &e;
    return nullptr;
}

// would a rock thrown from where he stands (facing 'face', aimed at 'band') hit 'target' (moving vx a tick)?
// Its flight is worked out as Sammy's rocks fly; pillars and solid floors stop it. -1: no; else ticks till it hits
static bool hRockBlocked(const Level& L, const Sammy& t, const QR& r) {
    for (auto& w : t.walls) if (w.on && w.style && hSect(r, mkRect(w.x - 2, w.top, w.x + 9, w.bot))) return true;
    for (const Floor& F : L.floors) {
        if (F.style == 1 || F.pts.size() < 2) continue;
        float fl = F.pts[0].x, fr = fl; for (auto& p : F.pts) { fl = std::min(fl, p.x); fr = std::max(fr, p.x); }
        float yy; if (!(r.r > fl && r.l < fr) || !floorYAt(F, std::max(fl, std::min(fr, (r.l + r.r) / 2.0f)), yy)) continue;
        int y = (int)std::lround(yy);
        if (hSect(r, mkRect((int)std::lround(fl), y, (int)std::lround(fr), y + 8))) return true;
    }
    return false;
}
static int huntShot(const Level& L, const Sammy& t, Sammy& probe, int face, int band, const QR& target, int vx) {
    int cx = hCx(t.r);
    probe.r = mkRect(cx - 6, t.r.b - 44, cx + 6, t.r.b); probe.face = face; probe.aim = band;
    int lead = std::abs(band - t.aim) + (t.st == 13 ? 0 : 3) + 5;
    Shot sh = newRock(probe);
    for (int k = 1; k <= 60; k++) {
        if (!moveRock(sh)) return -1;
        if (hRockBlocked(L, t, sh.r)) return -1;
        int ahead = std::min(lead + k, 30) * vx;
        QR tg = mkRect(target.l + 4 + ahead, target.t, target.r - 4 + ahead, target.b);
        if (hSect(sh.r, tg)) return lead + k;
    }
    return -1;
}
// the best throw at the target: the band, and the face it needs (-1: none hits)
static int huntBestShot(const Level& L, const Sammy& t, const QR& target, int vx, int& face) {
    Sammy probe; probe.r = t.r;
    int best = -1, bestT = 1 << 20;
    int side = hCx(target) >= hCx(t.r) ? 1 : 0;
    for (int f = 0; f < 2; f++) {
        int fc = f == 0 ? t.face : 1 - t.face;
        if (fc != side && f == 1) continue;                      // (turning round only to face him)
        for (int b = 1; b <= kAimBands; b++) {
            int k = huntShot(L, t, probe, fc, b, target, vx);
            if (k >= 0 && k + (f ? 8 : 0) < bestT) { bestT = k + (f ? 8 : 0); best = b; face = fc; }
        }
        if (best >= 0) break;
    }
    return best;
}

// the zapper beams lighting up now (that he has noticed, after his hesitation): where each will fire, and when
struct HuntDanger { QR hit; int k; };
static std::vector<HuntDanger> huntDangers(const Sammy& s, const Sammy& t) {
    std::vector<HuntDanger> v;
    for (auto& f : s.foes) {
        if (!f.on || f.type != 4 || f.st < 1001 || f.st > 1020) continue;
        int since = f.st - (f.face ? 1001 : 1007);
        if (since < t.hesitate * 3) continue;                    // (hesitating: not noticed yet)
        int y = f.face ? f.r.t + 5 : f.r.t + 39;
        v.push_back({mkRect(f.r.l + 2, y - 1, f.r.l + f.w6 - 9, y + 1), 1020 - f.st});
    }
    return v;
}
static bool huntSafe(const Level& L, const Params& P, Sammy c, const std::vector<HuntDanger>& D, const std::vector<Input>& keys) {
    int last = 0; for (auto& d : D) last = std::max(last, d.k);
    c.brain.reset();
    for (int i = 0; i <= last; i++) {
        huntStep(L, P, c, keys[std::min((size_t)i, keys.size() - 1)]);
        if (c.lifeLost || c.st == 30) return false;
        for (auto& d : D) if (d.k == i && hSect(mkRect(c.r.l + 4, c.r.t, c.r.r - 4, c.r.b), d.hit)) return false;
    }
    return true;
}

static unsigned huntRand(Sammy& t) { t.huntRng = t.huntRng * 1103515245u + 12345u; return (t.huntRng >> 16) & 0x7FFF; }

// the hunter's keys this tick
static Input huntInput(const Level& L, const Params& P, Sammy& s, Sammy& t, size_t self) {
    Input none; none.aim = t.aim;
    if (!t.hmap || !t.brain) return none;
    const HuntMap& M = *t.hmap; HuntBrain& B = *t.brain;
    const int tick = t.t;
    if (B.pos < B.macro.size()) return B.macro[B.pos++];        // a move it committed to: carry it through
    B.macro.clear(); B.pos = 0;
    const bool grounded = hOnFloor(t) || hOnLift(t);

    Input want = none;                                           // what the hunt says to do this tick (then the zappers)
    auto commit = [&](const std::vector<Input>& keys) { B.macro = keys; B.pos = 1; B.throwing = false; return keys.empty() ? none : keys[0]; };
    const bool samHere = !s.won && !s.dead && s.st != 1 && s.st != 55 && s.st != 30 && s.health > 0;

    // the red twin in his way (on his floor, between him and Sammy, close): that's what he throws at
    QR target = s.r; int vx = std::max(-6, std::min(6, hCx(s.r) - hCx(s.pr)));
    for (size_t j = 0; j < s.twins.size(); j++) {
        const Sammy& o = s.twins[j];
        if (j == self || o.twinKind != 0 || o.twinZap || o.st == 30 || o.st == 1) continue;
        bool between = (hCx(o.r) - hCx(t.r)) * (hCx(s.r) - hCx(t.r)) > 0 && std::abs(hCx(o.r) - hCx(t.r)) < std::abs(hCx(s.r) - hCx(t.r));
        if (between && std::abs(hCx(o.r) - hCx(t.r)) < 160 && std::abs(o.r.b - t.r.b) < 20) { target = o.r; vx = 0; }
    }

    bool decided = false;
    // throwing: lined up, he stands, aims and throws (after his hesitation; with his wobble)
    if (samHere && grounded && !s.huntNoThrow && (B.throwing || ++B.throwCheckT % 2 == 0)) {
        int face = t.face, band = huntBestShot(L, t, target, vx, face);
        if (band < 0) B.throwing = false;
        else {
            if (!B.throwing) {
                B.throwing = true; B.throwWait = t.hesitate * 3;
                int wob = t.wobble > 0 ? (int)(huntRand(t) % (unsigned)(t.wobble + 1)) - t.wobble / 2 : 0;
                B.throwBand = std::max(1, std::min(kAimBands, band + wob));
            }
            want = none; want.aim = B.throwBand; decided = true;
            if (face != t.face) {                                 // turn round to face him first
                if (t.st == 0 || t.st == 13 || t.st == 12 || t.st == 15) want = hKeys(face ? 1 : -1, B.throwBand);
            } else if (B.throwWait > 0) B.throwWait--;
            else if (t.st == 13 && t.aim == B.throwBand && t.fireOK) { want.fireHeld = true; want.firePressed = true; B.throwing = false; }
        }
    }

    // the hunt: the next step on the quickest way to Sammy
    if (!decided && samHere && grounded) {
        int cur = huntNodeOf(M, t), goal = huntNodeBelow(M, s);
        std::vector<int> kinds;
        std::vector<int> route = cur == goal ? std::vector<int>() : huntRoute(M, B, tick, cur, goal, &kinds);
        if (cur >= 0 && cur == goal) {                            // on his floor, near: straight at him
            int dx = hCx(s.r) - hCx(t.r);
            if (std::abs(dx) > 2) want = hKeys(dx > 0 ? 1 : -1, t.aim);
            decided = true;
        } else if (cur >= 0 && !route.empty()) {
            // walk to where the first move that isn't rolling along starts (or to the end, if there's none)
            size_t i = 0; int at = cur;
            while (i < route.size() && kinds[i] == HE_WALK) { at = route[i]; i++; }
            const HuntNode& W = M.nodes[at];
            int dx = W.lift >= 0 ? 0 : W.x - hCx(t.r);
            if (i < route.size()) {
                const HuntEdge* e = huntEdge(M, at, route[i]);
                int kind = e ? e->kind : HE_WALK, dir = e ? e->dir : 0;
                const HuntNode& T = M.nodes[route[i]];
                bool lineUp = (kind == HE_JUMP || kind == HE_DROP) ? std::abs(dx) <= 28 : std::abs(dx) <= 6 || W.lift >= 0;
                if (lineUp) {
                    if (B.lineFrom != at || B.lineTo != route[i]) { B.lineFrom = at; B.lineTo = route[i]; B.tryT = 0; }
                    int dirNow = dir;
                    if ((kind == HE_BOARD || kind == HE_BOARDJ) && T.lift >= 0 && T.lift < (int)t.lifts.size()) dirNow = hCx(t.lifts[T.lift].r) >= hCx(t.r) ? 1 : -1;
                    if (kind == HE_LEAVE || kind == HE_LEAVEJ) dirNow = T.x >= hCx(t.r) ? 1 : -1;
                    int tryKind = kind == HE_BOARDJ || kind == HE_LEAVEJ ? HE_JUMP : kind;
                    HuntTry tr = huntTry(L, P, t, tryKind, dirNow, kind == HE_UP || kind == HE_DOWN ? 600 : 140);
                    bool good = tr.ok && (T.lift >= 0 ? tr.lift == T.lift : (tr.floor == T.floor && std::abs(tr.x - T.x) <= 48));
                    if (good) return commit(tr.keys);
                    bool liftMove = kind == HE_BOARD || kind == HE_LEAVE || kind == HE_BOARDJ || kind == HE_LEAVEJ;
                    if (++B.tryT > (liftMove ? 900 : 45)) {   // it won't go from here: try another way
                        B.penalty.push_back({(long long)at * 65536 + route[i], tick + 300}); B.tryT = 0;
                    }
                    // not from exactly here: a little nearer the start of the move, or wait (for the lift)
                    if ((kind == HE_JUMP || kind == HE_DROP) && std::abs(dx) > 3) want = hKeys(dx > 0 ? 1 : -1, t.aim);
                } else want = hKeys(dx > 0 ? 1 : -1, t.aim);
            } else if (std::abs(dx) > 2) want = hKeys(dx > 0 ? 1 : -1, t.aim);
            decided = true;
        }
        if (!decided) { want = none; want.rotorHeld = true; decided = true; }   // no way to him: he shrugs
    }

    // a zapper lighting up: keys that keep him out of the beam (tried out with his real movement)
    if (grounded || t.st == 40 || t.st == 41) {
        std::vector<HuntDanger> D = huntDangers(s, t);
        if (!D.empty()) {
            int last = 0; for (auto& d : D) last = std::max(last, d.k);
            int toward = want.right ? 1 : want.left ? -1 : (hCx(s.r) >= hCx(t.r) ? 1 : -1);
            std::vector<std::vector<Input>> options;
            auto seq = [&](Input a, int jumpTicks) { std::vector<Input> v; for (int i = 0; i <= last; i++) { Input b = a; b.firePressed = false; b.fireHeld = false; b.jumpHeld = a.jumpHeld && i < jumpTicks; v.push_back(b); } return v; };
            Input keep = want; keep.rotorHeld = false;
            options.push_back(seq(keep, 0));
            Input j = hKeys(toward, t.aim); j.jumpHeld = true; options.push_back(seq(j, 6));
            Input j0 = hKeys(0, t.aim); j0.jumpHeld = true; options.push_back(seq(j0, 6));
            Input dn = hKeys(0, t.aim); dn.down = true; options.push_back(seq(dn, 0));
            options.push_back(seq(hKeys(0, t.aim), 0));
            options.push_back(seq(hKeys(toward, t.aim), 0));
            options.push_back(seq(hKeys(-toward, t.aim), 0));
            for (size_t o = 0; o < options.size(); o++)
                if (huntSafe(L, P, t, D, options[o])) { if (o == 0) break; return commit(options[o]); }
        }
    }
    return want;
}
