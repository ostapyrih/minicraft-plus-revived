#pragma once
#include <stdint.h>
namespace play {
struct Game;
struct Mob;
// Joined actor index, squared upstream pixel distance. Equal distances keep stable index order.
int nearestJoined(Game &, const Mob &, int64_t &pixelDistance2);
void contactDamage(Game &, unsigned actor, int amount);
} // namespace play
