#pragma once
#include "wire.h"
namespace coop {
void writeVillage(Write &,const world::village::VillageLedger &);
bool readVillage(Read &,world::village::VillageLedger &);
}
