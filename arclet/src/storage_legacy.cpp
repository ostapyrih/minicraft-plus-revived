#include "storage/legacy.h"

namespace play {
bool migrate(const V1State &o, State &n) {
    if (o.version != 1 || o.count > MAX_EDITS)
        return false;
    n = {};
    n.version = 3;
    n.seed = o.seed;
    n.turn = o.turn;
    n.rng = o.rng;
    n.x = o.x;
    n.y = o.y;
    n.dx = o.dx;
    n.dy = o.dy;
    n.depth = o.depth;
    n.hp = o.hp;
    for (int i = 0; i < 22; i++)
        n.items[i] = o.items[i];
    n.count = o.count;
    for (int i = 0; i < o.count; i++)
        n.edits[i] = o.edits[i];
    for (int i = 0; i < MAX_MOBS; i++) {
        auto &m = o.mobs[i];
        n.mobs[i] = {m.x, m.y, m.depth, m.kind, m.hp, 0, 0, 0};
    }
    n.hitX = o.hitX;
    n.hitY = o.hitY;
    n.hitD = o.hitD;
    n.damage = o.damage;
    n.steps = o.steps;
    n.hunger = n.stamina = 10;
    return valid(n);
}

bool migrate(const V2State &o, State &n) {
    if (o.version != 2 || o.count > MAX_EDITS)
        return false;
    n = {};
    n.version = 3;
    n.seed = o.seed;
    n.turn = o.turn;
    n.rng = o.rng;
    n.x = o.x;
    n.y = o.y;
    n.dx = o.dx;
    n.dy = o.dy;
    n.depth = o.depth;
    n.hp = o.hp;
    for (int i = 0; i < 22; i++)
        n.items[i] = o.items[i];
    n.count = o.count;
    for (int i = 0; i < o.count; i++)
        n.edits[i] = o.edits[i];
    for (int i = 0; i < MAX_MOBS; i++)
        {const auto&m=o.mobs[i];n.mobs[i]={m.x,m.y,m.depth,m.kind,m.hp,m.hurtTime,m.kx,m.ky};}
    n.hitX = o.hitX;
    n.hitY = o.hitY;
    n.hitD = o.hitD;
    n.damage = o.damage;
    n.steps = o.steps;
    n.hunger = o.hunger;
    n.stamina = o.stamina;
    return valid(n);
}
} // namespace play
