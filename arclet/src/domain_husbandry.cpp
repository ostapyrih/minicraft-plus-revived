#include "domain/husbandry.h"
#include "domain/food.h"
#include "domain/game.h"
namespace play {
bool shearWhiteSheep(bool &clipped, bool shears, ShearEffects fx) {
    if (clipped || !shears)
        return false;
    clipped = true;
    fx.wool(fx.context);
    fx.wear(fx.context);
    return true;
}
bool shearInFront(Game &g) {
    auto &s = g.s;
    auto *m = g.mob(s.x + s.dx, s.y + s.dy);
    if (!m || (m->kind != Sheep && m->kind != ClippedSheep) || !s.items[Ishears])
        return false;
    if (!rewardRoom(s,1)) return false;
    bool clipped = m->kind == ClippedSheep;
    ShearEffects fx{&g,
                    [](void *ctx) {
                        auto &g = *static_cast<Game *>(ctx);
                        give(g.s, Iwhitewool, 1 + random(g.s, 3));
                    },
                    [](void *ctx) {
                        auto &g = *static_cast<Game *>(ctx);
                        int remain = rules::maxDur(rules::Shears, 0) - g.s.wear[Ishears];
                        if (rules::spend(remain, false))
                            g.finishWear(Ishears, remain);
                    }};
    if (!shearWhiteSheep(clipped, true, fx))
        return false;
    m->kind = ClippedSheep;
    g.notice = Notice::Sheared;
    g.dirty = true;
    return true;
}
void grazeSheep(Game &g, Mob &m) {
    if ((m.kind != Sheep && m.kind != ClippedSheep) || g.tile(m.x, m.y, m.depth) != grass)
        return;
    // A coordinate/turn roll keeps passive grazing independent of player loot rolls.
    if (world::mix(g.s.seed ^ g.s.turn, m.x, m.y, m.depth) % 1000)
        return;
    if (recordHarvestChange(g.s, m.x, m.y, m.depth, dirt))
        m.kind = Sheep;
}
void collectSheepLoot(State &s, const Mob &m) {
    // Normal difficulty: two independent 1..2 rolls, rather than one replicated bundle.
    if (m.kind == Sheep)
        give(s, Iwhitewool, 1 + random(s, 2));
    give(s, Irawbeef, 1 + random(s, 2));
}
} // namespace play
