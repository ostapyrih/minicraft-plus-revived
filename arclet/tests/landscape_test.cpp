#include "coop/wire.h"
#include "domain/landscape.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    assert(s.join(0, 100) && s.join(1, 101));
    auto &g = s.g;
    auto &a = s.players[0];
    auto &b = s.players[1];
    for (auto &m : g.s.mobs)
        m = {};
    set(g.s, 0, 1, Surface, sand);
    set(g.s, 0, -1, Surface, lava);
    set(g.s, 1, 0, Surface, water);
    a.items[Iwoodshovel] = 1;
    a.items[Iemptybucket] = 2;
    b.items[Iemptybucket] = 1;
    assert(s.cmd(0, 1, Place, Iwoodshovel) && a.items[Isand] == 1 && a.wear[Iwoodshovel] == 1 &&
           g.tile(0, 1, Surface) == hole);
    assert(!s.cmd(0, 1, Place, Iwoodshovel) && a.items[Isand] == 1 && a.wear[Iwoodshovel] == 1);
    a.dx = b.dx = 1;
    a.dy = b.dy = 0;
    assert(s.cmd(0, 2, Place, Iemptybucket) && a.items[Iemptybucket] == 1 && a.items[Iwaterbucket] == 1);
    assert(s.cmd(1, 1, Place, Iemptybucket) && b.items[Iemptybucket] == 1 && !b.items[Iwaterbucket]);
    a.dx = 0;
    a.dy = -1;
    assert(s.cmd(0, 3, Place, Iwaterbucket) && a.items[Iemptybucket] == 2 && !a.items[Iwaterbucket] &&
           g.tile(0, -1, Surface) == obsidian);
    uint8_t bytes[MAX_IMAGE];
    int n = encode(s, bytes, sizeof bytes);
    View v;
    assert(n && decode(bytes, n, v));
    assert(v.players[0].wear[Iwoodshovel] == 1 && v.players[0].items[Isand] == 1);
    assert(!useBucket(dirt, Iemptybucket).success && !useBucket(water, Ilavabucket).success);
    Game ng;
    ng.start(256);
    for (auto &m : ng.s.mobs)
        m = {};
    set(ng.s, 0, 1, Surface, hole);
    set(ng.s, 1, 1, Surface, water);
    for (int i = 0; i < 200 && ng.tile(0, 1, Surface) == hole; i++) {
        ++ng.s.turn;
        tickExcavation(ng);
    }
    assert(ng.tile(0, 1, Surface) == water);
    ng.s.items[Isand] = 1;
    assert(ng.useItem(Isand) && ng.tile(0, 1, Surface) == sand);
    while (ng.s.count < MAX_EDITS) {
        int i = ng.s.count;
        assert(set(ng.s, 50 + i, 50, Surface, rock));
    }
    ng.s.x = 100;
    ng.s.y = 100;
    ng.s.dx = 1;
    ng.s.dy = 0;
    for (; ng.s.x < 1000 && ng.tile(ng.s.x + 1, ng.s.y, Surface) != grass; ++ng.s.x) {
    }
    ng.s.items[Iwoodshovel] = 1;
    int st = ng.s.stamina;
    assert(ng.s.x < 1000 && !ng.useItem(Iwoodshovel) && ng.s.stamina == st && ng.s.wear[Iwoodshovel] == 0);
    puts("PASS shovel yield, bucket conservation under 2-player race/retry, backfilling a flooded cell, "
         "shore irrigation, cold decode and full-map refusal.");
}
