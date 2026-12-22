// GPL-3.0. See differential inputs in tests/ore_tools.py.
#pragma once
namespace rules {
enum Tool { Shovel, Hoe, Sword, Pickaxe, Axe, Bow, Claymore, Shears, NoTool };
int maxDur(Tool t, int level);
bool depleted(int dur, int base);
bool spend(int &dur, bool creative);
int damage(int level, int roll5);
unsigned bonusBound(Tool t, int level);
int attackBonus(Tool t, int level, int &dur, bool creative, bool mob, int roll);
int playerDamage(int baseRoll, int bonus);
struct OreImpact {
    int data, replace, drop;
    bool gemAchievement;
};
OreImpact oreHurt(int prior, int dmg, bool creative, bool cloud, bool gem, int hardnessRoll, int dropRoll);
} // namespace rules
