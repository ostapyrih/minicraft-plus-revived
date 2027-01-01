#include "domain/game.h"
#include "domain/chests.h"
#include "domain/initial_region.h"
#include "domain/construction.h"
#include "domain/world.h"
#include "domain/level_features.h"
#include "generated/biomes.h"

namespace play {
Tile Game::tile(int x, int y, int d) {
    int lamp=lampAt(s.lamps,x,y,d);if(lamp>=0)return lampTile(s.lamps.entries[lamp].kind);
    int i = findEdit(s, x, y, d);
    if(i>=0)return s.edits[i].tile;
    if (window) {
        int at = window->index(x,y,d);
        if (at >= 0 && window->cells[at] != TILE_COUNT) return window->cells[at];
    }
    if (sharedWindows) {
        for (unsigned i=0;i<4;i++) {
            const auto &v=sharedWindows[i];
            int at=v.index(x,y,d);
            if (at>=0 && v.cells[at]!=TILE_COUNT) return v.cells[at];
        }
    }
    if(s.patches.count){auto t=patchedTile(s.patches,x,y,d);if(t!=TILE_COUNT)return t;}
    if(s.layout==1){auto b=starter.atSeed(s.seed,x,y,d);if(b!=TILE_COUNT)return b;}
    if(seeded(s.generator) && s.layout==1 && d==Dungeon){
        auto entry=dungeonGate(s.seed,x,y);if(entry!=TILE_COUNT)return entry;
    }
    Tile raw=cache.readWorld(s.fullSeed(),s.generator,x,y,d);
    // Natural sky landings win over underlying village terrain and its furniture.
    if(raw!=stairsup && raw!=hardrock && villageChestAt(s,x,y,d)>=0)return chesttile;
    return raw;
}

bool Game::traversable(int x, int y) {
    if(s.depth==KnightHall&&(x < -3||x>3||y < -3||y>3))return false;
    return x >= -32000 && x <= 32000 && y >= -32000 && y <= 32000 &&
           (pass(tile(x, y, s.depth), s.items[Iboat] || s.effects.ticks[Effects::Swim]) ||
            (s.effects.ticks[Effects::Lava] && tile(x,y,s.depth)==lava));
}
} // namespace play

namespace world {
int connectedLayer(unsigned d, Tile t) {
    if (d == KnightHall || !validLayer(d)) return -1;
    if (t == stairsup) return d == Sky ? -1 : d == Dungeon ? int(GemCave) : d == Surface ? int(Sky) : int(d) - 1;
    if (t == stairsdown) return d == Sky ? int(Surface) : d == GemCave ? int(Dungeon) : d == Dungeon ? -1 : int(d) + 1;
    return -1;
}

uint32_t mix(uint32_t s, int x, int y, int z) {
    uint32_t h = s ^ uint32_t(x) * 0x9e3779b9u ^ uint32_t(y) * 0x85ebca6bu ^ uint32_t(z) * 0xc2b2ae35u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    return h ^ (h >> 16);
}

Tile natural(uint32_t seed, int x, int y, int depth) {
    if(depth==KnightHall)return knightHallTile(x,y);
    Field f{{seed}, x, y};
    const Climate c = climate(f);
    static constexpr int surface[] = {BSurface, BDesert, BForest, BOcean, BRiver, BRiverBank, BRock};
    static constexpr int gold[] = {BIronCave, BGoldCave}, gem[] = {BGemCave, BLavaStoneCave, BGoldCave};
    const int *candidates = surface;
    int n = 7, b = BIronCave;
    if (depth == Dungeon) return dungeonTile(seed,x,y);
    if (depth == Sky) {
        b = BSky; n = 0;
    } else if (depth == 1) {
        n = 0;
    } else if (depth == 2) {
        candidates = gold;
        n = 2;
    } else if (depth == 3) {
        candidates = gem;
        n = 3;
    }
    float best = -1e30f;
    for (int i = 0; i < n; ++i) {
        float w = weight(candidates[i], f, c);
        if (w > best) {
            best = w;
            b = candidates[i];
        }
    }
    return biomeTile(b, f, c, mix(seed, x, y, depth) / 4294967296.0);
}

bool pass(Tile t, bool boat) {
    return play::flowerTile(t) || play::woolTile(t) || t==stonebricktile || t==ornatewoodtile ||
           t==ornatestonetile || t==openstonegate || (t!=tnttile && t!=blastcentertile && play::hasPlot(t)) || t == obsidian || t == rawobsidian || t == ornateobsidian || t == openobsidiandoor || t == cloud || t == grass || t == sand || t == dirt || t == flower || t == asheddirt || t == floorplank ||
           t == opendoor || t == torch || ((t == stairsdown || t == stairsup) && stairsPass(false)) ||
           (boat && t == water);
}

void Cache::clear() {
    hasSeed=false;
    for (auto &c : cells)
        c.t = TILE_COUNT;
}

Tile Cache::read(uint32_t seed, int x, int y, int d) {
    // A guest may receive a different world without quitting the app. A terrain result
    // belongs to its world even if its coordinates match a previous cache entry.
    return readWorld(seed,1,x,y,d);
}

Tile Cache::readWorld(uint64_t seed,unsigned generator,int x,int y,int d) {
    // Centre a page at the origin so crossing zero does not thrash the cache.
    const unsigned ux=uint16_t(unsigned(x)+2048),uy=uint16_t(unsigned(y)+1024);
    const unsigned key=(ux>>12) | ((uy>>11)<<4) | (unsigned(d)<<9);
    const bool cacheable=x==int16_t(x) && y==int16_t(y) && validLayer(d);
    if (!hasSeed || cachedSeed!=seed || cachedGenerator!=generator || key!=page) {
        page=key;
        clear();
        cachedSeed=seed; cachedGenerator=generator;
        hasSeed=true;
    }
    Cell &c = cells[(uint32_t(x) & 15) + 16 * (uint32_t(y) & 7)];
    const uint8_t tx=uint8_t(ux>>4),ty=uint8_t(uy>>3);
    if (!cacheable || c.t==TILE_COUNT || c.x!=tx || c.y!=ty) {
        Tile value=TILE_COUNT;
        if(seeded(generator) && d!=KnightHall)initial::handheldTile(seed,d,x,y,value,generator);
        // All six playable Java terrain elevations are handled above. The extra boss arena is
        // a native play-space, not a seventh upstream terrain layer. Classic saves keep v1.
        if(value==TILE_COUNT){
            if(generator==1 || (seeded(generator) && d==KnightHall))value=natural(uint32_t(seed),x,y,d);
            else value=rock; // Bad coordinates/IDs never silently switch a seeded map to v1.
        }
        // Do not alias distant coordinates when packing the handheld cache.
        if (!cacheable) return value;
        c={tx,ty,value};
    }
    return c.t;
}
} // namespace world
