// Quagmire 3 - Sammy's enemies and hazards, ported from the original game's own code.
// Every enemy keeps Sammy's 52-byte record (state, four settings, rectangles), and each type's routine is a
// line-by-line translation of the original 68k routine for that type (see enemies.cpp), run 30 times a second
// as in Sammy. Coordinates are Sammy's own 640 x 480 screen pixels.
#pragma once
#include <string>
#include <cmath>
#include <vector>
#include <cstdint>
#include <vector>

// a QuickDraw rectangle, as Sammy stores them: top, left, bottom, right
struct QR { short t = 0, l = 0, b = 0, r = 0; };
inline QR mkRect(int l, int t, int r, int b) { QR q; q.t = (short)t; q.l = (short)l; q.b = (short)b; q.r = (short)r; return q; }

struct EnemyInfo {
    int type;              // Sammy's own type number
    const char* name;      // what it is (our name)
    const char* sheet;     // sprite sheet (picture number in Sammy)
    short fx, fy, fw, fh;  // the frame shown in the editor palette
    short w6, wA;          // typical settings (the two numbers Sammy's levels give each enemy)
    const char* set6;      // what the first setting does for this type ("" = not used)
    const char* setA;      // what the second setting does
    short placeA, placeW, placeH;  // Sammy's placement: top of its box = floor top + placeA; box size
    bool onFloor;          // placed standing on (or hanging under) a floor
    bool face1Right;       // Sammy's facing byte 1 means right (otherwise left)
    const char* about;     // what it does
};
extern const EnemyInfo kEnemyTypes[];
extern const int kEnemyTypeCount;
const EnemyInfo* enemyInfo(int type);

// one enemy placed in a level: top-left of its box, which way it faces, Sammy's two settings
struct Enemy { int type = 3; float x = 0, y = 0; int face = 1; int w6 = 1, wA = 45;
               std::string text; };   // (the white twin's question and answers: "question|answer 1|answer 2|...")
std::vector<std::string> quizParts(const Enemy& e);      // the white twin's question, then its 2-4 answers

// a floor seen as one of Sammy's platforms (left and right end, height)
struct Plat { bool on = false; short l = 0, r = 0, y = 0; int floor = -1;
              float x1 = 0, y1 = 0, x2 = 0, y2 = 0;    // (Quagmire 3) the floor piece itself, left end first; y is its top
              bool sloped() const { return std::fabs(y1 - y2) > 2; }   // a real slope (Sammy's floors are all flat)
              float yAt(float x) const { return x2 > x1 ? y1 + (y2 - y1) * (x - x1) / (x2 - x1) : y1; } };

// pieces of picture an enemy leaves in the background (a nest, a turret's pad, a wreck)
struct Stamp { QR src, dst; };

// an enemy while the level is being played: Sammy's record plus what our engine needs to draw it
struct Foe {
    bool on = true; uint8_t face = 0, b2 = 0;      // +0 active, +1 facing, +2 second direction flag
    short type = 0, w6 = 0, st = 1, wA = 0, wC = 1; // +4 type, +6 .. +C
    QR r, p, f, q;                                  // +E box, +16 box last drawn, +1E frame in the sheet, +26 extra box
    short w2E = 0, w30 = 0, w32 = 0;                // +2E .. +32
    int slot = 1;
    Plat plat;                                      // the floor it walks on (Sammy's platform index)
    std::vector<Stamp> stamps;                      // drawn into the background
    unsigned char alpha = 255;                      // (Quagmire 3) how solid it is drawn (the angel fades)
    short w36 = 0;                                  // (Quagmire 3) the angel's own clock (her wings and bob)
    bool xOn = false; QR xf, xr;                    // an extra sprite drawn each frame (a bomb, a thrown axe, a shot)
    bool yOn = false; QR yf, yr;                    // a second one (the turret's damage)
    bool beam = false; QR beamR;                    // the electric beam (type 4)
    bool gone = false;                              // removed for good
    bool killed = false;                            // its "still there" flag cleared: it is not built again when the level reloads
    bool visible() const;                           // Sammy's drawing rules
};

// a rock in the air, as enemies see it
struct RockView { QR r; int dx = 0, age = 0; bool on = true; };

// what an enemy can see and change of Sammy and the level
struct FoeWorld {
    QR sam;                        // Sammy's box
    int* health = nullptr; long* score = nullptr; int* gas = nullptr; int* lives = nullptr; int* ammo = nullptr;
    int sState = 0;                // Sammy's state: 1 means not there (reappearing, finished)
    // Sammy as the enemies see him (the original's own flags): samFloor -$1800 his platform, samGround -$1817 (set once
    // he has landed on a platform), samRotor -$180D (rotor out), samLeft -$1802 (his facing byte: true = facing right),
    // samTrack -$1813 (riding a track)
    int samFloor = -1; bool samGround = false, samRotor = false, samLeft = false, samTrack = false;
    bool samLift = false, samLiftH = false; int samLiftFix = 0;   // -$1815 on a lift; that lift goes across; its height
    const std::vector<QR>* lifts = nullptr;                      // the lifts' boxes
    const std::vector<struct LiftRT>* liftsRT = nullptr;          // the lifts (with where each was last drawn, and its speed)
    const std::vector<QR>* walls = nullptr;                       // the walls' boxes (x .. x+8, top .. bottom), the screen's sides last
    const std::vector<QR>* wallsNo = nullptr;                     // every wall by its number (1 = first; gone ones too), as Sammy's table
    int nL = 0, nR = 0;            // how CODE 2 $5B80 narrows his box now (added to its left and right)
    const std::vector<Plat>* plats = nullptr;   // every floor surface
    std::vector<RockView>* rocks = nullptr;
    std::vector<Foe>* foes = nullptr;
    std::vector<int> sounds;       // Sammy sound numbers asked for this tick
    std::vector<int> drops;        // items dropped: type, x, y (three ints each)
    bool knock = false;            // a snake tripped Sammy
    void (*knockFn)(void*, struct FoeWorld&) = nullptr; void* knockArg = nullptr;   // knocks him off his bar there and then (CODE 6 $10CC)
    const std::vector<QR>* twins = nullptr; std::vector<char>* twinZap = nullptr;
    const std::vector<QR>* hunters = nullptr; std::vector<char>* hunterHit = nullptr;   // (Quagmire 3) the blue hunters' boxes; set when a mine gets one   // (Quagmire 3) the red twins' boxes; set when a beam zaps one
    bool samInvinc = false;                // Sammy is invincible (an invincibility bottle): enemies can't hurt him
    int* samSlow = nullptr;                // (Quagmire 3) a zombie's touch: ticks Sammy stays slowed
    int boss = 0;                  // Sammy's -$16A (only the demon uses it outside the last level)
    uint32_t rng = 12345;
    int random(int n);             // Sammy's Random(n): 1..n
};

Foe makeFoe(const Enemy& e, int slot, const std::vector<Plat>& plats, const std::vector<Plat>* bars = nullptr, const std::vector<QR>* walls = nullptr);
int enemyPlatArg(const Enemy& e, const std::vector<Plat>& plats, const std::vector<Plat>* bars, const std::vector<QR>* walls = nullptr);   // the platform number Sammy's builder is given (-1: none fits)
bool enemyPlaceTable(int type, int w6, int& a, int& b, int& c);       // how the builder places a type (false: by a height)
void stepFoe(Foe& f, FoeWorld& w);                       // one of Sammy's ticks (every 2nd frame)
bool rockHitsFoe(Foe& f, const QR& rock, FoeWorld& w);   // Sammy's rock-against-enemy rules; true = rock used up
QR placedBox(const Enemy& e);                            // the box an enemy is placed with
// (editor) the left and right edges an enemy reaches when left to itself, and its floor's ends (0, 0: no floor)
bool enemyPatrol(const Enemy& e, const std::vector<Plat>& plats, const std::vector<Plat>* bars, const std::vector<QR>* walls,
                 int& l, int& r, int& floorL, int& floorR, int ticks = 1600);
int enemyFitWalk(const Enemy& e, const std::vector<Plat>& plats, const std::vector<Plat>* bars, const std::vector<QR>* walls);   // walk setting that fills its floor (-1: none)
bool enemyFacesRight(const Enemy& e);                    // which way it looks on the screen
void setEnemyFacing(Enemy& e, bool right);
