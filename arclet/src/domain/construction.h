#pragma once
#include "state.h"

namespace play {
struct Game;
bool constructionOccupied(Game &, int x, int y);
bool buildingItem(Item);
Tile constructionTarget(Item, Tile under);
// DoorTile.hurt returns false even when a player's bump toggles the door data.
bool hurtDoor(bool player, int &data);
struct WallStrike {
    int data;
    bool broken;
    int minDrop, maxDrop;
};
WallStrike strikeWoodWall(int data, int hit, bool creative);
bool useConstruction(Game &, Item);
} // namespace play
