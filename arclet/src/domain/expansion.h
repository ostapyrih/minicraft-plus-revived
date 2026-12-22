#pragma once
#include "../generated/world_types.h"
namespace world::expansion {
// Immutable expansion cell after LevelGen's biome assignment and raw terrain phase.
// level is Java elevation (+1..-4), NOT the Arclet wire depth ID.
struct Cell { Tile tile; uint8_t data; Biome biome; bool ornatePool; };
bool sample(uint64_t levelSeed,int level,int x,int y,Cell &out);
// Explicit test seam for Java BiomeCollection and biome generate's wall-clock RNG.
bool sampleAtClock(uint64_t levelSeed,int level,int x,int y,uint64_t clock,Cell &out);
uint64_t featureClock(uint64_t levelSeed,int level,int x,int y);
}
