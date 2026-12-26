#include "coop/wire.h"
#include "domain/creeper.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++)
        assert(s.join(i, 100 + i));
    auto &g = s.g;
    for (auto &m : g.s.mobs)
        m = {};
    for (int y = 16; y < 25; y++)
        for (int x = 16; x < 25; x++)
            assert(set(g.s, x, y, Surface, grass));
    auto &m = g.s.mobs[0];
    m = {20, 20, Surface, Creeper, 20};
    for (int i = 0; i < 4; i++) {
        s.players[i].x = 20;
        s.players[i].y = 19;
    }
    s.players[1].x = 18;
    s.players[1].y = 18;
    s.players[2].x = 26;
    s.players[2].y = 26;
    s.players[3].depth = IronCave;
    // Keep movement on a different layer, not with the targeted actor.
    assert(set(g.s, 20, 18, IronCave, hardrock));
    g.s.turn = 8;
    assert(set(g.s, 20, 21, Surface, chesttile));
    assert(set(g.s, 21, 20, Surface, stairsup));
    unsigned chest = findEdit(g.s, 20, 21, Surface);
    g.s.chests[0].anchor = chest + 1;
    g.s.chests[0].slots[0] = {Iwood, 6, 0};
    auto step = [&] { bool ok=s.cmd(3, s.players[3].ack + 1, Up); s.advance(4); return ok; };
    assert(step());
    assert(m.kindClock == 57 && s.players[0].hp == 9 && s.players[3].hp == 10);
    uint8_t raw[MAX_IMAGE];
    int n = encode(s, raw, MAX_IMAGE);
    View v;
    assert(n && decode(raw, n, v) && v.state.mobs[0].kindClock == 57);
    raw[0] = 22;
    assert(!decode(raw, n, v));
    raw[0] = BASE_IMAGE;
    assert(!s.cmd(3, s.players[3].ack, Up));
    assert(m.kindClock == 57);
    for (int i = 0; i < 14; i++)
        assert(step());
    assert(m.kindClock == 1);
    assert(step());
    assert(!m.hp && s.players[0].hp == 6 && s.players[1].hp == 10 && s.players[2].hp == 10 &&
           s.players[3].hp == 10);
    assert(g.tile(19, 21, Surface) == hole && g.tile(21, 20, Surface) == stairsup &&
           g.tile(20, 21, Surface) == chesttile && g.s.chests[0].slots[0].quantity == 6);
    assert(!s.cmd(3, s.players[3].ack, Up) && s.players[0].hp == 6);
    for (auto &p : s.players)
        assert(!p.items[Igunpowder]);
    // Leave the entire floor while countdown is active: defuse without editing terrain. No bystander
    // authorizes rewards.
    m = {20, 20, Surface, Creeper, 20};
    m.kindClock = 1;
    for (auto &p : s.players)
        p.depth = IronCave;
    unsigned cnt = g.s.count;
    assert(step());
    assert(m.hp == 20 && !m.kindClock && g.s.count == cnt);
    // Two in range on the same floor, one on the same coordinates on a different floor,
    // a fourth sending the command. An environmental mob death grants none of them gunpowder.
    m = {20, 20, Surface, Creeper, 20};
    m.kindClock = 1;
    g.s.mobs[1] = {21, 20, Surface, Creeper, 1};
    for (int i = 0; i < 4; i++) {
        s.players[i].hp = 10;
        s.players[i].armor = {};
    }
    s.players[0].x = 20;
    s.players[0].y = 19;
    s.players[0].depth = Surface;
    s.players[1].x = 21;
    s.players[1].y = 21;
    s.players[1].depth = Surface;
    s.players[2].x = 21;
    s.players[2].y = 21;
    s.players[2].depth = IronCave;
    assert(step());
    assert(s.players[0].hp == 7 && s.players[1].hp == 7 && s.players[2].hp == 10 && s.players[3].hp == 10);
    assert(!g.s.mobs[1].hp);
    for (auto &p : s.players)
        assert(!p.items[Igunpowder]);
    // The guest who actually kills the unlit mob gets the item; both duplicate and another seat get nothing.
    m = {21, 20, Surface, Creeper, 1};
    s.players[1].dx = 0;
    s.players[1].dy = -1;
    auto seq = s.players[1].ack + 1;
    assert(s.cmd(1, seq, Use));
    auto won = s.players[1].items[Igunpowder];
    assert(won >= 1 && won <= 3 && !m.hp && !s.cmd(1, seq, Use) && s.players[1].items[Igunpowder] == won);
    assert(!s.players[0].items[Igunpowder] && !s.players[2].items[Igunpowder] &&
           !s.players[3].items[Igunpowder]);
    Game solo;
    solo.start(729);
    auto &c = solo.s.mobs[0];
    for (int i = 0; i < 10; i++) {
        c = {0, 0, Surface, Creeper, 1};
        c.kindClock = i % 2;
        unsigned old = solo.s.items[Igunpowder];
        solo.damageMob(c, 20, 0, 0);
        auto add = solo.s.items[Igunpowder] - old;
        assert(c.hp == 0 && ((i % 2) ? add == 0 : (add >= 1 && add <= 3)));
        solo.damageMob(c, 20, 0, 0);
        assert(solo.s.items[Igunpowder] == old + add);
    }
    // Groups of edits can never half-apply when the durable store has no capacity.
    solo.start(1);
    c = {26, 26, Surface, Creeper, 20};
    c.kindClock = 1;
    solo.s.x = 27;
    solo.s.y = 25;
    assert(set(solo.s, 25, 25, Surface, dirt));
    while (solo.s.count < MAX_EDITS)
        assert(set(solo.s, 100 + solo.s.count, 199, Surface, grass));
    tickCreepers(solo);
    assert(!c.hp && solo.tile(25, 25, Surface) == dirt && solo.s.count == MAX_EDITS);
    puts("PASS nearest owner contact, 4 joined seats and layers, defuse, terrain/chest/stair protection, "
         "cold state, loot on unlit death only, full-store atomic refusal.");
}
