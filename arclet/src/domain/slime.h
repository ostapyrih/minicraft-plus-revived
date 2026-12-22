#pragma once
#include "food.h"
#include "random_draw.h"
namespace play {
struct Game;
// Upstream counter is signed: 10..0 airborne, 0..-10 (and lower when idle) resting.
struct Hop {
    int jump = 0, x = 0, y = 0, wander = 0;
};
void advanceHop(Hop &);
void randomWalk(Hop &, bool byChance, int chance, int duration, RandomDraw);
void randomizeSlime(Hop &, bool byChance, RandomDraw);
unsigned slimeDrops(Difficulty, bool scoreMode, RandomDraw);
bool validMobClock(const Mob &);
bool isLeaping(const Mob &);
void tickSlimes(Game &);
} // namespace play
