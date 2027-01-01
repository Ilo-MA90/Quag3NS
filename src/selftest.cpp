// Quagmire 3 self-test: plays the sample levels with scripted buttons and checks the results.
// Run:  quagmire3 --selftest <levels folder>     (prints PASS/FAIL lines, exit code 0 when all pass)
#include "world.h"
#include "original.h"
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <functional>
#include <sstream>

static bool readLevel(const std::string& path, Level& L) {
    std::ifstream f(path); if (!f) return false;
    std::stringstream ss; ss << f.rdbuf(); std::string err;
    if (!L.load(ss.str(), &err)) { printf("  %s: %s\n", path.c_str(), err.c_str()); return false; }
    return true;
}

using Plan = std::function<void(const Sammy&, int, Input&)>;
// once Sammy stands on the floor under the exit, the player rolls over under its dome and holds Q
static bool exitSeek(const Level& L, const Sammy& s, Input& in) {
    if (!L.hasExit()) return false;
    if (s.st == 50 || s.st == 55) return true;
    float fy0 = floorUnder(L, L.exit);
    if ((s.st == 11 || s.st == 7 || s.st == 10) && s.r.b < fy0 && std::fabs((s.r.l + s.r.r) / 2.0f - L.exit.x) < 60) { in = Input(); in.aim = 9; return true; }   // over it: let go
    bool standing = s.st == 0 || s.st == 13 || s.st == 5 || s.st == 6 || s.st == 3 || s.st == 4 || s.st == 15 || s.st == 16 || s.st == 17;
    float fy = floorUnder(L, L.exit), cx = (s.r.l + s.r.r) / 2.0f;
    if (!standing || std::fabs(s.r.b - fy) > 1.5f) return false;
    const Floor* ef = nullptr;                                     // the floor the exit hangs over: Sammy has to be on that one
    for (auto& f : L.floors) for (auto& g : f.segs) { float x1 = std::min(g.x1, g.x2), x2 = std::max(g.x1, g.x2);
        if (L.exit.x >= x1 && L.exit.x <= x2 && std::fabs(g.y1 + (L.exit.x - g.x1) / (g.x2 - g.x1) * (g.y2 - g.y1) - fy) < 1) ef = &f; }
    if (!ef) return false;
    float lo = 1e9f, hi = -1e9f; for (auto& p : ef->pts) { lo = std::min(lo, p.x); hi = std::max(hi, p.x); }
    if (cx < lo || cx > hi) return false;
    in = Input(); in.aim = 9;
    QR b = teleporterBox(L, L.exit);                               // Q works when the middle of him is under the dome
    bool under = s.r.l + 5 < b.r && s.r.r - 5 > b.l;
    if (s.st == 5 || s.st == 6) { if (!under) { bool r = (b.l + b.r) / 2.0f > cx; in.right = r; in.left = !r; } return true; }
    if (under) in.rotorHeld = true; else if ((b.l + b.r) / 2.0f > cx) in.right = true; else in.left = true;
    return true;
}
static Sammy play(const Level& L, const Params& P, const Plan& plan, int frames = 1500) {
    Sammy s = newSammy(L);
    for (int f = 0; f < frames && !s.won && !s.dead && s.lives == 3; f++) { Input in; plan(s, f, in); exitSeek(L, s, in); stepSammy(L, s, P, in); }   // one attempt: stops at the first lost life
    return s;
}

// waits until Sammy has finished beaming in (and raised his arm if he has rocks)
static void settle(const Level& L, Sammy& s, const Params& P) {
    for (int i = 0; i < 300 && (s.st == 1 || s.st == 12 || s.respawnT > 0); i++) { Input in; stepSammy(L, s, P, in); }
    for (int i = 0; i < 4; i++) { Input in; stepSammy(L, s, P, in); }
}

// Picks up level item k as in Sammy: roll over to it, stand still, hold Q (he bends down for it); then follows 'then'
static Plan pickThen(const Level& L, int k, Plan then) {
    float ix = L.items[k].p.x;
    return [=](const Sammy& s, int f, Input& in) {
        if (k >= (int)s.itemsLeft.size() || !s.itemsLeft[k]) { then(s, f, in); return; }
        float cx = s.r.l + 6.5f;                                // the middle of his 12 px standing box
        if (s.st == 45) return;
        if (cx < ix - 2) in.right = true; else if (cx > ix + 2) in.left = true; else in.rotorHeld = true;
    };
}

// Frames (relative to rolling off the ramp lip) in which one jump press reaches the goal.
static std::vector<int> jumpWindow(const Level& L, const Params& P) {
    int lip = -1;
    { Sammy s = newSammy(L); for (int f = 0; f < 900 && lip < 0 && s.lives == 3; f++) { Input in; in.right = true; auto m = s.mode; stepSammy(L, s, P, in); if (m == Sammy::GROUND && s.mode == Sammy::AIR && s.x > 200) lip = f; } }
    std::vector<int> w;
    for (int jf = 0; jf < 300; jf++) {
        Sammy s = play(L, P, [&](const Sammy&, int f, Input& in) { in.right = true; in.jumpPressed = f == jf; }, 900);
        if (s.won) w.push_back(jf - lip);
    }
    return w;
}

int selftest(const std::string& dir) {
    int fails = 0;
    auto check = [&](bool ok, const std::string& what) { printf("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str()); if (!ok) fails++; };
    Params P;
    Level drop, hard, boost, hills, maze, rotor;
    check(readLevel(dir + "/momentum/001 The Drop.q3l", drop) && readLevel(dir + "/momentum/002 The Drop - Hard.q3l", hard) && readLevel(dir + "/momentum/003 Boost Gap.q3l", boost) &&
          readLevel(dir + "/004 Hills.q3l", hills) && readLevel(dir + "/005 Pad Maze.q3l", maze) && readLevel(dir + "/006 Up and Over.q3l", rotor), "sample levels load");
    if (fails) { printf("(the sample levels aren't all in %s: the tests that play them can't run)\n1 failed\n", dir.c_str()); return 1; }
    // Up the Ladder: roll to the ladder, climb it with W (Sammy's climbing states 20-26), then the exit on the top floor
    {   Level lad; check(readLevel(dir + "/013 Up the Ladder.q3l", lad) && lad.ladders.size() == 1 && lad.ladders[0].top == 1 && lad.ladders[0].bot == 0, "a ladder joins its two floors");
        Sammy s = newSammy(lad); bool climbed = false;
        for (int f = 0; f < 4000 && !s.won && s.lives == 3; f++) {
            Input in;
            if (s.st >= 20 && s.st <= 26) { in.up = true; climbed = true; }
            else if (s.r.b > 300) {                                // on the bottom floor: over to the ladder, then up
                float cx = (s.r.l + s.r.r) / 2.0f, lx = lad.ladders[0].x + 9;
                if (std::fabs(cx - lx) < 7 && (s.st == 0 || s.st == 13)) in.up = true; else if (cx < lx) in.right = true; else in.left = true;
            }
            exitSeek(lad, s, in); stepSammy(lad, s, P, in);
        }
        check(climbed && s.won, "Up the Ladder: climbs the ladder and leaves by the exit"); }

    // Going Up: rides a lift across a gap, then a wide one up to the exit ledge (lifts: CODE 3 $19BC)
    {   Level up; check(readLevel(dir + "/014 Going Up.q3l", up) && up.lifts.size() == 2, "the lift sample loads");
        { Level c; c.load(up.save()); check(c.save() == up.save() && c.lifts.size() == 2 && !c.lifts[1].horiz && c.lifts[1].wide && c.lifts[1].hi == 386, "lifts save and load"); }
        Sammy s = newSammy(up); bool rodeA = false, rodeB = false, go = false, wasLift = false;
        for (int f = 0; f < 8000 && !s.won && s.lives == 3 && s.lifts.size() == 2; f++) {
            Input in; in.aim = 9;
            const LiftRT &a = s.lifts[0], &b = s.lifts[1]; float cx = (s.r.l + s.r.r) / 2.0f;
            bool stand = s.st == 0 || s.st == 13;
            // the player: on a floor, wait for the lift to come close, then roll onto it and let go; on a lift, wait
            // for the far end, then roll off
            if (s.onLift && s.plat == 0) { rodeA = true; if (!go) go = a.r.r >= 352 && a.speed > 0 && stand; else if (s.r.l > a.r.r + 2) go = false; }
            else if (s.onLift && s.plat == 1) { rodeB = true; if (!go) go = b.r.t <= 140 && b.speed < 0 && stand; }
            else if (s.onPlat && s.pk == PK_FLOOR && s.plat == 0) { if (cx < 85) in.right = true; else if (!go) go = a.r.l <= 106 && a.speed > 0 && stand; }
            else if (s.onPlat && s.pk == PK_FLOOR && s.plat == 1) { if (cx < 400 && !rodeB) in.right = true; else if (!go) go = b.r.t >= 366 && stand; }
            if (go) in.right = true;
            if (go && ((s.onLift && !wasLift) || (!s.onLift && wasLift && s.onPlat))) go = false;   // arrived: let go
            wasLift = s.onLift;
            exitSeek(up, s, in); stepSammy(up, s, P, in);
        }
        check(rodeA && rodeB && s.won, "Going Up: rides one lift across and another up, then leaves by the exit"); }

    // The Code: press the lock's buttons in the right order (Sammy rolls to each and presses Q); the pillar goes, he leaves
    {   Level cl; check(readLevel(dir + "/015 The Code.q3l", cl) && cl.lock.on && cl.walls.size() == 1, "the code lock sample loads");
        auto run = [&](bool right, Sammy& s) {
            s = newSammy(cl); settle(cl, s, P);
            std::vector<int> code = s.lockCode; if (!right) { code = s.lockCode; code[0] = code[0] == 1 ? 2 : 1; }
            size_t k = 0; int wait = 0;
            for (int f = 0; f < 4000 && !s.won && s.lives == 3 && !s.dead; f++) {
                Input in; in.aim = 9;
                if (k < code.size()) {
                    QR btn = s.lockBtns[code[k] - 1]; float tx = (btn.l + btn.r) / 2.0f, cx = (s.r.l + s.r.r) / 2.0f;
                    if (s.lockT != 0 || s.st == 60) wait = 1;
                    else if (wait) { wait = 0; k++; }
                    else if (s.st == 0 || s.st == 13 || s.st == 5 || s.st == 6) {
                        float d = tx - cx; bool still = s.st == 0 || s.st == 13;
                        bool over = s.r.l + 5 < btn.r && s.r.r - 5 > btn.l;     // his reach (as keyExtra tests it) over the button
                        if (still && over) in.rotorHeld = true;
                        else if (still || (s.st == 5 && (s.sub < 5 || std::fabs(d) > 12))) { in.right = d > 0; in.left = d < 0; }
                    }
                }
                if (k >= code.size() && s.lockT == 0) exitSeek(cl, s, in);
                stepSammy(cl, s, P, in);
            }
        };
        Sammy a; run(true, a); check(a.won && !a.walls[0].on, "The Code: the right code takes the pillar away, and he leaves by the exit");
        Sammy b; run(false, b); check(!b.won && b.walls[0].on && b.lockOn && b.lockIn.empty(), "The Code: a wrong code leaves the pillar, and the lock starts again"); }

    // a bar: jumping with the arm up (Q) catches it; he moves along it hanging; Space drops him
    {   Level bl; bl.load("quagmire3-level 1\nstart 60 300\nfloor 20,310 400,310\nbar 30 300 245\n"); bl.build();
        Sammy s = newSammy(bl); settle(bl, s, P); bool hung = false; int x0 = 0, moved = 0;
        for (int f = 0; f < 600; f++) {
            Input in; in.aim = 9;
            if (!hung && (s.st == 0 || s.st == 13)) in.jumpHeld = in.jumpPressed = true;
            if (!hung && (s.st == 7 || s.st == 11)) in.rotorHeld = true;
            if (s.onBar && !hung) { hung = true; x0 = s.r.l; }
            if (hung && f < 400) in.right = true;
            if (hung && s.onBar) moved = s.r.l - x0;
            if (f > 420 && f < 430 && s.onBar) in.jumpHeld = in.jumpPressed = true;
            stepSammy(bl, s, P, in);
        }
        check(hung && moved > 40 && !s.onBar && std::abs(s.r.b - 310) <= 1, "a bar: caught with the arm up, travelled along (" + std::to_string(moved) + " px), let go onto the floor"); }

    // Hang On: jump at the pit with the arm up, along the bar, drop, out by the exit
    {   Level hl; check(readLevel(dir + "/016 Hang On.q3l", hl) && hl.bars.size() == 1, "the bar sample loads");
        Sammy s = newSammy(hl); settle(hl, s, P); bool hung = false;
        for (int f = 0; f < 3000 && !s.won && s.lives == 3; f++) {
            Input in; in.aim = 9; int cx = (s.r.l + s.r.r) / 2;
            if (s.onBar) { hung = true; if (cx < 432) in.right = true; else in.jumpHeld = in.jumpPressed = true; }
            else if (!hung) {
                in.right = true;
                if (s.st == 5 && s.sub >= 5 && cx >= 222) in.jumpHeld = in.jumpPressed = true;
                if ((s.st == 11 || s.st == 7) && cx > 200) in.rotorHeld = true;
            }
            exitSeek(hl, s, in); stepSammy(hl, s, P, in);
        }
        check(hung && s.won, "Hang On: along the bar over the pit, out by the exit"); }

    // a trapdoor opens when Sammy rolls onto it, and he drops through
    {   Level tl; tl.load("quagmire3-level 1\nstart 40 300\nfloor 20,300 300,300 trap=120\nfloor 20,400 300,400\n"); tl.build();
        Sammy s = newSammy(tl); settle(tl, s, P);
        for (int f = 0; f < 400; f++) { Input in; in.aim = 9; in.right = s.r.l < 200; stepSammy(tl, s, P, in); }
        check(s.trapOpen.size() == 2 && s.trapOpen[0].size() == 1 && s.trapOpen[0][0] && std::abs(s.r.b - 400) <= 1, "a trapdoor drops open under Sammy and he falls to the floor below"); }

    // a wall stops him rolling into it
    {   Level wl; wl.load("quagmire3-level 1\nstart 40 300\nfloor 20,300 400,300\nwall 200 200 300 pillar\n"); wl.build();
        Sammy s = newSammy(wl); settle(wl, s, P);
        for (int f = 0; f < 300; f++) { Input in; in.aim = 9; in.right = true; stepSammy(wl, s, P, in); }
        check(s.r.r <= 205 && s.r.r > 180, "a wall stops Sammy (his right edge " + std::to_string(s.r.r) + ")"); }

    // a lift turns round at its limits, and carries Sammy standing on it
    {   Level l1; l1.floors.push_back(Floor{}); l1.floors[0].pts = {{20, 300}, {120, 300}};
        Lift d; d.x = 200; d.y = 200; d.horiz = true; d.speed = 2; d.lo = 150; d.hi = 300; l1.lifts.push_back(d); l1.start = {60, 290}; l1.build();
        Sammy s = newSammy(l1); int turns = 0, sp = s.lifts[0].speed; short minL = 999, maxR = -999;
        for (int i = 0; i < 400; i++) { liftTick(s); if (s.lifts[0].speed != sp) { turns++; sp = s.lifts[0].speed; } minL = std::min(minL, s.lifts[0].r.l); maxR = std::max(maxR, s.lifts[0].r.r); }
        check(turns >= 4 && minL >= 148 && minL <= 152 && maxR >= 300 && maxR <= 302, "a lift goes to and fro between its limits");
        Sammy t = newSammy(l1); t.r = mkRect(s.lifts[0].r.l + 8, s.lifts[0].r.t - 44, s.lifts[0].r.l + 20, s.lifts[0].r.t); t.st = 0; t.lifts = s.lifts;
        liftTick(t);
        int x0 = t.r.l, lx0 = t.lifts[0].r.l; Input none;
        check(t.onLift && t.r.b == t.lifts[0].r.t, "standing over a lift puts Sammy on it");
        Sammy u = t; for (int i = 0; i < 40; i++) stepSammy(l1, u, P, none);
        check(u.onLift && u.r.b == u.lifts[0].r.t && std::abs((u.r.l - u.lifts[0].r.l) - (x0 - lx0)) <= 1, "a lift going across carries him with it"); }

    // save and load give the same level back
    { Level b; b.load(drop.save()); check(b.save() == drop.save() && b.floors.size() == 2 && b.hasExit() && b.exit.x == drop.exit.x, "level file save/load round trip"); }
    { Level o; o.load("quagmire3-level 1\nstart 40 300\nfloor 20,310 300,310\nfloor goal 400,310 600,310\n");
      check(o.hasExit() && o.exit.x == 500 && std::fabs(o.exit.y - 310) < 0.5f && !o.floors[1].goal, "an older file's goal floor becomes an exit teleporter"); }

    // Sammy's rolling hop on the flat, recorded in the original: the box's left edge goes 115 -> 171 (56 px), up to 19 px high
    { Level f; f.load("quagmire3-level 1\nstart 40 330\nfloor 20,330 600,330\n");
      Sammy s = newSammy(f); settle(f, s, P); int x0 = -1, x1 = -1, top = 0, t0 = 0;
      for (int fr = 0; fr < 300 && x1 < 0; fr++) { Input in; in.right = true; in.jumpPressed = fr == 40; int was = s.st; int wl = s.r.l; stepSammy(f, s, P, in);
          if (s.st == 11 && was == 5) { x0 = wl; t0 = s.r.b; } if (s.st == 11) top = std::max(top, t0 - (int)s.r.b + 5); if (x0 >= 0 && s.st == 11 && s.sub == 11) x1 = s.r.l; }
      check(x1 - x0 == 56 && top == 19, "rolling hop " + std::to_string(x1 - x0) + " px long, " + std::to_string(top) + " px high (Sammy: 56, 19)"); }

    // The momentum system (off by default: Sammy's own speed everywhere). These test it switched on.
    check(!Params().momentum, "momentum off by default (Sammy's own speed)");
    Params PM = P; PM.momentum = true;
    // The Drop: a jump on the edge at speed reaches the goal (a 6-frame window; the hard version 2), no jump falls short
    // (with the optional 3-frame jump grace from the settings file; Sammy itself has none, which is the default)
    check(Params().coyote == 0, "no jump grace by default, as in Sammy");
    { Params G = PM; G.coyote = 3; auto w = jumpWindow(drop, G); std::string t; for (int v : w) t += std::to_string(v) + " ";
      check(w.size() == 6, "The Drop jump window with grace " + std::to_string(w.size()) + " frames [ " + t + "] (wanted 6)"); }
    { Params G = PM; G.coyote = 3; auto w = jumpWindow(hard, G); check(w.size() == 2, "The Drop: Hard jump window with grace " + std::to_string(w.size()) + " frames (wanted 2)"); }
    { auto w = jumpWindow(drop, PM); check(w.size() == 2, "The Drop jump window without grace " + std::to_string(w.size()) + " frames (wanted 2)"); }
    { Sammy s = play(drop, PM, [](const Sammy&, int, Input& in) { in.right = true; }); check(s.lives < 3, "The Drop without a jump falls short (loses a life)"); }

    // Boost Gap: needs the boost
    { Plan jumpAtEdge = [](const Sammy& s, int, Input& in) { in.right = true; in.jumpPressed = s.mode == Sammy::GROUND && s.x > 270; };
      Sammy a = play(boost, PM, pickThen(boost, 0, jumpAtEdge)); Level nb = boost; nb.items.clear(); Sammy b = play(nb, PM, jumpAtEdge);
      check(a.won && !b.won, "Boost Gap: cleared with the boost, not without"); }

    // Hills: rolling right reaches the goal; speed goes above base downhill and below base uphill
    { float mx = 0, mn = 99; Sammy s = newSammy(hills);
      for (int f = 0; f < 1500 && !s.won && s.lives == 3; f++) { Input in; in.right = true; exitSeek(hills, s, in); stepSammy(hills, s, PM, in); if (s.mode == Sammy::GROUND && f > 30) { mx = std::max(mx, s.sp); mn = std::min(mn, s.sp); } }
      char b[96]; snprintf(b, sizeof b, "Hills: speed ranged %.1f to %.1f px/frame (base 2), goal reached", mn, mx);
      check(s.won && mx > 2.5f && mn < 1.5f, b); }

    // momentum off: on the same hills he always rolls at Sammy's own speed
    { float mx = 0, mn = 99; Sammy s = newSammy(hills);
      for (int f = 0; f < 1500 && !s.won && s.lives == 3; f++) { Input in; in.right = true; exitSeek(hills, s, in); stepSammy(hills, s, P, in); if (s.mode == Sammy::GROUND && s.st == 5 && f > 30) { mx = std::max(mx, s.sp); mn = std::min(mn, s.sp); } }
      char b[96]; snprintf(b, sizeof b, "Hills with momentum off: speed %.1f to %.1f px/frame (always 2)", mn, mx);
      check(mx == 2.0f && mn == 2.0f, b); }

    // Pad Maze: through teleporter pairs 1-4 (stand under each dome, press Q) to the exit; pair 5 is a trap over the pit
    { int tele = 0, cheerExit = 0, cheerPad = 0;
      auto run = [&](bool trap) { tele = 0; if (!trap) cheerExit = cheerPad = 0;
        Plan p = [&](const Sammy& s, int, Input& in) {
            in.right = true;
            if (s.st != 0 && s.st != 13 && s.st != 5 && s.st != 6) return;
            float cx = (s.r.l + s.r.r) / 2.0f;
            for (size_t q = 0; q < maze.pads.size(); q += 2) {            // each pair is listed entrance first
                const Pad& pd = maze.pads[q];
                if ((pd.pair == 5) != trap || std::fabs(s.r.b - pd.p.y) > 1 || std::fabs(cx - (pd.p.x - 1.5f)) > 14) continue;
                QR b = teleporterBox(maze, pd.p); bool under = s.r.l + 5 < b.r && s.r.r - 5 > b.l;
                in.right = !under && cx < pd.p.x; in.left = !under && cx > pd.p.x;
                if (under && (s.st == 0 || s.st == 13)) in.rotorHeld = true;
            }
        };
        Sammy s = newSammy(maze);
        for (int f = 0; f < 4000 && !s.won && s.lives == 3; f++) { Input in; p(s, f, in); exitSeek(maze, s, in); stepSammy(maze, s, P, in); if (s.events & EV_TELEPORT) tele++;
            for (int id : s.sounds) if (id == 450) { if (s.won) cheerExit++; else cheerPad++; } }
        return s; };
      Sammy a = run(false); int ta = tele; Sammy b = run(true);
      check(a.won && ta == 4, "Pad Maze: through 4 teleporters to the exit (" + std::to_string(ta) + " teleports)");
      check(cheerExit == 0 && cheerPad == 0, "no \"All right!\": not at the level's own teleporters, nor at the exit (Quagmire 3)");
      check(b.lives < 3, "Pad Maze: the trap teleporter drops Sammy in the pit (loses a life)");
      { Level tr; tr.load("quagmire3-level 1\nstart 40 300\nfloor 20,300 220,300\nexit 610 100\nfloor 590,100 630,100\npad 1 140 300\npad 1 400 120\n");
        Sammy n = newSammy(tr), t = newSammy(tr); bool went = false;
        for (int f = 0; f < 3000 && t.lives == 3; f++) { Input in; float cx = (t.r.l + t.r.r) / 2.0f;
            QR b = teleporterBox(tr, tr.pads[0].p); bool under = t.r.l + 5 < b.r && t.r.r - 5 > b.l;
            if (!went) { in.right = !under; if (under && (t.st == 0 || t.st == 13)) in.rotorHeld = true; } (void)cx;
            stepSammy(tr, t, P, in); if (t.events & EV_TELEPORT) went = true; }
        check(went && t.lives == 2 && t.r.l == n.r.l && t.r.b == n.r.b, "a lost life after a trap teleporter puts Sammy back at the level's start"); }
      // an in-level teleporter moves only Sammy: a lift and an enemy carry on just as if he had never used it
      { Level sm; sm.load("quagmire3-level 1\nstart 40 300\nfloor 20,300 220,300\nfloor 400,300 620,300\nexit 610 100\nfloor 590,100 630,100\npad 1 140 300\npad 1 500 300\nlift 300 200 across narrow 1 100 360\nenemy 3 450 266 left 3 0\n");
        Sammy a = newSammy(sm), c = newSammy(sm); bool went = false; int at = -1;
        for (int f = 0; f < 900; f++) { Input in;
            QR b = teleporterBox(sm, sm.pads[0].p); bool under = a.r.l + 5 < b.r && a.r.r - 5 > b.l;
            if (!went) { in.right = !under; if (under && (a.st == 0 || a.st == 13)) in.rotorHeld = true; }
            stepSammy(sm, a, P, in); if (!went && (a.events & EV_TELEPORT)) { went = true; at = f; }
            Input none; stepSammy(sm, c, P, none); }
        bool same = a.lifts.size() == 1 && a.lifts[0].r.l == c.lifts[0].r.l && a.foes.size() == 1 && a.foes[0].r.l == c.foes[0].r.l && a.foes[0].r.t == c.foes[0].r.t;
        check(went && at > 0 && same, "an in-level teleporter moves only Sammy; the lifts and enemies carry on"); } }

    // Up and Over: fuel, rotor on, climb, fly right, press down onto the high goal; without fuel the rotor won't start
    { Plan plan = [](const Sammy& s, int, Input& in) {
          if (!s.rotor) { in.rotorHeld = true; return; }                                         // Q held: the rotor unfolds
          if (s.x < 460) { in.up = s.y > 130; in.right = s.y <= 140; } else in.down = true; };   // over the ledge: down lands him
      Sammy a = play(rotor, P, pickThen(rotor, 0, plan), 3000);
      Level nf = rotor; nf.items.clear(); Sammy b = play(nf, P, [](const Sammy& s, int f, Input& in) { in.rotorPressed = f % 10 == 0; in.up = true; (void)s; }, 300);
      check(a.won, "Up and Over: fuel, rotor and flight reach the high goal (gas left " + std::to_string(a.gas) + ")");
      check(!b.rotor && b.mode == Sammy::GROUND, "Up and Over: no fuel, no rotor"); }

    // Rocks, compared with throws recorded in the original Sammy (moves every 2nd frame):
    //   level throw (aim 9):  dx 8, y steps 0 0 1 1 1 1 1 2 2 2 2 2 3
    //   straight up (aim 2):  dx 0, y steps -8 -8 -7 -7 -7 -7 -7 -6 -6 -6 -6 -6 -5   (band 1 is a little forward: dx 1, dy -7)
    //   up-right (aim 6):     dx 5, y steps -3 -3 -2 -2 -2 -2 -2 -1 -1 -1 -1 -1 0
    { check(aimBandFromY(188) == 9 && aimBandFromY(0) == 2 && aimBandFromY(479) == 17, "aim bands from the pointer's height match Sammy (y 188 level)");
      auto throwRock = [&](int aim, std::vector<int>& dys, int& dx) {
          Level f; f.load("quagmire3-level 1\nstart 100 350\nfloor 20,350 600,350\n");
          Sammy s = newSammy(f); settle(f, s, P);
          for (int i = 0; i < 100 && !(s.aim == aim && s.st == 13); i++) { Input in; in.aim = aim; stepSammy(f, s, P, in); }
          Input fire; fire.firePressed = true; fire.aim = aim; stepSammy(f, s, P, fire);
          std::vector<float> ys; size_t was = 0; dys.clear(); dx = 99;
          for (int i = 0; i < 80; i++) { Input in; in.aim = aim; stepSammy(f, s, P, in);
              if (!s.shots.empty()) { if (was == 0 || s.t % 2 == 0) ys.push_back(s.shots[0].y); dx = s.shots[0].dx; } was = s.shots.size(); }
          for (size_t k = 1; k < ys.size() && dys.size() < 13; k++) dys.push_back((int)std::lround(ys[k] - ys[k - 1]));
          return s; };
      auto same = [](const std::vector<int>& a, std::vector<int> b) { if (a.size() < b.size()) { printf("    got:"); for (int v : a) printf(" %d", v); printf("\n"); return false; } std::vector<int> c(a.begin(), a.begin() + b.size()); if (c != b) { printf("    got:"); for (int v : a) printf(" %d", v); printf("\n"); } return c == b; };
      std::vector<int> d; int dx;
      throwRock(9, d, dx); check(dx == 8 && same(d, {0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3}), "level throw arcs down like Sammy's");
      throwRock(2, d, dx); check(dx == 0 && same(d, {-8, -8, -7, -7, -7, -7, -7, -6, -6, -6, -6, -6, -5}), "straight-up throw slows like Sammy's");
      throwRock(6, d, dx); check(dx == 5 && same(d, {-3, -3, -2, -2, -2, -2, -2, -1, -1, -1, -1, -1, 0}), "up-right throw matches Sammy's");
      Level f; f.load("quagmire3-level 1\nstart 100 350\nfloor 20,350 600,350\n");
      Sammy s = newSammy(f); settle(f, s, P);
      int thrown = 0, used = 0, ammo0 = s.ammo; for (int i = 0; i < 600; i++) { Input in; in.fireHeld = true; in.aim = 9; int a = s.ammo; stepSammy(f, s, P, in); if (s.events & EV_FIRE) thrown++; if (s.ammo < a) used++; }
      check(ammo0 == kAmmoStart && used == kAmmoStart && s.ammo == 0 && thrown >= 5 && s.lives == 3, "Sammy has 10 rocks; throwing stops when they run out (" + std::to_string(thrown) + " flew, at most 5 at once)");
      for (int i = 0; i < 10; i++) { Input in; in.down = true; stepSammy(f, s, P, in); }
      float x0 = s.x; for (int i = 0; i < 30; i++) { Input in; in.down = true; in.right = true; stepSammy(f, s, P, in); }
      check(s.ducking && std::fabs(s.x - x0) < 1, "ducking (S) stops Sammy"); }

    // Enemies run Sammy's own routines (enemies.cpp). Red bird, compared with level 1 of the original: starting at
    // x 500 facing left it walks to x 147 (44 steps of 8 px, 1 px every 2nd frame), pauses 34 frames, turns. Touching it
    // costs 2 health every 2nd frame (131 to start). Spikes kill outright; Sammy falls apart and appears at the start.
    // A rock stuns the bird for 142 frames. Rocks fly through floors.
    { Level f; f.load("quagmire3-level 1\nstart 40 340\nfloor 20,350 620,350\nenemy 3 500 323 left 1 45\n");   // Sammy's level 1 places it at x 500
      Sammy s = newSammy(f); int minX = 9999, turnAt = -1;
      for (int i = 0; i < 900; i++) { Input in; stepSammy(f, s, P, in); minX = std::min(minX, (int)s.foes[0].r.l); if (turnAt < 0 && s.foes[0].face == 1) turnAt = i; }
      check(minX == 147 && turnAt >= 704 + 30 && turnAt <= 704 + 38, "red bird walks 500 -> 147, pauses, turns round (as on level 1 of Sammy) [turn at " + std::to_string(turnAt) + "]");
      Level g; g.load("quagmire3-level 1\nstart 300 340\nfloor 20,350 620,350\nenemy 3 200 323 right 1 45\n");
      Sammy t = newSammy(g); int h0 = -1, h1 = -1;
      for (int i = 0; i < 600 && t.health == kHealthMax; i++) { Input in; stepSammy(g, t, P, in); }   // until the bird walks into him
      for (int i = 0; i < 30; i++) { Input in; stepSammy(g, t, P, in); if (i == 0) h0 = t.health; if (i == 20) h1 = t.health; }
      check(h0 - h1 == 20, "touching the red bird costs 2 health every 2nd frame, as in Sammy");
      Level st; st.load("quagmire3-level 1\nstart 300 340\nfloor 20,350 620,350\nenemy 8 288 347 right 10 11\n"); t = newSammy(st);
      int deadAt = -1, lostAt = -1;
      for (int i = 0; i < 600 && lostAt < 0; i++) { Input in; stepSammy(st, t, P, in); if (deadAt < 0 && t.health <= 0) deadAt = i; if (t.events & EV_LIFE_LOST) lostAt = i; }
      check(deadAt >= 0 && lostAt > deadAt && t.lives == 2 && t.health == kHealthMax && t.st == 1 && t.ammo == kAmmoStart,
            "spikes kill Sammy: he falls apart, then is back at the start appearing, with 10 rocks (" + std::to_string(lostAt - deadAt) + " frames)");
      Level k; k.load("quagmire3-level 1\nstart 100 350\nfloor 20,350 620,350\nenemy 3 200 323 left 1 45\n");
      Sammy u = newSammy(k); settle(k, u, P);
      for (int i = 0; i < 30; i++) { Input in; stepSammy(k, u, P, in); }   // (his arm starts aimed high, as in Sammy: let it come level)
      Input fire; fire.firePressed = true; fire.aim = 9; stepSammy(k, u, P, fire);
      int stunFrames = 0; int bx = u.foes[0].r.l; bool hit = false;
      for (int i = 0; i < 400; i++) { Input in; stepSammy(k, u, P, in); if (u.foes[0].w6 >= 500) { stunFrames++; hit = true; if (u.foes[0].r.l != bx) hit = false; } bx = u.foes[0].r.l; }
      check(hit && stunFrames == kStunFrames && u.score == 100, "a rock stuns the red bird for 142 frames (100 points)");
      Level m; m.load("quagmire3-level 1\nstart 100 350\nfloor 20,350 620,350\n");
      Sammy v = newSammy(m); settle(m, v, P);
      for (int i = 0; i < 30; i++) { Input in; stepSammy(m, v, P, in); }
      stepSammy(m, v, P, fire); float lowest = 0; for (int i = 0; i < 80; i++) { Input in; stepSammy(m, v, P, in); for (auto& r : v.shots) lowest = std::max(lowest, r.y); }
      check(lowest > 360, "rocks fly through floors, as in Sammy"); }

    // the red twin's own Q and rocks: an item under him is used up on him (poison kills him; anything else does
    // nothing), he presses a lock button, and his rocks hit enemies with the points going to Sammy
    // (Quagmire 3) sloping floors: cannonballs bounce off the slope itself, and spear men walk up and down it
    for (int dir = 0; dir < 2; dir++) {
        Level h; h.load(std::string("quagmire3-level 1\nstart 40 450\nfloor 20,450 100,450\nfloor 20,200 200,200 400,330 620,330\n")
                        + (dir == 0 ? "enemy 2 120 177 right 1 30\n" : "enemy 2 560 307 left 1 30\n"));
        if (dir == 1) h.load("quagmire3-level 1\nstart 40 450\nfloor 20,450 100,450\nfloor 20,330 220,330 420,200 620,200\nenemy 2 560 177 left 1 30\n");
        Sammy s = newSammy(h); int worst = 0, bounces = 0, airBounce = 0, below = 0, maxX = 0, minX = 999;
        for (int f = 0; f < 900; f++) { Input in; stepSammy(h, s, P, in);
            const Foe& c = s.foes[0]; if (c.st != 104) continue;
            float cx = (c.r.l + c.r.r) / 2.0f, y; if (!floorYAt(h.floors[1], cx, y)) continue;
            maxX = std::max(maxX, (int)cx); minX = std::min(minX, (int)cx);
            if (c.r.b > y + 4) { below++; worst = std::max(worst, (int)(c.r.b - y)); }
            if (c.w6 == 0) { bounces++; if (std::fabs(c.r.b - y) > 4) airBounce++; } }
        check(bounces > 3 && airBounce == 0 && below == 0 && (dir == 0 ? maxX > 380 : minX < 240),
              std::string("cannonball on a sloping floor: bounces on the floor itself, never in mid-air or under it (") + (dir ? "uphill start" : "downhill") + ", " + std::to_string(bounces) + " bounces, " + std::to_string(airBounce) + " in the air, " + std::to_string(below) + " under)");
    }
    {   Level h; h.load("quagmire3-level 1\nstart 40 450\nfloor 20,450 100,450\nfloor 100,200 250,200 450,320 600,320\nenemy 12 300 203 left 3 3\n");
        Sammy s = newSammy(h); int off = 0, lo = 999, hi = 0;
        for (int f = 0; f < 3000; f++) { Input in; stepSammy(h, s, P, in);
            const Foe& m = s.foes[0]; if (m.st < 1 || m.st > 9) continue;
            float cx = (m.r.l + m.r.r) / 2.0f, y; if (!floorYAt(h.floors[1], cx, y)) { off++; continue; }
            if (std::fabs(m.r.b - y) > 1.5f) { if (getenv("QDBG") && off < 6) fprintf(stderr, "spear st%d box %d-%d bottom %d floorY %.1f plat %d\n", m.st, m.r.l, m.r.r, m.r.b, y, m.plat.floor); off++; } lo = std::min(lo, (int)m.r.l); hi = std::max(hi, (int)m.r.r); }
        check(off == 0 && lo < 200 && hi > 500, "spear man: walks the whole sloping floor, feet on it (" + std::to_string(lo) + "-" + std::to_string(hi) + ", " + std::to_string(off) + " off)");
    }

    // (Quagmire 3) rising acid: waits, rises, kills Sammy (invincible or not) and the robots, drops back when he dies
    {   Level a; a.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nfloor 400,140 600,140\nacid 470 150 1 30\n");
        check(a.acid.on && a.acid.start == 470 && a.acid.stop == 150 && a.acid.delay == 1 && a.acid.speed == 30, "acid: loads");
        { Level b; b.load(a.save()); check(b.save() == a.save(), "acid: saves and loads back"); }
        check(!notLikeSammy(a, P).empty(), "acid: flagged as not in Sammy");
        Sammy s = newSammy(a); int lives = s.lives, diedAt = -1, hitAt = -1, ticks = 0; float waited = s.acidY;
        for (int f = 0; f < 3000 && diedAt < 0; f++) { Input in; int t0 = s.acidT; stepSammy(a, s, P, in); if (s.acidT != t0) ticks++;
            if (ticks == 25) waited = s.acidY; if (hitAt < 0 && s.health < kHealthMax) hitAt = ticks; if (s.health <= 0) diedAt = ticks; }
        check(waited == 470, "acid: waits its delay before rising");
        check(hitAt > 150 && hitAt < 260 && diedAt - hitAt >= 80 && diedAt - hitAt <= 95,
              "acid: rises at its speed and eats Sammy away in about 3 s (in at tick " + std::to_string(hitAt) + ", gone at " + std::to_string(diedAt) + ")");
        for (int f = 0; f < 600 && s.lives == lives; f++) { Input in; stepSammy(a, s, P, in); }
        { const float y0 = s.acidY; bool smooth = s.acidY < 470, down = true; float prev = s.acidY;   // (it sinks back smoothly while he beams in)
          for (int f = 0; f < 100; f++) { Input in; stepSammy(a, s, P, in); if (s.acidY < prev) down = false; prev = s.acidY; }
          check(s.lives == lives - 1 && smooth && down && y0 < 470 && s.acidY == 470 && s.acidT < 30, "acid: drops back down when he loses a life"); }
        Sammy v = newSammy(a); bool hurtInv = false, diedAfter = false;
        for (int f = 0; f < 1200; f++) { Input in; v.invinc = true; v.invT = 2000; stepSammy(a, v, P, in); if (v.health < kHealthMax) hurtInv = true; }
        v.invinc = false; v.invT = 0;
        for (int f = 0; f < 400 && !diedAfter; f++) { Input in; stepSammy(a, v, P, in); diedAfter = v.health <= 0; }
        check(!hurtInv && diedAfter, "acid: can't touch him while he's invincible; once it wears off, it eats him away");
        Level hi = a; hi.start = {500, 140}; Sammy u = newSammy(hi); bool died2 = false; float top = 9999;
        for (int f = 0; f < 3000 && !died2; f++) { Input in; stepSammy(hi, u, P, in); died2 = u.lives < 3 || u.health <= 0; top = std::min(top, u.acidY); }
        check(!died2 && top == 150, "acid: stops at its height, and Sammy above it is safe");
        Level h; h.load("quagmire3-level 1\nstart 500 140\nfloor 20,300 620,300\nfloor 400,140 600,140\nenemy 31 100 256 right 0 0\nacid 470 150 1 30\n");
        Sammy w = newSammy(h); bool gone = false;
        for (int f = 0; f < 1500 && !gone; f++) { Input in; stepSammy(h, w, P, in); gone = w.twins.empty() || w.twins[0].twinZap; }
        check(gone, "acid: kills the blue hunter");
        Level n; n.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n"); Sammy z = newSammy(n);
        check(!n.acid.on && z.acidY > 5000, "acid: off unless the level has it"); }

    // the white twin: Q facing him asks his question; right, he dies for the rest of the level; wrong, he shoots (one hit kills)
    {   Level rt; rt.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nenemy 32 300 256 left 2 0 q:3 apples, take 1?|3|2|1\n");
        check(rt.enemies.size() == 1 && rt.enemies[0].text == "3 apples, take 1?|3|2|1" && rt.enemies[0].w6 == 2, "white twin: his question is loaded");
        Level rt2; rt2.load(rt.save()); check(rt2.enemies.size() == 1 && rt2.enemies[0].text == rt.enemies[0].text && rt2.enemies[0].w6 == 2, "white twin: his question is saved and loaded back");
        check(!notLikeSammy(rt, P).empty(), "white twin: flagged as not in Sammy");
        // walk up to him (from the left or the right, gap g), Q: the question comes up; then answer
        auto meet = [&](bool fromLeft, int answer, bool invinc, Level& L, Sammy& s, bool& asked) {
            L.load(std::string("quagmire3-level 1\nstart ") + (fromLeft ? "100" : "500") + " 300\nfloor 20,300 620,300\nenemy 32 300 256 " + (fromLeft ? "left" : "right") + " 2 0 q:Which?|A|B|C\n");
            s = newSammy(L); asked = false;
            for (int f = 0; f < 400 && !asked; f++) { Input in; in.aim = s.aim; (fromLeft ? in.right : in.left) = f < 300;
                if (f >= 300) { in.rotorPressed = f == 300; in.rotorHeld = true; }
                if (invinc) { s.invinc = true; s.invT = 2000; }
                stepSammy(L, s, P, in);
                if (s.signNow >= kQuizBase) { asked = s.signNow == kQuizBase; s.quizFor = s.signNow - kQuizBase; s.quizPick = answer; s.signNow = -1; } }
        };
        {   // standing by him with his arm up (aiming, as he does with rocks), a tap of Q, as a player would
            Level q; q.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nenemy 32 300 256 left 2 0 q:Which?|A|B\n");
            Sammy m = newSammy(q); int st = -1; bool up = false;
            for (int f = 0; f < 460 && !up; f++) { Input in; in.aim = 9; in.right = f < 250; if (f == 330) st = m.st;
                if (f >= 400 && f < 404) { in.rotorPressed = f == 400; in.rotorHeld = true; }
                stepSammy(q, m, P, in); up = m.signNow >= kQuizBase; }
            check(st == 13 && up, "white twin: a tap of Q, standing by him with Sammy's arm up, brings up his question");
            check(up && m.face == 1 && m.st != 80, "white twin: Sammy stays facing him while he asks (no turning round)");
            for (int f = 0; f < 20; f++) { m.signNow = -1; Input in; in.aim = 9; stepSammy(q, m, P, in); }
            check(m.face == 1 && m.st != 80 && m.signNow == -1, "white twin: after the question, Sammy is still facing him");
        }
        Level a; Sammy s; bool asked;
        meet(true, 2, false, a, s, asked);
        bool gone = false; int lives = s.lives; float x0 = s.x;
        for (int f = 0; f < 200 && !gone; f++) { Input in; stepSammy(a, s, P, in); gone = s.twins.empty(); }
        check(asked && gone && s.lives == lives && s.health > 0 && a.enemies.size() == 1 && s.foes[0].killed, "white twin: right answer, he dies and is gone");
        for (int f = 0; f < 80; f++) { Input in; in.aim = s.aim; in.right = true; stepSammy(a, s, P, in); }
        check(s.x > 330 && x0 < 300, "white twin: once he's gone, Sammy can go on past");
        s.health = 0; for (int f = 0; f < 400 && s.lives == lives; f++) { Input in; stepSammy(a, s, P, in); }
        for (int f = 0; f < 100; f++) { Input in; stepSammy(a, s, P, in); }
        check(s.lives == lives - 1 && s.twins.empty(), "white twin: answered, he stays gone when Sammy loses a life");
        Sammy fresh = newSammy(a); check(fresh.twins.size() == 1 && fresh.twins[0].twinKind == 2, "white twin: a new go at the level brings him back");
        for (int side = 0; side < 2; side++) {
            Level b; Sammy u; bool q2; meet(side == 0, 1, false, b, u, q2); int l2 = u.lives; bool died = false;
            for (int f = 0; f < 600 && !died; f++) { Input in; (side == 0 ? in.left : in.right) = true; stepSammy(b, u, P, in); died = u.lives < l2; }
            for (int f = 0; f < 200; f++) { Input in; stepSammy(b, u, P, in); }
            check(q2 && died && u.twins.size() == 1 && u.twins[0].twinKind == 2, std::string("white twin: wrong answer, he shoots and Sammy dies (even running) - he's still there (from the ") + (side ? "right)" : "left)"));
        }
        { Level c; Sammy v; bool q3; meet(true, 3, true, c, v, q3); int l3 = v.lives;
          for (int f = 0; f < 300; f++) { Input in; v.invinc = true; v.invT = 2000; stepSammy(c, v, P, in); }
          check(q3 && v.lives == l3 && v.health > 0 && v.twins.size() == 1, "white twin: wrong answer while invincible, the shot does nothing"); }
        { Level d; d.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nenemy 32 300 256 left 2 0 q:Which?|A|B\n");   // facing away: no question
          Sammy w = newSammy(d); bool asked4 = false;
          for (int f = 0; f < 400; f++) { Input in; in.aim = w.aim; in.right = f < 300; in.left = f >= 300 && f < 302;
              if (f >= 320 && f % 10 == 0) { in.rotorPressed = true; in.rotorHeld = true; } stepSammy(d, w, P, in); if (w.signNow >= kQuizBase) asked4 = true; }
          check(!asked4, "white twin: no question with Sammy's back to him");
          check(w.x < 300 && w.twins.size() == 1, "white twin: Sammy can't get past him");
          { Sammy r = newSammy(d); int gx = -1; bool moved = false, past = false;     // running into him again and again
            for (int f = 0; f < 1500; f++) { Input in; in.aim = r.aim; in.right = (f / 40) % 2 == 0; in.left = !in.right && (f / 40) % 4 == 1;
                if ((f / 40) % 8 == 6) { in.right = false; in.left = false; in.jumpPressed = f % 40 == 0; in.jumpHeld = true; in.right = true; }
                stepSammy(d, r, P, in);
                if (!r.twins.empty() && r.twins[0].st == 0) { if (gx < 0) gx = r.twins[0].r.l; else if (r.twins[0].r.l != gx) moved = true; }
                if (r.x > 312 && r.lives == 3) past = true; }
            check(gx >= 0 && !moved && !past, "white twin: running (and jumping) into him again and again doesn't shift him"); }
          // rocks pass through him
          Sammy z = newSammy(d); int hits = 0;
          for (int f = 0; f < 300; f++) { Input in; in.aim = 9; in.right = f < 100; if (f > 120 && f % 30 == 0) { in.firePressed = true; in.fireHeld = true; }
              stepSammy(d, z, P, in); if (z.events & EV_SHOT_HIT) hits++; }
          check(hits == 0 && z.twins.size() == 1 && z.twins[0].stunT == 0, "white twin: rocks pass through him"); }
    }

    // a trapdoor a twin rolls onto opens in the level (for Sammy too), not just in the twin's own copy
    { Level a; a.load("quagmire3-level 1\nstart 200 300\nfloor 0,300 640,300 trap=560\nexit 600 100\nfloor 580,100 630,100\nenemy 30 494 256 left 0 0\n");
      Sammy s = newSammy(a); bool open = false, twinFell = false;
      for (int f = 0; f < 300 && !open; f++) { Input in; in.left = f >= 120 && f < 200; stepSammy(a, s, P, in); open = s.trapOpen[0][0]; }
      for (int f = 0; f < 60; f++) { Input in; stepSammy(a, s, P, in); }
      twinFell = s.twins.empty() || s.twins[0].y > 320 || s.twins[0].twinZap;
      check(open && twinFell, "red twin: a trapdoor he rolls onto opens in the level, and he drops through");
      Level b; b.load("quagmire3-level 1\nstart 100 300\nfloor 0,300 640,300 trap=400\nenemy 31 560 256 left 0 0\n");
      Sammy u = newSammy(b); bool open2 = false;
      for (int f = 0; f < 900 && !open2; f++) { Input in; stepSammy(b, u, P, in); open2 = u.trapOpen[0][0]; }
      check(open2, "blue hunter: a trapdoor he rolls onto opens in the level"); }
    { std::string base = "quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nexit 600 100\nfloor 580,100 630,100\nenemy 30 494 256 left 0 0\n";
      auto run = [&](const std::string& extra, int frames, bool q, int aim, Level& L) {
          L.load(base + extra); Sammy s = newSammy(L); s.ammo = 0;          // (Sammy throws nothing: only the twin does)
          for (int f = 0; f < frames; f++) { Input in; in.aim = aim;
              if (q && f >= 150 && f % 40 < 6) { in.rotorHeld = true; in.rotorPressed = f % 40 == 0; }
              if (!q && f >= 150 && f < 156) { in.fireHeld = true; in.firePressed = f == 150; }
              stepSammy(L, s, P, in); }
          return s; };
      Level a, b, c, d;
      Sammy p1 = run("item poison 500 293\n", 400, true, 9, a);
      check(!p1.itemsLeft[0] && p1.twins.empty() && p1.foes[0].killed, "red twin: a poison potion he picks up kills him");
      Sammy p2 = run("item health 500 293\n", 400, true, 9, b);
      check(!p2.itemsLeft[0] && p2.twins.size() == 1, "red twin: another item he picks up is just used up");
      Sammy p3 = run("lock 500 300 3 2 1,2\n", 600, true, 9, c);
      check(p3.lockIn.size() >= 1, "red twin: he presses a lock button");
      Sammy p4 = run("enemy 3 380 273 left 1 45\n", 400, false, 3, d);
      check(p4.score > 0, "red twin: his rocks hit enemies, the points going to Sammy"); }

    // the blue hunter: he comes together, waits, then finds his way to Sammy (rolling, jumping a gap, a ladder,
    // lifts up and across), shrugs when there's no way, crosses zappers safely, dies on a mine, shoots the red
    // twin in his way, kills by touch and by rock, and is frozen by a stun
    { auto reach = [&](const std::string& lv, int frames, int& at) {
          Level h; h.load(lv); Sammy s = newSammy(h); s.huntNoThrow = true; at = -1;
          for (int f = 0; f < frames && at < 0; f++) { Input in; s.invinc = true; s.invT = 2000; stepSammy(h, s, P, in);
              if (!s.twins.empty() && std::abs((s.twins[0].r.l + s.twins[0].r.r) / 2 - (s.r.l + s.r.r) / 2) < 24 && std::abs(s.twins[0].r.b - s.r.b) < 4) at = f; }
          return s; };
      const std::string end = "exit 600 100\nfloor 580,100 630,100\n";
      int at = 0;
      { Level h; h.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n" + end + "enemy 31 494 256 left 0 0\n"); Sammy s = newSammy(h);
        int nodes, moves; huntMapInfo(s.twins[0], nodes, moves);
        bool pieces = s.twins[0].st == 32; int still = 0, x0 = s.twins[0].r.l;
        for (int f = 0; f < 200; f++) { Input in; stepSammy(h, s, P, in); if (std::abs(s.twins[0].r.l - x0) <= 2) still++; }
        check(pieces && nodes > 50 && moves > 100 && still >= 190, "blue hunter: comes together from pieces, then waits before hunting"); }
      reach("quagmire3-level 1\nstart 60 300\nfloor 20,300 260,300\nfloor 310,300 620,300\n" + end + "enemy 31 494 256 left 0 0\n", 1500, at);
      check(at > 0, "blue hunter: rolls and jumps a gap to Sammy");
      reach("quagmire3-level 1\nstart 450 250\nfloor 20,400 620,400\nfloor 300,250 620,250\nladder 320 250 400\n" + end + "enemy 31 100 356 right 0 0\n", 2000, at);
      check(at > 0, "blue hunter: climbs a ladder to Sammy");
      reach("quagmire3-level 1\nstart 520 200\nfloor 20,400 305,400\nfloor 346,200 620,200\nlift 310 300 updown narrow 1 194 406\n" + end + "enemy 31 100 356 right 0 0\n", 3000, at);
      check(at > 0, "blue hunter: waits for a lift, rides it up and steps off to Sammy");
      reach("quagmire3-level 1\nstart 60 360\nexit 595 135\nfloor 30,370 110,370\nfloor 350,380 460,380\nfloor 520,135 630,135\nlift 130 370 across narrow 1 100 360\nlift 455 300 updown wide -1 110 386\nenemy 31 560 91 left 0 0\n", 4000, at);
      check(at > 0, "blue hunter: down one lift, a jump onto another, across to Sammy (Going Up backwards)");
      { Level h; h.load("quagmire3-level 1\nstart 60 300\nfloor 20,300 250,300\nfloor 330,300 620,300\n" + end + "enemy 31 494 256 left 0 0\n");
        Sammy s = newSammy(h); s.huntNoThrow = true; bool shrug = false;
        for (int f = 0; f < 600; f++) { Input in; stepSammy(h, s, P, in); if (s.twins[0].st == 46) shrug = true; }
        check(shrug && s.twins[0].r.l > 400, "blue hunter: with no way to Sammy, he stands and shrugs"); }
      { int safe = 0;
        for (int seed = 0; seed < 8; seed++) {
            Level h; h.load("quagmire3-level 1\nstart 60 300\nfloor 20,300 620,300\n" + end + "enemy 4 240 253 left 180 3\nenemy 31 560 256 left 0 0\n");
            Sammy s = newSammy(h); s.huntNoThrow = true; s.rng = 1 + seed * 7777; s.foes[0].st = 2 + seed * 3; int r = 0;
            for (int f = 0; f < 3000 && !r; f++) { Input in; s.invinc = true; s.invT = 2000; stepSammy(h, s, P, in);
                if (s.twins.empty() || s.twins[0].twinZap) r = 2; else if ((s.twins[0].r.l + s.twins[0].r.r) / 2 < 200) r = 1; }
            if (r == 1) safe++; }
        check(safe == 8, "blue hunter: ducks and jumps a zapper's beam to cross it (" + std::to_string(safe) + " of 8)"); }
      { Level h; h.load("quagmire3-level 1\nstart 60 300\nfloor 20,300 620,300\n" + end + "enemy 9 300 295 left 0 0\nenemy 31 560 256 left 0 0\n");
        Sammy s = newSammy(h); s.huntNoThrow = true; bool gone = false;
        for (int f = 0; f < 2000 && !gone; f++) { Input in; s.invinc = true; s.invT = 2000; stepSammy(h, s, P, in); gone = s.twins.empty(); }
        s.invinc = false; s.health = 0; bool back = false;
        for (int f = 0; f < 400 && !back; f++) { Input in; stepSammy(h, s, P, in); back = !s.twins.empty(); }
        check(gone && back, "blue hunter: a mine kills him; he's back when Sammy loses a life"); }
      { Level h; h.load("quagmire3-level 1\nstart 60 300\nfloor 20,300 620,300\n" + end + "enemy 30 260 256 left 0 0\nenemy 31 560 256 left 0 0\n");
        Sammy s = newSammy(h); bool red = true;
        for (int f = 0; f < 2000 && red; f++) { Input in; s.invinc = true; s.invT = 2000; stepSammy(h, s, P, in); red = false; for (auto& t : s.twins) if (t.twinKind == 0) red = true; }
        check(!red, "blue hunter: shoots dead the red twin in his way"); }
      { Level h; h.load("quagmire3-level 1\nstart 60 300\nfloor 20,300 620,300\n" + end + "enemy 31 300 256 left 0 0\n");
        Sammy s = newSammy(h); s.huntNoThrow = true; bool zap = false; int lives = s.lives;
        for (int f = 0; f < 2000 && s.lives == lives; f++) { Input in; stepSammy(h, s, P, in); for (int id : s.sounds) if (id == 406) zap = true; }
        check(zap && s.lives < lives, "blue hunter: touching him kills Sammy, with a zap"); }
      { Level h; h.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n" + end + "enemy 31 494 256 left 0 0\n");
        Sammy s = newSammy(h); int lives = s.lives;
        for (int f = 0; f < 1500 && s.lives == lives; f++) { Input in; stepSammy(h, s, P, in); }
        check(s.lives < lives, "blue hunter: his rock kills Sammy"); }
      { Level h; h.load("quagmire3-level 1\nstart 60 300\nfloor 20,300 620,300\n" + end + "enemy 31 300 256 left 0 0\n");
        Sammy s = newSammy(h); s.huntNoThrow = true; int xa = 0, xb = 0, xc = 0;
        for (int f = 0; f < 500; f++) { Input in; s.invinc = true; s.invT = 2000; if (f == 260) s.twins[0].stunT = 45;
            stepSammy(h, s, P, in); if (f == 290) xa = s.twins[0].r.l; if (f == 340) xb = s.twins[0].r.l; if (f == 480) xc = s.twins[0].r.l; }
        check(std::abs(xa - xb) <= 4 && std::abs(xc - xb) > 20, "blue hunter: a stun freezes him (his roll coasts a little), then he carries on"); }
      // (Quagmire 3) the key thief
      { Level h; h.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n" + end + "enemy 35 300 256 left 0 0\nitem key 250 293\n");
        Sammy s = newSammy(h); int took = -1;
        for (int f = 0; f < 900; f++) { Input in; stepSammy(h, s, P, in); if (took < 0 && !s.twins.empty() && s.twins[0].keys > 0) took = f; }
        int tx = s.twins.empty() ? 0 : (s.twins[0].r.l + s.twins[0].r.r) / 2;
        check(took > 0 && !s.itemsLeft[0] && tx > 500, "key thief: takes a key he sees, then runs from Sammy with it (at x " + std::to_string(tx) + ")"); }
      { Level h; h.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n" + end + "enemy 35 220 256 left 0 0\n");
        Sammy s = newSammy(h); s.keys = 1;
        for (int f = 0; f < 600 && s.keys > 0; f++) { Input in; stepSammy(h, s, P, in); }
        check(s.keys == 0 && !s.twins.empty() && s.twins[0].keys == 1, "key thief: robs Sammy of his key by touching him (no harm done)"); }
      { Level h; h.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n" + end + "enemy 35 400 256 left 0 0\n");
        Sammy s = newSammy(h); for (int f = 0; f < 200; f++) { Input in; stepSammy(h, s, P, in); }
        s.twins[0].keys = 1; int hits = 0; bool down = false;
        for (int f = 0; f < 3000 && !down; f++) { Input in; in.aim = 9;
            int gap = s.twins.empty() ? 0 : (s.twins[0].r.l + s.twins[0].r.r) / 2 - (s.r.l + s.r.r) / 2;
            if (gap > 90) in.right = true; else { in.fireHeld = f % 20 < 3; in.firePressed = f % 20 == 0; }
            s.invinc = true; s.invT = 2000; stepSammy(h, s, P, in); if (!s.twins.empty()) hits = s.twins[0].thiefHits; down = s.twins.empty() || s.twins[0].twinZap; }
        for (int f = 0; f < 10; f++) { Input in; stepSammy(h, s, P, in); }
        bool drop = false; for (auto& d : s.drops) if (d.on && d.type == kDropKey && std::lround(d.y) == 300) drop = true;
        check(down && hits >= 2 && drop, "key thief: two hits down him, and his key falls to the floor"); }
      { Level h; h.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n" + end + "enemy 35 400 256 left 0 0\n");
        Sammy s = newSammy(h); for (int f = 0; f < 200; f++) { Input in; stepSammy(h, s, P, in); }
        s.twins[0].keys = 1; int x0 = s.twins[0].r.l; s.health = 0; int lives = s.lives;
        for (int f = 0; f < 400 && s.lives == lives; f++) { Input in; stepSammy(h, s, P, in); }
        check(s.lives < lives && s.twins.size() == 1 && s.twins[0].keys == 1 && std::abs(s.twins[0].r.l - x0) < 80, "key thief: Sammy losing a life leaves him be, key and all"); }
      { Level h; h.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\n" + end + "wall 580 200 300 pillar enemies\nenemy 35 400 256 left 0 0\n");
        Sammy s = newSammy(h); for (int f = 0; f < 200; f++) { Input in; stepSammy(h, s, P, in); }
        bool shut = !s.foeGateOpen; s.twins[0].twinZap = true; s.twins[0].health = 0;
        for (int f = 0; f < 200; f++) { Input in; stepSammy(h, s, P, in); }
        check(shut && s.foeGateOpen, "key thief: an enemy gate waits for him to be downed"); } }

    // an electric beam with one emitter fires from it, whichever way it was placed facing (style 1: high, 2: low)
    { Level b; b.load("quagmire3-level 1\nstart 30 450\nfloor 10,450 630,450\nexit 600 100\nfloor 580,100 630,100\nfloor 20,150 620,150\nfloor 20,300 620,300\n"
                    "enemy 4 40 103 right 120 1\nenemy 4 340 103 left 120 1\nenemy 4 40 253 right 120 2\nenemy 4 340 253 left 120 2\n");
      Sammy s = newSammy(b); bool hi[4] = {}, lo[4] = {};
      for (int f = 0; f < 6000; f++) { Input in; stepSammy(b, s, P, in);
          for (int i = 0; i < 4; i++) if (s.foes[i].beam) (s.foes[i].beamR.t - s.foes[i].r.t < 20 ? hi : lo)[i] = true; }
      check(hi[0] && hi[1] && !lo[0] && !lo[1] && lo[2] && lo[3] && !hi[2] && !hi[3], "electric beam: style 1 fires high, style 2 low, either way it faces"); }

    // the invincibility bottle (checked against the original): picked up with Q, then the red bird walking into Sammy
    // can't hurt him until it wears off (it still does on the tick he picks it up, as in the original)
    { Level v; v.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nexit 600 100\nfloor 580,100 630,100\nitem invincible 135 293.5\nenemy 3 230 273 left 1 45\n");
      Sammy s = newSammy(v); int hpAt = -1, minInv = 999, hpAfter = 999; bool got = false;
      for (int f = 0; f < 1200; f++) { Input in; bool over = s.r.l <= 130 && s.r.r >= 139;
          if (!got) { in.right = s.st != 1 && !over && s.r.l < 128; if (over && s.st == 0 && f % 4 == 0) in.rotorHeld = in.rotorPressed = true; }
          bool was = s.invinc; stepSammy(v, s, P, in);
          if (s.invinc && !was) { got = true; hpAt = s.health; }
          if (s.invinc && was) minInv = std::min(minInv, s.health);
          if (got && !s.invinc && s.t % 2 == 0) hpAfter = std::min(hpAfter, s.health); }
      check(got && minInv == hpAt && hpAfter < hpAt, "invincible: the enemies can't hurt Sammy until it wears off"); }

    // Quagmire 3's red twin: moves as the player's mirror image, a little faster; can't be passed; touching hurts;
    // stands up from a duck twice as fast; a rock stuns it; off the level it beams back in; a zapper beam ends it
    { const char* base = "quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nexit 610 100\nfloor 590,100 630,100\nenemy 30 400 256 left 20 125\n";
      Level t; t.load(base); Sammy s = newSammyR(t, 1);
      check(s.twins.size() == 1 && s.foes.size() == 1 && !s.foes[0].on, "the red twin is made as a robot, not an enemy");
      for (int f = 0; f < 120; f++) { Input c; c.right = f > 80; stepSammy(t, s, P, c); }
      int sx = s.r.l, tx = s.twins[0].r.l;
      for (int f = 0; f < 20; f++) { Input c; c.right = true; stepSammy(t, s, P, c); }
      check(s.r.l - sx == 40 && tx - s.twins[0].r.l == 40, "the red twin rolls the other way, as fast as Sammy");
      for (int f = 0; f < 100; f++) { Input c; c.right = true; stepSammy(t, s, P, c); }
      check(s.r.r <= s.twins[0].r.l && s.health < kHealthMax, "the robots can't pass through each other, and touching hurts");
      Level d; d.load(base); Sammy u = newSammyR(d, 1); int samUp = -1, twinUp = -1;
      for (int f = 0; f < 260; f++) { Input c; c.down = f > 80 && f < 200; stepSammy(d, u, P, c);
          if (f >= 200 && samUp < 0 && u.st != 40 && u.st != 41) samUp = f; if (f >= 200 && twinUp < 0 && u.twins[0].st != 40 && u.twins[0].st != 41) twinUp = f; }
      check(twinUp > 0 && samUp > 0 && samUp - 199 == 12 && twinUp - 199 == 2, "the red twin stands up from a duck all at once");
      Level r; r.load("quagmire3-level 1\nstart 100 300\nfloor 20,300 620,300\nexit 610 100\nfloor 590,100 630,100\nenemy 30 200 256 left 20 125\n");
      Sammy v = newSammyR(r, 1); bool stunned = false, killed = false;
      for (int f = 0; f < 240; f++) { Input c; c.fireHeld = f > 120 && f < 124; c.aim = 9; stepSammy(r, v, P, c); if (v.twins[0].stunT > 0) stunned = true; if (v.health <= 0) killed = true; }
      check(stunned && killed, "the twin's rock kills in one hit; the player's rock stuns the twin");
      Level o; o.load("quagmire3-level 1\nstart 300 300\nfloor 100,300 500,300\nexit 610 100\nfloor 590,100 630,100\nenemy 30 400 256 left 20 125\n");
      Sammy w = newSammyR(o, 1); bool fell = false, back = false;
      for (int f = 0; f < 280; f++) { Input c; c.left = f > 80 && f < 160; stepSammy(o, w, P, c); if (w.twins[0].r.t > 400) fell = true; if (fell && w.twins[0].st == 1) back = true; }
      check(fell && back && w.twins.size() == 1, "a red twin off the level beams back in where it started");
      Level z; z.load(std::string(base) + "enemy 4 330 253 right 150 1\n");
      Sammy y = newSammyR(z, 1); bool gone = false;
      for (int f = 0; f < 900 && !gone; f++) { Input c; stepSammy(z, y, P, c); gone = y.twins.empty(); }
      check(gone && y.foes[0].killed && y.health == kHealthMax, "a zapper beam ends the red twin");
      int lives = y.lives; bool backAgain = false;
      for (int f = 0; f < 3000 && !backAgain; f++) { Input c; c.right = f < 140; stepSammy(z, y, P, c); if (y.lives < lives && y.twins.size() == 1) backAgain = true; }
      check(backAgain && !y.foes[0].killed, "a zapped red twin comes back when Sammy loses a life");
      check(!notLikeSammy(t, P).empty(), "the red twin is flagged as not in Sammy"); }

    // the crusher (the first Quagmire's enemy 10): hums under its floor, drives down to the floor below and back up,
    // kills Sammy under it, and rocks pass through it
    { Level t; t.load("quagmire3-level 1\nstart 340 300\nfloor 20,300 620,300\nfloor 300,200 500,200\n");
      Enemy e; e.type = 10; e.w6 = 3; e.wA = 0; e.x = 392; e.y = 206; setEnemyFacing(e, true); t.enemies.push_back(e);
      Sammy s = newSammy(t); int top0 = -1, lowest = -9999, backUp = 0; size_t most = 0; bool alive = true;
      for (int f = 0; f < 400; f++) { Input c; c.firePressed = f % 40 == 5; c.aim = 9; stepSammy(t, s, P, c);
          if (s.foes.empty()) break; const Foe& k = s.foes[0];
          if (!k.on) { alive = false; break; }
          if (top0 < 0) top0 = k.r.t; lowest = std::max(lowest, (int)k.r.b); most = std::max(most, k.stamps.size());
          if (lowest > 280 && k.r.t == top0 && k.stamps.empty()) backUp++; }
      check(top0 == 206, "a crusher hangs 6 px under its floor");
      check(lowest >= 292 && lowest <= 296, "a crusher drives down to just above the floor below (" + std::to_string(lowest) + ")");
      check(most > 20 && backUp > 0, "a crusher's shaft grows and it goes back up, its shaft gone");
      check(alive && !s.dead && s.lives == 3, "rocks pass through a crusher, and it leaves Sammy alone when he isn't under it");
      Level u = t; u.start = {400, 300}; Sammy v = newSammy(u); int lives = v.lives; bool died = false;
      for (int f = 0; f < 400 && !died; f++) { Input c; stepSammy(u, v, P, c); if (v.health <= 0 || v.lives < lives) died = true; }
      check(died, "a crusher kills Sammy under it");
      check(!notLikeSammy(t, P).empty(), "the crusher is flagged as not in Sammy"); }

    // every enemy type: placed on a test level, run for a minute and a half of play with Sammy rolling to and fro
    // and throwing; nothing may run off into nonsense (boxes stay near the screen or the enemy is gone)
    { int bad = 0; std::string which;
      for (int i = 0; i < kEnemyTypeCount; i++) {
          const EnemyInfo& in = kEnemyTypes[i];
          Enemy e; e.type = in.type; e.w6 = in.w6; e.wA = in.wA; setEnemyFacing(e, i % 2 == 0);
          e.x = 380; e.y = in.onFloor ? 300 + in.placeA : 220; if (e.type == 7 || e.type == 10) e.y = 200 + 6; if (e.type == 20) e.wA = 220; if (e.type == 24) e.y = 120;
          Level t; t.load("quagmire3-level 1\nstart 120 300\nfloor 20,300 620,300\nfloor 300,200 500,200\n"); t.enemies.push_back(e);
          Sammy s = newSammy(t); bool ok = true;
          for (int f = 0; f < 5400 && !s.dead; f++) { Input c; c.right = (f / 300) % 2 == 0; c.left = !c.right; c.firePressed = f % 90 == 0; c.aim = 9 - (f / 500) % 3;
              stepSammy(t, s, P, c);
              for (auto& fo : s.foes) if (fo.on && (fo.r.l < -2000 || fo.r.l > 3000 || fo.r.t < -2000 || fo.r.t > 3000)) ok = false; }
          if (!ok) { bad++; which += std::string(" ") + in.name; }
      }
      check(bad == 0, "every enemy type runs a long play-test without going wrong" + (bad ? " (" + which + ")" : std::string())); }

    printf("%d failed\n", fails);
    return fails ? 1 : 0;
}
