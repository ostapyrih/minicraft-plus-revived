#include "domain/interaction.h"

namespace rules {
void Impact::drop(DropId i, int low, int high) {
    drops[nd++] = {i, low, high};
}

Impact hardRockHurt(int data, int dmg, bool creative, bool surface) {
    Impact h{data + dmg};
    if (creative || h.data >= 200) {
        h.data = 0;
        h.replace = surface ? 1 : 2;
        h.drop(Stone, 1, 3);
        h.drop(Coal, 0, 1);
    }
    return h;
}

Impact treeHurt(int data, int dmg, bool creative, int appleRoll) {
    Impact h{data};
    if (appleRoll == 0)
        h.drop(Apple, 1, 1);
    if (creative || data + dmg >= 20) {
        h.drop(Wood, 1, 3);
        h.drop(Acorn, 0, 2);
        h.replace = 0;
        h.data = 0;
        h.woodcutter = true;
    } else
        h.data += dmg;
    return h;
}

Impact rockHurt(int data, int dmg, bool creative, bool pick, bool hard, int stoneRoll) {
    Impact h{data};
    if (creative || data + dmg >= 50) {
        int n = 1;
        if (pick || creative) {
            n += 1 + stoneRoll;
            h.drop(Coal, 0, hard ? 1 : 2);
        }
        h.drop(Stone, n, n);
        h.data = 0;
        h.replace = 1;
    } else
        h.data += dmg;
    return h;
}

bool recover(int &data) {
    if (data <= 0)
        return false;
    --data;
    return true;
}

void doHurt(Combat &s, int damage, int dx, int dy) {
    if (s.removed || s.hurtTime > 0)
        return;
    s.hp -= damage;
    s.kx = dx * 6;
    s.ky = dy * 6;
    s.hurtTime = 10;
}

void heal(Combat &s, int amount, int maxHp) {
    if (s.hurtTime > 0)
        return;
    s.hp += amount;
    if (s.hp > maxHp)
        s.hp = maxHp;
}

bool payStamina(int &stamina, int cost, bool energy) {
    if (energy)
        return true;
    if (stamina <= 0)
        return false;
    if (cost < 0)
        cost = 0;
    stamina -= stamina < cost ? stamina : cost;
    return true;
}

bool eat(int &count, int &hunger, int &stamina, int feed, bool creative, bool energy) {
    if (!count || hunger >= 10 || !payStamina(stamina, 2, energy))
        return false;
    hunger += feed;
    if (hunger > 10)
        hunger = 10;
    if (!creative)
        --count;
    return true;
}
} // namespace rules
