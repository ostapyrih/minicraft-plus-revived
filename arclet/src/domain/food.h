#pragma once
#include "state.h"
namespace play {
enum Creature : uint8_t { Pig = 0, Zombie = 1, Slime = 2, Cow = 3, Sheep=4, ClippedSheep=5, Skeleton=6, Creeper=7 };
enum class Difficulty { Easy, Normal, Hard };
struct MeatDrops {
    unsigned minimum, maximum;
    Item first, second;
};
// A cow's repeated bundles each contain leather AND meat; their counts must not be rolled independently.
MeatDrops meatDrops(Creature, Difficulty);
using DropBundle = void (*)(void *, int x, int y, const Item *, unsigned);
void rollMobDrops(int x, int y, unsigned minimum, unsigned maximum, const Item *, unsigned count, void *,
                  unsigned (*roll)(void *, unsigned), DropBundle);
void collectAnimalLoot(State &, const Mob &, Difficulty);
int nutrition(Item);
} // namespace play
