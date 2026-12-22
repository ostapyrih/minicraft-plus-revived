#pragma once
#include "wire.h"
namespace coop {
void writeChests(Write &, const State &);
bool readChests(Read &, State &);
} // namespace coop
