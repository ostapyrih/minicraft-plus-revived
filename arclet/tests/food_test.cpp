#include <initializer_list>
#include "coop/wire.h"
#include "domain/food.h"
#include <cassert>
#include <cstdio>
using namespace play;
static unsigned indexOf(Item item) {
    for (int i = 0; i < NR; i++)
        if (recipes[i].out == item)
            return i;
    return NR;
}
int main() {
    Game g;
    g.start();
    g.s.items[Istone] = 15;
    assert(!g.make(indexOf(Ioven)));
    set(g.s, 1, 0, 0, workbench);
    assert(g.make(indexOf(Ioven)));
    assert(!g.s.items[Istone]);
    assert(g.useItem(Ioven));
    assert(g.station(4) && g.tile(0, 1, 0) == ovenstation);
    for (auto k : {Pig, Cow}) {
        g.s.mobs[1] = {1, 1, 0, uint8_t(k), 1};
        g.s.hunger = 3;
        auto raw = k == Pig ? Irawpork : Irawbeef;
        auto cooked = k == Pig ? Icookedpork : Isteak;
        assert(!g.s.items[raw]);
        assert(g.strike(g.s.mobs[1]));
        int count = g.s.items[raw];
        assert(count >= 1 && count <= 2);
        assert(k != Cow || g.s.items[Ileather] == count);
        assert(!g.strike(g.s.mobs[1]) && g.s.items[raw] == count);
        assert(!g.make(indexOf(cooked)));
        g.s.items[Icoal] = 1;
        assert(g.make(indexOf(cooked)) && !g.s.items[Icoal]);
        assert(g.useItem(cooked) && g.s.hunger == 6);
        while (g.s.items[raw]) {
            g.s.hunger = 4;
            g.s.stamina = 10;
            assert(g.useItem(raw) && g.s.hunger == 5);
        }
    }
    assert(nutrition(Iwood) == 0 && !g.useItem(ITEM_COUNT));
    puts("PASS: station-gated oven, animal drops, duplicate kill denial, raw and cooked "
         "nutrition/consumption.");
}
