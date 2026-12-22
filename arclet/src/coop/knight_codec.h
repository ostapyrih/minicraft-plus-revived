#pragma once
#include "wire.h"
namespace coop {
void writeKnight(Write &, const Knight &);
bool readKnight(Read &, Knight &);
} // namespace coop
