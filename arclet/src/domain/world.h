#pragma once
#include "../generated/world_types.h"
namespace world {
// Core generators 1, 2 and 3 keep their original bytes. New presets use
// paired identifiers (plain / villages) so old readers reject unknown maps.
constexpr bool seeded(unsigned id) { return id==2 || id==3 || (id>=64 && id<102); }
constexpr bool withVillages(unsigned id) { return seeded(id) && (id&1); }
constexpr unsigned preset(unsigned id) { return id<64 ? 0 : 1+(id-64)/2; }
constexpr unsigned generatorId(unsigned type,unsigned theme,bool villages) {
    unsigned code=4*theme+type;
    return (code ? 64+2*(code-1) : 2)+unsigned(villages);
}
// Wire depth IDs are stable; logical layer numbers need not be contiguous.
enum Layer : uint8_t { Surface = 0, IronCave, GoldCave, GemCave, Sky, Dungeon, KnightHall };
constexpr bool validLayer(unsigned d) {
    return d <= KnightHall;
}
constexpr int elevation(unsigned d) {
    return d == Sky ? 1 : d >= Dungeon ? -4 : -int(d);
}
int connectedLayer(unsigned here, Tile stair);
uint32_t mix(uint32_t s, int x, int y, int z);
Tile natural(uint32_t seed, int x, int y, int depth);
bool pass(Tile t, bool boat);
struct Cache {
    struct Cell {
        // A viewport and its tree-neighbour border fit without aliasing.
        // Within each 16x8 tag block the modulo index is unique.
        // The remaining high bits and layer are common to one cache page.
        uint8_t x,y;
        Tile t;
    };
    Cell cells[20 * 10]{};
    unsigned page=0;
    uint64_t cachedSeed=0;
    unsigned cachedGenerator=0;
    bool hasSeed=false;
    void clear();
    Tile read(uint32_t seed, int x, int y, int d);
    Tile readWorld(uint64_t seed,unsigned generator,int x,int y,int d);
};
} // namespace world
