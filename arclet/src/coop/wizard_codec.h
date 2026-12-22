#pragma once
#include "wire.h"
namespace coop {
void writeWizard(Write &, const play::Wizard &);
bool readWizard(Read &, play::Wizard &);
} // namespace coop
