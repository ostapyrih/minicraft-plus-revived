#pragma once
#include "../generated/world_types.h"
namespace world {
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
        int32_t x, y;
        int8_t d;
        Tile t;
        bool used;
    };
    Cell cells[16 * 8]{};
    uint64_t cachedSeed=0;
    unsigned cachedGenerator=0;
    bool hasSeed=false;
    void clear();
    Tile read(uint32_t seed, int x, int y, int d);
    Tile readWorld(uint64_t seed,unsigned generator,int x,int y,int d);
};
} // namespace world
