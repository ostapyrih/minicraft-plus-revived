#pragma once
#include "state.h"
namespace play {
struct Game;
bool validVillageState(const State &);
int villageChestAt(const State &, int x, int y, int d);
int facingVillage(Game &);
world::village::Loot villageOffers(const Game &, unsigned chest);
bool takeVillage(Game &, Item);
bool validChests(const State &);
Chest *facingChest(State &);
bool placeChest(Game &, int x, int y);
unsigned countInChest(const Chest &, Item);
bool transferItem(Game &, Item, bool withdraw);
} // namespace play
