#include "coop/wire.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace coop;
static_assert(treesapling == 48 && Iacorn == 3);
void tests() {
    for (auto invalid : {dirt, sand, asheddirt, water, tree}) {
        Game g{};
        g.start(256);
        g.s.items[Iacorn] = 1;
        assert(set(g.s, 0, 1, Surface, invalid));
        assert(!g.useItem(Iacorn) && g.s.items[Iacorn] == 1 && !g.s.turn);
    }
    Game g{};
    g.start(256);
    g.s.items[Iacorn] = 2;
    assert(g.useItem(Iacorn) && world::pass(treesapling, false));
    assert(g.s.items[Iacorn] == 1);
    auto oldWood = g.s.items[Iwood];
    assert(g.action());
    assert(g.tile(0, 1, Surface) == grass && !plotAt(g.s, 0, 1, Surface) && g.s.items[Iwood] == oldWood &&
           g.s.items[Iacorn] == 1);
    assert(g.useItem(Iacorn));
    auto &p = g.s.plots[0];
    p.data = 111;
    assert(!validPlots(g.s));
    p.data = 110;
    assert(!set(g.s, 0, 1, Surface, rock) && valid(g.s));
    auto m = g.s.mobs[0];
    g.s.mobs[0] = {0, 1, Surface, 0, 2};
    tickPlotAt(g,0,1,Surface);
    assert(p.data == 110 && g.tile(0, 1, Surface) == treesapling);
    g.s.mobs[0].depth = IronCave;
    tickPlotAt(g,0,1,Surface);
    assert(!p.anchor && g.tile(0, 1, Surface) == tree);
    g.s.mobs[0] = m;
    // All resident plot anchors are shared with food production: never silently evict a crop.
    g.start(256);
    for (unsigned i = 0; i < MAX_PLOTS; i++) {
        assert(set(g.s, 6 + i, 3, Surface, wheatcrop));
        g.s.plots[i] = {uint8_t(i + 1), 8};
    }
    g.s.items[Iacorn] = 1;
    assert(valid(g.s));
    assert(!g.useItem(Iacorn) && g.notice == Notice::WorldEditLimit);
    assert(g.s.turn == 0 && g.s.items[Iacorn] == 1 && g.tile(0, 1, Surface) == grass && valid(g.s));
    // Full edit table with free plot slots: no item charge or orphan plot.
    g.start(256);
    for (int i = 0; i < MAX_EDITS; i++)
        assert(set(g.s, 6 + i, 3, Surface, grass));
    g.s.items[Iacorn] = 1;
    assert(!g.useItem(Iacorn) && g.s.items[Iacorn] == 1 && g.s.turn == 0 && valid(g.s));
    // A guest, not the current actor, stands on this plot. Retries can neither spend twice nor age it.
    Session s;
    s.open(256);
    assert(s.join(0, 10) && s.join(1, 11) && s.join(2, 12) && s.join(3, 13));
    s.players[0].items[Iacorn] = 1;
    assert(s.cmd(0, 1, Place, Iacorn));
    auto turn = s.g.s.turn;
    auto age = s.g.s.plots[0].data;
    assert(!s.cmd(0, 1, Place, Iacorn) && s.g.s.turn == turn && s.g.s.plots[0].data == age);
    assert(s.cmd(1, 1, Down) && s.players[1].y == 1);
    s.g.s.plots[0].data = 110;
    assert(s.cmd(2, 1, Left) && s.g.tile(0, 1, Surface) == treesapling);
    assert(s.cmd(3, 1, Right) && s.g.tile(0, 1, Surface) == treesapling);
    assert(s.cmd(1, 2, Up));
    for (int i=0;i<60 && s.g.s.plots[0].anchor;++i) s.advance(1);
    assert(s.g.tile(0, 1, Surface) == tree && !s.g.s.plots[0].anchor);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, sizeof bytes);
    View v;
    assert(n && decode(bytes, n, v) && v.players[0].items[Iacorn] == 0);
}
int main() {
    tests();
    puts("PASS sapling-only grass, juvenile hurt/no loot, shared creature/player occupancy, retries, "
         "plot/edit capacity, age validation.");
}
