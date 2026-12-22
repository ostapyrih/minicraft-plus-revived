#pragma once
#include "world.h"
namespace world {
// Pure derivative of (layout version 1,seed), deliberately not serialized.
// Signed-byte positions are sufficient for this bounded spawn/arrival area.
struct StarterLayout {
    struct Cell {
        int8_t x, y;
        uint8_t depth;
        Tile tile;
    };
    static constexpr unsigned Capacity = 112;
    Cell cells[Capacity]{};
    unsigned count = 0;
    uint32_t seed = 0;
    bool ready = false;
    Tile at(int x, int y, int depth) const;
    void put(int x, int y, int depth, Tile t);
    void build(uint32_t newSeed);
    Tile atSeed(uint32_t newSeed, int x, int y, int depth);
};
} // namespace world
