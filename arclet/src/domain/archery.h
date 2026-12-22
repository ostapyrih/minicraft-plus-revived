#pragma once
#include <stdint.h>
namespace play {
struct Game;
// World coordinates in 1/16-tile pixels. One outstanding shot belongs to each actor,
// so a different local/online player cannot advance that shot and receive its loot.
struct ArrowFlight {
    int32_t x = 0, y = 0;
    int8_t dx = 0, dy = 0;
    uint8_t depth = 0, level = 0, life = 0;
};
struct Archery {
    uint8_t equipped = 0;
    ArrowFlight shot{};
}; // 0=stowed; 1..5 = bow tier+1
constexpr int ShotLife = 24;
bool validArchery(const Archery &);
int mobEntityDamage(int amount);
int knightEntityDamage(bool arrow, bool broken, int amount, bool &removed);
int arrowTile(int pixel);
bool chooseBow(Game &, unsigned level);
bool useBow(Game &);
void tickArrow(Game &);
} // namespace play
