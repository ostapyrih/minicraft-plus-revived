#pragma once
#include "food.h"
#include "random_draw.h"
namespace play {
struct ZombieLoot {
    unsigned cloth;
    bool iron;
    Item clothes; // ITEM_COUNT when the independent clothes roll missed.
    bool potato;
};
ZombieLoot zombieDrops(Difficulty, RandomDraw);
void collectZombieLoot(State &);
} // namespace play
