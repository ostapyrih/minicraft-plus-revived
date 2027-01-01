#pragma once
#include "state.h"
namespace play {
struct Game;
// Sheep use their otherwise unused kindClock byte as a persistent fleece color.
Item fleece(const Mob &);
bool dyeInFront(Game &, Item);
struct ShearEffects {
    void *context;
    void (*wool)(void *);
    void (*wear)(void *);
};
bool shearWhiteSheep(bool &clipped, bool isShears, ShearEffects);
bool shearInFront(Game &);
void grazeSheep(Game &, Mob &);
void collectSheepLoot(State &, const Mob &);
} // namespace play
