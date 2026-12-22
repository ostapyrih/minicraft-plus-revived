#include "domain/level_features.h"
#include "domain/game.h"
#include "generated/biomes.h"
#include "generated/dungeon_structures.h"
namespace world {
namespace {
Tile pattern(const char *cells, int half, int dx, int dy) {
    // Upstream Structure.setData uses row i as X, column c as Y.
    char c = cells[(dx + half) * (2 * half + 1) + dy + half];
    return c == 'W' ? obsidianwall : c == 'D' ? obsidiandoor : c == 'L' ? lava : obsidian;
}
constexpr double roll(uint32_t n) {
    return n / 4294967296.0;
}
} // namespace
Tile knightHallTile(int x,int y){
    if(x < -4||x>4||y < -4||y>4)return obsidianwall;
    return pattern(dungeonBossRoomTiles,4,x,y);
}
void createDungeonLock(TileRegion region, int entryX, int y) {
    // Represent the gate in the gem cave as ordinary edits at world creation, never add one to saved terrain.
    int x = entryX + 6;
    for (int q = 1; q <= 3; q++)
        region.put(region.ctx,entryX+q,y,dirt,0);
    for (int dx = -2; dx <= 2; dx++)
        for (int dy = -2; dy <= 2; dy++)
            region.put(region.ctx,x+dx,y+dy,pattern(dungeonLockTiles,2,dx,dy),0);
    region.put(region.ctx,x,y,stairsdown,0);
}
Tile dungeonGate(uint32_t seed, int x, int y) {
    const int gateX = (seed & 1 ? -2 : 6) + 6, gateY = seed & 1 ? -4 : 4;
    int dx = x - gateX, dy = y - gateY;
    if (dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2) {
        if (!dx && !dy)
            return stairsup;
        return pattern(dungeonGateTiles, 2, dx, dy);
    }
    return TILE_COUNT;
}
Tile dungeonTile(uint32_t seed, int x, int y) {
    auto entry=dungeonGate(seed,x,y);
    if(entry!=TILE_COUNT)return entry;
    // Decoration is driven by each source tile's rare first roll. Inspect only candidates;
    // a non-decorated neighbor never runs the noise sampler. Overlaps use a fixed row-major order.
    for (int sy = y - 3; sy <= y + 3; sy++)
        for (int sx = x - 3; sx <= x + 3; sx++) {
            double r = roll(mix(seed, sx, sy, Dungeon));
            if (r >= 0.001)
                continue;
            Field anchor{{seed}, sx, sy};
            auto c = biomeCell(BDungeon, anchor, {}, r, roll(mix(seed, sx, sy, 19)));
            if (c.decor) {
                auto t = pattern(ornateLavaPoolTiles, 3, x - sx, y - sy);
                return t == obsidian ? ornateobsidian : t;
            }
        }
    Field f{{seed}, x, y};
    return biomeCell(BDungeon, f, {}, roll(mix(seed, x, y, Dungeon)), roll(mix(seed, x, y, 19))).t;
}
} // namespace world
