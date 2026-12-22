#pragma once
#include <stdint.h>
namespace rules {
// Effects cross a boundary: the platform may show particles, while level logic mutates tile data,
// replacement tile, achievement and drop requests before an inventory tries to collect them.
enum DropId { Apple, Wood, Acorn, Stone, Coal };
struct Drop {
    DropId id;
    int min, max;
};
struct Impact {
    int data;
    int replace = -1;
    bool woodcutter = false;
    int nd = 0;
    Drop drops[3]{};
    void drop(DropId i, int low, int high);
};
// replace: 0 grass, 1 dirt, 2 ashed dirt; -1 leaves the tile unchanged.
Impact hardRockHurt(int data, int dmg, bool creative, bool surface);
Impact treeHurt(int data, int dmg, bool creative, int appleRoll);
Impact rockHurt(int data, int dmg, bool creative, bool pick, bool hard, int stoneRoll);
bool recover(int &data);
struct Combat {
    int hp, hurtTime, kx, ky;
    bool removed;
};
void doHurt(Combat &s, int damage, int dx, int dy);
void heal(Combat &s, int amount, int maxHp);
bool payStamina(int &stamina, int cost, bool energy);
bool eat(int &count, int &hunger, int &stamina, int feed, bool creative, bool energy);
} // namespace rules
