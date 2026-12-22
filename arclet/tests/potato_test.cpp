#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
using namespace coop;
int main() {
    Session s;
    s.open(256);
    for (int i = 0; i < 4; i++)
        assert(s.join(i, 10 + i));
    auto &g = s.g;
    assert(set(g.s, 0, 1, Surface, potatocrop));
    assert(set(g.s, 1, 1, Surface, water));
    unsigned edit = findEdit(g.s, 0, 1, Surface);
    g.s.plots[0] = {uint8_t(edit + 1), uint16_t(7 * 8 + 3)};
    assert(!set(g.s, 0, 1, Surface, dirt));
    assert(s.cmd(2, 1, Use));
    auto n = s.players[2].items[Ipotato];
    assert(n >= 2 && n <= 4);
    assert(!s.cmd(2, 1, Use) && s.cmd(1, 1, Use));
    assert(!s.players[1].items[Ipotato] && !s.players[2].items[Iwheatseeds]);
    assert(s.cmd(2, 2, Place, Ipotato) && s.players[2].items[Ipotato] == n - 1 &&
           g.tile(0, 1, Surface) == potatocrop);
    assert(!s.cmd(2, 2, Place, Ipotato) && s.cmd(2, 3, Place, Ipotato) &&
           s.players[2].items[Ipotato] == n - 1);
    // Harvest by another actor on the same square: exactly one tuber for a nonmature seedless field.
    assert(s.cmd(3, 1, Use) && s.players[3].items[Ipotato] == 1 && s.players[2].items[Ipotato] == n - 1);
    assert(!s.cmd(3, 1, Use) && s.cmd(0, 1, Use) && !s.players[0].items[Ipotato]);
    uint8_t bytes[MAX_IMAGE];
    s.players[2].items[Igreenclothes] = 1;
    s.players[2].items[Iredclothes] = 2;
    int len = encode(s, bytes, sizeof bytes);
    View v;
    assert(len && decode(bytes, len, v));
    assert(v.players[2].items[Igreenclothes] == 1 && v.players[2].items[Iredclothes] == 2 &&
           !v.players[1].items[Igreenclothes]);
    assert(g.tile(0, 1, Surface) == farmland && validPlots(g.s));
    assert(g.s.plots[0].data >= 3 && g.s.plots[0].data <= 7);
    assert(nutrition(Ipotato) == 0 && nutrition(Ibakedpotato) == 1);
    puts("PASS seedless crop: distinct winners for mature/immature harvest, retained moisture, no "
         "seed/wheat, duplicate-safe planting and ownership, counted saves.");
}
