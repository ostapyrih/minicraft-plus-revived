#pragma once
#include "world.h"
namespace play {
struct Game;
}
namespace world {
// Narrow level read/write view. Upstream TileCheck/Level are not platform or renderer interfaces.
struct TileRegion {
    void *ctx;
    Tile (*at)(void *, int, int);
    void (*put)(void *, int, int, Tile, int);
};
using TileCheck = bool (*)(Tile, int, int);
void areaTiles(TileRegion, int x, int y, int radius, Tile, int data);
void areaTiles(TileRegion, int x, int y, int radius, Tile, int data, bool overwriteStairs);
void areaTiles(TileRegion, int x, int y, int radius, Tile, int data, TileCheck when);
bool stairsPass(bool isFurniture);
// Versioned layout: old explicit-edit maps do not consult the new derived starter layer.
Tile knightHallTile(int x,int y);
Tile dungeonGate(uint32_t seed,int x,int y);
Tile dungeonTile(uint32_t seed,int x,int y);
void createDungeonLock(TileRegion, int x, int y);
} // namespace world
