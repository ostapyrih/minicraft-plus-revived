#pragma once
#include "world.h"
namespace world::initial {
// One active layer's recomputable storage per simulation process or WASM instance.
// The native host and UI use the same event-loop thread. Never place this in State/Session.
// Finished terrain in native player coordinates; the raw provider below is in Java coordinates.
bool handheldTile(uint64_t seed,int depth,int x,int y,Tile &out);
bool handheldRegion(uint64_t seed,int depth,int javaX,int javaY,Tile &out);
}
