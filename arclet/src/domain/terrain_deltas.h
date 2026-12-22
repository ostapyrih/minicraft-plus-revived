#pragma once
#include "world.h"
#include <stdint.h>
namespace play {
struct State;
constexpr unsigned PATCHES = 32, PATCH_EDGE = 8, DENSE_AFTER = 64;
struct TerrainPatch {
    int16_t cx = 0, cy = 0;
    uint8_t depth = 0;
    world::Tile result{};
    uint8_t rows[PATCH_EDGE]{};
};
struct TerrainPatches {
    uint8_t count = 0;
    TerrainPatch entries[PATCHES]{};
};
bool validPatches(const TerrainPatches &);
world::Tile patchedTile(const TerrainPatches &, int x, int y, int z);
bool canHarvestChange(const State &, int x, int y, int z, world::Tile result);
bool recordHarvestChange(State &, int x, int y, int z, world::Tile result);
unsigned patchCells(const TerrainPatches &);
} // namespace play
