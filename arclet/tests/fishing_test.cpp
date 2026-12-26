#include "coop/wire.h"
#include "domain/chests.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    s.join(0, 100);
    s.join(1, 101);
    auto &g = s.g;
    s.players[0].items[Iwoodfishingrod] = 1;
    assert(s.cmd(0, 1, Place, Iwoodfishingrod) && !s.players[0].fishingLine.active &&
           !s.players[0].wear[Iwoodfishingrod]);
    set(g.s, 0, 1, Surface, water);
    assert(s.cmd(0, 2, Place, Iwoodfishingrod) && s.players[0].fishingLine.active);
    auto r = s.players[0].fishingLine.ticks;
    assert(s.cmd(1, 1, Left) && s.players[0].fishingLine.ticks == r);
    assert(!s.cmd(0, 2, Place, Iwoodfishingrod) && s.players[0].wear[Iwoodfishingrod] == 1);
    uint8_t raw[MAX_IMAGE];
    int n = encode(s, raw, MAX_IMAGE);
    View v;
    assert(n && decode(raw, n, v));
    assert(v.players[0].fishingLine.ticks == r && !v.players[1].fishingLine.active);
    assert(s.cmd(0, 3, Left) && !s.players[0].fishingLine.active);
    s.players[0].x = 0;
    s.players[0].y = 0;
    s.players[0].dx = 0;
    s.players[0].dy = 1;
    s.players[0].wear[Iwoodfishingrod] = 120;
    assert(s.cmd(0, 4, Place, Iwoodfishingrod) && !s.players[0].items[Iwoodfishingrod] &&
           !s.players[0].wear[Iwoodfishingrod] && !s.players[0].fishingLine.active);
    {
        Game pg;
        pg.start(256);
        pg.s.items[Iwoodfishingrod] = 1;
        set(pg.s, 0, 1, Surface, water);
        assert(pg.useItem(Iwoodfishingrod) && pg.s.fishingLine.active);
        assert(protectPlayer(pg, 20) && !pg.s.fishingLine.active);
        assert(pg.useItem(Iwoodfishingrod));
        set(pg.s, 0, 1, Surface, dirt);
        pg.action();
        for(int i=0;i<4;i++)pg.tick();
        assert(!pg.s.fishingLine.active && !pg.s.items[Irawfish]);
    }
    puts("PASS independent fishing line, shore-only cast, no extra wear on replay, move cancellation, worn "
         "rod break, durable in-flight timer.");
}
