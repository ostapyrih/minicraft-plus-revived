#pragma once
#include "villages.h"

namespace world::village {
// The deterministic map derivative does not contain any player inventory or mutable loot.
const Plan *planFor(uint64_t seed);
bool inReach(int javaX,int javaY);
}
