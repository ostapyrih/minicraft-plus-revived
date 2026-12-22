#include "domain/armor.h"
#include "domain/game.h"
namespace play {
unsigned armorCapacity(unsigned rank) {
    constexpr uint8_t values[] = {0, 30, 40, 50, 70, 100};
    return rank < 6 ? values[rank] : 0;
}
bool validArmor(const Armor &a) {
    return a.rank <= 5 && a.points <= armorCapacity(a.rank) && (bool(a.rank) == bool(a.points)) &&
           a.buffer <= a.rank && a.invuln <= 30;
}
bool equipArmor(Armor &a, int &count, int &stamina, unsigned rank, bool creative, bool energy) {
    if (!count || !armorCapacity(rank) || a.rank || !rules::payStamina(stamina, 9, energy))
        return false;
    a.rank = rank;
    a.points = armorCapacity(rank);
    a.buffer = 0;
    if (!creative)
        --count;
    return true;
}
bool absorbDamage(Armor &a,uint8_t &hp,int damage, Armor *unbrokenAtDeath) {
    if (a.invuln || damage <= 0)
        return false;
    int healthDamage = damage;
    if (a.rank) {
        int buffered = a.buffer + damage;
        healthDamage = buffered / (a.rank + 1);
        a.buffer = buffered % (a.rank + 1);
        int left = int(a.points) - damage;
        if (left <= 0) {
            healthDamage -= left;
            a = {};
        } else
            a.points = left;
    }
    a.invuln = 30;
    if (healthDamage < hp) {
        hp -= healthDamage;
        return false;
    }
    if(unbrokenAtDeath){*unbrokenAtDeath=a;unbrokenAtDeath->invuln=0;}
    hp=10; a={};return true;
}
bool protectPlayer(Game &g, int damage) {
    auto &s=g.s;Armor intact{}; if(!absorbDamage(s.armor,s.hp,damage,&intact))return false;
    claimOnDefeat(g,g.activeActor,intact);
    bool hall = s.depth == KnightHall;
    s.hp = 10;
    respawnAtHome(g,g.activeActor);
    s.fishingLine = {};
    if(!s.recoverOnDeath)s.armor = {};
    g.notice = Notice::Respawned;
    if (hall && !g.otherHallPlayers)
        settleKnight(g);
    return true;
}
} // namespace play
