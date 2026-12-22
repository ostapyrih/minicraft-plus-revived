#pragma once
#include "../generated/fishing_tables.h"
namespace play::fishing {
constexpr unsigned RetryTicks = 120;
struct Line {
    uint8_t active = 0, level = 0, ticks = RetryTicks;
};
struct Result {
    Catch loot = Catch::none;
    bool gotAway = false;
    bool stopped = false;
};
struct Random {
    void *ctx;
    unsigned (*next)(void *, unsigned);
};
int threshold(unsigned category, unsigned tier);
bool cast(Line &, unsigned &casts, unsigned tier, bool water, bool swimming);
bool broken(unsigned casts, unsigned tier, unsigned roll100);
Result bite(unsigned tier, Random);
Result reel(Line &, Random);
bool validLine(const Line &);
} // namespace play::fishing
