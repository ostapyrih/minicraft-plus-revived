#include "domain/targets.h"
#include "domain/game.h"
namespace play {
int nearestJoined(Game &g, const Mob &m, int64_t &dist) {
    int best = -1;
    dist = INT64_MAX;
    for (unsigned i = 0; i < 4; i++) {
        auto a = g.body(i);
        if (!a.x || *a.depth != m.depth)
            continue;
        int64_t dx = int(*a.x) - m.x, dy = int(*a.y) - m.y, d = (dx * dx + dy * dy) * 256;
        if (d < dist) {
            dist = d;
            best = int(i);
        }
    }
    return best;
}
void contactDamage(Game &g, unsigned actor, int amount) {
    auto a = g.body(actor);
    if (!a.x)
        return;
    Armor intact{};
    if (actor == g.activeActor)
        protectPlayer(g, amount);
    else if (absorbDamage(*a.armor, *a.hp, amount,&intact)) {
        claimOnDefeat(g,actor,intact);
        respawnAtHome(g, actor);
        if (a.line)
            *a.line = {};
    }
}
} // namespace play
