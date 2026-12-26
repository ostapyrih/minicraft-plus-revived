#include "domain/daylight.h"
#include "coop/wire.h"
#include "domain/skeleton.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(71);
    for (unsigned i = 0; i < 4; i++)
        assert(s.join(i, 100 + i));
    for (auto &m : s.g.s.mobs)
        m = {};
    for (int y = -2; y <= 3; y++)
        for (int x = 0; x <= 12; x++)
            set(s.g.s, x, y, Surface, grass);
    // Seat 1 acts 10 tiles away, while nearer seat 0 never moves. No client-directed damage.
    auto &g = s.g;
    auto &m = g.s.mobs[0];
    m = {0, 2, Surface, Skeleton, 12, 0, 0, 0, 1};
    for (int i = 1; i < 4; i++)
        s.players[i].x = 10;
    set(g.s, 10, -1, Surface, wallplank);
    set(g.s, 0, -1, Surface, wallplank);
    auto step = [&](int i) { assert(s.cmd(i, s.players[i].ack + 1, Up)); s.advance(4); };
    step(1);
    assert(g.s.enemyShots[0].life == ShotLife && g.s.enemyShots[0].dy == -1 && m.kindClock == 80);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, sizeof(bytes));
    View v;
    assert(n && decode(bytes, n, v));
    assert(v.state.enemyShots[0].y == 40 && v.state.mobs[0].kindClock == 80);
    s.leave(0);
    assert(s.join(3, 100) == false && s.join(0, 100));
    step(2);
    step(3);
    step(1);
    assert(g.s.enemyShots[0].life && s.players[0].hp == 10);
    step(1);
    assert(!g.s.enemyShots[0].life && s.players[0].hp >= 8 && s.players[0].hp <= 9);
    auto hp = s.players[0].hp;
    auto rng = g.s.rng;
    assert(!s.cmd(1, s.players[1].ack, Up) && s.players[0].hp == hp && g.s.rng == rng);
    for (int i = 1; i < 4; i++)
        assert(s.players[i].hp == 10);
    // A solid wall intercepts a fresh shot before the target, even on an otherwise empty tile.
    m.kindClock = 1;
    set(g.s, 0, 1, Surface, wallplank);
    for (int i = 0; i < 6; i++)
        step(1);
    assert(s.players[0].hp == hp && !g.s.enemyShots[0].life);
    // Empty slot, range limit, same-layer filter, and safe edge.
    for (auto &p : s.players)
        p.depth = IronCave;
    m.kindClock = 1;
    step(1);
    assert(m.kindClock == 1 && !g.s.enemyShots[0].life);
    g.s.enemyShots[0] = {32000 * 16 + 15, 0, 1, 0, IronCave, 1, 2};
    step(1);
    assert(!g.s.enemyShots[0].life);
    // The enemy's loot is given only once to the attacker.
    m.hp = 1;
    g.s.items[Ibone] = g.s.items[Iarrow] = g.s.items[Iantidious] = 0;
    g.damageMob(m, 2, 0, 1);
    assert(g.s.items[Iarrow] >= 1 && g.s.items[Iarrow] == g.s.items[Ibone] + g.s.items[Iantidious]);
    auto ct = g.s.items[Iarrow];
    g.damageMob(m, 2, 0, 1);
    assert(g.s.items[Iarrow] == ct);
    // Malformed wire values are rejected, not applied as off-layer/high-power hostile shots.
    m.kindClock = 84;
    n = encode(s, bytes, sizeof(bytes));
    assert(n && !decode(bytes, n, v));
    m.kindClock = 0;
    g.s.enemyShots[1] = {0, 0, 1, 0, Surface, 4, ShotLife};
    n = encode(s, bytes, sizeof(bytes));
    assert(n && !decode(bytes, n, v));
    int time = 1;
    assert(!skeletonClock(time, 83, true, 10000) && time == 0);
    assert(!skeletonClock(time, 83, false, 9999) && time == 0);
    assert(skeletonClock(time, 83, true, 9999) && time == 83);
    assert(hostileKind(0) == Slime && hostileKind(41) == Zombie && hostileKind(76)==Creeper && hostileKind(85) == Skeleton);
    puts("PASS nearest joined target, 4 actors, independent input source, wall/layer/bounds, in-flight wire "
         "and timer, duplicate, drops and rare-roll branch in Java pairs.");
}
