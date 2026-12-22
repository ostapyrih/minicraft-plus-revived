#pragma once
#include "villages.h"

namespace world::village {
// World-scoped, immutable generator version 3 + canonical surface plan. Each cell tracks the
// number of units already removed from a particular original stack; exhausted does NOT refill.
struct VillageLedger { uint8_t taken[Limit][8]{}; };
static_assert(sizeof(VillageLedger)==64);
bool validLedger(const Plan &,const VillageLedger &);
// On co-located chests, visit in original Java entity order; exhausted ones are excluded.
int firstLive(const Plan &,const VillageLedger &,int javaX,int javaY);
unsigned count(const Plan &,const VillageLedger &,unsigned chest,play::Item);
// Must run on the authority, against the linked actor and the same world revision.
// Both outputs change or neither; the caller persists its command receipt together with them.
bool take(const Plan &,VillageLedger &,unsigned chest,play::Item,uint16_t &actorQuantity);
} // namespace world::village
