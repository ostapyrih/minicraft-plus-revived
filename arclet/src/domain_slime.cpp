#include "domain/slime.h"
#include "domain/game.h"
#include "domain/targets.h"
namespace play {
void advanceHop(Hop &h) {
    if (h.jump <= -10 && (h.x || h.y))
        h.jump = 10;
    if (--h.jump == 0)
        h.x = h.y = 0;
}
void randomWalk(Hop &h, bool byChance, int chance, int duration, RandomDraw r) {
    if (!byChance && r.next(r.ctx, chance) != 0)
        return;
    h.wander = duration;
    h.x = int(r.next(r.ctx, 3)) - 1;
    h.y = int(r.next(r.ctx, 3)) - 1;
}
void randomizeSlime(Hop &h, bool byChance, RandomDraw r) {
    if (h.jump <= 0)
        randomWalk(h, byChance, 40, 60, r);
}
unsigned slimeDrops(Difficulty difficulty, bool score, RandomDraw r) {
    return 1 + r.next(r.ctx, score ? 2 : 4 - unsigned(difficulty));
}
bool validMobClock(const Mob &m) {
    if(m.passive())
        return (m.slimeWander>>4)<=8 && (m.kind==Sheep || m.kind==ClippedSheep ? m.kindClock<16 : !m.kindClock);
    if (m.kind == Slime)
        return m.kindClock <= 19 && m.slimeHeading <= 8 && m.slimeWander <= 60;
    return !m.slimeHeading && !m.slimeWander && (m.kind == Skeleton ? m.kindClock <= 83 : m.kind==Creeper ? m.kindClock<=61 : !m.kindClock);
}
bool isLeaping(const Mob &m) {
    return m.kind == Slime && m.kindClock > 0 && m.kindClock <= 9;
}
namespace {
// Zero encodes standing still for migrated saves. The other eight codes represent the eight directions.
constexpr int8_t xdir[] = {0, -1, 0, 1, -1, 1, -1, 0, 1}, ydir[] = {0, -1, -1, -1, 0, 0, 1, 1, 1};
void step(Game &g, Mob &m, int dx, int dy) {
    int nx = m.x + dx, ny = m.y + dy;
    if ((!dx && !dy) || nx < -32000 || nx > 32000 || ny < -32000 || ny > 32000)
        return;
    if (!world::pass(g.tile(nx, ny, m.depth), false))
        return;
    for (auto &other : g.s.mobs)
        if (other.hp && &other != &m && other.depth == m.depth && other.x == nx && other.y == ny)
            return;
    for (unsigned i = 0; i < 4; i++) {
        auto a = g.body(i);
        if (a.x && *a.depth == m.depth && *a.x == nx && *a.y == ny) {
            contactDamage(g, i, 1);
            return;
        }
    }
    m.x = nx;
    m.y = ny;
}
unsigned localRoll(void *ctx, unsigned n) {
    auto &v = *static_cast<uint32_t *>(ctx);
    v = v * 1664525u + 1013904223u;
    return (v >> 8) % n;
}
} // namespace
void tickSlimes(Game &g) {
    for (unsigned i = 0; i < MAX_MOBS; ++i) {
        auto &m = g.s.mobs[i];
        if (!m.hp || m.kind != Slime)
            continue;
        int64_t dist;
        int target = nearestJoined(g, m, dist);
        // No player on the floor or in the local active area: keep the current animation/AI state asleep.
        if (target < 0 || dist > 8 * 8 * 256)
            continue;
        auto a = g.body(target);
        // Pre-existing rooms or a freshly joined actor can overlap a creature at their spawn point.
        if (!dist) {
            contactDamage(g, unsigned(target), 1);
            if (*a.depth != m.depth)
                continue;
        }
        auto h = Hop{m.kindClock < 10 ? int(m.kindClock) : 9 - int(m.kindClock), xdir[m.slimeHeading],
                     ydir[m.slimeHeading], m.slimeWander};
        uint32_t ai = g.s.seed ^ ((g.s.turn / 4) * 0x9e3779b9u) ^ ((i + 1) * 0x85ebca6bu);
        RandomDraw r{&ai, localRoll};
        for (int frame = 0; frame < 4; ++frame) {
            if (*a.depth != m.depth)
                break;
            if (localRoll(&ai, 40) == 0)
                randomizeSlime(h, true, r);
            if (h.wander)
                --h.wander;
            if (!h.wander) {
                int dx = int(*a.x) - m.x, dy = int(*a.y) - m.y;
                if ((int64_t(dx) * dx + int64_t(dy) * dy) * 256 < 50 * 50) {
                    h.x = (dx > 0) - (dx < 0);
                    h.y = (dy > 0) - (dy < 0);
                } else
                    randomizeSlime(h, false, r);
            }
            advanceHop(h);
            // Tile-based execution: take one cardinal tile on launch, then a second at mid-flight.
            if (h.jump == 9 || h.jump == 4) {
                bool useX = h.x && (!h.y || h.jump == 9);
                step(g, m, useX ? h.x : 0, useX ? 0 : h.y);
            }
        }
        m.kindClock = uint8_t(h.jump < -10 ? 19 : h.jump < 0 ? 9 - h.jump : h.jump);
        for (unsigned j = 0; j < 9; ++j)
            if (xdir[j] == h.x && ydir[j] == h.y) {
                m.slimeHeading = uint8_t(j);
                break;
            }
        m.slimeWander = h.wander;
    }
}
} // namespace play
