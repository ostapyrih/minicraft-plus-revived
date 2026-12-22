#pragma once
#include "wire.h"
namespace coop {
void writeArchery(Write &, const Archery &);
bool readArchery(Read &, Archery &);
} // namespace coop
