// Quagmire 3 - levels and Sammy's movement.
// Units are Sammy's own: pixels on a 640 x 480 screen, one step per frame at 60 frames a second.
#pragma once
#include <string>
#include <vector>
#include <cmath>
#include <cstdint>
#include <memory>
#include "enemies.h"

struct Vec2 { float x = 0, y = 0; };

// Movement settings. Defaults are the ones agreed in the Physics Lab (every dial at its top, 3-frame jump grace).
struct Params {
    bool momentum = false;    // Quagmire 3's speed system (hills build speed, boost items, flying off ramp ends). Off: he
                              // always rolls at Sammy's own speed, as in the original (slopes are then only walked on)
    float maxMult = 4.0f;     // top speed as a multiple of base speed
    float gain = 0.20f;       // speed gained per frame on a 45-degree (or steeper) downhill
    float taperSec = 3.0f;    // time for extra speed to fade back to base on flat ground
    float uphillSlow = 60;    // % slower than base on a 45-degree (or steeper) uphill
    float climbDrain = 0.40f; // extra speed lost per frame on a steep climb
    float boostSec = 6.0f;    // how long the boost item holds top speed
    float coyote = 0;         // frames after rolling off a ramp lip in which a jump still counts (0: none, exactly as Sammy)
    int ammoMax = 20;         // (Quagmire 3) the most rocks Sammy can carry: Sammy's own is 20; the game itself sets 10
    bool lockRandom = false;  // (Quagmire 3) the code lock's code is new each time a level starts (Sammy drew it from his own
                              // random numbers, which start the same way each level: the same code every time)
    bool noFlyer = false;     // (Quagmire 3) no bonus flyer (Sammy's crossed the screen now and then, with its chime, 444)
    int jumpHold = 0;         // (Quagmire 3) ticks a jump tap is kept while he brakes or turns round, done when he can (Sammy's: 0,
                              // dropped; and setting off on a roll, his took it only if the key was still down when the roll got going)
    bool trapFix = false;     // (Quagmire 3) flying, only real trapdoors' edges stop him (Sammy also stopped at an unused
                              // trapdoor slot's, at x 0: invisible walls at x -12 and 26, at the height of every platform)
    int batHurt = 1;          // (Quagmire 3) a bat's touch: 1, Sammy's 1 a tick (30 a second); 2, half as much again
    bool mineKills = false;   // (Quagmire 3) the small mine's blast kills too (Sammy's halved his health)
    bool lockFx = false;      // (Quagmire 3) its own sounds for a lock: 485 a switch code or target gate opening, 486 a key
                              // picked up, 487 a key opening its wall (Sammy's own: false, his 431 for the switch code)
    int barHold = 0;          // (Quagmire 3) ticks (30 a second) after catching a bar in which he can't let go or jump off it,
                              // nor roll off its end; and he lets go only on a fresh press, not a held key. Sammy's own is 0
    int armStep = 1;          // (Quagmire 3) px a tick his arm goes up to catch a bar: Sammy's own is 1 (ready to catch after 5
                              // ticks, all the way up after 10); 3, ready after 2 ticks
    bool barFall = false;     // (Quagmire 3) out of health hanging from a bar, he lets go, falls and dies where he lands (Sammy's
                              // own: he dies hanging there)
    bool duckFire = false;    // (Quagmire 3) ducked, the fire button throws a rock straight ahead from his gun, whatever the aim
    bool landClunk = false;   // (Quagmire 3) the clunk on any landing coming down faster than 6 px a tick, hurt or not, as in
                              // the first Quagmire (its CODE 2 $7776 / $74A6). Sammy's own: only when the landing hurts (over 12)
    int pickReach = 2;        // (Quagmire 3) px either side of Sammy's box in which Q / X picks an item up. Sammy's own is
                              // -5 (his box narrowed by 5 each side: he had to be all but exactly over it)
};

constexpr float kBase = 2.0f;        // Sammy's base rolling speed (px/frame), as measured in Sammy
constexpr float kGrav = 0.264f;      // gravity giving Sammy's hop: about 19 px high, 24 frames in the air
constexpr float kHop = 3.17f;        // upward speed of a hop
constexpr float kFallMax = 9.0f;
constexpr int kGasMax = 655;         // Sammy's gas tank
constexpr int kFuelCan = 450;        // gas from one fuel can
constexpr float kRotorRise = 0.5f;   // rotor climb speed (Sammy: about 15 px every half second)
constexpr float kSammyHeight = 36;   // wheel contact to top of head
constexpr int kLevelW = 640, kLevelH = 480;
constexpr int kTileSets = 19;        // platform looks: Sammy's 5, then Quagmire 3's 14
// (Quagmire 3) the sides of the play area: Sammy's own 0 and 640, unless the Switch's wide screen makes the whole 16:9
// playable (-107 .. 747). Everything that stops at, appears at or leaves by the side of the screen goes by these.
extern int gPlayL, gPlayR;
inline int playR(int v) { return v + (gPlayR - kLevelW); }   // a place by Sammy's right edge, moved to the play area's
inline int playL(int v) { return v + gPlayL; }               // a place by his left edge, likewise

struct Seg { float x1, y1, x2, y2, len, tx, ty; };

struct Floor {
    std::vector<Vec2> pts;
    bool goal = false;
    int style = 1;            // Sammy's platform byte +1: 1 = rocks pass through it (drawn in the set's first colour), 0 = rocks break on it
    std::vector<float> traps; // trapdoors (up to 3): the left edge x of each 18 px hole, which opens when anything touches it
    std::vector<bool> trapSeen;   // (Quagmire 3) each trapdoor: true = it shows (a worn patch), false = hidden as in Sammy ("trap=x:seen")
    bool seen(size_t k) const { return k < trapSeen.size() && trapSeen[k]; }
    std::vector<Seg> segs;   // rebuilt from pts by build()
    void build();
};

// items: the boost (Quagmire 3's, with momentum on) and Sammy's own items. A Sammy item's number is its type in
// Sammy (CODE 6 $3E54: what picking it up does); the fuel can is Sammy's 12. p is the middle of its picture.
enum ItemType { ITEM_BOOST, ITEM_FUEL, ITEM_HEALTH, ITEM_POISON, ITEM_AMMO5, ITEM_AMMO3, ITEM_FULLHEALTH, ITEM_LIFE, ITEM_POINTS,
                ITEM_DEADLY, ITEM_HALFSCORE, ITEM_ZEROSCORE, ITEM_INVINCIBLE, ITEM_SCROLL, ITEM_KEY, ITEM_SNIPER, ITEM_SCOPE, ITEM_AMMO10, ITEM_TYPES };   // (and 10 rocks: Quagmire 3's own)   // (the sniper and the scope too)   // (the key: Quagmire 3's own)
struct Item { int type = ITEM_BOOST; Vec2 p; };
int sammyItemNo(int type);                  // Sammy's number for an item type (1-13), 0 for the boost
const char* itemLabel(int type);            // for the editor
const char* itemAbout(int type);
QR itemBox(const Item& it);
constexpr int kBackgroundCount = 67;        // 1-10 Sammy's own, 11-67 Quagmire 3's (art/backgrounds)                 // its box in the level (as Sammy places it: on a floor, by its left edge)
QR dropBox(int type, float x, float y);     // a Sammy item's box: left edge at x, sitting on a floor at y
struct Pad { int pair = 1; Vec2 p; };          // teleporter pad: the two pads with the same number are linked
// a ladder, as in Sammy: 18 px wide from its left edge x, joining a floor above (top) to one below (bot)
struct Ladder { float x = 0, yTop = 0, yBot = 0; int top = -1, bot = -1; };
// a lift, as in Sammy: a bar 31 px wide (62 if wide) and 6 high that moves to and fro between two limits.
// (x, y) is its top-left at the start; a level-across lift turns round when its left edge reaches lo or its right
// edge reaches hi, an up-and-down one when its top reaches lo or its bottom reaches hi. speed: px per tick (+ = right/down)
struct Lift { float x = 0, y = 0; bool horiz = true, wide = false; int speed = 1, lo = 0, hi = 0; };
constexpr int kMaxLifts = 5;                           // Sammy has room for 5 lifts in a level
struct LiftRT { QR r, p, home; int speed = 1, lo = 0, hi = 0, fixed = 0; bool horiz = true, wide = false, on = true;   // a lift while playing (p: where it was last drawn)
    int wheel = -1; float wAng = 0, wStep = 0, wCx = 0, wCy = 0, wR = 0; short cdx = 0, cdy = 0; };   // (a carousel's platform: its wheel, angle, turn a tick, middle, radius; this tick's move)
// (Quagmire 3) a carousel: a wheel turning about (x, y) with 'arms' spokes, a lift's platform at the end of each, which
// stays level as it goes round (and carries Sammy as a lift does). speed: degrees a second, + clockwise; start: the
// first arm's angle (degrees, 0 = to the right). The hub and spokes are only drawn: nothing collides with them.
struct Wheel { float x = 320, y = 240; int radius = 80, arms = 4, speed = 30, start = 0; bool wide = false; };
constexpr int kMaxWheelArms = 8;
void wheelArm(const Wheel& w, int k, float angDeg, QR& box);   // where arm k's platform is when the wheel is turned to angDeg
LiftRT liftStart(const Lift& d);
QR lockButton(const struct Lock& k, int i);           // where a lock button is (11 x 12, 14 px apart, 64 px above the floor)
QR liftBox(const Lift& d);                             // where a lift is at the start
// a wall, as in Sammy: an upright post 8 px wide (x .. x+8) from top to bottom. Sammy can't pass it (he is pushed out
// sideways), lands on its top, and hits his head on its bottom. style 1: a pillar, rocks break on it; 0: a rail, they pass
struct Wall { float x = 0, top = 0, bot = 0; int style = 1; int lock = 0; };   // (Quagmire 3) lock 1: locked (a key opens it); 2: a target gate (opens when every target is lit and any gold ninja is down)
constexpr int kMaxWalls = 8;                           // Sammy: 10 wall slots, the last two are the screen's sides
struct WallRT { short x = 0, top = 0, bot = 0; bool on = true, style = true; char lock = 0; };
// a bar, as in Sammy: a rail Sammy hangs from (he grabs it jumping with his arm up, Q), from l to r at height y
struct Bar { float l = 0, r = 0, y = 0; };
constexpr int kMaxBars = 6;
// a sign: Q next to it shows its message (Sammy's info terminals); it hangs 44 px above the floor at y
struct Sign { float x = 0, y = 0; int type = 1; std::string text;
    bool isReset() const { return text == "[reset]"; }
    // (Quagmire 3) types 4 and 5: unseen message signs. 4 opens once Sammy has beamed in and can move; 5 when he comes to
    // its spot (kMsgZone round it). Each opens once a visit to the level; for kMsgHold frames a press doesn't close it
    bool isMessage() const { return type == 4 || type == 5; } };
constexpr int kMsgHold = 90;                       // (1.5 s at 60 frames a second)   // (Quagmire 3) a sign whose text is [reset]: the item reset button
constexpr int kMaxSigns = 5;
// the code lock (Sammy has at most one a level): a row of coloured buttons over a floor. Pressing them (Q) in the right
// order - a code of 'len' presses, each one of the first 'kinds' buttons, drawn at random each time the level starts -
// opens the target: a lift that appears, or a wall that goes away
struct Lock { bool on = false; float x = 0, y = 0; std::vector<int> colours{1, 2}; int len = 3, kinds = 2; int liftT = -1, wallT = -1; };

// (Quagmire 3) rising acid: after 'delay' seconds it rises from 'start' (its surface's y) at 'speed' px a second,
// until its surface reaches 'stop'. Touching it kills Sammy (invincible or not) and the red and blue robots.
struct Acid { bool on = false; float start = 470, stop = 120; int delay = 3, speed = 12; };

struct Level {
    std::string name = "Untitled";
    int background = 1;                     // Sammy's level backgrounds 1-10
    Vec2 start{60, 60};
    Vec2 exit{-1, -1};                      // the exit teleporter (where Sammy stands under its dome); x < 0: none
    std::vector<Floor> floors;
    std::vector<Item> items;
    std::vector<Pad> pads;
    std::vector<Enemy> enemies;
    std::vector<Ladder> ladders;
    std::vector<Lift> lifts;
    std::vector<Wall> walls;
    std::vector<Bar> bars;
    std::vector<Sign> signs;
    std::vector<Wheel> wheels;              // (Quagmire 3) carousels
    Lock lock;
    bool survival = false;                  // (Ninja El) the survival arena: the ninja throughout, waves of enemies, no exit
    Acid acid;                              // (Quagmire 3) rising acid (off unless the level has it)
    int tiles = 1;                          // the platform style: Sammy's tile sets 1-5, then Quagmire 3's 6-12 (tools/make_tile_sets.py)
    void build();                           // floors' segments; each ladder finds its two floors
    std::string save() const;
    bool load(const std::string& text, std::string* err = nullptr);
    int nextPair() const;
    bool hasExit() const { return exit.x >= 0; }
};
// Sammy's teleporters (terminals): a dome 27 x 18 hanging 52 px above the floor Sammy stands on. A level's
// teleporters, in order: the exit (if any), then the pads. Their boxes are what Q is tested against.
QR teleporterBox(const Level& L, Vec2 standAt);
// Sammy's enemy slots are 1..7: a level's enemies take slots 2..7, or 1..7 when there are seven (an eighth and
// more have no slot in Sammy: -1)
inline int enemySlot(size_t i, size_t n) { int s = (int)i + (n >= 7 ? 1 : 2); return s <= 7 ? s : -1; }
bool teleporterNo(const Level& L, int k, Vec2& at);   // Sammy's teleporter k: 1 the start, 2 the exit (if any), then the pads
float floorUnder(const Level& L, Vec2 p);   // the floor surface at or below p (p.y if there is none)
bool floorYAt(const Floor& f, float x, float& y);   // a floor's surface height at x (false if it doesn't reach x)
int ladderTopY(const Level& L, const Ladder& d);    // where the ladder's floors are, at its middle (x + 9)
int ladderBotY(const Level& L, const Ladder& d);

struct Input {
    bool left = false, right = false, up = false, down = false, jumpPressed = false, rotorPressed = false;
    bool firePressed = false; int aim = 9;
    float power = 0;
    bool snAim = false; float snAng = 0;   // (Quagmire 3) with the sniper rifle: the shot's direction, any angle (radians; x right, y down)
    bool hatHeld = false, hatPressed = false;   // (Quagmire 3, the Switch's L3) the rotor's own button: unfold / fold, nothing else
    bool qNoRotor = false;                     // (the Switch) Q (X) does everything but the rotor, which has its own button             // (Quagmire 3, the Switch's right stick across) -1..1: a rock thrown now goes up to 35% slower..faster
    bool jumpHeld = false, fireHeld = false, rotorHeld = false;   // held down now (Sammy polls the keys every tick)   // aim band 1..17 as in Sammy: 9 = level, 1 = straight up, 17 = straight down
};
constexpr int kAimBands = 17, kAimLevel = 9, kMaxShots = 5;   // Sammy: 5 rocks in the air at once
constexpr int kRockSpeed = 8;            // Sammy: |dx| + |dy| = 8 px per move; rocks move every 2nd frame
constexpr int kAmmoStart = 10;           // Sammy starts a level with 10 rocks; each throw uses one
constexpr int kThrowDelay = 10;          // frames from pressing fire to the rock leaving Sammy's hand
// Sammy aims by the pointer's height on the screen: 17 bands of 28 px, band 9 (level) is y 174-201.
inline int aimBandFromY(float y) { int b = (int)std::floor((y - 174) / 28) + kAimLevel; return b < 1 ? 1 : b > kAimBands ? kAimBands : b; }
constexpr int kSndStop = 1 << 20;     // (Quagmire 3) with 479: the acid's sizzle fades out
constexpr int kSndSoft = 1 << 19;     // (Quagmire 3) a little quieter: the landing clunk when it doesn't hurt
constexpr int kSndHunter = 1 << 18;   // (Quagmire 3) a blue hunter's sound: on its own two voices, quieter (Sammy's never cut off)
constexpr int kSndIfQuiet = 1 << 17;   // a sound that plays only if neither voice is playing anything
constexpr int kSndIfNoPri3 = 1 << 16;  // a sound (in Sammy::sounds) that plays only if neither voice is playing a priority-3 sound
struct Shot { float x, y; int dx, dy, age; int st = 0; QR r{}, fr{}; bool on = true; bool straight = false;
              bool precise = false; float fx = 0, fy = 0, fdx = 0, fdy = 0; };   // (straight: the sniper's; precise: at any angle, its
                                                                       //  centre fx, fy moving fdx, fdy a step, the box following)   // (straight: the sniper's)   // a rock: centre, move per step (Sammy's aim), steps since thrown;
                                                                       // st 1000-1003: breaking up (box r, picture fr)

struct Sammy {
    enum Mode { AIR, GROUND } mode = AIR;
    float x = 0, y = 0, vx = 0, vy = 0;
    int g = -1, s = -1; float along = 0;   // on the ground: floor, segment, distance along it
    int dir = 1, facing = 1; float sp = 0;
    int boost = 0, launchT = 99, leftG = -1; bool jumped = false;
    float takeoffX = 0; bool hasTakeoff = false; float lastJump = -1;
    int gas = 0; bool rotor = false; int rotorT = 0;
    bool ducking = false; int duckT = 0;
    int ammo = kAmmoStart, throwT = 0, throwAim = kAimLevel;
    float rollDist = 0; int animKind = 0, animT = 0, animFace = 1;   // for drawing: 1 = setting off, 2 = turning round
    int rotorT2 = 0;
    std::vector<Shot> shots;
    Vec2 arriveAt; bool hasArrive = false;  // the teleporter he last came in by (a life lost puts him back there)
    int arriveNo = 1;                      // its number (-$8C6): 1 the start, then the exit, then the pads
    bool warpUsed = false;                 // -$482: the once-a-game warp (three rocks thrown straight up or down) is used
    int padLock = -1;                      // pad just arrived on: ignored until Sammy rolls off it
    // health and lives, as in Sammy: 131 health, 3 lives; touching an enemy costs 1 health a frame
    int health = 131, lives = 3, respawnT = 0, hurtT = 0;
    // Sammy's own movement (sammy.cpp): his box, picture and state machine, as in the original game
    QR r, pr, fr;                          // box, box when last drawn, picture in the robot sheet
    int st = 0, sub = 1, face = 1;         // state, sub-state, facing (1 = right)
    bool held = false, jumpBuf = false, onPlat = false, launched = false;   // onPlat (-$1817) stays set once he has landed
    bool onLift = false; int kind = 1;     // -$1815 riding a lift; -$17FA what he stands on (1 platform, 4 lift), CODE 1 $659E
    int pk = 0;                            // Quagmire 3: what 'plat' numbers (PK_FLOOR, a lift, a wall, a bar, a ladder), so the floor-following extras leave others alone
    std::vector<LiftRT> lifts;             // the level's lifts while playing (CODE 3 $19BC moves them)
    std::vector<WallRT> walls;             // the level's walls, then the screen's two sides (as Sammy's walls 9 and 10)
    std::vector<Bar> bars;
    std::vector<std::vector<float>> trapX, trapY; std::vector<std::vector<bool>> trapOpen;   // each floor's trapdoors (x, height, open)
    bool invinc = false; int invT = 0;     // -$1806 invincible, -$1808 its count (CODE 3 $1136)
    bool invAtTick = false;                // invincible as the tick began: what the enemies go by (a bottle protects from the next tick)
    bool onWall = false, onBar = false, armUp = false; int armT = 0;   // -$1816 on a wall's top, -$1813 hanging from a bar, -$1814 arm up, -$1804 its count
    QR armR{};                             // where the arm was drawn (-$3F0)
    std::vector<QR> signs;                 // the level's signs (boxes)
    std::vector<int> signFloor;            // the floor each sign hangs over
    int signIdx = -1, signNow = -1;        // the sign he is going to read; one being read now (shown by the app, the game waits)
    // the code lock
    bool lockOn = false, lockOpened = false; int lockLift = -1, lockWall = -1, lockFloor = -1, lockT = 0, lockBtn = 0; std::vector<QR> lockBtns; std::vector<int> lockCode, lockIn, lockLook;   // lockLook: 0 normal, 1 pressed, 2 right, 3 wrong
    std::vector<QR> teleporters;          // the level's teleporter domes (exit first), set by the world each tick
    int termIdx = -1; bool teleportNow = false;   // the teleporter being used; it sends him on this tick
    bool dieFlag = false, lifeLost = false, pickNow = false, kJump = false, kJumpPrev = false, fireOK = true; int pickItem = -1;
    std::vector<QR> pickable;              // items he could pick up (the level's, then dropped ones), set by the world each tick   // -$180F: he must die when next standing; a life was lost this tick; item being picked up
    int jumpJt = 1, plat = -1, jt = 0, lastDy = 0, edgeT = 99, aim = 9, prevAimGroup = 0;
    float shotPower = 0;                 // (Quagmire 3) Input::power, as it is this tick
    float mult = 1, fracX = 0;             // Quagmire 3's speed (a multiple of Sammy's 4 px a tick)
    bool kUp = false, kLeft = false, kRight = false, kDown = false, qJump = false, qFire = false, qRotor = false, qHat = false;
    float snAng = 0; bool snSet = false;    // (Quagmire 3) the sniper's aim, any angle, once set
    bool sniper = false, scope = false;      // (Quagmire 3) the sniper rifle (straight, long shots, a laser sight) and the scope (the
                                             // red line of a shot's path), held until the next level
    bool lockFresh = false;                  // (Quagmire 3) the code lock's code drawn again at random (lockRandom) for this go
    int jumpQ = 0;                           // (Quagmire 3) a jump tap he couldn't act on yet (braking, turning, setting off): ticks it waits
    int duckFireT = 0;   // (Quagmire 3) ticks until he can fire again while ducked
    int barLock = 0; bool barFresh = true;   // (Quagmire 3) ticks left that he holds on to a caught bar; keys let go since
    bool stackJunk = false;                // the roll's buffered jump call leaves part of an address where the bar edge check answers
    Shot thrown{};                         // the rock as it left his hand (before anything moves him later in the tick)
    bool runfold = false, throwNow = false; int rsub = 0, rst = 0;   // rotor unfolding / folding, blade picture
    std::vector<Foe> foes;
    std::vector<Plat> plats;               // the floors as Sammy's platforms (for the enemies)
    long score = 0, shownScore = 0; int boss = 0; uint32_t rng = 12345;
    int shownHealth = 0;                   // the health the status bar shows (-$17DA): a drop below it makes the hurt sound
    struct Drop { int type; float x, y; bool on; };
    std::vector<Drop> drops;               // items dropped by enemies (Sammy's item types 1-13)
    // the bonus flyer (CODE 3 $0000): now and then something flies down across the screen; touching it, or hitting it
    // with a rock, gives a bonus. It comes when Random(100) is 7 and the next is 24, or at once when two rocks are in
    // the air going opposite ways; each one adds 150 to a count that starts a game at 100, and none comes at 400
    int rockAge[5] = {0, 0, 0, 0, 0};       // each rock slot's move count, kept after the rock is gone (Sammy reads it)
    bool flyOn = false, flyTaken = false; QR flyR{}, flyP{}; int flyDx = 3, flyDy = 3, flyFrame = 1, flyT = 1, flyType = 1, flyCount = 100;
    std::vector<int> sounds;               // Sammy sound numbers asked for this frame
    bool won = false, dead = false; int t = 0;
    int padT = 0;   // dead = game over (no lives left)
    std::vector<bool> itemsLeft;
    std::vector<Vec2> trail;
    int events = 0;                        // bit flags of things that happened this frame (for sounds later)
    // Quagmire 3's red twin (enemy type kTwinType): a second robot, run by Sammy's own movement with the keys mirrored
    // left for right. These fields are only used in a twin (the player's own Sammy keeps the defaults).
    std::vector<Sammy> twins;              // the level's twins (in the player's Sammy)
    bool isTwin = false, twinZap = false, twinGone = false;
    int twinIdx = -1, stunT = 0, twinDmg = 20; float speedK = 1;   // its enemy's index; stunned for; rock damage; roll speed
    Vec2 twinAt; int twinFace = 1;         // where it beams in (as a teleporter point), which way it then faces
    // the blue hunter (enemy type kHunterType) is a twin too (twinKind 1): run by its own brain (hunter.inc)
    int twinKind = 0;                      // 0 the red twin, 1 the blue hunter, 2 the white twin, 3 the key thief
    // the white twin (enemy type kGhostType, twinKind 2): Q facing him asks his question. The app shows it while
    // signNow is kQuizBase + his enemy's index (the game waits), then sets quizFor and quizPick (the answer, 1-4)
    std::vector<QR> ghosts; std::vector<int> ghostIdx, ghostFloor;   // (in the player's Sammy: the white twins to talk to)
    int quizFor = -1, quizPick = 0;
    float acidY = 9999; int acidT = 0;     // (Quagmire 3) the rising acid's surface, and ticks since it was reset
    float acidFrom = 0; int acidDrain = 0; // (Quagmire 3) a life lost: the acid sinks back from acidFrom, acidDrain ticks still to go
    int acidIn = 0;                        // (Quagmire 3) ticks he has been in the acid, being eaten away
    int quizHold = 0, quizShoot = 0;       // (player) his keys do nothing while a white twin shoots; (white twin) throwing
    bool huntNoThrow = false;              // (self-test only, set on the player's Sammy: hunters don't throw)
    int huntDelay = 0, flashT = 0, hesitate = 0, wobble = 0; unsigned huntRng = 12345;
    // the key thief (enemy type kThiefType, twinKind 3): runs on the hunter's map, but away from Sammy. He goes for a key
    // he notices (lying in the level, or carried by Sammy, whom he robs by touching), then flees with it (t.keys: 1).
    // Rocks knock him back; the last of thiefHitsMax drops the key where he falls. Sammy losing a life leaves him be.
    int thiefRange = 160, thiefHits = 0, thiefHitsMax = 2, thiefInvT = 0, thiefDodgeT = 0, thiefGoal = -1, thiefChase = -1;
    int thiefDieT = 0, thiefSnatchT = 0; bool thiefTaunt = false;
    std::shared_ptr<struct HuntMap> hmap;  // the hunter's map of the level (built once, shared by copies)
    std::shared_ptr<struct HuntBrain> brain;   // what it is doing (its route, a move it has committed to...)
    // (Quagmire 3) the ninja scroll: for 30 s he is the ninja, run by ninjaTick (world.cpp) in place of
    // Sammy's own movement. nx: his middle, ny: his feet; nState: 0 on his feet, 1 crouching to spring, 2 in the air,
    // 4 landing, 5 taunting; nStrike: ticks into a kick or chop (0: none)
    int nPuffT = 0, nPuffX = 0, nPuffY = 0;
    // (Ninja El) the survival arena: the wave, ticks before it starts, enemies still to come in it, ticks to the next,
    // ticks he can't be hurt (as he comes back), and the puffs where enemies appear
    int wave = 0, waveT = 0, spawnLeft = 0, spawnT = 0, safeT = 0;
    struct Puff { int x, y, t; }; std::vector<Puff> puffs;
    // (Quagmire 3, for the wide screen) rocks that have left Sammy's 640 x 480 at the side fly on as pictures only, out past
    // the edges of the 16:9 screen: they hit nothing and use no rock slot, so play is still exactly Sammy's
    struct GhostRock { QR r; int dx, dy, age; }; std::vector<GhostRock> ghostRocks;
    std::vector<int> foeBorn;                // (Ninja El) the tick each enemy came in
    int slowT = 0; float slowCarry = 0;
    int keys = 0; bool gateOpen = false, foeGateOpen = false;   // (foeGateOpen: the enemy gates have opened)
       // (Quagmire 3) keys he carries; the target gates have opened
    // (Quagmire 3, as in Sammy) the start teleporter takes him back a level: allowed (not on level 1 or a checkpoint
    // level: the app says), and taken (he went in it: like `won`, but back)
    bool backOK = false, wentBack = false;      // (Quagmire 3) a zombie's touch: ticks he stays slowed (steps and jumps half as far)   // a puff of smoke as he changes (frames left, where)
    int ninjaT = 0, nState = 0, nT = 0, nFrame = 0, nLift = -1, nStrike = 0, nBlows = 0, nStep = 0, nHealth = 0, nFloor = -1;
    float nx = 0, ny = 0, nvx = 0, nvy = 0; bool nGround = false, nUpWas = false; QR nLiftR{}; std::vector<char> nHit;
};
enum { PK_FLOOR, PK_LIFT, PK_WALL, PK_BAR, PK_LADDER };
constexpr int kTwinType = 30;              // Quagmire 3's own enemy: the red twin (not in Sammy)
constexpr int kHunterType = 31;            // Quagmire 3's own enemy: the blue hunter (not in Sammy)
constexpr int kGhostType = 32;             // Quagmire 3's own enemy: the white twin, who asks a question (not in Sammy)
constexpr int kGoldNinjaType = 33;         // Quagmire 3's own enemy: the gold ninja, a boss
constexpr int kTargetType = 34;
constexpr int kThiefType = 35;            // Quagmire 3's own enemy: the key thief (a twin, twinKind 3)
constexpr int kDropKey = 20;               // (Quagmire 3) a dropped item: the key a thief let fall            // Quagmire 3's own: a target to hit with a rock (the target gates open when all are)
constexpr int kQuizBase = 1000;            // signNow at or past this: a white twin's question (kQuizBase + his enemy's index)
inline bool robotType(int t) { return t == kTwinType || t == kHunterType || t == kGhostType || t == kThiefType; }
void huntMapInfo(const struct Sammy& t, int& nodes, int& moves);   // the blue hunter's map: places to stand, moves between them
constexpr int kHealthMax = 131, kStunFrames = 142, kRespawnFrames = 45;
enum { EV_HURT = 1024, EV_LIFE_LOST = 2048, EV_STUN = 4096, EV_FIRE = 256, EV_SHOT_HIT = 512, EV_JUMP = 1, EV_LAND = 2, EV_PICKUP = 4, EV_TELEPORT = 8, EV_ROTOR_ON = 16, EV_ROTOR_OFF = 32, EV_GOAL = 64, EV_FELL = 128 };

Sammy newSammy(const Level& L, Vec2 at);
Sammy newSammyR(const Level& L, uint32_t seed);                  // starting from Sammy's random seed
Sammy newSammyR(const Level& L, uint32_t seed, Vec2 at);
inline Sammy newSammy(const Level& L) { return newSammy(L, L.start); }
void stepSammy(const Level& L, Sammy& s, const Params& P, const Input& in);
void sammyTick(const Level& L, Sammy& s, const Params& P, const Input& in);   // sammy.cpp: keys and the state machine
void sammyAfter(Sammy& s, const Input& in);                                    // sammy.cpp: rotor and aim (after the enemies)
void sammyNarrowing(const Sammy& s, int& dl, int& dr);
void liftTick(Sammy& s);
void lockTick(Sammy& s);                                                       // sammy.cpp: the code lock's buttons (CODE 3 $0286)
bool sammyTrap(Sammy& s, int floor, QR r);                                     // a trapdoor there? (opens it)                                                       // sammy.cpp: the lifts move and carry him (CODE 3 $19BC)
QR dropBox(int type, float x, float y);
Shot newRock(const Sammy& s);
constexpr float kBarrelLen = 9.0f;                                   // (Quagmire 3) the sniper's barrel, hand to muzzle
void sniperBarrel(const Sammy& s, float& hx, float& hy, float& dx, float& dy);
Shot aimedRock(const Sammy& s);                                                // the rock as it leaves his hand: shot power, and the sniper's
int rockPath(const Level& L, const Sammy& s, float* xs, float* ys, int maxN);   // (Quagmire 3) where the next rock would go: its points                                                  // a thrown rock, before its first step
void rocksMove(const Level& L, Sammy& s);
void rockStep(const Level& L, Sammy& s, Shot& sh, bool& gone);           // one rock, one step
void rockStep2(const Level& L, Sammy& s, Shot& sh, bool& gone, bool& done);                                     // CODE 3 $1EF2: all the rocks, one step
bool moveRock(Shot& sh);                                                       // one step; false once off the screen                                        // a dropped item's box (CODE 5 $2BD2)                         // how CODE 2 $5B80 narrows his box now
void placeSammy(const Level& L, Sammy& s, Vec2 at);
std::vector<Plat> levelPlats(const Level& L);         // the floors as Sammy's platforms
std::vector<Plat> barPlats(const Level& L);           // the bars, the same way
std::vector<QR> wallBoxes(const Sammy& s);            // every wall by its number
bool loadParams(const std::string& text, Params& P);
std::string saveParams(const Params& P);
