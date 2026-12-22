#pragma once
#include "wire.h"
namespace coop {
void writeTerrain(Write &, const play::TerrainPatches &);
bool readTerrain(Read &, play::TerrainPatches &);
} // namespace coop
