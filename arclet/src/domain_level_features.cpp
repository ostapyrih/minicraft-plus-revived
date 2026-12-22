#include "domain/level_features.h"
#include "domain/game.h"
namespace world {
namespace {
bool notStairs(Tile tile, int, int) {
    return tile != stairsup && tile != stairsdown;
}
} // namespace
void areaTiles(TileRegion region, int x, int y, int radius, Tile tile, int data) {
    areaTiles(region, x, y, radius, tile, data, false);
}
void areaTiles(TileRegion region, int x, int y, int radius, Tile tile, int data, bool overwriteStairs) {
    if (overwriteStairs) {
        // Upstream short circuits: no read or predicate call when writes are forced.
        for (int yy = y - radius; yy <= y + radius; yy++)
            for (int xx = x - radius; xx <= x + radius; xx++)
                region.put(region.ctx, xx, yy, tile, data);
    } else
        areaTiles(region, x, y, radius, tile, data, notStairs);
}
void areaTiles(TileRegion region, int x, int y, int radius, Tile tile, int data, TileCheck when) {
    for (int yy = y - radius; yy <= y + radius; yy++)
        for (int xx = x - radius; xx <= x + radius; xx++)
            if (when(region.at(region.ctx, xx, yy), xx, yy))
                region.put(region.ctx, xx, yy, tile, data);
}
bool stairsPass(bool furniture) {
    return !furniture;
}
} // namespace world
