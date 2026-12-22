#pragma once
#include "state.h"
namespace play {
struct Game;
// Centre plus the four orthogonal neighbours. Diagonals are never touched.
struct FluidCross {
    Tile center, west, east, north, south;
};
struct FluidRandom {
    void *ctx;
    unsigned (*next)(void *, unsigned);
};
bool flowTick(FluidCross &, FluidRandom);
Item bucketFor(Tile);
struct BucketChange {
    bool success = false;
    Tile tile{};
    Item into = ITEM_COUNT;
};
BucketChange useBucket(Tile at, Item held);
bool isLandscapeItem(Item);
bool useLandscapeItem(Game &, Item);
void tickExcavation(Game &);
} // namespace play
