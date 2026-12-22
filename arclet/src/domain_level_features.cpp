#include "domain/level_features.h"
#include "domain/game.h"
namespace world {
namespace {
bool notStairs(Tile tile, int, int) {
    return tile != stairsup && tile != stairsdown;
}
struct Plane {
    play::Game &game;
    int depth;
};
Tile at(void *ctx, int x, int y) {
    auto &p = *static_cast<Plane *>(ctx);
    return p.game.tile(x, y, p.depth);
}
void put(void *ctx, int x, int y, Tile t, int) {
    auto &p = *static_cast<Plane *>(ctx);
    play::set(p.game.s, x, y, p.depth, t);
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
void createStarterLandings(play::Game &game) {
    // Guarantees a path even on unlucky seeds. Set once, only while constructing a NEW save.
    // 26 original spawn edits + at most 39 cave edits and 20 sky approach/landing edits, safely below MAX_EDITS.
    static_assert(play::MAX_EDITS >= 85);
    // A one-tile ring is the original sky→surface rule. Reserve a walkable approach
    // and cloud landing on new maps only; loading an existing save does not insert edits.
    Plane surface{game, Surface}, sky{game, Sky};
    for (int sy = -3; sy >= -4; --sy) put(&surface, 0, sy, grass, 0);
    areaTiles({&surface, at, put}, 0, -6, 1, hardrock, 0);
    put(&surface, 0, -6, stairsup, 0);
    areaTiles({&sky, at, put}, 0, -6, 1, cloud, 0);
    put(&sky, 0, -6, stairsdown, 0);
    int x = 2, y = 0;
    for (int d = 1; d <= 3; d++) {
        Plane plane{game, d};
        TileRegion region{&plane, at, put};
        areaTiles(region, x, y, 1, dirt, 0); // upstream subterranean arrival: dirt square plus up stair
        put(&plane, x, y, stairsup, 0);
        if (d == 3) {
            createDungeonLock(game,x,y);
            break;
        }
        // Two short, differently oriented corridors. Most of the surrounding cave is ordinary natural
        // terrain.
        int dx = d == 1 ? 1 : 0, dy = d == 2 ? 1 : 0;
        if (game.s.seed & 1) {
            dx = -dx;
            dy = -dy;
        }
        for (int q = 1; q <= 4; q++)
            put(&plane, x + dx * q, y + dy * q, q == 4 ? stairsdown : dirt, 0);
        x += 4 * dx;
        y += 4 * dy;
    }
}
} // namespace world
