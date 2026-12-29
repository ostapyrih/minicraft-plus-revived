#pragma once
#include "villages.h"

namespace world::village {
// The deterministic map derivative does not contain any player inventory or mutable loot.
const Plan *planFor(uint64_t seed,unsigned generator=3);
bool inReach(int javaX,int javaY);
}
