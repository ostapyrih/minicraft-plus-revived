#include "domain/health.h"
namespace play {
HeartUse useHeart(uint8_t &hearts, uint8_t &hp, uint16_t &count, bool creative) {
    if (!count)
        return HeartUse::Empty;
    if (healthCeiling(hearts) >= 30)
        return HeartUse::AtLimit;
    ++hearts;
    hp += 5;
    if (!creative)
        --count;
    return HeartUse::Used;
}
} // namespace play
