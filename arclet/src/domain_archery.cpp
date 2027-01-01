#include "domain/archery.h"
#include "domain/game.h"
namespace play {
namespace {
constexpr Item bows[] = {Iwoodbow, Irockbow, Iironbow, Igoldbow, Igembow};
bool inside(int p) {
    return p >= -32000 * 16 && p <= 32000 * 16 + 15;
}
} // namespace
int mobEntityDamage(int amount) {
    return amount;
}
int knightEntityDamage(bool arrow, bool broken, int amount, bool &removed) {
    if (arrow && !broken) {
        removed = true;
        return 0;
    }
    return mobEntityDamage(amount);
}
// Mathematical floor independently of implementation-defined signed shifts.
int arrowTile(int p) {
    return p / 16 - (p < 0 && p % 16 != 0);
}
bool validArchery(const Archery &a) {
    const auto &p = a.shot;
    return a.equipped <= 5 &&
           (!p.life || (p.life <= ShotLife && inside(p.x) && inside(p.y) && validLayer(p.depth) &&
                        p.level <= 4 && p.dx * p.dx + p.dy * p.dy == 1));
}
bool chooseBow(Game &g, unsigned level) {
    if (level > 4 || !g.s.items[bows[level]])
        return false;
    auto &a = g.s.archery;
    a.equipped = a.equipped == level + 1 ? 0 : level + 1;
    g.notice = a.equipped ? Notice::BowReady : Notice::BowStowed;
    g.dirty = true;
    return true;
}
bool useBow(Game &g) {
    auto &s = g.s;
    auto &a = s.archery;
    if (!a.equipped || a.equipped > 5)
        return false;
    if (a.shot.life) {
        g.dirty = true;
        return true;
    } // A also advances a previously fired shot.
    auto level = unsigned(a.equipped - 1);
    auto item = bows[level];
    if (!s.items[item]) {
        a.equipped = 0;
        g.dirty = true;
        g.notice = Notice::BowStowed;
        return false;
    }
    if (!s.items[Iarrow]) {
        g.notice = Notice::NoArrows;
        return false;
    }
    if (s.stamina < 2 && !s.effects.ticks[Effects::Energy]) {
        g.notice = Notice::RecoveringStamina;
        g.dirty = true;
        return false;
    }
    // Source input consumes one stamina; Player.attack checks one still available.
    if (!s.effects.ticks[Effects::Energy]) --s.stamina;
    --s.items[Iarrow];
    g.finishWear(item, rules::maxDur(rules::Bow, level) - s.wear[item] - 1);
    a.shot = {s.x * 16 + 8, s.y * 16 + 8, s.dx, s.dy, s.depth, uint8_t(level), ShotLife};
    if (!s.items[item])
        a.equipped = 0;
    g.award(Award::bow);
    g.notice = Notice::ArrowFired;
    g.dirty = true;
    return true;
}
void tickArrow(Game &g) {
    auto &s = g.s;
    auto &p = s.archery.shot;
    if (!p.life)
        return;
    if (p.depth != s.depth) {
        p = {};
        return;
    }
    const int dx = p.dx, dy = p.dy, speed = p.level > 3 ? 8 : 7;
    p.x += dx * speed;
    p.y += dy * speed;
    if (!inside(p.x) || !inside(p.y)) {
        p = {};
        return;
    }
    int x = arrowTile(p.x), y = arrowTile(p.y);
    // Compare occupants at world-cell granularity. Fluid is transparent to arrows;
    // a solid tile stops them even when the tile contains no entity.
    auto tile = g.tile(x, y, s.depth);
    if (!world::pass(tile, false) && tile != world::water && tile != world::lava &&
        tile != world::infinitefall) {
        p = {};
        g.notice = Notice::BowBlocked;
        return;
    }
    auto *m = g.mob(x, y);
    bool wizard = wizardAt(g, x, y), knight = knightAt(g, x, y);
    if (m || wizard || knight) {
        const int impact = p.level + 3 + (random(s, 11) >= 9);
        p = {};
        if (m)
            g.damageMob(*m, impact, dx, dy);
        else if (wizard)
            damageWizard(g, impact, dx, dy);
        else
            damageKnight(g, impact, dx, dy, true);
        return;
    }
    if (!--p.life)
        p = {};
}
} // namespace play
