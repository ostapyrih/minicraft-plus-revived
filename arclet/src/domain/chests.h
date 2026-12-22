#pragma once
#include "state.h"
namespace play {
struct Game;
bool validChests(const State &);
Chest *facingChest(State &);
bool placeChest(Game &, int x, int y);
unsigned countInChest(const Chest &, Item);
bool transferItem(Game &, Item, bool withdraw);
} // namespace play
