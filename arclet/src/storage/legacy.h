#pragma once
#include "../domain/game.h"
namespace play {
struct OldMob {
    int16_t x, y;
    uint8_t depth, kind, hp;
};
struct V1State {
    uint32_t version, seed, turn, rng;
    int16_t x, y;
    int8_t dx, dy;
    uint8_t depth, hp;
    uint16_t items[22], count;
    Edit edits[MAX_EDITS];
    OldMob mobs[MAX_MOBS];
    int16_t hitX, hitY;
    uint8_t hitD, damage, steps;
};
static_assert(sizeof(V1State) == 1272, "legacy save layout changed");
bool migrate(const V1State &o, State &n);
struct V2Mob { int16_t x,y; uint8_t depth,kind,hp,hurtTime; int8_t kx,ky; };
struct V2State {
    uint32_t version, seed, turn, rng;
    int16_t x, y;
    int8_t dx, dy;
    uint8_t depth, hp;
    uint16_t items[22], count;
    Edit edits[MAX_EDITS];
    V2Mob mobs[MAX_MOBS];
    int16_t hitX, hitY;
    uint8_t hitD, damage, steps, hunger, stamina;
};
static_assert(sizeof(V2State) == 1284);
bool migrate(const V2State &o, State &n);

} // namespace play
