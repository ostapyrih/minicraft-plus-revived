#pragma once
#include "wire.h"
namespace coop {
void writeRecovery(Write &, const State &);
bool readRecovery(Read &, State &);
} // namespace coop
