#pragma once
#include <stdint.h>
namespace play {
struct Game;
struct Armor {
    uint8_t rank = 0, points = 0, buffer = 0, invuln = 0;
};
unsigned armorCapacity(unsigned rank);
bool validArmor(const Armor &);
bool equipArmor(Armor &, int &count, int &stamina, unsigned rank, bool creative, bool energy);
bool absorbDamage(Armor &, uint8_t &hp, int damage, Armor *unbrokenAtDeath=nullptr);
bool protectPlayer(Game &, int damage);
} // namespace play
