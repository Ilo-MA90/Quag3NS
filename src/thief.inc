// ---------- Quagmire 3's key thief: his brain (included in world.cpp, after hunter.inc) ----------
// The thief is a twin - Sammy's own body and movement - on the blue hunter's map of the level (the same moves,
// tried out the same way), but he runs the other way. Without a key he stands about until he notices one within his
// range: lying in the level, or carried by Sammy (he robs him by touching him). Then he goes straight for it. With
// a key he flees: he works out how soon Sammy could reach each place on the map, and heads, by places he reaches
// before Sammy could, for the one Sammy would take longest to reach. Cornered (no such place better than where he
// stands) he stands his ground; far from Sammy he stops and taunts. He never uses lifts or teleporters (the level
// shapes where he can run). Now and then - one rock in three, if he's standing on a floor - he dodges a rock that
// would hit him: a jump or a duck, tried out first with his real movement against the rock's real flight.

static unsigned thiefRand(Sammy& t) { return huntRand(t); }
static bool thiefLiftMove(int kind) { return kind == HE_BOARD || kind == HE_LEAVE || kind == HE_BOARDJ || kind == HE_LEAVEJ; }

// how soon (in ticks, by the map's costs) someone at 'from' could reach every place. safeAgainst: only through
// places reached before then (the thief's way out), and no lifts; prev: each place's way back
static std::vector<int> thiefDists(const HuntMap& M, int from, const std::vector<int>* safeAgainst, std::vector<int>* prev) {
    size_t N = M.nodes.size(); std::vector<int> dist(N, 1 << 29);
    if (prev) prev->assign(N, -1);
    if (from < 0 || from >= (int)N) return dist;
    using QI = std::pair<int, int>; std::priority_queue<QI, std::vector<QI>, std::greater<QI>> q;
    dist[from] = 0; q.push({0, from});
    while (!q.empty()) {
        auto [d, u] = q.top(); q.pop();
        if (d > dist[u]) continue;
        for (auto& e : M.out[u]) {
            if (safeAgainst && thiefLiftMove(e.kind)) continue;
            int nd = d + e.cost;
            if (safeAgainst && nd >= (*safeAgainst)[e.to]) continue;              // (Sammy would be there first)
            if (nd < dist[e.to]) { dist[e.to] = nd; if (prev) (*prev)[e.to] = u; q.push({nd, e.to}); }
        }
    }
    return dist;
}

// the keys to take him a step along a route (the hunter's way: walk to where the next move starts, line up, try
// the move out from exactly there, and commit to it if it works)
static Input thiefFollow(const Level& L, const Params& P, Sammy& t, const HuntMap& M, HuntBrain& B, int tick,
                         int cur, const std::vector<int>& route, const std::vector<int>& kinds, bool& committed) {
    Input none; none.aim = t.aim; committed = false;
    if (route.empty()) return none;
    size_t i = 0; int at = cur;
    while (i < route.size() && kinds[i] == HE_WALK) { at = route[i]; i++; }
    const HuntNode& W = M.nodes[at];
    int dx = W.x - hCx(t.r);
    if (i >= route.size()) return std::abs(dx) > 2 ? hKeys(dx > 0 ? 1 : -1, t.aim) : none;
    const HuntEdge* e = huntEdge(M, at, route[i]);
    int kind = e ? e->kind : HE_WALK, dir = e ? e->dir : 0;
    const HuntNode& T = M.nodes[route[i]];
    bool lineUp = (kind == HE_JUMP || kind == HE_DROP) ? std::abs(dx) <= 28 : std::abs(dx) <= 6;
    if (!lineUp) return hKeys(dx > 0 ? 1 : -1, t.aim);
    if (B.lineFrom != at || B.lineTo != route[i]) { B.lineFrom = at; B.lineTo = route[i]; B.tryT = 0; }
    HuntTry tr = huntTry(L, P, t, kind, dir, kind == HE_UP || kind == HE_DOWN ? 600 : 140);
    bool good = tr.ok && tr.floor == T.floor && std::abs(tr.x - T.x) <= 48;
    if (good) { B.macro = tr.keys; B.pos = 1; committed = true; return tr.keys.empty() ? none : tr.keys[0]; }
    if (++B.tryT > 45) { B.penalty.push_back({(long long)at * 65536 + route[i], tick + 300}); B.tryT = 0; }
    if ((kind == HE_JUMP || kind == HE_DROP) && std::abs(dx) > 3) return hKeys(dx > 0 ? 1 : -1, t.aim);
    return none;
}

// would this rock hit him, if he kept to these keys? (the rock moved as Sammy's rocks move; floors and pillars stop it)
static bool thiefRockHits(const Level& L, const Params& P, Sammy c, Shot sh, const std::vector<Input>& keys, int ticks) {
    c.brain.reset(); c.sounds.clear();
    for (int i = 0; i < ticks; i++) {
        huntStep(L, P, c, keys[std::min((size_t)i, keys.size() - 1)]);
        if (c.lifeLost || c.st == 30) return true;
        if (!moveRock(sh) || hRockBlocked(L, c, sh.r)) return false;
        if (hSect(mkRect(c.r.l + 2, c.r.t, c.r.r - 2, c.r.b), sh.r)) return true;
    }
    return false;
}

// the key the thief is after: 0.. a level item, 1000.. a dropped key, 2000: Sammy's. Its box
static bool thiefTarget(const Level& L, const Sammy& s, int id, QR& box) {
    if (id >= 0 && id < 1000) {
        if (id >= (int)L.items.size() || id >= (int)s.itemsLeft.size() || !s.itemsLeft[id] || L.items[id].type != ITEM_KEY) return false;
        box = itemBox(L.items[id]); return true;
    }
    if (id >= 1000 && id < 2000) {
        size_t k = (size_t)(id - 1000); if (k >= s.drops.size() || !s.drops[k].on || s.drops[k].type != kDropKey) return false;
        box = dropBox(kDropKey, s.drops[k].x, s.drops[k].y); return true;
    }
    if (id == 2000) { if (s.keys <= 0 || s.st == 1 || s.st == 55 || s.st == 30 || s.health <= 0) return false; box = s.r; return true; }
    return false;
}
// the place on the map under a box (the nearest standing place on a floor just under its foot)
static int thiefNodeUnder(const HuntMap& M, const QR& b) {
    int best = -1, bd = 1 << 30, x = hCx(b);
    for (size_t i = 0; i < M.nodes.size(); i++) {
        const HuntNode& a = M.nodes[i];
        if (a.floor < 0 || a.y < b.b - 6 || a.y > b.b + 60) continue;
        int d = std::abs(a.x - x) + (a.y - b.b) * 2;
        if (d < bd) { bd = d; best = (int)i; }
    }
    return best;
}

static Input thiefInput(const Level& L, const Params& P, Sammy& s, Sammy& t) {
    Input none; none.aim = t.aim;
    t.thiefTaunt = false;
    if (!t.hmap || !t.brain) return none;
    const HuntMap& M = *t.hmap; HuntBrain& B = *t.brain;
    const int tick = t.t;
    if (t.thiefDodgeT > 0) t.thiefDodgeT--;
    if (B.pos < B.macro.size()) return B.macro[B.pos++];
    B.macro.clear(); B.pos = 0;
    if (!hOnFloor(t)) return none;                               // (in the air, on a ladder: his move carries him)
    auto commit = [&](const std::vector<Input>& keys) { B.macro = keys; B.pos = 1; return keys.empty() ? none : keys[0]; };
    const bool samHere = !s.won && !s.dead && s.st != 1 && s.st != 55 && s.st != 30 && s.health > 0;

    // a rock on its way to him: one time in three he dodges it (if a jump or a duck gets him clear)
    if (t.thiefDodgeT == 0)
        for (auto& sh : s.shots) {
            if (!sh.on || sh.st >= 1000 || std::abs(hCx(sh.r) - hCx(t.r)) > 110 || std::abs(sh.r.t - t.r.t) > 80) continue;
            std::vector<Input> stay{hKeys(0, t.aim)};
            if (!thiefRockHits(L, P, t, sh, stay, 24)) continue;
            t.thiefDodgeT = 30;                                   // (this rock: decided, once)
            if (thiefRand(t) % 3 != 0) break;
            int away = hCx(sh.r) < hCx(t.r) ? 1 : -1;
            std::vector<std::vector<Input>> opts;
            auto seq = [&](Input a, int jumpTicks) { std::vector<Input> v; for (int i = 0; i < 24; i++) { Input b = a; b.jumpHeld = a.jumpHeld && i < jumpTicks; v.push_back(b); } return v; };
            Input j0 = hKeys(0, t.aim); j0.jumpHeld = true; opts.push_back(seq(j0, 8));
            Input dn = hKeys(0, t.aim); dn.down = true; opts.push_back(seq(dn, 0));
            Input ja = hKeys(away, t.aim); ja.jumpHeld = true; opts.push_back(seq(ja, 8));
            for (auto& o : opts) if (!thiefRockHits(L, P, t, sh, o, 24)) return commit(o);
            break;
        }

    const int cur = huntNodeOf(M, t);
    if (cur < 0) return none;

    if (t.keys <= 0) {                                           // no key: after one he has noticed (and keeps after it)
        QR box;
        if (t.thiefChase >= 0 && !thiefTarget(L, s, t.thiefChase, box)) t.thiefChase = -1;
        if (t.thiefChase < 0) {
            int best = -1, bd = 1 << 30;
            auto consider = [&](int id) {
                QR b; if (!thiefTarget(L, s, id, b)) return;
                int dx = std::abs(hCx(b) - hCx(t.r)), dy = std::abs(b.b - t.r.b);
                if (dx > t.thiefRange || dy > 60) return;
                if (dx + dy < bd) { bd = dx + dy; best = id; } };
            for (size_t i = 0; i < L.items.size(); i++) consider((int)i);
            for (size_t k = 0; k < s.drops.size(); k++) consider(1000 + (int)k);
            if (samHere) consider(2000);
            t.thiefChase = best;
        }
        if (t.thiefChase < 0 || !thiefTarget(L, s, t.thiefChase, box)) {   // nothing: he waits, watching Sammy
            if (samHere) {                                        // (but keeps out of his way when he comes near)
                const int sn0 = huntNodeBelow(M, s);
                std::vector<int> ds0 = thiefDists(M, sn0, nullptr, nullptr);
                if (sn0 >= 0 && ds0[cur] < 50) goto flee;
            }
            int want = hCx(s.r) > hCx(t.r) ? 1 : 0;
            if (samHere && t.face != want && (tick % 40) == 0) return hKeys(want ? 1 : -1, t.aim);
            return none;
        }
        int goal = t.thiefChase == 2000 ? huntNodeBelow(M, s) : thiefNodeUnder(M, box);
        if (goal < 0 || goal == cur) {
            int dx = hCx(box) - hCx(t.r);
            return std::abs(dx) > 1 ? hKeys(dx > 0 ? 1 : -1, t.aim) : none;
        }
        std::vector<int> kinds, route = huntRoute(M, B, tick, cur, goal, &kinds);
        bool lift = false; for (int k : kinds) if (thiefLiftMove(k)) lift = true;
        if (route.empty() || lift) { t.thiefChase = -1; return none; }   // (no way there on foot: he gives it up)
        bool c; return thiefFollow(L, P, t, M, B, tick, cur, route, kinds, c);
    }

    // with a key (or Sammy coming at him): away from Sammy
    if (!samHere) { t.thiefTaunt = t.keys > 0; return none; }
flee:
    const int sn = huntNodeBelow(M, s);
    std::vector<int> ds = thiefDists(M, sn, nullptr, nullptr), prev;
    if (sn < 0 || ds[cur] > 420) { t.thiefTaunt = t.keys > 0; return none; }   // far off (or no way to him): he taunts
    std::vector<int> dt = thiefDists(M, cur, &ds, &prev);
    auto worth = [&](int n) { return std::min(ds[n], 600); };
    int best = cur, bv = worth(cur);
    for (size_t n = 0; n < M.nodes.size(); n++) {
        if (M.nodes[n].floor < 0 || dt[n] >= (1 << 29)) continue;
        int v = worth((int)n);
        if (v > bv || (v == bv && dt[n] < dt[best])) { bv = v; best = (int)n; }
    }
    if (t.thiefGoal >= 0 && t.thiefGoal < (int)M.nodes.size() && t.thiefGoal != best && dt[t.thiefGoal] < (1 << 29)
        && worth(t.thiefGoal) + 24 >= bv) best = t.thiefGoal;   // (he sticks to where he was going unless there's much better)
    t.thiefGoal = best;
    if (best == cur) {                                           // nowhere better: he holds his ground, facing Sammy
        if (ds[cur] > 150) { t.thiefTaunt = t.keys > 0; return none; }
        int want = hCx(s.r) > hCx(t.r) ? 1 : 0;
        if (t.face != want && (tick % 20) == 0) return hKeys(want ? 1 : -1, t.aim);
        return none;
    }
    std::vector<int> route, kinds;
    for (int v = best; v != cur && v >= 0; v = prev[v]) route.push_back(v);
    std::reverse(route.begin(), route.end());
    int from = cur;
    for (int v : route) { const HuntEdge* e = huntEdge(M, from, v); kinds.push_back(e ? e->kind : HE_WALK); from = v; }
    bool c; return thiefFollow(L, P, t, M, B, tick, cur, route, kinds, c);
}
