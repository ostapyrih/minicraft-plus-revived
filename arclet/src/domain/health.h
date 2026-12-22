#pragma once
#include <stdint.h>
namespace play {
// One earned heart adds five to the per-player ceiling. The Java game uses a single static player.
constexpr unsigned healthCeiling(unsigned hearts) {
    return 10 + 5 * hearts;
}
constexpr bool validVitality(unsigned hearts, unsigned hp) {
    return hearts <= 4 && hp > 0 && hp <= healthCeiling(hearts);
}
enum class HeartUse { Used, AtLimit, Empty };
HeartUse useHeart(uint8_t &hearts, uint8_t &hp, uint16_t &count, bool creative);
} // namespace play
