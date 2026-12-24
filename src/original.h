// A Quagmire 3 level as calls to Sammy's own level-building routines (CODE 5, through the A5 jump table), so the
// original game builds the level itself. Also lists what in the level the original game cannot have: the editor
// shows these, since a level that has any of them can't play exactly as it would in Sammy.
#pragma once
#include "world.h"
#include "enemies.h"
#include <string>
#include <vector>
#include <cstdint>

struct OrigLevel {
    std::vector<uint8_t> code;          // 68k: the calls, in order
    std::vector<std::string> problems;  // things the original can't express (the level is not a fair test then)
    std::vector<int> platOf;            // Quagmire 3 floor -> Sammy platform number (1..8)
    std::vector<int> foeSlot;           // Quagmire 3 enemy -> Sammy enemy slot
    int startTele = 1;
};
OrigLevel buildOrig(const Level& L, int levelNo);
std::vector<uint8_t> stubFile(const Level& L, const OrigLevel& o);   // name (Pascal string, 16 bytes) + code
// everything in this level (and these settings) that Sammy itself couldn't have
std::vector<std::string> notLikeSammy(const Level& L, const Params& P);
