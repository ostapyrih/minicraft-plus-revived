#include "domain/landmarks.h"
#include "domain/level_features.h"
namespace world {
namespace {
struct Plane {
    StarterLayout &map;
    int depth;
};
Tile viewAt(void *ctx, int x, int y) {
    auto &p = *static_cast<Plane *>(ctx);
    auto value = p.map.at(x, y, p.depth);
    return value != TILE_COUNT ? value : natural(p.map.seed, x, y, p.depth);
}
void viewPut(void *ctx, int x, int y, Tile t, int) {
    auto &p = *static_cast<Plane *>(ctx);
    p.map.put(x, y, p.depth, t);
}
} // namespace
// At most 25 spawn + 2 approach + 18 sky ring/landing + 3*9 cave landings +
// 2*4 corridors + 3 lock approaches + 25 lock cells = 108 writes before overlaps.
static_assert(StarterLayout::Capacity >= 108);
Tile StarterLayout::at(int x, int y, int depth) const {
    for (unsigned i = 0; i < count; i++) {
        const auto &c = cells[i];
        if (c.depth == depth && c.x == x && c.y == y)
            return c.tile;
    }
    return TILE_COUNT;
}
void StarterLayout::put(int x, int y, int d, Tile t) {
    for (unsigned i = 0; i < count; i++)
        if (cells[i].depth == d && cells[i].x == x && cells[i].y == y) {
            cells[i].tile = t;
            return;
        }
    if (count == Capacity)
        __builtin_trap(); // internal invariant, not driven by user input
    cells[count++] = {int8_t(x), int8_t(y), uint8_t(d), t};
}
Tile StarterLayout::atSeed(uint32_t newSeed, int x, int y, int d) {
    if (x < -4 || x > 14 || y < -7 || y > 6 || d > Sky)
        return TILE_COUNT;
    if (!ready || seed != newSeed)
        build(newSeed);
    return at(x, y, d);
}
void StarterLayout::build(uint32_t newSeed) {
    ready = false;
    seed = newSeed;
    count = 0;
    Plane surface{*this, Surface}, sky{*this, Sky};
    for (int y = -2; y <= 2; y++)
        for (int x = -2; x <= 2; x++)
            viewPut(&surface, x, y, grass, 0);
    for (int x = -1; x <= 1; x++)
        viewPut(&surface, x, 2, tree, 0);
    viewPut(&surface, 2, 0, stairsdown, 0);
    for (int sy = -3; sy >= -4; --sy)
        viewPut(&surface, 0, sy, grass, 0);
    areaTiles({&surface, viewAt, viewPut}, 0, -6, 1, hardrock, 0);
    viewPut(&surface, 0, -6, stairsup, 0);
    areaTiles({&sky, viewAt, viewPut}, 0, -6, 1, cloud, 0);
    viewPut(&sky, 0, -6, stairsdown, 0);
    int x = 2, y = 0;
    for (int d = 1; d <= 3; d++) {
        Plane plane{*this, d};
        TileRegion region{&plane, viewAt, viewPut};
        areaTiles(region, x, y, 1, dirt, 0); // upstream subterranean arrival: dirt square plus up stair
        viewPut(&plane, x, y, stairsup, 0);
        if (d == 3) {
            createDungeonLock(region, x, y);
            break;
        }
        // Two short, differently oriented corridors. Most of the surrounding cave is ordinary natural
        // terrain.
        int dx = d == 1 ? 1 : 0, dy = d == 2 ? 1 : 0;
        if (seed & 1) {
            dx = -dx;
            dy = -dy;
        }
        for (int q = 1; q <= 4; q++)
            viewPut(&plane, x + dx * q, y + dy * q, q == 4 ? stairsdown : dirt, 0);
        x += 4 * dx;
        y += 4 * dy;
    }
    ready = true;
}
} // namespace world
