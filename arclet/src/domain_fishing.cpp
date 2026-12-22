#include "domain/fishing.h"
namespace play::fishing {
int threshold(unsigned category, unsigned tier) {
    return thresholds[tier][category];
}
bool cast(Line &line, unsigned &casts, unsigned tier, bool water, bool swimming) {
    if (tier > 3 || !water || swimming)
        return false;
    ++casts;
    line.active = 1;
    line.level = uint8_t(tier);
    return true;
}
bool broken(unsigned casts, unsigned tier, unsigned roll100) {
    return int(roll100) > 120 - int(casts) + int(tier) * 6;
}
Result bite(unsigned tier, Random rng) {
    Result out;
    int roll = int(rng.next(rng.ctx, 100));
    unsigned cat;
    if (roll > threshold(0, tier))
        cat = 0;
    else if (roll > threshold(1, tier))
        cat = 1;
    else if (roll > threshold(2, tier))
        cat = 2;
    else if (roll >= threshold(3, tier))
        cat = 3;
    else {
        out.stopped = true;
        return out;
    }
    for (unsigned i = rowEnds[cat]; i < rowEnds[cat + 1]; i++) {
        auto r = rows[i];
        if (1 + rng.next(rng.ctx, 100) > r.percent)
            continue;
        auto found = choices[r.first + (r.count > 1 ? rng.next(rng.ctx, r.count) : 0)];
        if (found == Catch::message0) {
            out.gotAway = true;
            continue;
        }
        out.loot = found;
        out.stopped = true;
        return out;
    }
    return out;
}
Result reel(Line &line, Random rng) {
    auto result = bite(line.level, rng);
    if (result.stopped)
        line.active = 0;
    line.ticks = RetryTicks;
    return result;
}
bool validLine(const Line &line) {
    return line.active <= 1 && line.level < 4 && line.ticks > 0 && line.ticks <= RetryTicks;
}
} // namespace play::fishing
