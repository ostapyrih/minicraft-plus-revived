#pragma once
#include "food.h"
namespace play {
struct Game;
constexpr uint8_t SkeletonDelay = 500 / (1 + 5);
Creature hostileKind(unsigned roll);
bool skeletonClock(int &remaining, int delay, bool eligible, int64_t pixelDistance2);
struct SkeletonDrops {
    unsigned bone, arrows, books;
};
SkeletonDrops skeletonDrops(Difficulty diff, unsigned quantityRoll, unsigned rareRoll);
void collectSkeletonLoot(State &s);
void tickSkeletons(Game &g);
void moveSkeleton(Game &g, Mob &m);
} // namespace play
