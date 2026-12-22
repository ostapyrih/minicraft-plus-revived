#include "domain/skeleton.h"
#include "domain/game.h"
namespace play {
Creature hostileKind(unsigned roll) {
    constexpr Creature kinds[] = {Zombie, Slime, Skeleton};
    return kinds[roll % 3];
}
// Preserve Skeleton.tick's delay, including the immediately-ready state if a
// player stays outside the 100-pixel range. Saturation is intentionally compact.
bool skeletonClock(int &remaining, int delay, bool eligible, int64_t distance2) {
    if (!eligible)
        return false;
    --remaining;
    if (remaining < 1 && distance2 < 100 * 100) {
        remaining = delay;
        return true;
    }
    return false;
}
SkeletonDrops skeletonDrops(Difficulty diff, unsigned quantityRoll, unsigned rareRoll) {
    const unsigned i = unsigned(diff), common[] = {13, 18, 28}, count = 1 + quantityRoll;
    if (rareRoll <= common[i])
        return {count, count, 0};
    if (diff == Difficulty::Easy && rareRoll >= 19)
        return {0, 10, 0};
    return {0, 1, 1};
}
void collectSkeletonLoot(State &s) {
    auto q = random(s, 2);
    random(s, 1);
    auto r = random(s, 20); // three source draws in order.
    auto loot = skeletonDrops(Difficulty::Normal, q, r);
    give(s, Ibone, loot.bone);
    give(s, Iarrow, loot.arrows);
    give(s, Iantidious, loot.books);
}
TargetBody Game::body(unsigned index) {
    if (index >= 4)
        return {};
    if (index == activeActor)
        return {&s.x, &s.y, &s.depth, &s.hp, &s.armor, &s.fishingLine};
    return peers[index];
}
namespace {
int closest(Game &g, const Mob &m, int64_t &dist) {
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
void direction(int x, int y, int &dx, int &dy) {
    dx = dy = 0;
    if ((x < 0 ? -x : x) >= (y < 0 ? -y : y) && x)
        dx = (x > 0) - (x < 0);
    else
        dy = (y > 0) - (y < 0);
    if (!dx && !dy)
        dy = 1;
}
void stepEnemyArrow(Game &g, ArrowFlight &p) {
    if (!p.life)
        return;
    p.x += p.dx * 7;
    p.y += p.dy * 7;
    int x = arrowTile(p.x), y = arrowTile(p.y);
    if (x < -32000 || x > 32000 || y < -32000 || y > 32000) {
        p = {};
        return;
    }
    auto t = g.tile(x, y, p.depth);
    if (!world::pass(t, false) && t != water && t != lava && t != infinitefall) {
        p = {};
        return;
    }
    for (unsigned i = 0; i < 4; i++) {
        auto a = g.body(i);
        if (!a.x || *a.depth != p.depth || *a.x != x || *a.y != y)
            continue;
        const int damage = 1 + (random(g.s, 11) >= 9);
        if (i == g.activeActor)
            protectPlayer(g, damage);
        else if (absorbDamage(*a.armor, *a.hp, damage)) {
            *a.x = *a.y = 0;
            *a.depth = Surface;
            if(a.line)*a.line={};
        }
        p = {};
        return;
    }
    if (!--p.life)
        p = {};
}
} // namespace
void tickSkeletons(Game &g) {
    for (auto &p : g.s.enemyShots)
        stepEnemyArrow(g, p);
    for (auto &m : g.s.mobs) {
        if (!m.hp || m.kind != Skeleton)
            continue;
        int64_t d;
        int i = closest(g, m, d);
        if (i < 0)
            continue;
        // The native simulation uses four source time units per world action.
        for (int frame = 0; frame < 4; frame++) {
            int time = m.shotTimer;
            bool fire = skeletonClock(time, SkeletonDelay, true, d);
            m.shotTimer = uint8_t(time < 0 ? 0 : time);
            if (!fire)
                continue;
            auto a = g.body(unsigned(i));
            int dx, dy;
            direction(*a.x - m.x, *a.y - m.y, dx, dy);
            for (auto &p : g.s.enemyShots)
                if (!p.life) {
                    p = {m.x * 16 + 8, m.y * 16 + 8, int8_t(dx), int8_t(dy), m.depth, 1, ShotLife};
                    break;
                }
        }
    }
}
void moveSkeleton(Game &g, Mob &m) {
    int64_t d;
    int i = closest(g, m, d);
    if (i < 0 || d <= 9 * 256 || d > 400 * 256)
        return;
    auto a = g.body(unsigned(i));
    int dx, dy;
    direction(*a.x - m.x, *a.y - m.y, dx, dy);
    int x = m.x + dx, y = m.y + dy;
    if (g.traversable(x, y) && !g.mob(x, y)) {
        m.x = x;
        m.y = y;
    }
}
} // namespace play
