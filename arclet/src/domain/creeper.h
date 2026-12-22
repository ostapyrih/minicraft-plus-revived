#pragma once
#include "food.h"
#include "random_draw.h"
namespace play {
struct Game;
// 0 = unlit, 1 = lit and ready, 2..61 = 1..60 ticks left. Wire stores this directly.
int touchCreeper(uint8_t &clock, bool isPlayer, bool creative);
enum class FuseResult { Idle, Waiting, Defused, Burst };
FuseResult tickFuse(uint8_t &clock, bool nearby, bool creative);
int creeperDamage(int rank, int dxTiles, int dyTiles, Difficulty);
unsigned creeperLoot(bool lit, Difficulty, RandomDraw);
unsigned creeperRank(unsigned layer);
void tickCreepers(Game &);
} // namespace play
