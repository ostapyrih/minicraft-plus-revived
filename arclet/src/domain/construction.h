#pragma once
#include "state.h"

namespace play {
struct Game;
bool constructionOccupied(Game &, int x, int y);
constexpr bool bedTile(Tile t) { return t==whitebedtile || (t>=blackbedtile && t<=yellowbedtile); }
constexpr bool woolTile(Tile t) { return t>=whitewooltile && t<=yellowwooltile; }
constexpr bool flowerTile(Tile t) { return t>=alliumtile && t<=whitetuliptile; }
Item placedItem(Tile);
Tile itemTile(Item);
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
bool dismantle(Game &,Item,int x,int y,Tile);
bool useConstruction(Game &, Item);
} // namespace play
