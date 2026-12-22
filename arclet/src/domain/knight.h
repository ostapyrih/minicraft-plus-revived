#pragma once
#include "wizard.h"
namespace play {
struct State;
enum class KnightPhase : uint8_t { Statue, Active, Beaten };
enum class Stance : uint8_t { Attack, Dash, Walk };
constexpr unsigned KnightHealth = 5000, FlameLimit = 4;
struct Knight {
    KnightPhase phase{};
    uint8_t touches = 0;
    int8_t x = 0, y = 0;
    uint16_t hp = KnightHealth;
    Stance stance = Stance::Attack;
    uint16_t change = 0, dashCool = 1000;
    uint8_t dash = 0, delay = 0, burst = 0, hurt = 0;
    Spark fire[FlameLimit]{};
};
bool validKnight(const Knight &);
bool knightPassage(Game &);
bool knightAt(const Game &, int, int);
bool useKnight(Game &);
void damageKnight(Game &, int amount, int dx, int dy, bool arrow);
bool summonKnightStatue(Game &);
enum class StatueNotice : uint8_t { None, Tapped, Touched, BossLimit };
struct StatueEffect {
    bool handled, remove;
    unsigned spawnHealth;
    StatueNotice notice;
};
StatueEffect touchStatue(unsigned &touches, bool active, unsigned health);
void tickKnight(Game &);
void settleKnight(Game &);
} // namespace play
