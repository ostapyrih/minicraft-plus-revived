#pragma once
#include "wire.h"
namespace coop {
void writePlots(Write &, const State &);
bool readPlots(Read &, State &);
} // namespace coop
