#pragma once
#include "state.h"
namespace play {
struct Game;
// White sheep only. Clipping is encoded alongside the mob kind in the existing save entry.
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
